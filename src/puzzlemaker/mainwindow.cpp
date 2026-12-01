//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Editor main window, file management, autosave, and map compile
//          (VBSP/VVIS/VRAD/publish) orchestration
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include <time.h>

#include "mainwindow.h"
#include "viewport.h"
#include "datamodel.h"
#include "editoritemfactory.h"
#include "editoruimanager.h"
#include "editoruipalette.h"
#include "actionfactory.h"
#include "keybindings.h"

//-----------------------------------------------------------------------------
// Globals
//-----------------------------------------------------------------------------
QString PORTAL2_INSTALL_FOLDER;
QString PORTAL2_MOD_FOLDER;
CVoxelTestChamber g_TestChamber;
CEditorItemFactory g_ItemManager;

double g_flCurTime = 0.0;
double g_flDeltaTime = 0.0;

extern bool g_bIsDevPreview;

//-----------------------------------------------------------------------------
// CQP2EditorMainWindow implementation
//-----------------------------------------------------------------------------
CQP2EditorMainWindow::CQP2EditorMainWindow( QWidget *parent )
	: QMainWindow( parent )
	, m_pViewport( NULL )
	, m_bLastCompileFailed( false )
	, m_nCompileFailedErrorCode( 0 )
	, m_imsecsLastExport( 0 )
	, m_pVBSPProcess( NULL )
	, m_pVVISProcess( NULL )
	, m_pVRADProcess( NULL )
	, m_pPublishProcess( NULL )
{
	ResetPuzzleData();

	KeyBindings_Initialize();
	ReadOptionsFromRegistryAndApply();

	g_ItemManager.Init();

	m_pViewport = new CQP2EditorViewport( NULL );
	ReadOptionsFromRegistryAndApply();

	QString strWindowTitle = UNTITILED_PUZZLE_NAME + "[*] - Experimental Chamber Convolver";
	setWindowTitle( QApplication::translate( "MainWindow", strWindowTitle.Get() ) );
	setWindowModified( false );

	m_pElapsedTimerToGame = new QElapsedTimer();

	QString strSDKPath = PORTAL2_INSTALL_FOLDER + "sdk_content/";
	m_puzzleInfo.m_strPuzzleTitle = UNTITILED_PUZZLE_NAME;
	m_strPathnameFileExport = strSDKPath + "maps/" + PREVIEW_FILE_NAME + ".vmf";
	m_eCompileStep = PUZZLE_COMPILE_NONE;

	Initialize();
}

void CQP2EditorMainWindow::Initialize( void )
{
	InitializeTimer();
	CActionFactory::Get()->Init( this );
}

void CQP2EditorMainWindow::closeEvent( QEvent *event )
{
	if ( OKtoContinue() )
	{
		WriteOptionsToRegistry();
		WriteWindowGeometryPreferences();
		event->accept();
	}
	else
	{
		event->ignore();
	}
}

void CQP2EditorMainWindow::UpdateWindowTitle( void )
{
	QString title;
	title += m_puzzleInfo.m_strPuzzleTitle;
	title += "[*]";
	title += QApplication::translate( "MainWindow", " - Portal2 Puzzle Maker" );
	setWindowTitle( title );
}

bool CQP2EditorMainWindow::OKtoContinue( void )
{
	if ( g_TestChamber.GetChamberDirty() )
	{
		QString msg = "\n ";
		if ( m_puzzleInfo.m_strPuzzleTitle == UNTITILED_PUZZLE_NAME )
		{
			msg += "Untitled puzzle ";
		}
		else
		{
			msg += QString( "Puzzle  \"" ) + (const char *)m_puzzleInfo.m_strPuzzleTitle + "\"  ";
		}
		msg += QApplication::translate( "MainWindow", "has unsaved changes.\t\n" );

		QMessageBox::warning(
			this,
			QString( "Save Changes" ),
			msg,
			(QMessageBox::StandardButtons)( QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel ) );

		qDebug() << "Discarding existing puzzle" << (const char *)m_puzzleInfo.m_strPuzzleTitle;
	}

	return true;
}

void CQP2EditorMainWindow::NewChamberSlot( void )
{
	NewChamber( false );
}

bool CQP2EditorMainWindow::NewChamber( bool bFromGameMenu )
{
	qDebug() << "New chamber!";

	if ( !OKtoContinue() )
	{
		return false;
	}

	m_pViewport->ResetTestChamber();
	ChamberUnModified();

	if ( !bFromGameMenu )
	{
		g_TestChamber.MarkPreviewDirty( true );
	}

	ResetPuzzleData();
	SetPuzzleTitle( UNTITILED_PUZZLE_NAME );
	m_imsecsLastExport = g_TestChamber.GetLastCompileTimeMS();

	g_pUIManager->GetPallete()->ShowPalette();
	CActionFactory::Get()->ClearData();

	return true;
}

void CQP2EditorMainWindow::OpenChamberSlot( void )
{
	QString filename;
	if ( OKtoContinue() )
	{
		QString strPuzzlePath = PORTAL2_INSTALL_FOLDER + PUZZLE_PATH;
		if ( !filename.isEmpty() )
		{
			OpenChamber( filename );
		}
	}
}

void CQP2EditorMainWindow::OpenChamber( const QString &strFileName )
{
	QString strPuzzlePath = PORTAL2_INSTALL_FOLDER + PUZZLE_PATH;
	bool bAutoSave = false;
	QString strAutoSaveName = PUZZLE_PATH + (const char *)m_puzzleInfo.m_strSteamIDPath + AUTOSAVE_FILE_NAME;
	if ( strFileName == strAutoSaveName )
	{
		bAutoSave = true;
	}

	if ( g_TestChamber.ReadP2CFile( strFileName ) )
	{
		if ( bAutoSave )
		{
			if ( m_puzzleInfo.m_uTimeStamp_Created != 0 )
			{
				m_puzzleInfo.m_strPuzzleFileName = PUZZLE_PATH + (const char *)m_puzzleInfo.m_strSteamIDPath + QString::number( (__int64)m_puzzleInfo.m_uTimeStamp_Created ) + QString( ".p2c" );
			}
			else
			{
				m_puzzleInfo.m_strPuzzleFileName = UNTITILED_PUZZLE_NAME;
			}
		}

		m_imsecsLastExport = g_TestChamber.GetLastCompileTimeMS();
		qDebug() << "Loaded puzzle" << strFileName;
		m_pViewport->Reset();

		if ( bAutoSave )
		{
			g_TestChamber.MarkChamberDirty( true );
			ChamberModified();
		}
		else
		{
			QFileInfo info( strFileName );
			ChamberUnModified();
			UpdateRecentFileActions( strFileName );
		}

		CActionFactory::Get()->ClearData();
	}
	else
	{
		QMessageBox::warning( this, QString( "Open Fail" ), QString( "File could not be read" ), QMessageBox::Ok );
	}
}

void CQP2EditorMainWindow::SetFileInfo( const QString &strFileName )
{
	QFileInfo puzzlePath( strFileName );
	m_puzzleInfo.m_strPuzzleFileName = strFileName + ".p2c";
	m_puzzleInfo.m_strPuzzleTitle = puzzlePath.fileName();
	m_puzzleInfo.m_uFileID = 0;
}

void CQP2EditorMainWindow::SaveChamberSlot( void )
{
	SaveChamber( false );
}

bool CQP2EditorMainWindow::SaveChamberAs( void )
{
	return SaveChamber( false );
}

QString CQP2EditorMainWindow::GetPuzzlePath( void )
{
	QString strPuzzlePath;
	strPuzzlePath = PORTAL2_MOD_FOLDER + PUZZLE_PATH + (const char *)m_puzzleInfo.m_strSteamIDPath;

	QFile puzzlePath( strPuzzlePath );
	if ( !puzzlePath.exists() )
	{
		if ( !QDir( "." ).mkpath( strPuzzlePath ) )
		{
			return QString( "" );
		}
	}

	return strPuzzlePath;
}

bool CQP2EditorMainWindow::SaveChamber( bool bAutoSave )
{
	if ( bAutoSave && m_pViewport->IsItemBeingCreated() )
	{
		return false;
	}

	QString strPuzzlePath = GetPuzzlePath();
	if ( strPuzzlePath.isEmpty() )
	{
		qDebug() << ( QString( " Can't save. Needs: " ) + strPuzzlePath );
		QMessageBox::warning(
			this,
			QString( "Portal2 Puzzle Editor" ),
			QString( "\nPortal2 Authoring Tools could not be found.\n\n1. Verify that P2 Auth. Tools are installed in Steam->View->Tools\n\n2. Check install folder setting under Editor->Tools->Options\n\n(" ) + PORTAL2_INSTALL_FOLDER + ")\n",
			QMessageBox::Ok );
		return false;
	}

	if ( QString( (const char *)m_puzzleInfo.m_strPuzzleFileName ).isEmpty() && !bAutoSave )
	{
		qDebug() << "Cannot save if the save file name is empty" << (const char *)m_puzzleInfo.m_strPuzzleFileName;
		SaveError();
		return false;
	}

	if ( m_puzzleInfo.m_strPuzzleTitle != UNTITILED_PUZZLE_NAME || bAutoSave )
	{
		QString strRealPuzzleFileName( (const char *)m_puzzleInfo.m_strPuzzleFileName );
		if ( bAutoSave )
		{
			m_puzzleInfo.m_strPuzzleFileName = strPuzzlePath + AUTOSAVE_FILE_NAME;
		}

		m_puzzleInfo.m_uTimeStamp_Modified = _time64( NULL );
		bool bSuccess = g_TestChamber.WriteP2CFile( QString( (const char *)m_puzzleInfo.m_strPuzzleFileName ) );
		if ( bSuccess )
		{
			qDebug() << "Saved puzzle:" << (const char *)m_puzzleInfo.m_strPuzzleFileName;
			if ( !bAutoSave )
			{
				ChamberUnModified();
				UpdateRecentFileActions( QString( (const char *)m_puzzleInfo.m_strPuzzleFileName ) );
				g_TestChamber.MarkChamberDirty( false );
			}
			g_PuzzleMaker.TakeScreenshotAsync( NULL, true, bAutoSave );
		}

		m_puzzleInfo.m_strPuzzleFileName = strRealPuzzleFileName;

		if ( bSuccess )
		{
			return true;
		}
	}

	SaveError();
	return false;
}

void CQP2EditorMainWindow::SaveError( void )
{
	QMessageBox::warning( this, QString( "Portal2 Puzzle Editor" ), QString( "\nUnable to save file.\t\n" ), QMessageBox::Ok );
}

QString CQP2EditorMainWindow::GetSaveFileName( void )
{
	QString strPuzzlePath = PORTAL2_INSTALL_FOLDER + PUZZLE_PATH;
	return QString( (const char *)m_puzzleInfo.m_strPuzzleTitle );
}

void CQP2EditorMainWindow::UpdateRecentFileActions( QString strFileName )
{
}

void CQP2EditorMainWindow::ChamberModified( void )
{
	setWindowModified( true );
	UpdateWindowTitle();
}

void CQP2EditorMainWindow::ChamberUnModified( void )
{
	setWindowModified( false );
	UpdateWindowTitle();
}

void CQP2EditorMainWindow::CreateProgressDialog( void )
{
	m_pElapsedTimerToGame->start();
	m_bLastCompileFailed = false;
	m_nCompileFailedErrorCode = 0;
	m_bCompileCanceled = false;
	m_strFailedProcess = QString();
	QApplication::setOverrideCursor( Qt::WaitCursor );
}

void CQP2EditorMainWindow::DestroyProgressDialog( void )
{
	QApplication::restoreOverrideCursor();
}

void CQP2EditorMainWindow::CreateProcess( QProcess **ppProcess, const QString &program, const QStringList &arguments, const QString &workingDir, const char *pszFinishedFunc )
{
	*ppProcess = new QProcess( this );
	(*ppProcess)->setWorkingDirectory( workingDir );
	(*ppProcess)->start( program, arguments );
}

void CQP2EditorMainWindow::DestroyProcess( QProcess **ppProcess, const char *pProcessName, int iResult )
{
	if ( !*ppProcess )
	{
		return;
	}

	static ConVarRef developer( "developer", false );
	if ( iResult != 0 || developer.GetInt() > 0 )
	{
		Warning( "\n%s %s.\n\n", pProcessName, ( iResult != 0 ) ? "failed" : "succeeded" );

		CSplitString errorLines( (*ppProcess)->readAllStandardOutput().Get(), "\n" );
		for ( int i = 0; i < errorLines.Count(); ++i )
		{
			Warning( "%s\n", errorLines[i] );
		}
		Warning( "\n\n" );

		if ( iResult != 0 )
		{
			m_nCompileFailedErrorCode = iResult;
			m_bLastCompileFailed = true;
			m_strFailedProcess = QString( pProcessName );
			m_eCompileStep = PUZZLE_COMPILE_NONE;
		}
	}

	(*ppProcess)->close();
	(*ppProcess)->deleteLater();
	*ppProcess = NULL;
}

QString CQP2EditorMainWindow::GetExportFileName( VMFExportType exportType )
{
	QString strSDKMapPath = PORTAL2_INSTALL_FOLDER + EXPORT_PATH;
	QString result;

	switch ( exportType )
	{
	case VMF_EXPORT_PREVIEW:
		result = strSDKMapPath + PREVIEW_FILE_NAME;
		break;
	case VMF_EXPORT_PUBLISH:
		result = strSDKMapPath + QString::number( (__int64)m_puzzleInfo.m_uTimeStamp_Created );
		break;
	case VMF_EXPORT_CUSTOM:
		result = strSDKMapPath + m_puzzleInfo.m_strPuzzleTitle.Get() + ".vmf";
		break;
	default:
		break;
	}

	QFileInfo fileInfo( result );
	result = fileInfo.path() + "/" + fileInfo.completeBaseName();
	return result;
}

void CQP2EditorMainWindow::ExportFileToVMF( void )
{
	m_pViewport->CancelCurrentAction();
	if ( !g_ItemManager.AllItemsValid() )
	{
		QMessageBox::warning( this, QString( "Portal2 Puzzle Editor" ), QString( "\nCannot export.  One or more items are in an invalid state.\n" ), QMessageBox::Ok );
		return;
	}

	g_bIsDevPreview = false;
	m_strPathnameFileExport = GetExportFileName( VMF_EXPORT_CUSTOM ) + ".vmf";
	if ( !g_TestChamber.ExportVMFFile( m_strPathnameFileExport ) )
	{
		QMessageBox::warning( this, QString( "Portal 2 Puzzle Builder" ), QString( "Couldn't save file.\n" ), QMessageBox::Ok );
	}
}

void CQP2EditorMainWindow::ExportAndCompileForPreview( void )
{
	ExportAndCompileMap( VMF_EXPORT_PREVIEW );
}

void CQP2EditorMainWindow::ExportAndCompileMap( VMFExportType exportType )
{
	m_CurrentExportType = exportType;

	QFile sdkpath( PORTAL2_INSTALL_FOLDER + EXPORT_PATH );
	if ( !sdkpath.exists() )
	{
		qDebug() << ( QString( " Can't export. Needs: " ) + PORTAL2_INSTALL_FOLDER + EXPORT_PATH );
		QMessageBox::warning(
			this,
			QString( "Portal2 Puzzle Editor" ),
			QString( "\nPortal2 Authoring Tools could not be found.\n\n1. Verify that P2 Auth. Tools are installed in Steam->View->Tools\n\n2. Check install folder setting under Editor->Tools->Options\n\n(" ) + PORTAL2_INSTALL_FOLDER + ")\n",
			QMessageBox::Ok );
		return;
	}

	if ( !g_ItemManager.AllItemsValid() )
	{
		QMessageBox::warning( this, QString( "Portal2 Puzzle Editor" ), QString( "\nCannot compile.  One or more items are in an invalid state.\n" ), QMessageBox::Ok );
		return;
	}

	g_TestChamber.WriteP2CFile( GetPuzzlePath() + ERROR_FILE_NAME );

	CreateProgressDialog();

	g_bIsDevPreview = ( exportType == VMF_EXPORT_PREVIEW );
	m_stringVMFExportFileName = GetExportFileName( m_CurrentExportType );

	if ( !g_TestChamber.ExportVMFFile( m_stringVMFExportFileName + ".vmf" ) )
	{
		DestroyProgressDialog();
		QMessageBox::warning( this, QString( "Simulation Failed" ), QString( "VMF Export failed." ), QMessageBox::Ok );
		return;
	}

	qDebug() << "Compilation time (after export):" << m_pElapsedTimerToGame->elapsed() << "(ms)";

	m_puzzleInfo.m_strMapFileName = m_stringVMFExportFileName + ".bsp";

	QString workingDir = PORTAL2_INSTALL_FOLDER + "bin/";
	QString vbsp = workingDir + "vbsp";
#if defined( _WIN32 )
	vbsp += ".exe";
#endif

	QStringList arguments;
	arguments.push_back( "-entity_limit" );
	arguments.push_back( "1750" );
	arguments.push_back( "-game" );
	arguments.push_back( PORTAL2_MOD_FOLDER );
	arguments.push_back( m_stringVMFExportFileName + ".vmf" );

	CreateProcess( &m_pVBSPProcess, vbsp, arguments, workingDir, "1CompileMapVis(int)" );
	m_eCompileStep = PUZZLE_COMPILE_VBSP;
}

void CQP2EditorMainWindow::CompileCanceled( void )
{
	qDebug() << "Compilation canceled";
	m_bCompileCanceled = true;
	DestroyProgressDialog();
	DestroyProcess( &m_pVBSPProcess, "", 0 );
	DestroyProcess( &m_pVVISProcess, "", 0 );
	DestroyProcess( &m_pVRADProcess, "", 0 );
	m_eCompileStep = PUZZLE_COMPILE_NONE;
}

bool CQP2EditorMainWindow::IsCompiling( void ) const
{
	return ( m_pVBSPProcess != NULL ) || ( m_pVVISProcess != NULL ) || ( m_pVRADProcess != NULL );
}

void CQP2EditorMainWindow::CompileMapVis( int nExitCode )
{
	DestroyProcess( &m_pVBSPProcess, "VBSP", nExitCode );
	if ( m_bCompileCanceled || nExitCode != 0 )
	{
		DestroyProgressDialog();
		m_eCompileStep = PUZZLE_COMPILE_NONE;
		return;
	}

	qDebug() << "Compilation time (after VBSP):" << m_pElapsedTimerToGame->elapsed() << "(ms)";

	QString workingDir = PORTAL2_INSTALL_FOLDER + "bin/";
	QString vvis = workingDir + "vvis";
#if defined( _WIN32 )
	vvis += ".exe";
#endif

	QStringList arguments;
	arguments.push_back( "-game" );
	arguments.push_back( PORTAL2_INSTALL_FOLDER + "portal2" );
	arguments.push_back( m_stringVMFExportFileName + ".bsp" );

	CreateProcess( &m_pVVISProcess, vvis, arguments, workingDir, "1CompileMapLight(int)" );
	m_eCompileStep = PUZZLE_COMPILE_VVIS;
}

void CQP2EditorMainWindow::CompileMapLight( int nExitCode )
{
	DestroyProcess( &m_pVVISProcess, "VVIS", nExitCode );
	if ( m_bCompileCanceled || nExitCode != 0 )
	{
		DestroyProgressDialog();
		m_eCompileStep = PUZZLE_COMPILE_NONE;
		return;
	}

	qDebug() << "Compilation time (after VVIS):" << m_pElapsedTimerToGame->elapsed() << "(ms)";

	QString workingDir = PORTAL2_INSTALL_FOLDER + "bin/";
	QString vrad = workingDir + "vrad";
#if defined( _WIN32 )
	vrad += ".exe";
#endif

	QStringList arguments;
	arguments.push_back( "-final" );
	arguments.push_back( "-staticproppolys" );
	arguments.push_back( "-staticproplighting" );
	arguments.push_back( "-textureshadows" );
	arguments.push_back( "-hdr" );
	arguments.push_back( "-game" );
	arguments.push_back( PORTAL2_INSTALL_FOLDER + "portal2" );
	arguments.push_back( m_stringVMFExportFileName + ".bsp" );

	CreateProcess( &m_pVRADProcess, vrad, arguments, workingDir, "1CopyToGameMaps(int)" );
	m_eCompileStep = PUZZLE_COMPILE_VRAD;
}

bool CQP2EditorMainWindow::CopyFileTo( const QString &src, const QString &dst )
{
	QFile fileIn( src );
	QFile fileOut( dst );

	if ( !fileIn.open( QIODevice::ReadOnly ) )
	{
		return false;
	}

	if ( !fileOut.open( QIODevice::WriteOnly ) )
	{
		return false;
	}

	QDataStream streamIn( &fileIn );
	QDataStream streamOut( &fileOut );
	while ( !streamIn.atEnd() )
	{
		unsigned char byte;
		streamIn >> byte;
		streamOut << byte;
	}

	fileIn.close();
	fileOut.close();
	return true;
}

void CQP2EditorMainWindow::CopyToGameMaps( int nExitCode )
{
	DestroyProcess( &m_pVRADProcess, "VRAD", nExitCode );
	if ( m_bCompileCanceled || nExitCode != 0 )
	{
		DestroyProgressDialog();
		m_eCompileStep = PUZZLE_COMPILE_NONE;
		return;
	}

	qDebug() << "Compilation time (after VRAD):" << m_pElapsedTimerToGame->elapsed() << "(ms)";

	QFileInfo fileInfo( m_stringVMFExportFileName );
	QString src = m_stringVMFExportFileName + ".bsp";
	QString dst;
	if ( m_CurrentExportType != VMF_EXPORT_PREVIEW )
	{
		dst = PORTAL2_MOD_FOLDER + "maps/puzzlemaker/" + (const char *)m_puzzleInfo.m_strSteamIDPath + fileInfo.completeBaseName() + ".bsp";
	}
	else
	{
		dst = PORTAL2_MOD_FOLDER + "maps/puzzlemaker/" + fileInfo.completeBaseName() + ".bsp";
	}

	if ( CopyFileTo( src, dst ) )
	{
		CompileFinished();
	}
	else
	{
		QMessageBox::warning(
			this,
			QString( "Simulation Failed" ),
			QString( "CQP2EditorMainWindow::CopyToGameMaps - could not copy (" ) + src + ") to (" + dst + ")",
			QMessageBox::Ok );
	}
}

void CQP2EditorMainWindow::CompileFinished( void )
{
	DestroyProgressDialog();

	int time = (int)m_pElapsedTimerToGame->elapsed();
	QString nextTask = ( m_CurrentExportType == VMF_EXPORT_PREVIEW ) ? "...launching map!" : "...publishing map!";
	qDebug() << "Compilation time (complete):" << m_pElapsedTimerToGame->elapsed() << "(ms)" << nextTask;

	m_imsecsLastExport = time;
	g_TestChamber.SetLastCompileTime( (float)time * 0.001f );
	m_eCompileStep = PUZZLE_COMPILE_NONE;

	QFile errorFile( GetPuzzlePath() + ERROR_FILE_NAME );
	if ( errorFile.exists() )
	{
		errorFile.remove();
	}

	if ( !m_bCompileCanceled )
	{
		g_TestChamber.SetHasPreviewed( true );
		g_TestChamber.MarkPreviewDirty( false );

		if ( m_CurrentExportType == VMF_EXPORT_PREVIEW )
		{
			if ( m_puzzleInfo.m_bIsCoop == g_PuzzleMaker.IsInCoopSession() )
			{
				g_PuzzleMaker.ClientCmd( QString( "puzzlemaker_show 0; changelevel puzzlemaker/" ) + PREVIEW_FILE_NAME );
			}
			else
			{
				QString strSessionType = m_puzzleInfo.m_bIsCoop ? "mp" : "sp";
				g_PuzzleMaker.ClientCmd( QString( "puzzlemaker_show 0; puzzlemaker_switch_session puzzlemaker/" ) + PREVIEW_FILE_NAME + " " + strSessionType );
			}
		}
		else
		{
			g_PuzzleMaker.ClientCmd( "puzzlemaker_request_publish" );
		}
	}
}

void CQP2EditorMainWindow::PublishToSteam( void )
{
	if ( !g_ItemManager.AllItemsValid() )
	{
		QMessageBox::warning( this, QString( "Portal2 Puzzle Editor" ), QString( "\nCannot publish to Steam.  One or more items are in an invalid state.\n" ), QMessageBox::Ok );
		return;
	}

	SaveChamber( false );
	ExportAndCompileMap( VMF_EXPORT_PUBLISH );
}

void CQP2EditorMainWindow::LaunchPublishTool( void )
{
	QString strImagePath = PORTAL2_INSTALL_FOLDER + "portal2_dlc2/screenshots/";
	QFile imagePath( strImagePath );
	if ( !imagePath.exists() )
	{
		if ( !QDir( "." ).mkpath( strImagePath ) )
		{
			QMessageBox::warning( this, QString( "Unable to take screenshot" ), QString( "\nPlease ensure that " ) + strImagePath + " exists", QMessageBox::Ok );
			return;
		}
	}

	QString SCREENCAP_SUFFIX( ".jpg" );
	QFileInfo fileInfo( QString( (const char *)m_puzzleInfo.m_strPuzzleTitle ) );
	QString strImageName = strImagePath + fileInfo.completeBaseName() + SCREENCAP_SUFFIX;
	if ( !m_pViewport->ScreenCapture( strImageName ) )
	{
		QMessageBox::warning( this, QString( "Unable to take screenshot" ), QString( "\nUnknown error..." ), QMessageBox::Ok );
		return;
	}

	qDebug() << "Took screenshot: " << strImageName;

	QString strMapName = PORTAL2_INSTALL_FOLDER + "portal2/maps/" + fileInfo.completeBaseName() + ".bsp";
	QString workingDir = PORTAL2_INSTALL_FOLDER + "bin/";
	QString strPublish = workingDir + "p2map_publish.exe";

	QStringList arguments;
	arguments.push_back( "-map" );
	arguments.push_back( strMapName );
	arguments.push_back( "-preview" );
	arguments.push_back( strImageName );

	CreateProcess( &m_pPublishProcess, strPublish, arguments, workingDir, "1PublishToSteamFinished( int )" );
}

void CQP2EditorMainWindow::CreatePublishingMessageBox( void )
{
}

void CQP2EditorMainWindow::DestroyPublishingMessageBox( void )
{
}

void CQP2EditorMainWindow::PublishToSteamFinished( int nExitCode )
{
	DestroyProcess( &m_pPublishProcess, "PublishToSteam", nExitCode );
	qDebug() << "CQP2EditorMainWindow::PublishToSteamFinished - Publish process complete";
}

void CQP2EditorMainWindow::WriteOptionsToRegistry( void )
{
	QSettings settings( "Valve", "Portal2Editor" );
	settings.setValue( "Portal2InstallFolder", (const char *)PORTAL2_INSTALL_FOLDER );
	settings.setValue( "PathnameFileExport", (const char *)m_strPathnameFileExport );
	settings.setValue( "GameLaunchOptions", (const char *)m_strGameLaunchOptions );
	settings.setValue( "SecsAutoSaveFrequency", m_iSecsAutoSaveFrequency );
	settings.setValue( "PromptAutoSaveOnStart", m_bPromptAutoSaveOnStart );
	settings.setValue( "LoadAutoSave", m_bLoadAutoSave );
	settings.setValue( "ShouldAutoSave", m_bShouldAutoSave );
	settings.setValue( "TestInGameUI", m_bTestInGameUI );
	settings.setValue( "AnimateMenus", g_bAnimateMenus );
	settings.setValue( "PlaySounds", m_bPlaySounds );
	settings.setValue( "ShowBudgetNumbers", m_bShowBudgetNumbers );
	settings.setValue( "BudgetBarEnabled", m_bBudgetBarEnabled );

	if ( m_pViewport )
	{
		settings.setValue( "ZoomToMouseMode", m_pViewport->GetZoomToMouseMode() );
	}
}

void CQP2EditorMainWindow::ReadOptionsFromRegistryAndApply( void )
{
	QSettings settings( "Valve", "Portal2Editor" );

	PORTAL2_INSTALL_FOLDER = QString( settings.value( "Portal2InstallFolder", "/home" ) );
	m_strPathnameFileExport = QString( settings.value( "PathnameFileExport", "" ) );
	m_strGameLaunchOptions = QString( settings.value( "GameLaunchOptions", "" ) );
	m_iSecsAutoSaveFrequency = settings.value( "SecsAutoSaveFrequency", 60 );
	m_bPromptAutoSaveOnStart = settings.value( "PromptAutoSaveOnStart", true );
	m_bLoadAutoSave = settings.value( "LoadAutoSave", true );
	m_bShouldAutoSave = settings.value( "ShouldAutoSave", true );
	m_bTestInGameUI = settings.value( "TestInGameUI", false );
	g_bAnimateMenus = settings.value( "AnimateMenus", true );
	m_bPlaySounds = settings.value( "PlaySounds", false );
	m_bShowBudgetNumbers = settings.value( "ShowBudgetNumbers", false );
	m_bBudgetBarEnabled = settings.value( "BudgetBarEnabled", false );

	if ( m_pViewport )
	{
		m_pViewport->SetZoomToMouseMode( settings.value( "ZoomToMouseMode", 1 ) );
		m_pViewport->SetDiagonalNudgingEnabled( settings.value( "DiagonalNudgingEnabled", true ) );
		m_pViewport->SetNudgeScreenSpaceEnabled( settings.value( "NudgeScreenspaceEnabled", true ) );
		m_pViewport->OutlineWipeSpeedChanged( settings.value( "OutlineWipeSpeed", 0 ) );
		m_pViewport->SetFull3DOutlineEnabled( settings.value( "Full3DOutline", true ) );
		m_pViewport->SetShouldDrawSelectionMeshes( settings.value( "DrawSelectionMeshes", false ) );
		m_pViewport->SetShouldDrawCaratSolidHint( settings.value( "DrawCaratSolidHint", true ) );
		m_pViewport->SetShouldDrawItemsDebugInfo( settings.value( "DrawItemsDebugInfo", false ) );
	}

	if ( PORTAL2_INSTALL_FOLDER == "/home" )
	{
		QDir curPath( QDir::currentPath() );
		PORTAL2_INSTALL_FOLDER = curPath.absolutePath() + "/";
	}

	PORTAL2_MOD_FOLDER = PORTAL2_INSTALL_FOLDER + "portal2/";

	if ( m_strPathnameFileExport == "" )
	{
		m_strPathnameFileExport = PORTAL2_INSTALL_FOLDER + EXPORT_PATH + PREVIEW_FILE_NAME + ".vmf";
	}
}

void CQP2EditorMainWindow::WriteWindowGeometryPreferences( void )
{
	QSettings settings( "Valve", "Portal2Editor" );
}

void CQP2EditorMainWindow::ReadAndApplyWindowGeometryPreferences( void )
{
}

bool CQP2EditorMainWindow::AutoSaveTimerUpdate( void )
{
	return SaveChamber( true );
}

const PuzzleFilesInfo_t &CQP2EditorMainWindow::GetPuzzleInfo( void ) const
{
	return m_puzzleInfo;
}

void CQP2EditorMainWindow::ResetPuzzleData( void )
{
	m_puzzleInfo.m_strPuzzleTitle = "";
	m_puzzleInfo.m_strDescription = "";
	m_puzzleInfo.m_strPuzzleFileName = "";
	m_puzzleInfo.m_strMapFileName = "";
	m_puzzleInfo.m_strScreenshotFileName = "";
	m_puzzleInfo.m_strSteamIDPath = "";
	m_puzzleInfo.m_uFileID = 0;
	m_puzzleInfo.m_uTimeStamp_Created = _time64( NULL );
	m_puzzleInfo.m_uTimeStamp_Modified = 0;
	m_puzzleInfo.m_bIsCoop = false;
}

void CQP2EditorMainWindow::AutoSaveFrequencyChanged( int nSecs )
{
	m_iSecsAutoSaveFrequency = nSecs;
	WriteOptionsToRegistry();
}

void CQP2EditorMainWindow::ResetAutoSaveTimer( void )
{
}

void CQP2EditorMainWindow::CheckForAutoSave( void )
{
	if ( m_bPromptAutoSaveOnStart && m_bLoadAutoSave )
	{
		QString strAutoSavePath = PORTAL2_INSTALL_FOLDER + PUZZLE_PATH + AUTOSAVE_FILE_NAME + ".p2c";
		QFile autoSavePath( strAutoSavePath );
		if ( autoSavePath.exists() )
		{
			QMessageBox::warning( this, QString( "Portal2 Puzzle Editor" ), QString( "Autosave found and loaded." ), QMessageBox::Ok );
			OpenChamber( strAutoSavePath );
		}
	}

	m_bLoadAutoSave = true;
	WriteOptionsToRegistry();
}

void CQP2EditorMainWindow::InitializeTimer( void )
{
	m_CurTime = m_PrevTime = Plat_FloatTime();
}

void CQP2EditorMainWindow::UpdateMainTimer( void )
{
	m_PrevTime = m_CurTime;
	m_CurTime = Plat_FloatTime();
	g_flDeltaTime = m_CurTime - m_PrevTime;
	if ( g_flDeltaTime > 0.1 )
	{
		g_flDeltaTime = 0.1;
	}
	g_flCurTime += g_flDeltaTime;

	g_ItemManager.FrameUpdate();
	g_TestChamber.FrameUpdate();
	CActionFactory::Get()->FrameUpdate();
	m_pViewport->FrameUpdate();
}

void CQP2EditorMainWindow::ClearAutoSaveFlag( void )
{
	m_bLoadAutoSave = false;

	QString strPuzzlePath = PORTAL2_MOD_FOLDER + PUZZLE_PATH + (const char *)m_puzzleInfo.m_strSteamIDPath;
	char szFullPath[MAX_PATH];
	V_strncpy( szFullPath, strPuzzlePath, sizeof( szFullPath ) );
	V_FixSlashes( szFullPath, '\\' );
	strPuzzlePath = QString( szFullPath );

	QString strAutoSaveName = strPuzzlePath + AUTOSAVE_FILE_NAME;
	QFile autosaveFile( strAutoSaveName );
	if ( autosaveFile.exists() )
	{
		autosaveFile.remove();
	}

	QString strAutoSaveScreenshotName = strPuzzlePath + "autosave.jpg";
	QFile screenshotFile( strAutoSaveScreenshotName );
	if ( screenshotFile.exists() )
	{
		screenshotFile.remove();
	}
}

bool CQP2EditorMainWindow::CanPlaySounds( void )
{
	static ConVarRef puzzlemaker_play_sounds( "puzzlemaker_play_sounds" );
	return puzzlemaker_play_sounds.GetBool();
}

void CQP2EditorMainWindow::SetCanPlaySounds( bool bPlaySounds )
{
	m_bPlaySounds = bPlaySounds;
}

bool CQP2EditorMainWindow::ShouldShowBudgetNumbers( void )
{
	static ConVarRef puzzlemaker_show_budget_numbers( "puzzlemaker_show_budget_numbers" );
	return puzzlemaker_show_budget_numbers.GetBool();
}

void CQP2EditorMainWindow::SetShouldShowBudgetNumbers( bool bShow )
{
	m_bShowBudgetNumbers = bShow;
	WriteOptionsToRegistry();
}

bool CQP2EditorMainWindow::IsBudgetBarEnabled( void )
{
	static ConVarRef puzzlemaker_enable_budget_bar( "puzzlemaker_enable_budget_bar" );
	return puzzlemaker_enable_budget_bar.GetBool();
}

void CQP2EditorMainWindow::SetBudgetBarEnabled( bool bEnabled )
{
	m_bBudgetBarEnabled = bEnabled;
	WriteOptionsToRegistry();
}

float CQP2EditorMainWindow::GetCurrentCompileProgress( int *pnFailedErrorCode, QString *pstrFailedProcess, PuzzleCompileSteps *peCompileStep )
{
	if ( peCompileStep )
	{
		*peCompileStep = m_eCompileStep;
	}

	if ( m_bLastCompileFailed )
	{
		if ( pnFailedErrorCode )
		{
			*pnFailedErrorCode = m_nCompileFailedErrorCode;
		}
		if ( pstrFailedProcess )
		{
			*pstrFailedProcess = m_strFailedProcess;
		}
		return -1.0f;
	}

	QString strOutput;
	int nExpectedChars = 1;
	switch ( m_eCompileStep )
	{
	case PUZZLE_COMPILE_VBSP:
		if ( m_pVBSPProcess )
		{
			strOutput = m_pVBSPProcess->readAllStandardOutput();
		}
		nExpectedChars = 1300;
		break;
	case PUZZLE_COMPILE_VVIS:
		if ( m_pVVISProcess )
		{
			strOutput = m_pVVISProcess->readAllStandardOutput();
		}
		nExpectedChars = 650;
		break;
	case PUZZLE_COMPILE_VRAD:
		if ( m_pVRADProcess )
		{
			strOutput = m_pVRADProcess->readAllStandardOutput();
		}
		nExpectedChars = 7100;
		break;
	default:
		break;
	}

	float flFraction = (float)strOutput.length() / (float)nExpectedChars;
	return flFraction / ( flFraction + 0.2f );
}

CQP2EditorMainWindow *GetMainWindow( void )
{
	return g_PuzzleMaker.GetMainWindow();
}
