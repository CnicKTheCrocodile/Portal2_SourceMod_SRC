//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Internal header for the Portal 2 Puzzle Maker (CPuzzleMaker,
//          Qt-compatibility wrappers, and Source-backed OpenGL shim)
//
//==========================================================================//

#ifndef PUZZLEMAKER_INTERNAL_H
#define PUZZLEMAKER_INTERNAL_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_pch.h"
#include "puzzlemaker/puzzlemaker.h"
#include "dmxloader/dmxloader.h"
#include "tier0/vprof.h"
#include "igameevents.h"

// Global Source Engine interface pointers used by the Puzzle Maker
extern IVEngineClient			*engine;
extern IMaterialSystem			*materials;
extern CGlobalVarsBase			*gpGlobals;
extern IVModelInfoClient		*modelinfo;
extern IVModelRender			*modelrender;
extern IGameEventManager2		*gameeventmanager;

class QString;
class QStringList;
class QFileInfoList;
class QFile;
class QWidget;
class QPixmap;
class QCursor;
class QColor;
class QPoint;
class QPointF;
class QRect;
class QRectF;
class QVector2D;
class QVector3D;
class QVector4D;
class QMatrix4x4;
class CQP2EditorMainWindow;
class CPuzzleModel;
class CPuzzleTexture;
class CPuzzleMakerFrame;

//-----------------------------------------------------------------------------
// CPuzzleMaker - concrete implementation of IPuzzleMaker
//-----------------------------------------------------------------------------
class CPuzzleMaker : public IPuzzleMaker
{
public:
	CPuzzleMaker( void );
	virtual ~CPuzzleMaker( void );

	// IPuzzleMaker implementation
	virtual void Connect(	IFileSystem *_g_pFullFileSystem, IVEngineClient *_engine, IMaterialSystem *_materials, CGlobalVarsBase *_gpGlobals,
							IMDLCache *_g_pMDLCache, IVModelInfoClient *_modelinfo, IVModelRender *_modelrender, IStudioRender *_g_pStudioRender,
							vgui::ISurface *_g_pVGuiSurface, vgui::IInput *_g_pVGuiInput, vgui::IVGUILocalize *_g_pVGuiLocalize,
							IProcessUtils *_g_pProcessUtils, ICvar *_g_pCVar, IGameEventManager2 *_g_pGameEventManager );

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void Show( bool bShow );
	virtual bool IsVisible( void );
	virtual bool FrameUpdate( bool bIgnore = false );

	virtual void RenderPuzzleMaker( FlashlightState_t	*pFlashlight	= NULL,
									CTextureReference	*pDepthTexture	= NULL,
									CTextureReference	*pColorTexture	= NULL,
									VMatrix				*pWorldToShadow	= NULL );
	virtual void RenderPuzzleMakerGlow( void );
	virtual void RenderPuzzleMakerUI( int xOrigin, int yOrigin );

	virtual bool ShouldRenderWorld( void );
	virtual void UpdateSnapshot( ITexture *pTexture );
	virtual bool GetDepthShadowState( FlashlightState_t &flashlightState );

	virtual void OnKeyCodeTyped(		ButtonCode_t code );
	virtual void OnKeyCodeReleased(		ButtonCode_t code );
	virtual void OnMousePressed(		ButtonCode_t code );
	virtual void OnMouseReleased(		ButtonCode_t code );
	virtual void OnMouseDoublePressed(	ButtonCode_t code );
	virtual void OnMouseWheeled(		int delta );
	virtual void OnCursorMoved(			int x, int y );

	virtual void NewPuzzle( bool bFromGameMenu );
	virtual void LoadPuzzle( const char *name );
	virtual void SavePuzzle( bool bGenerateFileName );
	virtual void CompilePuzzle( void );
	virtual void CancelCompile( void );
	virtual bool IsCompiling( void );
	virtual void SetActive( bool bActive );
	virtual bool GetActive( void ) const;
	virtual bool HasUnsavedChanges( void );
	virtual bool HasUncompiledChanges( void );
	virtual bool HasErrors( void );
	virtual bool IsOverLimits( void );
	virtual bool IsSaving( void );
	virtual void TakeScreenshotAsync( void (*pt2Callback)( const char * ), bool bUsePuzzleName, bool bAutoSave = false );
	virtual const PuzzleFilesInfo_t &GetPuzzleInfo( void ) const;
	virtual void SetPuzzleInfo( const PuzzleFilesInfo_t &publishInfo );
	virtual bool CanShowInGameMenu( void );
	virtual void RestartSounds( void );
	virtual void StopSounds( void );
	virtual float GetCurrentCompileProgress( int *pnFailedErrorCode, CUtlString *pstrFailedProcess, PuzzleCompileSteps *peCompileStep );
	virtual void GetTagsForCurrentPuzzle( CUtlVector< const char * > &vecTags );
	virtual bool RequestQuitGame( PuzzleMakerQuitReason_t reason );
	virtual bool CanQuitGame( void );
	virtual void QuitGame( void );

	virtual void PostInit( CPuzzleMakerFrame *pFrame );
	virtual void LevelInitPreEntity( void );
	virtual void LevelInitPostEntity( void );
	virtual void LevelShutdownPostEntity( void );
	virtual void Shutdown( void );

	virtual void LoadPuzzle_Dev( const char *name );
	virtual void SavePuzzle_Dev( const char *name );
	virtual void ExportPuzzle_Dev( const char *name );
	virtual void PublishPuzzle_Dev( void );
	virtual void AutoSave_Dev( void );

	virtual void UpdateSaveFileVersion( KeyValues *pKeyValues, const char *pFileName );
	virtual bool IsInCoopSession( void );

	// Internal helpers
	CQP2EditorMainWindow *GetMainWindow( void ) { return m_pWindow; }
	GLGlobalState &GLState( void ) { return *m_pGLState; }

	unsigned int LoadOpenGLTexture( const QString &filename );
	unsigned int LoadOpenGLModel( const QString &filename );
	CPuzzleModel *GetOpenGLModel( unsigned int handle );
	IMaterial *GetOpenGLTexture( unsigned int handle );
	unsigned int LoadCustomCursor( const char *pFilename );
	void SetMouseCursor( unsigned int handle );
	void ClientCmd( const char *pCommand );
	void GetTextSize( unsigned long hFont, const wchar_t *pText, int &nWide, int &nTall );
	wchar_t *FindLocalizedString( const char *pToken );
	bool TakeScreenshotSync( const QString &filename );
	bool IsTakingScreenshotASyncNotAutoSave( void ) const { return m_bScreenshotRequested && !m_bScreenshotForAutoSave; }
	void GetAnimationInfo( unsigned int handle, int nSequence, float *pflCycleRate, bool *pbLooping );
	void PrecacheSounds( void );
	void PlaySound( const char *pszSoundName );
	void StopSound( const char *pszSoundName ) {}

private:
	bool IsVisible_Internal( void );
	void ProcessQtEventQueue( void );
	bool UpdateQProcesses( void );
	void EnableInput( bool bEnable );
	void EnableMatQueueMode( bool bEnable );
	int GetKeyboardModifiers( void );
	void QueueKeyEvent( int nType, ButtonCode_t code );
	void QueueMouseEvent( int nType, ButtonCode_t code );
	void UpdateDepthShadowMap( FlashlightState_t *pFlashlight, CTextureReference *pDepthTexture, CTextureReference *pColorTexture, VMatrix *pWorldToShadow );
	void RenderFlashlightPass( FlashlightState_t *pFlashlight, CTextureReference *pDepthTexture, VMatrix *pWorldToShadow );
	void BeginSelectionMode( int x, int y );
	void EndSelectionMode( void );
	void SetPuzzleName( const char *pName );
	void DoAutosave( void );
	void UpdateSaveAsync( void );
	void UpdateScreenshotAsync( void );
	QString GetSteamIDPath( void ) const;

	bool							m_bShowing;
	bool							m_bActive;
	float							m_flTransition;
	float							m_flZoomScale;
	bool							m_bInputEnabled;
	int								m_LastUpdateFrame;
	bool							m_bIsInLevel;
	bool							m_bCanQuitGame;
	int								m_nCachedSSSlot;
	CQP2EditorMainWindow			*m_pWindow;
	GLGlobalState					*m_pGLState;
	CPuzzleMakerFrame				*m_pFrame;
	CTSQueue< IQEvent * >			m_EventQueue;
	CUtlVector< CPuzzleModel * >	m_Models;
	CUtlVector< CPuzzleTexture * >	m_Textures;
	CTextureReference				m_ShadowCookieTexture;
	CTextureReference				m_NoShadowCookieTexture;
	CMaterialReference				m_pDepthWrite;
	CMaterialReference				m_pSnapshot;
	bool							m_bSnapshotDirty;
	int								m_nOldMatQueueMode;
	int								m_nCursorX;
	int								m_nCursorY;
	bool							m_bScreenshotRequested;
	bool							m_bScreenshotForAutoSave;
	ScreenshotCallback_t			m_pfnScreenshot;
	bool							m_bIsSaving;
	float							m_flSaveStartTime;
	bool							m_bHasToggledViewMode;

	friend class CGLStateScope;
	friend void glBegin_RenderState( void );
	friend void glEnd_RenderState( void );
	friend void glBegin( int prim, int num );
	friend void glEnd( void );
	friend void qglColor( const QColor &col );
	friend void glColor3ub( unsigned char r, unsigned char g, unsigned char b );
	friend void glColor4ub( unsigned char r, unsigned char g, unsigned char b, unsigned char a );
	friend void glTexCoord2f( const float u, const float v );
	friend void glVertex3f( const float x, const float y, const float z );
	friend void glMatrixMode( MaterialMatrixMode_t mode );
	friend void glPushMatrix( void );
	friend void glPopMatrix( void );
	friend void glLoadMatrixd( const float *m );
	friend void glLoadIdentity( void );
	friend void glTranslatef( float x, float y, float z );
	friend void glRotatef( float ang, float x, float y, float z );
	friend void gluPerspective( double fovY, double aspect, double nearZ, double farZ );
	friend void glOrtho( double left, double right, double bottom, double top, double nearZ, double farZ );
	friend void glBindTexture( int type, int handle );
	friend void glEnable( int id );
	friend void glDisable( int id );
	friend void glDepthMask( bool enableDepthWrite );
	friend void glDepthFunc( int id );
	friend void qglClearColor( const QColor &c );
	friend void glClear( unsigned int nFlags );
	friend void glFogi( unsigned int id, unsigned int val );
	friend void glFogf( unsigned int id, float fVal );
	friend void glFogfv( unsigned int id, float *pVal );
	friend void glHint( unsigned int id, unsigned int val );
	friend void glCallList( int list, int nSequence, float flCycle, bool bWireframe );
	friend void glInitNames( void );
	friend void glLoadName( unsigned int id );
	friend void glPushName( unsigned int id );
	friend void glPopName( void );
	friend void glSelectBuffer( int nBufferSize, unsigned int *pBuffer );
	friend int glRenderMode( unsigned int nMode );
	friend void glGetIntegerv( unsigned int id, int *pValues );
	friend void gluPickMatrix( double x, double y, double w, double h, int * const viewport );
};

extern CPuzzleMaker g_PuzzleMaker;
extern double g_flCurTime;
extern double g_flDeltaTime;
extern int g_glLineWidth;

bool ScreenCapture_JPEG( const QString &fileName );

#if !defined( QT_DLL )

//-----------------------------------------------------------------------------
// Qt compatibility macros & math/memory helpers
//-----------------------------------------------------------------------------
#ifndef Q_OBJECT
#define Q_OBJECT
#endif
#ifndef slots
#define slots
#endif
#ifndef signals
#define signals public
#endif
#ifndef emit
#define emit
#endif
#ifndef SIGNAL
#define SIGNAL( x ) #x
#endif
#ifndef SLOT
#define SLOT( x ) #x
#endif

typedef unsigned char quint8;
typedef unsigned short quint16;
typedef unsigned int quint32;
typedef unsigned long long quint64;
typedef signed char qint8;
typedef short qint16;
typedef int qint32;
typedef long long qint64;
typedef float qreal;

namespace Qt
{
	enum CaseSensitivity
	{
		CaseInsensitive = 0,
		CaseSensitive = 1,
	};

	enum ContextMenuPolicy
	{
		NoContextMenu = 0,
		DefaultContextMenu = 1,
		ActionsContextMenu = 2,
		CustomContextMenu = 3,
		PreventContextMenu = 4,
	};

	enum CursorShape
	{
		ArrowCursor = 0,
		CrossCursor = 1,
		WaitCursor = 2,
		PointingHandCursor = 3,
		NumCursorShapes = 4,
	};

	enum Key
	{
		Key_Escape = 0x01000000,
		Key_Tab = 0x01000001,
		Key_Backspace = 0x01000003,
		Key_Enter = 0x01000005,
		Key_Insert = 0x01000006,
		Key_Delete = 0x01000007,
		Key_Pause = 0x01000008,
		Key_Print = 0x01000009,
		Key_Home = 0x01000010,
		Key_End = 0x01000011,
		Key_Left = 0x01000012,
		Key_Up = 0x01000013,
		Key_Right = 0x01000014,
		Key_Down = 0x01000015,
		Key_PageUp = 0x01000016,
		Key_PageDown = 0x01000017,
		Key_Shift = 0x01000020,
		Key_Control = 0x01000021,
		Key_Alt = 0x01000023,
		Key_F1 = 0x01000030,
		Key_F2 = 0x01000031,
		Key_F3 = 0x01000032,
		Key_F4 = 0x01000033,
		Key_F5 = 0x01000034,
		Key_F6 = 0x01000035,
		Key_F7 = 0x01000036,
		Key_F8 = 0x01000037,
		Key_F9 = 0x01000038,
		Key_F10 = 0x01000039,
		Key_F11 = 0x0100003a,
		Key_F12 = 0x0100003b,
		Key_Menu = 0x01000055,
		Key_Space = 0x20,
		Key_Apostrophe = 0x27,
		Key_Asterisk = 0x2a,
		Key_Plus = 0x2b,
		Key_Minus = 0x2d,
		Key_Slash = 0x2f,
		Key_0 = 0x30,
		Key_1 = 0x31,
		Key_2 = 0x32,
		Key_3 = 0x33,
		Key_4 = 0x34,
		Key_5 = 0x35,
		Key_6 = 0x36,
		Key_7 = 0x37,
		Key_8 = 0x38,
		Key_9 = 0x39,
		Key_Semicolon = 0x3b,
		Key_Equal = 0x3d,
		Key_A = 0x41,
		Key_B = 0x42,
		Key_C = 0x43,
		Key_D = 0x44,
		Key_E = 0x45,
		Key_F = 0x46,
		Key_G = 0x47,
		Key_H = 0x48,
		Key_I = 0x49,
		Key_J = 0x4a,
		Key_K = 0x4b,
		Key_L = 0x4c,
		Key_M = 0x4d,
		Key_N = 0x4e,
		Key_O = 0x4f,
		Key_P = 0x50,
		Key_Q = 0x51,
		Key_R = 0x52,
		Key_S = 0x53,
		Key_T = 0x54,
		Key_U = 0x55,
		Key_V = 0x56,
		Key_W = 0x57,
		Key_X = 0x58,
		Key_Y = 0x59,
		Key_Z = 0x5a,
		Key_BracketLeft = 0x5b,
		Key_Backslash = 0x5c,
		Key_BracketRight = 0x5d,
		Key_Underscore = 0x5f,
	};

	enum KeyboardModifiers
	{
		NoModifier = 0x00000000,
		ShiftModifier = 0x02000000,
		ControlModifier = 0x04000000,
		AltModifier = 0x08000000,
		MetaModifier = 0x10000000,
	};

	enum MouseButtons
	{
		NoButton = 0x00000000,
		LeftButton = 0x00000001,
		RightButton = 0x00000002,
		MidButton = 0x00000004,
		XButton1 = 0x00000008,
		XButton2 = 0x00000010,
		MouseButtonMask = 0x000000ff,
	};

	typedef MouseButtons MouseButton;
}

template < typename T >
inline T qAbs( const T &val ) { return ( val < 0 ) ? -val : val; }
inline int qRound( float val ) { return ( val < 0.0f ) ? (int)( val - 0.5f ) : (int)( val + 0.5f ); }
inline float qSqrt( float val ) { return sqrtf( val ); }
inline float qPow( float x, float y ) { return powf( x, y ); }
inline unsigned short qFromLittleEndian( const unsigned short &src ) { return src; }
inline unsigned int qFromLittleEndian( const unsigned int &src ) { return src; }
inline float qFromLittleEndian( const float &src ) { return src; }
inline void qMemSet( void *pDest, int c, unsigned int n ) { V_memset( pDest, c, n ); }

template < typename T >
inline T qMin( const T &a, const T &b ) { return ( a < b ) ? a : b; }
template < typename T >
inline T qMax( const T &a, const T &b ) { return ( a > b ) ? a : b; }
template < typename T >
inline T qBound( const T &minVal, const T &val, const T &maxVal ) { return qMax( minVal, qMin( maxVal, val ) ); }

//-----------------------------------------------------------------------------
// QVector - Qt vector wrapper backed by CUtlVector
//-----------------------------------------------------------------------------
template < class T >
class QVector : public CUtlVector< T >
{
public:
	QVector( void ) : CUtlVector< T >() {}
	QVector( int n ) : CUtlVector< T >() { if ( n > 0 ) this->InsertMultipleBefore( 0, n ); }
	QVector( const QVector< T > &src ) : CUtlVector< T >()
	{
		for ( int i = 0; i < src.size(); ++i )
		{
			this->AddToTail( src[i] );
		}
	}

	int size( void ) const { return this->Count(); }
	int count( void ) const { return this->Count(); }
	void clear( void ) { this->Purge(); }
	void append( const T &src ) { this->AddToTail( src ); }
	void remove( int i ) { this->Remove( i ); }
	int indexOf( const T &src ) const { return this->Find( src ); }
	bool isEmpty( void ) const { return this->Count() == 0; }
	T &at( int i ) { return this->Element( i ); }
	const T &at( int i ) const { return this->Element( i ); }
	T &front( void ) { return this->Element( 0 ); }
	T &last( void ) { return this->Element( this->Count() - 1 ); }
	void pop_front( void ) { this->Remove( 0 ); }
	void pop_back( void ) { this->Remove( this->Count() - 1 ); }
	void push_front( const T &src ) { this->AddToHead( src ); }
	void push_back( const T &src ) { this->AddToTail( src ); }
	void resize( int n )
	{
		int diff = n - this->Count();
		if ( diff > 0 )
		{
			this->InsertMultipleBefore( this->Count(), diff );
		}
		else if ( diff < 0 )
		{
			this->RemoveMultipleFromTail( -diff );
		}
	}
	void fill( const T &val )
	{
		for ( int i = 0; i < this->Count(); ++i )
		{
			this->Element( i ) = val;
		}
	}
	bool contains( const T &src ) { return this->Find( src ) != -1; }
};

//-----------------------------------------------------------------------------
// QMap - Qt map wrapper backed by CUtlMap
//-----------------------------------------------------------------------------
template < class K >
inline bool QMapLessFunc( const K &a, const K &b )
{
	return a < b;
}

template < class K, class V >
class QMap : public CUtlMap< K, V, unsigned short >
{
public:
	QMap( void ) : CUtlMap< K, V, unsigned short >( QMapLessFunc< K > ) {}

	void insert( const K &key, const V &value )
	{
		unsigned short idx = this->Find( key );
		if ( idx == this->InvalidIndex() )
		{
			this->Insert( key, value );
		}
		else
		{
			this->Element( idx ) = value;
		}
	}

	bool contains( const K &key ) const
	{
		return this->Find( key ) != this->InvalidIndex();
	}

	V &operator[]( const K &key )
	{
		return this->Element( this->Find( key ) );
	}

	const V &operator[]( const K &key ) const
	{
		return this->Element( this->Find( key ) );
	}

	int size( void ) const
	{
		return this->Count();
	}

	int count( void ) const
	{
		return this->Count();
	}

	bool remove( const K &key )
	{
		return this->Remove( key );
	}
};

//-----------------------------------------------------------------------------
// QString - Qt string wrapper backed by CUtlString
//-----------------------------------------------------------------------------
class QString : public CUtlString
{
public:
	QString( void ) : CUtlString() {}
	QString( const char *pString ) : CUtlString( pString ) {}
	QString( const QString &string ) : CUtlString( string ) {}

	bool contains( const char *pSearchString ) const { return V_strstr( Get(), pSearchString ) != NULL; }
	void append( const char *pString ) { Append( pString ); }
	void append( char letter )
	{
		int nLen = Length();
		SetLength( nLen + 1 );
		Get()[nLen] = letter;
		Get()[nLen + 1] = '\0';
	}
	int size( void ) const { return Length(); }
	void resize( int nLen ) { SetLength( nLen ); }
	bool isEmpty( void ) const { return Length() == 0; }
	int toInt( void ) const { return V_atoi( Get() ); }
	unsigned int toUInt( void ) const { return (unsigned int)strtoul( Get(), NULL, 10 ); }
	float toFloat( void ) const { return V_atof( Get() ); }
	QString toUpper( void ) const
	{
		QString result( *this );
		if ( Length() != 0 )
		{
			V_strupr( result.Get() );
		}
		return result;
	}
	QString toLower( void ) const
	{
		QString result( *this );
		if ( Length() != 0 )
		{
			V_strlower( result.Get() );
		}
		return result;
	}
	int length( void ) const { return Length(); }
	void clear( void ) { Set( "" ); }

	QString &replace( const QString &before, const QString &after, Qt::CaseSensitivity cs = Qt::CaseSensitive )
	{
		if ( Length() != 0 )
		{
			static char buf[4096];
			bool bCaseSensitive = ( cs == Qt::CaseSensitive );
			V_StrSubst( Get(), (const char *)before, (const char *)after, buf, sizeof( buf ), bCaseSensitive );
			Set( buf );
		}
		return *this;
	}

	QStringList split( const char *pSeparator ) const;

	QString &setNum( float f )
	{
		Format( "%g", f );
		return *this;
	}

	const char *toAscii( void ) const { return Get(); }

	static QString number( int n ) { QString s; s.Format( "%d", n ); return s; }
	static QString number( float f )
	{
		QString s;
		if ( f == -0.0f )
		{
			f = 0.0f;
		}
		s.Format( "%g", f );
		return s;
	}
	static QString number( unsigned int n ) { QString s; s.Format( "%u", n ); return s; }
	static QString number( __int64 n ) { QString s; s.Format( "%lld", n ); return s; }

	bool operator<( const QString &other ) const { return V_stricmp( Get(), other.Get() ) < 0; }

	static wchar_t *fromWCharArray( wchar_t *pwcsString ) { return pwcsString; }
};

template <>
inline bool QMapLessFunc< QString >( const QString &a, const QString &b )
{
	return V_stricmp( a.Get(), b.Get() ) < 0;
}

inline const QString operator+( const QString &s1, const QString &s2 )
{
	QString res( s1 );
	res += s2;
	return res;
}

inline const QString operator+( const char *s1, const QString &s2 )
{
	QString res( s1 );
	res += s2;
	return res;
}

inline const QString operator+( const QString &s1, const char *s2 )
{
	QString res( s1 );
	res += s2;
	return res;
}

//-----------------------------------------------------------------------------
// QStringList
//-----------------------------------------------------------------------------
class QStringList : public QVector< QString >
{
public:
	QStringList( void ) : QVector< QString >() {}
	QStringList( const QStringList &src ) : QVector< QString >( src ) {}
};

inline QStringList QString::split( const char *pSeparator ) const
{
	CSplitString splitString( Get(), pSeparator );
	QStringList result;
	for ( int i = 0; i < splitString.Count(); ++i )
	{
		result.AddToTail( QString( splitString[i] ) );
	}
	return result;
}

//-----------------------------------------------------------------------------
// QList - Qt linked list wrapper backed by CUtlLinkedList
//-----------------------------------------------------------------------------
template < class T >
class QList : public CUtlLinkedList< T, unsigned short >
{
public:
	int count( void ) { return this->Count(); }
	void pop_front( void ) { this->Remove( this->Head() ); }
	void pop_back( void ) { this->Remove( this->Tail() ); }
	void push_back( const T &src ) { this->AddToTail( src ); }
	bool isEmpty( void ) { return this->Count() == 0; }
	T &last( void ) { return this->Element( this->Tail() ); }
	T &back( void ) { return this->Element( this->Tail() ); }
	T &front( void ) { return this->Element( this->Head() ); }
};

//-----------------------------------------------------------------------------
// QVector3D / QVector2D / QVector4D
//-----------------------------------------------------------------------------
class QVector3D : public Vector
{
public:
	QVector3D( void ) : Vector( 0.0f, 0.0f, 0.0f ) {}
	QVector3D( float x, float y, float z ) : Vector( x, y, z ) {}
	QVector3D( const QVector3D &src ) : Vector( src ) {}
	QVector3D( const Vector &src ) : Vector( src ) {}

	void setX( float val ) { Vector::x = val; }
	void setY( float val ) { Vector::y = val; }
	void setZ( float val ) { Vector::z = val; }
	float x( void ) const { return Vector::x; }
	float y( void ) const { return Vector::y; }
	float z( void ) const { return Vector::z; }

	void normalize( void ) { VectorNormalize( *this ); }
	QVector3D normalized( void ) const
	{
		QVector3D v( *this );
		VectorNormalize( v );
		return v;
	}
	float lengthSquared( void ) const { return LengthSqr(); }
	float length( void ) const { return Length(); }

	static QVector3D crossProduct( const QVector3D &a, const QVector3D &b )
	{
		return QVector3D(
			a.y() * b.z() - a.z() * b.y(),
			a.z() * b.x() - a.x() * b.z(),
			a.x() * b.y() - a.y() * b.x() );
	}
	static float dotProduct( const QVector3D &a, const QVector3D &b )
	{
		return DotProduct( a, b );
	}

private:
	bool isNull( void ) const;
	bool operator==( const QVector3D &other ) const;
};

inline const QVector3D operator+( const QVector3D &a, const QVector3D &b )
{
	QVector3D res( a );
	res += b;
	return res;
}

inline const QVector3D operator-( const QVector3D &a, const QVector3D &b )
{
	QVector3D res( a );
	res -= b;
	return res;
}

inline const QVector3D operator*( const QVector3D &a, const float &s )
{
	QVector3D res( a );
	res *= s;
	return res;
}

inline const QVector3D operator*( const float &s, const QVector3D &a )
{
	QVector3D res( a );
	res *= s;
	return res;
}

inline const QVector3D operator*( const QVector3D &a, const QVector3D &b )
{
	QVector3D res( a );
	res *= b;
	return res;
}

inline const QVector3D operator/( const QVector3D &a, const float &s )
{
	QVector3D res( a );
	res /= s;
	return res;
}

class QVector2D : public Vector2D
{
public:
	QVector2D( void ) : Vector2D( 0.0f, 0.0f ) {}
	QVector2D( float x, float y ) : Vector2D( x, y ) {}
	QVector2D( const Vector2D &src ) : Vector2D( src ) {}
	QVector2D( const QVector2D &src ) : Vector2D( src ) {}

	void setX( float val ) { Vector2D::x = val; }
	void setY( float val ) { Vector2D::y = val; }
	float x( void ) const { return Vector2D::x; }
	float y( void ) const { return Vector2D::y; }
	float lengthSquared( void ) const { return LengthSqr(); }
	float length( void ) const { return Length(); }
};

class QVector4D : public Vector4D
{
public:
	QVector4D( void ) : Vector4D( 0.0f, 0.0f, 0.0f, 0.0f ) {}
	QVector4D( float x, float y, float z, float w ) : Vector4D( x, y, z, w ) {}
	QVector4D( const QVector3D &src ) : Vector4D( src.x(), src.y(), src.z(), 0.0f ) {}
	QVector4D( const QVector4D &src ) : Vector4D( src ) {}

	void setX( float val ) { Vector4D::x = val; }
	void setY( float val ) { Vector4D::y = val; }
	void setZ( float val ) { Vector4D::z = val; }
	void setW( float val ) { Vector4D::w = val; }
	float x( void ) const { return Vector4D::x; }
	float y( void ) const { return Vector4D::y; }
	float z( void ) const { return Vector4D::z; }
	float w( void ) const { return Vector4D::w; }
	QVector3D toVector3D( void ) const { return QVector3D( Vector4D::x, Vector4D::y, Vector4D::z ); }
};

//-----------------------------------------------------------------------------
// QPoint / QPointF
//-----------------------------------------------------------------------------
class QPoint
{
public:
	QPoint( void ) : mX( 0 ), mY( 0 ) {}
	QPoint( int x, int y ) : mX( x ), mY( y ) {}

	int x( void ) const { return mX; }
	int y( void ) const { return mY; }

private:
	int mX;
	int mY;
};

inline QPoint operator-( const QPoint &a, const QPoint &b )
{
	return QPoint( a.x() - b.x(), a.y() - b.y() );
}

class QPointF
{
public:
	QPointF( void ) : mX( 0.0f ), mY( 0.0f ) {}
	QPointF( float x, float y ) : mX( x ), mY( y ) {}
	QPointF( const QPoint &pt ) : mX( (float)pt.x() ), mY( (float)pt.y() ) {}

	float x( void ) const { return mX; }
	float y( void ) const { return mY; }
	void setX( float x ) { mX = x; }
	void setY( float y ) { mY = y; }

private:
	bool isNull( void ) { return mX == 0.0f && mY == 0.0f; }

	float mX;
	float mY;
};

//-----------------------------------------------------------------------------
// QColor
//-----------------------------------------------------------------------------
class QColor : public Color
{
public:
	QColor( void ) : Color( 255, 255, 255, 255 ) {}
	QColor( const Color &c ) : Color( c ) {}
	QColor( int r, int g, int b, int a = 255 ) : Color( r, g, b, a ) {}

	int red( void ) const { return r(); }
	int green( void ) const { return g(); }
	int blue( void ) const { return b(); }
	int alpha( void ) const { return a(); }

	float redF( void ) const { return r() / 255.0f; }
	float greenF( void ) const { return g() / 255.0f; }
	float blueF( void ) const { return b() / 255.0f; }
	float alphaF( void ) const { return a() / 255.0f; }

	void setRgb( int r, int g, int b, int a = 255 ) { SetColor( r, g, b, a ); }
	void setAlpha( int a ) { ( *this )[3] = (unsigned char)a; }
	void setAlphaF( float a ) { ( *this )[3] = (unsigned char)(int)( a * 255.999f ); }

	QColor lighter( int factor = 150 ) const
	{
		float s = factor * 0.01f;
		int nr = clamp( qRound( r() * s ), 0, 255 );
		int ng = clamp( qRound( g() * s ), 0, 255 );
		int nb = clamp( qRound( b() * s ), 0, 255 );
		return QColor( nr, ng, nb, a() );
	}
};

//-----------------------------------------------------------------------------
// QMatrix4x4
//-----------------------------------------------------------------------------
class QMatrix4x4 : public VMatrix
{
public:
	QMatrix4x4( void ) { MatrixSetIdentity( *this ); }

	void setToIdentity( void ) { MatrixSetIdentity( *this ); }

	QVector3D operator*( const QVector3D &vVec ) const
	{
		QVector3D result;
		result.setX( m[0][0] * vVec.x() + m[0][1] * vVec.y() + m[0][2] * vVec.z() + m[0][3] );
		result.setY( m[1][0] * vVec.x() + m[1][1] * vVec.y() + m[1][2] * vVec.z() + m[1][3] );
		result.setZ( m[2][0] * vVec.x() + m[2][1] * vVec.y() + m[2][2] * vVec.z() + m[2][3] );
		return result;
	}

	QVector4D row( int nRow ) const { return QVector4D( m[nRow][0], m[nRow][1], m[nRow][2], m[nRow][3] ); }
	QVector4D column( int nCol ) const { return QVector4D( m[0][nCol], m[1][nCol], m[2][nCol], m[3][nCol] ); }
	const float *constData( void ) const { return Base(); }

	void setColumn( int nCol, const QVector3D &column )
	{
		m[0][nCol] = column.x();
		m[1][nCol] = column.y();
		m[2][nCol] = column.z();
	}

	void translate( const QVector3D &vPos )
	{
		VMatrix trans, res;
		MatrixBuildTranslation( trans, vPos );
		MatrixMultiply( *this, trans, res );
		*static_cast< VMatrix * >( this ) = res;
	}

	void translate( float x, float y, float z )
	{
		translate( QVector3D( x, y, z ) );
	}

	void rotate( float angleInDegrees, const QVector3D &vector )
	{
		VMatrix rot, res;
		MatrixBuildRotationAboutAxis( rot, vector, angleInDegrees );
		MatrixMultiply( *this, rot, res );
		*static_cast< VMatrix * >( this ) = res;
	}

	void rotate( float angleInDegrees, float x, float y, float z )
	{
		rotate( angleInDegrees, QVector3D( x, y, z ) );
	}

	void scale( const QVector3D &s )
	{
		VMatrix scaleMat, res;
		MatrixBuildScale( scaleMat, s );
		MatrixMultiply( *this, scaleMat, res );
		*static_cast< VMatrix * >( this ) = res;
	}

	QMatrix4x4 inverted( bool *bSuccess = NULL ) const
	{
		QMatrix4x4 result;
		bool bLocalSuccess = InverseGeneral( result );
		if ( bSuccess )
		{
			*bSuccess = bLocalSuccess;
		}
		return result;
	}
};

//-----------------------------------------------------------------------------
// QTimer / QElapsedTimer
//-----------------------------------------------------------------------------
class QTimer
{
public:
	QTimer( void *parent = NULL ) {}
	void setInterval( float ms ) { m_IntervalMS = ms; }
	void start( void ) {}
	void stop( void ) {}

private:
	float m_IntervalMS;
};

class QElapsedTimer
{
public:
	QElapsedTimer( void ) : m_flStartTime( -1.0 ) {}
	void start( void ) { m_flStartTime = Plat_FloatTime(); }
	__int64 elapsed( void ) { return (__int64)( ( Plat_FloatTime() - m_flStartTime ) * 1000.0 ); }
	bool isValid( void ) { return m_flStartTime >= 0.0; }

private:
	double m_flStartTime;
};

//-----------------------------------------------------------------------------
// Event hierarchy: IQEvent -> QEvent -> QInputEvent -> QKeyEvent / QMouseEvent / QWheelEvent / QContextMenuEvent
//-----------------------------------------------------------------------------
class IQEvent
{
public:
	virtual void Process( void ) = 0;
	virtual bool IsReady( void ) = 0;
};

class QEvent : public IQEvent
{
public:
	enum Type
	{
		None = 0,
		MouseButtonPress = 2,
		MouseButtonRelease = 3,
		MouseButtonDblClick = 4,
		MouseMove = 5,
		KeyPress = 6,
		KeyRelease = 7,
		Enter = 10,
		Leave = 11,
		Close = 19,
		Wheel = 31,
		DragEnter = 60,
		DragMove = 61,
		DragLeave = 62,
		Drop = 63,
		ContextMenu = 82,
	};

	QEvent( Type nType ) : m_nType( nType ) {}
	virtual ~QEvent( void ) {}

	Type type( void ) { return m_nType; }
	void accept( void ) {}
	void ignore( void ) {}

	virtual void Process( void );
	virtual bool IsReady( void ) { return true; }

private:
	QEvent( void );

	Type m_nType;
};

class QInputEvent : public QEvent
{
public:
	QInputEvent( QEvent::Type nType, Qt::KeyboardModifiers nModifiers )
		: QEvent( nType )
		, m_nModifiers( nModifiers )
	{
	}
	virtual ~QInputEvent( void ) {}

	Qt::KeyboardModifiers modifiers( void ) const { return m_nModifiers; }
	void setModifiers( Qt::KeyboardModifiers nModifiers ) { m_nModifiers = nModifiers; }

private:
	Qt::KeyboardModifiers m_nModifiers;
};

class QKeyEvent : public QInputEvent
{
public:
	QKeyEvent( QEvent::Type nType, Qt::Key nKey, Qt::KeyboardModifiers nModifiers, bool bAutoRepeat = false )
		: QInputEvent( nType, nModifiers )
		, m_nKey( nKey )
	{
	}
	virtual ~QKeyEvent( void ) {}

	Qt::Key key( void ) const { return m_nKey; }

private:
	Qt::Key m_nKey;
};

class QMouseEvent : public QInputEvent
{
public:
	QMouseEvent( QEvent::Type type, const QPoint &pos, Qt::MouseButtons button, Qt::MouseButtons buttons, Qt::KeyboardModifiers modifiers )
		: QInputEvent( type, modifiers )
		, m_Pos( pos )
		, m_Button( button )
		, m_Buttons( buttons )
	{
	}
	virtual ~QMouseEvent( void ) {}

	const QPoint &pos( void ) const { return m_Pos; }
	Qt::MouseButtons button( void ) const { return m_Button; }
	Qt::MouseButtons buttons( void ) const { return m_Buttons; }

private:
	QPoint				m_Pos;
	Qt::MouseButtons	m_Button;
	Qt::MouseButtons	m_Buttons;
};

class QWheelEvent : public QInputEvent
{
public:
	QWheelEvent( const QPoint &pos, int delta, Qt::KeyboardModifiers modifiers )
		: QInputEvent( QEvent::Wheel, modifiers )
		, m_Pos( pos )
		, m_nDelta( delta )
	{
	}
	virtual ~QWheelEvent( void ) {}

	const QPoint &pos( void ) const { return m_Pos; }
	int delta( void ) const { return m_nDelta; }

private:
	QPoint	m_Pos;
	int		m_nDelta;
};

class QContextMenuEvent : public QInputEvent
{
public:
	QContextMenuEvent( Qt::KeyboardModifiers modifiers )
		: QInputEvent( QEvent::ContextMenu, modifiers )
	{
	}
	virtual ~QContextMenuEvent( void ) {}
};

//-----------------------------------------------------------------------------
// File & Directory I/O wrappers: QIODevice, QFile, QFileInfo, QFileInfoList, QDir, QDataStream
//-----------------------------------------------------------------------------
namespace QIODevice
{
	enum OpenModeFlag
	{
		ReadOnly = 1,
		WriteOnly = 2,
	};
}

namespace QSysInfo
{
	enum Endian
	{
		BigEndian = 0,
		LittleEndian = 1,
	};

	const Endian ByteOrder = LittleEndian;
}

class QFile
{
public:
	QFile( const char *filename )
		: m_bOpen( false )
	{
		m_FileName = QString( filename );
	}
	~QFile( void )
	{
		close();
	}

	bool exists( void ) const
	{
		QString temp( m_FileName );
		temp.StripTrailingSlash();
		return g_pFullFileSystem->FileExists( temp );
	}

	bool isOpen( void ) const { return m_bOpen; }

	void close( void )
	{
		if ( m_bOpen && m_Flag == QIODevice::WriteOnly )
		{
			g_pFullFileSystem->WriteFile( m_FileName, NULL, m_Buffer );
		}
		m_Buffer.Purge();
		m_bOpen = false;
	}

	bool open( QIODevice::OpenModeFlag flag )
	{
		m_Flag = flag;
		if ( flag == QIODevice::ReadOnly )
		{
			m_bOpen = g_pFullFileSystem->ReadFile( m_FileName, NULL, m_Buffer );
		}
		else
		{
			m_Buffer.PutChar( 0 );
			m_bOpen = g_pFullFileSystem->WriteFile( m_FileName, NULL, m_Buffer );
			m_Buffer.Purge();
		}
		return m_bOpen;
	}

	bool remove( void )
	{
		if ( !exists() )
		{
			return false;
		}
		close();
		g_pFullFileSystem->RemoveFile( m_FileName, NULL );
		return true;
	}

	void setFileName( const QString &filename )
	{
		close();
		m_FileName = filename;
	}

	unsigned int size( void ) { return (unsigned int)m_Buffer.TellPut(); }

private:
	QString					m_FileName;
	bool					m_bOpen;
	CUtlBuffer				m_Buffer;
	QIODevice::OpenModeFlag	m_Flag;

	friend class QDataStream;
};

class QFileInfo
{
public:
	QFileInfo( const QString &filename )
	{
		char temp[1024];
		g_pFullFileSystem->RelativePathToFullPath( filename, "GAME", temp, sizeof( temp ) );
		m_FullName = QString( temp );

		V_ExtractFilePath( m_FullName, temp, sizeof( temp ) );
		V_StripTrailingSlash( temp );
		m_Path = QString( temp );

		V_FileBase( m_FullName, temp, sizeof( temp ) );
		m_BaseName = QString( temp );

		m_Extension = QString( V_GetFileExtension( m_FullName ) );
		m_FileName = m_BaseName + "." + m_Extension;
	}

	const QString &completeBaseName( void ) const { return m_BaseName; }
	const QString &fileName( void ) const { return m_FileName; }
	const QString &path( void ) const { return m_Path; }

private:
	QString m_Path;
	QString m_BaseName;
	QString m_Extension;
	QString m_FileName;
	QString m_FullName;
};

class QFileInfoList : public QVector< QFileInfo >
{
public:
	QFileInfoList( void ) : QVector< QFileInfo >() {}
	QFileInfoList( const QFileInfoList &src ) : QVector< QFileInfo >( src ) {}
};

class QDir
{
public:
	QDir( const char *path = "" )
	{
		char temp[1024];
		V_strncpy( temp, path, sizeof( temp ) );
		Clean( temp );
		m_Path = QString( temp );
	}

	bool cdUp( void )
	{
		char temp[1024];
		V_ExtractFilePath( m_Path, temp, sizeof( temp ) );
		Clean( temp );
		m_Path = QString( temp );
		return true;
	}

	QString absolutePath( void )
	{
		char temp[1024];
		V_MakeAbsolutePath( temp, sizeof( temp ), m_Path );
		Clean( temp );
		return QString( temp );
	}

	bool mkpath( const QString &path )
	{
		g_pFullFileSystem->CreateDirHierarchy( path, NULL );
		QFile f( path );
		return f.exists();
	}

	static QString currentPath( void )
	{
		char temp[1024];
		V_GetCurrentDirectory( temp, sizeof( temp ) );
		Clean( temp );
		return QString( temp );
	}

	QFileInfoList entryInfoList( const QStringList &nameFilters ) const
	{
		QFileInfoList result;
		FileFindHandle_t hFind = FILESYSTEM_INVALID_FIND_HANDLE;
		for ( int i = 0; i < nameFilters.size(); ++i )
		{
			const char *pszFileName = g_pFullFileSystem->FindFirst( m_Path + nameFilters[i], &hFind );
			while ( pszFileName )
			{
				QString strFileName( pszFileName );
				QFileInfo fileInfo( strFileName );
				result.AddToTail( fileInfo );
				pszFileName = g_pFullFileSystem->FindNext( hFind );
			}
		}
		return result;
	}

private:
	static char *Clean( char *path )
	{
		V_StripTrailingSlash( path );
		V_FixSlashes( path, '/' );
		return path;
	}

	QString m_Path;
};

class QDataStream
{
public:
	enum Version
	{
		Qt_4_6 = 12,
		Qt_4_7 = 12,
	};

	enum FloatingPointPrecision
	{
		SinglePrecision = 0,
		DoublePrecision = 1,
	};

	enum ByteOrder
	{
		BigEndian = 0,
		LittleEndian = 1,
	};

	enum Status
	{
		Ok = 0,
		ReadPastEnd = 1,
		ReadCorruptData = 2,
	};

	QDataStream( QFile *pFile ) : m_pFile( pFile )
	{
		if ( pFile->m_Flag == QIODevice::ReadOnly )
		{
			pFile->m_Buffer.SeekGet( CUtlBuffer::SEEK_HEAD, 0 );
		}
		if ( pFile->m_Flag == QIODevice::WriteOnly )
		{
			pFile->m_Buffer.SeekPut( CUtlBuffer::SEEK_HEAD, 0 );
		}
	}

	bool atEnd( void ) { return m_pFile->m_Buffer.TellGet() == m_pFile->m_Buffer.TellMaxPut(); }
	void setVersion( Version version ) {}
	void setFloatingPointPrecision( FloatingPointPrecision precision ) {}
	void setByteOrder( ByteOrder endianness ) {}
	Status status( void ) { return m_pFile->m_Buffer.IsValid() ? Ok : ReadPastEnd; }

	void operator>>( unsigned char &result ) { result = m_pFile->m_Buffer.GetUnsignedChar(); }
	void operator>>( unsigned short &result ) { result = (unsigned short)m_pFile->m_Buffer.GetShort(); }
	void operator>>( unsigned int &result ) { result = (unsigned int)m_pFile->m_Buffer.GetInt(); }
	void operator>>( float &result ) { result = m_pFile->m_Buffer.GetFloat(); }

	void skipRawData( int nBytes ) { m_pFile->m_Buffer.SeekGet( CUtlBuffer::SEEK_CURRENT, nBytes ); }
	void operator<<( const unsigned char &data ) { m_pFile->m_Buffer.PutUnsignedChar( data ); }
	void writeRawData( const char *s, int len ) { m_pFile->m_Buffer.Put( s, len ); }

private:
	QDataStream( void );

	QFile *m_pFile;
};

//-----------------------------------------------------------------------------
// QSettings / qVariantValue
//-----------------------------------------------------------------------------
class QSettings
{
public:
	QSettings( const QString &, const QString & ) {}
	const char *value( const char *key, const char *defaultValue ) { return defaultValue; }
	int value( const char *key, int defaultValue ) { return defaultValue; }
	bool value( const char *key, bool defaultValue ) { return defaultValue; }
	void setValue( const char *key, const char *value ) {}
	void setValue( const char *key, int value ) {}
	void setValue( const char *key, bool value ) {}
	void remove( const char *key ) {}
};

template < typename T >
inline T qVariantValue( const T &value )
{
	return value;
}

//-----------------------------------------------------------------------------
// QPixmap / QCursor / QRect / QRectF / QFont / QFontMetrics
//-----------------------------------------------------------------------------
class QPixmap
{
public:
	QPixmap( const QString &filename ) : m_Filename( filename ) {}

	QString m_Filename;

private:
	QPixmap( void );
};

class QCursor
{
public:
	QCursor( Qt::CursorShape shape ) : m_Cursor( (unsigned int)shape ) {}
	QCursor( const QPixmap &pixmap, int hotX = -1, int hotY = -1 )
	{
		QString pngName( pixmap.m_Filename );
		pngName.replace( QString( ".png" ), QString( ".cur" ), Qt::CaseInsensitive );
		m_Cursor = g_PuzzleMaker.LoadCustomCursor( pngName.Get() );
	}

	unsigned int shape( void ) const { return m_Cursor; }

private:
	QCursor( void );

	unsigned int m_Cursor;
};

class QRect
{
public:
	QRect( int nWidth, int nHeight ) : m_nWidth( nWidth ), m_nHeight( nHeight ) {}
	int width( void ) { return m_nWidth; }
	int height( void ) { return m_nHeight; }

private:
	int m_nWidth;
	int m_nHeight;
};

class QRectF
{
public:
	QRectF( void ) : m_x( 0.0f ), m_y( 0.0f ), m_w( 0.0f ), m_h( 0.0f ) {}
	QRectF( float x, float y, float w, float h ) : m_x( x ), m_y( y ), m_w( w ), m_h( h ) {}

	bool contains( float x, float y )
	{
		return ( x >= m_x ) && ( x <= ( m_x + m_w ) ) && ( y >= m_y ) && ( y <= ( m_y + m_h ) );
	}

private:
	float m_x;
	float m_y;
	float m_w;
	float m_h;
};

class QFont
{
public:
	QFont( void ) : m_FontHandle( 0 ) {}
	QFont( unsigned long fontHandle ) : m_FontHandle( fontHandle ) {}
	QFont( const QFont &font ) : m_FontHandle( font.m_FontHandle ) {}

	unsigned long GetHandle( void ) const { return m_FontHandle; }

private:
	unsigned long m_FontHandle;
};

class QFontMetrics
{
public:
	QFontMetrics( const QFont &font ) : m_Font( font ) {}

	QRect tightBoundingRect( const wchar_t *pwcsText )
	{
		unsigned long font = m_Font.GetHandle();
		if ( font )
		{
			int nWide = 0, nTall = 0;
			g_PuzzleMaker.GetTextSize( font, pwcsText, nWide, nTall );
			return QRect( nWide, nTall );
		}
		return QRect( 0, 0 );
	}

private:
	QFont m_Font;
};

//-----------------------------------------------------------------------------
// QWidget / QMainWindow / QApplication / QMessageBox / QProcess / QDebug / QSound
//-----------------------------------------------------------------------------
class QWidget
{
public:
	QWidget( void ) : m_Width( 640 ), m_Height( 480 ) {}

	void update( void ) {}
	void setFocus( void ) {}
	void enterEvent( QEvent *event ) {}
	void leaveEvent( QEvent *event ) {}
	void setMouseTracking( bool enable ) {}
	void setAcceptDrops( bool enable ) {}
	void setCursor( const QCursor &cursor ) { g_PuzzleMaker.SetMouseCursor( cursor.shape() ); }
	void resize( int w, int h ) { m_Width = w; m_Height = h; }
	int width( void ) const { return m_Width; }
	int height( void ) const { return m_Height; }
	void setContextMenuPolicy( Qt::ContextMenuPolicy ) {}

private:
	int m_Width;
	int m_Height;
};

class QMainWindow : public QWidget
{
public:
	QMainWindow( QWidget * = NULL ) : QWidget(), m_Modified( false ) {}

	void setWindowTitle( const QString & ) {}
	void close( void ) {}
	void setCentralWidget( QWidget * ) {}
	void setWindowModified( bool modified ) { m_Modified = modified; }
	bool isWindowModified( void ) { return m_Modified; }
	QPoint pos( void ) const { return QPoint( 0, 0 ); }
	bool isMaximized( void ) const { return true; }

private:
	bool m_Modified;
};

class QApplication
{
public:
	static QString translate( const char *context, const char *text )
	{
		return QString( text );
	}

	static void setOverrideCursor( Qt::CursorShape shape )
	{
		Stack().push_back( shape );
		g_PuzzleMaker.SetMouseCursor( shape );
	}

	static void restoreOverrideCursor( void )
	{
		if ( Stack().size() > 1 )
		{
			Stack().pop_back();
		}
		g_PuzzleMaker.SetMouseCursor( Stack().last() );
	}

private:
	static QVector< Qt::CursorShape > &Stack( void )
	{
		static QVector< Qt::CursorShape > s_CursorStack;
		if ( s_CursorStack.isEmpty() )
		{
			s_CursorStack.push_back( Qt::ArrowCursor );
		}
		return s_CursorStack;
	}
};

class QMessageBox
{
public:
	enum StandardButtons
	{
		NoButton = 0x00000000,
		Ok = 0x00000400,
		Save = 0x00000800,
		Yes = 0x00004000,
		No = 0x00010000,
		Cancel = 0x00400000,
		Discard = 0x00800000,
	};

	static void warning( QWidget *parent, const QString &title, const QString &text, StandardButtons buttons = Ok, StandardButtons defaultButton = NoButton )
	{
		CUtlString title_ = title.Replace( '\n', ' ' );
		CUtlString text_ = text.Replace( '\n', ' ' );
		Warning( "[PORTAL2 PUZZLEMAKER] (%s) (%s)\n", title_.Get(), text_.Get() );
	}

	static void critical( QWidget *parent, const QString &title, const QString &text, StandardButtons buttons = Ok, StandardButtons defaultButton = NoButton )
	{
		warning( parent, title, text, buttons, defaultButton );
	}
};

class QProcess
{
public:
	enum ProcessState
	{
		NotRunning = 0,
		Starting = 1,
		Running = 2,
	};

	QProcess( QWidget *pCaller = NULL ) : m_pProcess( NULL ), m_nExitCode( 0 ) {}
	~QProcess( void ) { close(); }

	void deleteLater( void ) { delete this; }
	void setWorkingDirectory( const QString &workingDir ) { m_WorkingDir = workingDir; }

	void start( const QString &program, const QStringList &arguments )
	{
		AddArgument( program );
		for ( int i = 0; i < arguments.size(); ++i )
		{
			AddArgument( arguments[i] );
		}

		CUtlString workDir = ( m_WorkingDir.Length() != 0 ) ? CUtlString( m_WorkingDir ) : CUtlString( (const char *)NULL );
		m_pProcess = g_pProcessUtils->StartProcess( m_Command, STARTPROCESS_CONNECTSTDPIPES | STARTPROCESS_FATPIPES, workDir );
		if ( !m_pProcess )
		{
			m_StdErr = QString( "Failed to start process (" ) + (const char *)m_Command + ") with working dir (" + (const char *)m_WorkingDir + ")";
			m_nExitCode = -1;
		}
	}

	void close( void )
	{
		if ( m_pProcess )
		{
			DrainPipes();
			m_nExitCode = m_pProcess->GetExitCode();
			m_pProcess->Abort();
			m_pProcess->Release();
			m_pProcess = NULL;
		}
	}

	ProcessState state( void )
	{
		DrainPipes();
		if ( m_pProcess && m_pProcess->IsComplete() )
		{
			close();
		}
		return m_pProcess ? Running : NotRunning;
	}

	int exitCode( void ) { return m_nExitCode; }

	QString readAllStandardOutput( void )
	{
		DrainPipes();
		return QString( ( m_StdOut + "\n\n" + (const char *)m_StdErr ).Get() );
	}

private:
	void AddArgument( const CUtlString &argument )
	{
		if ( m_Command.Length() != 0 )
		{
			m_Command += " ";
		}
		if ( V_strstr( argument, " " ) && !V_strstr( argument, "\"" ) )
		{
			m_Command += QString( "\"" ) + (const char *)argument + "\"";
		}
		else
		{
			m_Command += argument;
		}
	}

	void DrainPipes( void )
	{
		if ( m_pProcess )
		{
			CUtlString newSpew;
			IPipeRead *pPipeRead = m_pProcess->GetStdout();
			if ( pPipeRead )
			{
				pPipeRead->ReadAvailable( newSpew, INT_MAX );
				m_StdOut += newSpew;
			}
			pPipeRead = m_pProcess->GetStderr();
			if ( pPipeRead )
			{
				pPipeRead->ReadAvailable( newSpew, INT_MAX );
				m_StdErr += newSpew;
			}
		}
	}

	IProcess	*m_pProcess;
	CUtlString	m_Command;
	CUtlString	m_WorkingDir;
	CUtlString	m_StdOut;
	CUtlString	m_StdErr;
	int			m_nExitCode;
};

class QDebug
{
public:
	QDebug( void ) {}
	~QDebug( void )
	{
		if ( m_String.Length() != 0 )
		{
			Msg( "[PORTAL2 PUZZLEMAKER] %s\n", m_String.Get() );
		}
	}

	QDebug &operator<<( const QString &b ) { m_String += QString( " " ) + b; return *this; }
	QDebug &operator<<( const char *b ) { return *this << QString( b ); }
	QDebug &operator<<( int b ) { return *this << QString::number( b ); }
	QDebug &operator<<( unsigned int b ) { return *this << QString::number( b ); }
	QDebug &operator<<( __int64 b ) { return *this << QString::number( b ); }
	QDebug &operator<<( float b ) { return *this << QString::number( b ); }
	QDebug &operator<<( const QVector3D &b )
	{
		CFmtStr str( "(%g,%g,%g)", b.x(), b.y(), b.z() );
		return *this << str.Access();
	}

	QString m_String;
};

inline QDebug qDebug( void ) { return QDebug(); }

class QSound
{
public:
	static void play( const char *pszSoundName ) { g_PuzzleMaker.PlaySound( pszSoundName ); }

private:
	QSound( void );
};

//-----------------------------------------------------------------------------
// Source-backed OpenGL compatibility state & functions
//-----------------------------------------------------------------------------
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef float GLfloat;
typedef double GLdouble;
typedef unsigned char GLubyte;
typedef unsigned int GLenum;
typedef unsigned int GLbitfield;
typedef bool GLboolean;

struct GLGlobalState
{
	GLGlobalState( void )
	{
		memset( this, 0, sizeof( GLGlobalState ) );
		m_bDepthWrite = true;
		m_bDepthTest = true;
		m_ClearColour.SetColor( 255, 255, 255, 255 );
		m_Color.SetColor( 255, 255, 255, 255 );
		m_fFogEnd = 10000.0f;
	}

	CMatRenderContextPtr	m_pRenderContext;
	unsigned int			m_nColourClears;
	unsigned int			m_nDepthClears;
	unsigned int			m_nBatches;
	unsigned int			m_nPickCalls;
	CFastTimer				m_PickTimer;
	float					m_fPickTimeMS;
	unsigned int			*m_pSelectionBuffer;
	int						m_nSelectionBufferSize;
	bool					m_bSelectionMode;
	int						m_nSelectionDepth;
	MaterialMatrixMode_t	m_nMatrixMode;
	int						m_nMatrixStackDepth;
	bool					m_bShadowsEnabled;
	bool					m_bFlashlightPass;
	bool					m_bGlowPass;
	bool					m_bDepthWrite;
	bool					m_bDepthTest;
	bool					m_bTextureEnable;
	CMaterialReference		m_pOverrideMaterial;
	unsigned int			m_nCurTextureHandle;
	unsigned int			m_nViewportWidth;
	unsigned int			m_nViewportHeight;
	Color					m_ClearColour;
	bool					m_bFogEnable;
	float					m_fFogStart;
	float					m_fFogEnd;
	float					m_fFogDensity;
	Color					m_FogColour;
	Vector					m_vShadowDir;
	IMesh					*m_pMesh;
	CMeshBuilder			*m_pMeshBuilder;
	MaterialPrimitiveType_t	m_nPrimType;
	int						m_nVerts;
	Color					m_Color;
	Vector					m_TexCoord;
};

#define PM_FOURCC( a, b, c, d ) ( (unsigned int)(a) | ( (unsigned int)(b) << 8 ) | ( (unsigned int)(c) << 16 ) | ( (unsigned int)(d) << 24 ) )

#define GL_QUADS				PM_FOURCC( 'Q', 'U', 'A', 'D' )
#define GL_LINES				PM_FOURCC( 'L', 'I', 'N', 'E' )
#define GL_TRIANGLES			PM_FOURCC( 'T', 'R', 'I', '_' )
#define GL_TEXTURE_2D			PM_FOURCC( 'T', 'X', '2', 'D' )
#define GL_BLEND				PM_FOURCC( 'B', 'L', 'N', 'D' )
#define GL_CULL_FACE			PM_FOURCC( 'C', 'U', 'L', 'L' )
#define GL_DEPTH_TEST			PM_FOURCC( 'Z', 'T', 'S', 'T' )
#define GL_FOG					PM_FOURCC( 'F', 'O', 'G', '_' )
#define GL_LESS					PM_FOURCC( 'L', 'E', 'S', 'S' )
#define GL_ALWAYS				PM_FOURCC( 'A', 'L', 'W', 'Y' )
#define GL_FOG_START			PM_FOURCC( 'F', 'G', 'S', 'T' )
#define GL_FOG_END				PM_FOURCC( 'F', 'G', 'E', 'D' )
#define GL_FOG_DENSITY			PM_FOURCC( 'F', 'G', 'D', 'N' )
#define GL_FOG_COLOR			PM_FOURCC( 'F', 'G', 'C', 'L' )
#define GL_FOG_MODE				PM_FOURCC( 'F', 'G', 'M', 'D' )
#define GL_FOG_HINT				PM_FOURCC( 'F', 'G', 'H', 'T' )
#define GL_NICEST				PM_FOURCC( 'N', 'I', 'C', 'E' )
#define GL_LINEAR				PM_FOURCC( 'L', 'I', 'N', 'R' )
#define GL_EXP					PM_FOURCC( 'E', 'X', 'P', '_' )
#define GL_EXP2					PM_FOURCC( 'E', 'X', 'P', '2' )
#define GL_RENDER				PM_FOURCC( 'R', 'N', 'D', 'R' )
#define GL_SELECT				PM_FOURCC( 'S', 'L', 'C', 'T' )
#define GL_VIEWPORT				PM_FOURCC( 'V', 'W', 'P', 'T' )

#define GL_COLOR_BUFFER_BIT		0x00004000
#define GL_DEPTH_BUFFER_BIT		0x00000100

#define GL_MODELVIEW			MATERIAL_MODEL
#define GL_PROJECTION			MATERIAL_PROJECTION
#define GL_VIEW					MATERIAL_VIEW

inline void nop( void ) {}

extern int g_glLineWidth;

void glBegin_RenderState( void );
void glEnd_RenderState( void );
void glBegin( int prim, int num );
void glEnd( void );
void qglColor( const QColor &col );
void glColor3ub( unsigned char r, unsigned char g, unsigned char b );
void glColor4ub( unsigned char r, unsigned char g, unsigned char b, unsigned char a );
void glTexCoord2f( const float u, const float v );
void glVertex3f( const float x, const float y, const float z );
void glMatrixMode( MaterialMatrixMode_t mode );
void glPushMatrix( void );
void glPopMatrix( void );
void glLoadMatrixd( const float *m );
void glLoadIdentity( void );
void glTranslatef( float x, float y, float z );
void glRotatef( float ang, float x, float y, float z );
void gluPerspective( double fovY, double aspect, double nearZ, double farZ );
void glOrtho( double left, double right, double bottom, double top, double nearZ, double farZ );
void glBindTexture( int type, int handle );
void glEnable( int id );
void glDisable( int id );
void glDepthMask( bool enableDepthWrite );
void glDepthFunc( int id );
void qglClearColor( const QColor &c );
void glClear( unsigned int nFlags );
void glFogi( unsigned int id, unsigned int val );
void glFogf( unsigned int id, float fVal );
void glFogfv( unsigned int id, float *pVal );
void glHint( unsigned int id, unsigned int val );
void glCallList( int list, int nSequence = 0, float flCycle = 0.0f, bool bWireframe = false );
void glInitNames( void );
void glLoadName( unsigned int id );
void glPushName( unsigned int id );
void glPopName( void );
void glSelectBuffer( int nBufferSize, unsigned int *pBuffer );
int glRenderMode( unsigned int nMode );
void glGetIntegerv( unsigned int id, int *pValues );
void gluPickMatrix( double x, double y, double w, double h, int * const viewport );

inline void glBeginLines( int num, int nLineWidth = 1 )
{
	g_glLineWidth = nLineWidth;
	glBegin( ( nLineWidth <= 1 ) ? GL_LINES : GL_QUADS, num );
}

inline void qglVertex( const QVector3D &vPos )
{
	glVertex3f( vPos.x(), vPos.y(), vPos.z() );
}

namespace QGL
{
	enum FormatOption
	{
		DoubleBuffer = 0x0001,
		DepthBuffer = 0x0002,
		Rgba = 0x0004,
		AlphaChannel = 0x0008,
		SampleBuffers = 0x0080,
	};
}

struct QGLFormat
{
	QGLFormat( int id ) {}
	void setSamples( int samples ) {}
	void setSwapInterval( int interval ) {}
};

class QGLWidget : public QWidget
{
public:
	QGLWidget( QWidget *parent = NULL ) : QWidget() {}
	void updateGL( void ) {}
	void makeCurrent( void ) {}
	void resizeGL( int w, int h ) { resize( w, h ); }
	void qglColor( const QColor &color ) { ::qglColor( color ); }
	void setFormat( const QGLFormat & ) {}
};

//-----------------------------------------------------------------------------
// Shadow tweaks namespace (defined in puzzlemaker_internal.cpp)
//-----------------------------------------------------------------------------
namespace ShadowTweaks
{
	extern float flAmbient;
	extern float flDirectional;
	extern float flFlashlight;
	extern float flDepthBias;
	extern float flDepthSlopeBias;
	extern bool bCookie;
}

#endif // !QT_DLL

#endif // PUZZLEMAKER_INTERNAL_H
