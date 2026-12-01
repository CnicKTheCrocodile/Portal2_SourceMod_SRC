//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Editor main window, file management, and map compile orchestration
//
//==========================================================================//

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "viewport.h"

static QString UNTITILED_PUZZLE_NAME( "" );
static QString PREVIEW_FILE_NAME( "preview" );
static QString AUTOSAVE_FILE_NAME( "autosave.p2c" );
static QString ERROR_FILE_NAME( "error.p2c" );
static QString PUZZLE_PATH( "puzzles\\" );
static QString EXPORT_PATH( "sdk_content\\maps\\" );

extern QString PORTAL2_INSTALL_FOLDER;
extern QString PORTAL2_MOD_FOLDER;

class CPuzzleMaker;
class QEvent;

class CQP2EditorMainWindow : public QMainWindow
{
	Q_OBJECT

	friend class CPuzzleMaker;
	friend class QEvent;

public:
	CQP2EditorMainWindow( QWidget *parent = NULL );
	~CQP2EditorMainWindow( void ) {}

	void Initialize( void );
	void CheckForAutoSave( void );
	void UpdateWindowTitle( void );
	const PuzzleFilesInfo_t &GetPuzzleInfo( void ) const;
	void ResetPuzzleData( void );

	void SetPuzzleTitle( const QString &strPuzzleTitle )
	{
		m_puzzleInfo.m_strPuzzleTitle = strPuzzleTitle;
		UpdateWindowTitle();
	}
	void SetPuzzleDescription( const QString &strDescription ) { m_puzzleInfo.m_strDescription = strDescription; }
	void SetPuzzleFileName( const QString &strFileName ) { m_puzzleInfo.m_strPuzzleFileName = strFileName; }
	void SetMapFileName( const QString &strMapName ) { m_puzzleInfo.m_strMapFileName = strMapName; }
	void SetScreenShotName( const QString &strScreenShotName ) { m_puzzleInfo.m_strScreenshotFileName = strScreenShotName; }
	void SetSteamIDPath( const QString &strSteamIDPath ) { m_puzzleInfo.m_strSteamIDPath = strSteamIDPath; }
	void SetTimeStampCreated( unsigned __int64 nTimeStamp ) { m_puzzleInfo.m_uTimeStamp_Created = nTimeStamp; }
	void SetTimeStampModified( unsigned __int64 nTimeStamp ) { m_puzzleInfo.m_uTimeStamp_Modified = nTimeStamp; }
	void SetPuzzleFileID( unsigned int nID ) { m_puzzleInfo.m_uFileID = nID; }
	void SetPuzzleCoopState( bool bIsCoop ) { m_puzzleInfo.m_bIsCoop = bIsCoop; }
	bool IsCoop( void ) const { return m_puzzleInfo.m_bIsCoop; }

	void ClearAutoSaveFlag( void );
	float GetCurrentCompileProgress( int *pErrorCode, QString *pFailedProcess, PuzzleCompileSteps *pCompileStep );
	CQP2EditorViewport *GetViewport( void ) { return m_pViewport; }
	bool CanPlaySounds( void );
	void SetCanPlaySounds( bool bPlaySounds );

public slots:
	void NewChamberSlot( void );
	bool NewChamber( bool bCheckModified = true );
	void OpenChamberSlot( void );
	void SaveChamberSlot( void );
	bool SaveChamberAs( void );
	void ChamberModified( void );
	void ChamberUnModified( void );

	void ExportFileToVMF( void );
	void ExportAndCompileForPreview( void );
	void CompileMapVis( int nExitCode );
	void CompileMapLight( int nExitCode );
	void CopyToGameMaps( int nExitCode );
	void CompileFinished( void );
	void CompileCanceled( void );
	bool IsCompiling( void ) const;

	void PublishToSteam( void );
	void LaunchPublishTool( void );
	void PublishToSteamFinished( int nExitCode );
	void CreatePublishingMessageBox( void );
	void DestroyPublishingMessageBox( void );

	bool ShouldShowBudgetNumbers( void );
	void SetShouldShowBudgetNumbers( bool bShow );
	bool IsBudgetBarEnabled( void );
	void SetBudgetBarEnabled( bool bEnabled );

	void UpdateMainTimer( void );
	void AutoSaveFrequencyChanged( int nSecs );
	bool AutoSaveTimerUpdate( void );

protected:
	enum VMFExportType
	{
		VMF_EXPORT_PREVIEW = 0,
		VMF_EXPORT_PUBLISH = 1,
		VMF_EXPORT_CUSTOM = 2,
	};

	virtual void closeEvent( QEvent *pEvent );
	void UpdateRecentFileActions( QString strFileName );
	bool OKtoContinue( void );
	void ReadOptionsFromRegistryAndApply( void );
	void WriteOptionsToRegistry( void );
	void WriteWindowGeometryPreferences( void );
	void ReadAndApplyWindowGeometryPreferences( void );
	bool CopyFileTo( const QString &strSrc, const QString &strDst );
	void OpenChamber( const QString &strFileName );
	bool SaveChamber( bool bSaveAs = false );
	void SaveError( void );
	QString GetSaveFileName( void );
	void SetFileInfo( const QString &strFileName );

	PuzzleFilesInfo_t		m_puzzleInfo;
	QString GetExportFileName( VMFExportType exportType );
	void ExportAndCompileMap( VMFExportType exportType );
	VMFExportType			m_CurrentExportType;
	CQP2EditorViewport		*m_pViewport;
	QString					m_strPathnameFileExport;

	void CreateProgressDialog( void );
	void DestroyProgressDialog( void );

	QElapsedTimer			*m_pElapsedTimerToGame;
	bool					m_bLastCompileFailed;
	int						m_nCompileFailedErrorCode;
	QString					m_strFailedProcess;
	PuzzleCompileSteps		m_eCompileStep;
	QString					m_stringVMFExportFileName;

	void ResetAutoSaveTimer( void );
	QString GetPuzzlePath( void );

	int						m_iSecsAutoSaveFrequency;
	bool					m_bPromptAutoSaveOnStart;
	bool					m_bLoadAutoSave;
	bool					m_bShouldAutoSave;
	bool					m_bTestInGameUI;
	bool					m_bPlaySounds;
	bool					m_bShowBudgetNumbers;
	bool					m_bBudgetBarEnabled;
	QString					m_strGameLaunchOptions;

	void CreateProcess( QProcess **ppProcess, const QString &strExe, const QStringList &args, const QString &strWorkDir, const char *pszFinishedSlot );
	void DestroyProcess( QProcess **ppProcess, const char *pszName, int nExitCode );

	bool					m_bCompileCanceled;
	int						m_imsecsLastExport;
	QProcess				*m_pVBSPProcess;
	QProcess				*m_pVVISProcess;
	QProcess				*m_pVRADProcess;
	QProcess				*m_pPublishProcess;
	double					m_CurTime;
	double					m_PrevTime;

	void InitializeTimer( void );
};

CQP2EditorMainWindow *GetMainWindow( void );

#endif // MAINWINDOW_H
