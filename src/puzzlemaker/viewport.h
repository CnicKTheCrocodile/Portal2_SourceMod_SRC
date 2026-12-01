//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 3D OpenGL/MaterialSystem editor viewport and camera
//
//==========================================================================//

#ifndef VIEWPORT_H
#define VIEWPORT_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "viewportstate.h"
#include "keybindings.h"
#include "render_batch.h"
#include "carat.h"
#include "datamodel.h"
#include "editoruimanager.h"
#include "reader3ds.h"

class CEditorItemBase;
class CPuzzleMaker;
class CGLStateScope;
class QEvent;

//-----------------------------------------------------------------------------
// Shadow rendering tweak parameters (shared with puzzlemaker_internal.cpp)
//-----------------------------------------------------------------------------
namespace ShadowTweaks
{
	extern float	flInclBias;
	extern float	flInclScale;
	extern float	flAzBias;
	extern float	flAzScale;
	extern float	flFov;
	extern bool		bTwoSidedVoxels;
	extern bool		bMainCamCulling;
	extern bool		bCookie;
	extern float	flAmbient;
	extern float	flDirectional;
	extern float	flFlashlight;
	extern float	flDimLight;
	extern float	flDimDark;
	extern float	flZoomBias;
	extern float	flZoomScale;
	extern float	flNearZoomScale;
	extern float	flFarZoomScale;
	extern float	flDepthBias;
	extern float	flDepthSlopeBias;
}

extern QString basepath;
extern QString modelpath;
extern QString texturepath;
extern QString datapath;
extern bool g_bDisableAllAsserts;

//-----------------------------------------------------------------------------
// Camera_t
//-----------------------------------------------------------------------------
struct Camera_t
{
	Camera_t( void )
	{
		memset( this, 0, sizeof( Camera_t ) );
		flZoom = 1.0f;
		flNearZ = 1.0f;
		height = 1024;
		width = 1024;
		flFovY = 20.0f;
		flFovX = 20.0f;
		flFarZ = 150.0f;
	}

	void Update( const QVector3D &pivot, float zoom, float inclination, float azimuth, float fovY, float nearZ, float farZ, float aspect, int w, int h );
	void Update( void );
	void MovePivot( const QVector3D &vDelta );

	QVector3D	vPivot;
	float		flZoom;
	float		flInclination;
	float		flAzimuth;
	float		flFovX;
	float		flFovY;
	float		flNearZ;
	float		flFarZ;
	int			width;
	int			height;
	QMatrix4x4	viewMatrix;
	QVector3D	vPos;
	QVector3D	vForward;
	QVector3D	vRight;
	QVector3D	vUp;
	float		flViewplanePixelScale;
	Plane_t		frustum[FRUSTUM_NUM_PLANES];
};

//-----------------------------------------------------------------------------
// CQP2EditorViewport
//-----------------------------------------------------------------------------
class CQP2EditorViewport : public QGLWidget
{
	Q_OBJECT

	friend class CPuzzleMaker;
	friend class CGLStateScope;
	friend class QEvent;

public:
	enum ViewportCursors_t
	{
		CURS_ARROW = 0,
		CURS_ARROW_MOVE = 1,
		CURS_ARROW_MOVE_PRESS = 2,
		CURS_ARROW_PLUS = 3,
		CURS_ARROW_SELECTING = 4,
		CURS_ARROWHEAD_POINT_EMPTY = 5,
		CURS_MAGNIFY = 6,
		CURS_HAND_OPEN = 7,
		CURS_HAND_CLOSED = 8,
		CURS_ARROW_ORBIT = 9,
		CURS_ARROW_ORBIT_PRESS = 10,
		CURS_DIR_000 = 11,
		CURS_DIR_009 = 12,
		CURS_DIR_018 = 13,
		CURS_DIR_027 = 14,
		CURS_DIR_036 = 15,
		CURS_DIR_045 = 16,
		CURS_DIR_054 = 17,
		CURS_DIR_063 = 18,
		CURS_DIR_072 = 19,
		CURS_DIR_081 = 20,
		CURS_DIR_090 = 21,
		CURS_DIR_099 = 22,
		CURS_DIR_108 = 23,
		CURS_DIR_117 = 24,
		CURS_DIR_126 = 25,
		CURS_DIR_135 = 26,
		CURS_DIR_144 = 27,
		CURS_DIR_153 = 28,
		CURS_DIR_162 = 29,
		CURS_DIR_171 = 30,
		CURS_TOTAL = 31,
	};

	CQP2EditorViewport( QWidget *parent = NULL );
	~CQP2EditorViewport( void );

	void ResetTestChamber( void );
	void Reset( void );

	bool IsDebug2DEnabled( void ) { return m_bDraw2DDebugEnabled; }
	bool IsVerticalCueEnabled( void ) { return m_bVerticalCueEnabled; }
	bool IsAmbientShadingFloorEnabled( void ) { return m_bAmbientShadingFloorEnabled; }
	bool IsAmbientShadingWallsEnabled( void ) { return m_bAmbientShadingWallsEnabled; }
	bool IsFogEnabled( void ) { return m_iFogMode != 0; }
	int GetZoomToMouseMode( void );
	bool IsDiagonalNudgingEnabled( void ) { return m_bDiagonalNudgingEnabled; }
	bool IsNudgeScreenSpaceEnabled( void ) { return m_bNudgeScreenspaceEnabled; }
	int OutlineWipeSpeed( void ) { return m_nOutlineWipeSpeed; }
	bool IsFull3DOutlineEnabled( void ) { return m_bFull3DOutline; }
	int ProfileLineWidth( void ) { return m_nProfileLineWidth; }
	int ProfileLineAlpha( void ) { return m_nProfileLineAlpha; }
	bool ShouldDrawCaratSolidHint( void ) { return m_bDrawCaratSolidHint; }
	bool ShouldDrawSelectionMeshes( void ) { return m_bDrawSelectionMeshes; }
	bool ShouldDrawItemsDebugInfo( void ) { return m_bDrawItemsDebugInfo; }
	bool ShouldDrawItemBackfaceHint( void ) { return ( m_nForceBackfaceSurfaceRendering != 0 ) || m_bAlt; }

	ModelHandle_t LoadOpenGLModel( const QString &strModelName, const QString &strTextureName );
	unsigned int LoadOpenGLModel( const QString &strModelName );
	unsigned int LoadOpenGLTexture( const QString &strTextureName );
	bool ScreenCapture( const QString &strFileName );
	void SetAutoSaving( bool bAutoSaving );

	void DrawDisplayList( unsigned int nModel, unsigned int nTexture, const QColor &color, const QVector3D &vPos, const IntVector3D &ivAngles, unsigned int nRenderName, unsigned int nItemID, int nSequence = 0, float flCycle = 0.0f, bool bGlow = false );
	void DrawDisplayListModel( ModelHandle_t modelHandle, const QColor &color, const QVector3D &vPos, const IntVector3D &ivAngles, unsigned int nRenderName, unsigned int nItemID, int nSequence = 0, float flCycle = 0.0f );
	void DrawDisplayListModelScreenSpace( unsigned int nModel, unsigned int nTexture, const QPoint &ptScreen );
	void DrawBackfaceOutline( const IntVector3D &ivVoxelPos, Orientation_t side, const CEditorItemBase *pItem, QColor color );
	void FrameUpdate( void );

	void Draw2DTexturedQuad( int x, int y, int w, int h, unsigned int nTexture, QColor color );
	void Draw2DQuadFilled( int x, int y, int w, int h, QColor color );
	void Draw2DLine( int x0, int y0, int x1, int y1, const QColor &color );
	void Draw2DLineThickAxisAligned( int x0, int y0, int x1, int y1, int nThickness, const QColor &color );
	void Draw2DBoxOutline( int x, int y, int w, int h, const QColor &color );
	void Draw2DTriangleFilled( int x0, int y0, int x1, int y1, int x2, int y2, const QColor &color );
	void DrawUIText( void );

	int GetViewportHeight( void ) { return m_nCurHeight; }
	int GetViewportWidth( void ) { return m_nCurWidth; }
	void StartItemDragCreation( int nMouseX, int nMouseY, int nItemDataIndex, int nItemSubType );
	bool ShouldDrawObscured( void );
	ViewportViewState_t GetViewState( void ) { return m_nViewState; }

	void FilePublish( void );

	void SetFog( bool bEnable ) { m_iFogMode = bEnable ? 1 : 0; }
	void SetFogNone( void ) { m_iFogMode = 0; }
	void SetFogLinear( void ) { m_iFogMode = 1; }
	void SetFogExp( void ) { m_iFogMode = 2; }
	void SetFogExp2( void ) { m_iFogMode = 3; }
	void ToggleFog( void ) { m_iFogMode = ( m_iFogMode != 1 ) ? 1 : 0; }
	void ToggleItemFog( void ) { m_bFogItems = !m_bFogItems; }
	void ToggleVerticalCue( void ) { m_bVerticalCueEnabled = !m_bVerticalCueEnabled; }
	void ToggleDropShadows( void ) { m_bDropShadowsEnabled = !m_bDropShadowsEnabled; }
	void SetVerticalCueEnabled( bool bEnable ) { m_bVerticalCueEnabled = bEnable; }
	void OutlineWipeSpeedChanged( int speed ) { m_nOutlineWipeSpeed = speed; }
	void SetFull3DOutlineEnabled( bool bEnable ) { m_bFull3DOutline = bEnable; }
	void ToggleProfileLines( void ) { m_bProfileLinesEnabled = !m_bProfileLinesEnabled; }
	void SetProfileLineWidth( int width ) { m_nProfileLineWidth = width; }
	void SetProfileLineAlpha( int alpha ) { m_nProfileLineAlpha = alpha; }

	void PlaceItemForHotKey( int nIndex );
	void PlaceItemDuplicateSelected( void );
	void PlaceItemAtMouseCursor( int nItemTypeIndex, int nSubTypeIndex );

	void UndoActions( void );
	void RedoActions( void );
	bool ClearSelection( void );
	bool CancelCurrentAction( void );
	bool CancelPendingActions( void );
	bool IsItemBeingCreated( void ) const;
	void ConnectSelectedTo( void );

	void SelectionSolid( void );
	void SelectionVoid( void );
	void ExtrudeToSolid( void );
	void ExtrudeToVoid( void );
	void SetSelectionToSolid( void );
	void SetSelectionToVoid( void );
	void DeleteItemsInSelection( void );
	void ReviseItemMoveInProgressToCopy( void );
	void ReviseItemCopyInProgressToStampCopy( void );
	void SetSelectionPortalableToggle( bool bInvert );
	void SetSelectionPortalable( bool bPortalable );

	void SetDebug2DEnabled( bool bEnable ) { m_bDraw2DDebugEnabled = bEnable; }
	void SetAmbientShadingFloorEnabled( bool bEnable ) { m_bAmbientShadingFloorEnabled = bEnable; m_bShouldUpdateCachedVoxelData = true; }
	void ToggleAmbientShadingFloor( void ) { m_bAmbientShadingFloorEnabled = !m_bAmbientShadingFloorEnabled; m_bShouldUpdateCachedVoxelData = true; }
	void SetAmbientShadingWallsEnabled( bool bEnable ) { m_bAmbientShadingWallsEnabled = bEnable; m_bShouldUpdateCachedVoxelData = true; }
	void ToggleAmbientShadingWalls( void ) { m_bAmbientShadingWallsEnabled = !m_bAmbientShadingWallsEnabled; m_bShouldUpdateCachedVoxelData = true; }
	void SetShouldDrawCaratSolidHint( bool b ) { m_bDrawCaratSolidHint = b; }
	void SetShouldDrawSelectionMeshes( bool b ) { m_bDrawSelectionMeshes = b; }
	void SetShouldDrawItemsDebugInfo( bool b ) { m_bDrawItemsDebugInfo = b; }
	void ToggleDrawItemsDebugInfo( void ) { m_bDrawItemsDebugInfo = !m_bDrawItemsDebugInfo; }
	void ToggleVisibleSelection( void ) { m_bSelectionVisible = !m_bSelectionVisible; }
	void SetZoomToMouseMode( int nMode ) { m_nZoomToMouseMode = nMode; }
	void SetDiagonalNudgingEnabled( bool b ) { m_bDiagonalNudgingEnabled = b; }
	void SetNudgeScreenSpaceEnabled( bool b ) { m_bNudgeScreenspaceEnabled = b; }

	void SelectAllVolume( void );
	void ViewReset( void );
	void ResetMainCameraPivot( void )
	{
		const IntVector3D &ivSize = g_TestChamber.GetChamberSize();
		m_MainCamera.vPivot = QVector3D( ivSize.x() * 0.5f, ivSize.y() * 0.5f, ivSize.z() * 0.5f );
		m_MainCamera.Update();
	}
	void MoveMainCameraPivot( const QVector3D &vDelta );
	float GetZoomRatio( void ) { return ( m_glfZoomFactor - m_glfZoomFactorMin ) / ( m_glfZoomFactorMax - m_glfZoomFactorMin ); }

	void ShowInGameUI( void );
	void HideInGameUI( void );
	void ForceBackfaceSurfaceRendering( Orientation_t side ) { m_nForceBackfaceSurfaceRendering |= ( 1 << side ); }
	void ClearForceBackfaceSurfaceRendering( void ) { m_nForceBackfaceSurfaceRendering = 0; }
	bool IsSurfaceVisible( const IntVector3D &ivPos, Orientation_t side, float *pflDot = NULL );
	void ExecuteKeyAction( KeyAction_t action );
	int GetGratingTexture( void ) { return (int)m_iGratingTexture; }
	CEditorItemBase *GetHoveringItem( void );
	void VertexShading( const IntVector3D &ivPos, Orientation_t side, int &c0, int &c1, int &c2, int &c3 );
	void MarkVoxelDataDirty( void ) { m_bShouldUpdateCachedVoxelData = true; }
	int GetTextureCount( void ) const { return mapTextures.count(); }

protected:
	virtual void initializeGL( void );
	virtual void resizeGL( int w, int h );
	virtual void paintGL( void );
	virtual bool event( QEvent *pEvent );
	virtual void enterEvent( QEvent *pEvent );
	virtual void leaveEvent( QEvent *pEvent );
	virtual void mousePressEvent( QMouseEvent *pEvent );
	virtual void mouseDoubleClickEvent( QMouseEvent *pEvent );
	virtual void mouseMoveEvent( QMouseEvent *pEvent );
	virtual void mouseReleaseEvent( QMouseEvent *pEvent );
	virtual void wheelEvent( QWheelEvent *pEvent );
	virtual void keyPressEvent( QKeyEvent *pEvent );
	virtual void keyReleaseEvent( QKeyEvent *pEvent );
	virtual void MousePressLMB( QMouseEvent *pEvent );
	virtual void MouseReleaseLMB( QMouseEvent *pEvent );
	virtual void MousePressMMB( QMouseEvent *pEvent );
	virtual void MouseReleaseMMB( QMouseEvent *pEvent );
	virtual void MousePressRMB( QMouseEvent *pEvent );
	virtual void MouseReleaseRMB( QMouseEvent *pEvent );
	virtual void contextMenuEvent( QContextMenuEvent *pEvent );

	void UpdateModifiers( QInputEvent *pEvent );
	void UpdateModifiers_KeyEvent( QKeyEvent *pEvent, bool bPressed );

	void KeyAction_FileSave( void );
	void KeyAction_FileSaveAs( void );
	void KeyAction_FileOpen( void );
	void KeyAction_FileNew( void );
	void KeyAction_FilePreview( void );
	void KeyAction_FileExport( void );
	void KeyAction_GameView( void );
	void KeyAction_Quit( PuzzleMakerQuitReason_t reason );
	void KeyAction_OpenContextMenu( void );

private:
	enum ViewportInputState_t
	{
		INPT_HOVER = 0,
		INPT_HOVERPAUSING = 1,
		INPT_PRESSING = 2,
		INPT_PRESSLOCKED = 3,
		INPT_MOMENTUMFLICKED = 4,
	};

	bool InitializeCursors( void );
	void Hover( float x, float y, bool bUpdateCarat );
	void BeginDragOrOrbit( void );
	void DragOrbitStart( bool bBackground );
	void DragOrbitUpdate( const QVector2D &vDelta );
	void DragOrbitEnd( void );
	void DragPanStart( void );
	void DragPanUpdate( const QVector2D &vDelta );
	void DragPanEnd( void );
	void DragZoomStart( void );
	void DragZoomUpdate( const QVector2D &vDelta );
	void DragZoomEnd( void );

	bool CanDragExtrude( void );
	void DragExtrudeHandleStart( const QPoint &pt );
	void DragExtrudeHandle( const QPoint &pt );
	int GetProjectedExtrusionAxes( const QVector3D &vOrigin, QVector< QVector3D > &axes ) const;
	Orientation_t GetExcludedExtrusionSide( const QVector< QVector3D > &axes, int nAxisCount ) const;
	Orientation_t GetExtrusionSideFromProjectedAxes( const QPoint &pt ) const;

	void DragResizeHandleStart( int nHandle );
	void DragResizeHandle( const QPoint &pt );
	void DragCatapultHandle( const QPoint &pt );

	void ConstrainPan( void );
	void ConstrainZoom( void );
	float GetZoomFactor( void );
	void SetZoomScale( float flScale );
	void GetMaxPanningDistance( float &flMaxX, float &flMaxY );
	void Pan( float flDX, float flDY );

	bool PlaceItemLandOnSurface( void );
	void CreateConnectionPickTargetEnd( const QPoint &pt );

	const QVector2D &UpdateDragSpeed( const QPoint &pt );
	void ZeroDragSpeed( void );
	void ZeroKineticMotion( void );
	bool InitKineticFlick( void );
	void UpdateAnimatedMotion( void );
	void ApplyKineticFlickDecay( float flDecay, float flCutoff, QVector2D &vDelta );

	QVector3D GetMouseOnPlaneModelSpace( const QPoint &pt, const QVector3D &vPlaneOrigin, const QVector3D &vPlaneNormal ) const;
	IntVector3D GetMostFacingPlaneNormal( void ) const;
	bool IsExtrudableDirection( const QVector3D &vDir ) const;
	QVector3D GetDraggingPosition( const QPoint &pt, const QVector3D &vStartPos, const IntVector3D &ivNormal );

	void DrawBackground( void );
	void Draw3DScene( RenderPass_t pass );
	void DrawForeground( void );
	void EnableFog( bool bEnable );
	void Draw2DBackdropRadial( void );
	void DrawDropShadowsSimple( void );
	void DrawDropShadowsHard( void );
	void DrawDropShadowsSoft( void );
	void DrawHandles( const CEditorItemBase *pItem );
	void DrawSelectionResizeHandles( bool bPicking );
	void DrawUI( void );
	void DrawVProfOutput( void ) {}
	void DrawAutoSaveText( void );
	void DrawOutline( const IntVector3D &ivPos, Orientation_t side, const float flAlpha, CBatchGeometryQuad &quadBatch );
	void DrawFrontFaceProfile( const IntVector3D &ivPos, Orientation_t side );
	QColor SetSurfaceColor( const IntVector3D &ivPos, Orientation_t side, const QColor &colLight, const QColor &colDark, bool bSelected );
	bool IsTopGoo( const IntVector3D &ivPos ) { return g_TestChamber.GetVoxel( ivPos ).m_gooState == GOO_TOP; }
	void DrawOpaqueVoxels( void );
	void DrawVoxelDecorators( void );
	void DrawBackfaceSelection( const IntVector3D &ivPos, Orientation_t side );
	void DrawBoundingQuadsInner( const QVector3D &vMins, const QVector3D &vMaxs, const QColor &color, float flInset, int nFlags, bool bForce );
	void DrawFaceHighlight( const QVector3D &vMins, const QVector3D &vMaxs, const QColor &color, float flInset, int nFlags, bool bForce );
	void DrawTexturedSquareXYShaded( Orientation_t side, const IntVector3D &ivPos, float flOffset, CBatchGeometrySurfaceTexture &texBatch, CBatchGeometryQuad &quadBatch );
	void DrawHandleSelection4Way( const QVector3D &vPos, const IntVector3D &ivAngles );
	void DrawHandleSelection5Way( const QVector3D &vPos, const IntVector3D &ivAngles );
	void DrawHandleSelection6Way( const QVector3D &vPos, const IntVector3D &ivAngles );
	void DrawHandleSelection36Way( const QVector3D &vPos, const IntVector3D &ivAngles );
	void DrawHandleSelectionQuad( const float x, const float y, const float z, const float w, const float h, bool bVertical, const float flAngle );
	void DrawExtrusionHint( void );
	void DrawExtrusionHintSide( Orientation_t side, IntVector3D ivMins, IntVector3D ivMaxs, const QColor &color );
	void DrawExtrusionHintTrail( Orientation_t side, IntVector3D ivMins, IntVector3D ivMaxs, const QColor &color, int nSteps );
	void DrawExtrusionCollisionHint( void );

	float GetMouseDistanceRelativeToPoint( const QPoint &pt, const QVector3D &vPoint, const QVector3D &vAxis, const IntVector3D &ivNormal );
	bool ShouldDrawCarat( void );
	void DrawCarat( void );
	void DrawCaratSurface( void );
	void DrawCaratVolume( void );
	void DrawCaratSelectionMesh( void );

	void SetExtrudeCursor( void );
	void SetDirectionalCursor( const IntVector3D &ivDir );

	void NudgeCarat( const IntVector3D &ivDir, bool bExpand, bool bExtrude );
	void NudgeCaratLeft( bool bExpand, bool bExtrude );
	void NudgeCaratRight( bool bExpand, bool bExtrude );
	void NudgeCaratTop( bool bExpand, bool bExtrude );
	void NudgeCaratBottom( bool bExpand, bool bExtrude );
	void NudgeCursor( const IntVector3D &ivDir, bool bExpand );
	void NudgeCursorIn( bool bExpand );
	void NudgeCursorOut( bool bExpand );
	void NudgeCursorUpAlongFloor( bool bExpand );
	void NudgeCursorDownAlongFloor( bool bExpand );
	void NudgeCursorZPos( bool bExpand );
	void NudgeCursorZNeg( bool bExpand );
	void NudgeViewUp( void );
	void NudgeViewDown( void );
	void NudgeViewLeft( void );
	void NudgeViewRight( void );
	void NudgeViewIn( void );
	void NudgeViewOut( void );
	void NudgeViewOrbitLeft( void );
	void NudgeViewOrbitRight( void );
	void NudgeViewOrbitUp( void );
	void NudgeViewOrbitDown( void );

	void ClearCarat( void );
	void ClearSelectionIfFloatingItem( void );
	int GetPickingInfo( const QPoint &pt, unsigned int *pBuffer, int nBufferSize );
	RenderName_t GetFaceIDAtPositionUpdateCarat( const QPoint &pt, bool bUpdateCarat, bool bStartCarat );
	RenderName_t GetFaceIDAtPosition( const QPoint &pt );

	float		m_glfOrbitAzimuth;
	float		m_glfOrbitInclination;
	float		m_glfZoomFactor;
	float		m_glfZoomFactorMin;
	float		m_glfZoomFactorMax;
	float		m_glfZoomScale;
	Camera_t	m_MainCamera;
	Camera_t	m_ShadowCamera;
	Camera_t	*m_pCurrentCamera;

	void DrawCameraFrustum( Camera_t *pCamera, float flNear, float flFar, const QColor &color );
	void ApplyMainCameraMatrix( void );
	void ApplyShadowCameraMatrix( void );
	bool GetShadowMapParams( QMatrix4x4 &viewMatrix, QVector3D &vOrigin, QVector3D &vRight, QVector3D &vUp, QVector3D &vForward, float &flShadowFOV, float &flNearZ, float &flFarZ, QColor &flashlightColour );
	void EnableShadowMap( bool bEnable, int nPass );
	bool ShadowsEnabled( void ) { return m_ShadowCamera.width != 0; }

public:
	Camera_t *GetCurrentCamera( void ) { return m_pCurrentCamera; }
	Camera_t *GetMainCamera( void ) { return &m_MainCamera; }
	QVector3D ProjectPointToScreen( const QVector3D &vPos, bool bMainCamera = false ) const;
	QVector3D ProjectMousePointToWorld( const QPoint &pt, float flDepth, bool bMainCamera = false );
	float ComputePixelWidthAtPoint( const QVector3D &vPos, bool bMainCamera = false );

	void StartRenderPass( RenderPass_t pass );
	void EndRenderPass( void );
	void EnableGeometry( GeometryTypeFlag_t iGeomFlags );
	void DisableGeometry( GeometryTypeFlag_t iGeomFlags );
	bool IsGeometryEnabled( GeometryTypeFlag_t iGeomFlags ) { return ( iGeomFlags & m_iEnabledGeometryTypes ) != 0; }

	RenderPass_t	m_nCurrentRenderPass;
	unsigned int	m_iCurrentRenderPassAllowedGeometryTypes;
	unsigned int	m_iEnabledGeometryTypes;

private:
	ViewportViewState_t		m_nViewState;
	ViewportInputState_t	m_nInputState;
	int						m_nHoverRenderType;
	bool					m_bShift;
	bool					m_bCtrl;
	bool					m_bAlt;
	bool					m_bMeta;
	QPoint					m_clickPressPoint;
	QPoint					m_lastMovePoint;
	QPoint					m_lastHoverPoint;
	QVector2D				m_vecLastDragDelta;
	QVector2D				m_vecKineticFlickOrbitDelta;
	QVector2D				m_vecKineticFlickPanDelta;
	QVector2D				m_vecKineticFlickZoomDelta;
	float					m_glfOrbitAzimuthTarget;
	float					m_glfOrbitInclinationTarget;
	float					m_glfZoomFactorTarget;
	bool					m_bSnapOrbit;
	bool					m_bPossibleClickBackground;
	int						m_iPieceBeingDraggedRotation;

	unsigned int RandMaterial( bool bPortalable );
	bool RandDK( void );

	QTimer						*m_pTimerTouch;
	QElapsedTimer				*m_pDragElapsedTimer;
	float						m_glfTouchSpin;
	QVector< int >				m_viSelectedFaces;
	unsigned int				m_i4x4NonPortalableTextureIndex;
	QVector< unsigned int >		m_iPortalableTextures;
	QVector< unsigned int >		m_iUnportalableTextures;
	unsigned int				m_iApertureLogo;
	unsigned int				m_iGratingTexture;
	QMap< QString, unsigned int > mapModels;
	QMap< QString, unsigned int > mapTextures;
	ModelHandle_t				m_hDispListHandle_Grip_Sphere;
	ModelHandle_t				m_hDispListHandle_Grip_Diamond;
	ModelHandle_t				m_hDispListHandle_Grip_Square;
	ModelHandle_t				m_hDispListHandle_Grip_Arrow;
	ModelHandle_t				m_hDispListHandleRotationgrip;
	ModelHandle_t				m_hDispListHandleRotation;
	ModelHandle_t				m_hDispListHandleRotation45;
	ModelHandle_t				m_hDispListHandle_pos_4way;
	ModelHandle_t				m_hDispListHandleRotation5way;
	ModelHandle_t				m_hDispListHandleRotation6way;
	ModelHandle_t				m_hDispListHandleRotation6waygrip;
	ModelHandle_t				m_hDispListHandleSelectionResize;
	int							m_iSurfacePressed;
	CEditorItemBase				*m_pGamePieceConnectStart;
	int							m_iFogMode;
	bool						m_bFogItems;
	bool						m_bDraw2DDebugEnabled;
	bool						m_bVerticalCueEnabled;
	bool						m_bAmbientShadingFloorEnabled;
	bool						m_bAmbientShadingWallsEnabled;
	bool						m_bDropShadowsEnabled;
	bool						m_bProfileLinesEnabled;
	int							m_nZoomToMouseMode;
	bool						m_bDiagonalNudgingEnabled;
	bool						m_bNudgeScreenspaceEnabled;
	int							m_nOutlineWipeSpeed;
	bool						m_bFull3DOutline;
	int							m_nProfileLineWidth;
	int							m_nProfileLineAlpha;
	bool						m_bDrawCaratSolidHint;
	bool						m_bDrawSelectionMeshes;
	bool						m_bDrawItemsDebugInfo;
	bool						m_bSelectionVisible;
	int							m_iItemTypeBeingPlaced;
	bool						m_bItemStamped;
	bool						m_bItemDuplication;
	int							m_nItemSubTypeBeingPlaced;
	ModelHandle_t				m_hDraggedModel;
	int							m_nCurrentDragItemIndex;
	float						m_flDraggedRotation;
	float						m_fCursorBlink;
	bool						m_bCursorDescent;

	void UpdateItemDragCreation( int nMouseX, int nMouseY );
	void CommitItemDragCreation( void );

	bool						m_bIsAutoSaving;

	void GetMouseState( UI_MouseState_t &mouseState, QMouseEvent *pEvent );
	bool CloseMenus( void );

	CEditorUIManager			m_UI;
	int							m_nPrevWidth;
	int							m_nPrevHeight;
	int							m_nCurWidth;
	int							m_nCurHeight;
	bool						m_bUIHasFocus;
	bool						m_bIsUIShown;
	bool						m_bShouldShowContextMenu;
	bool						m_bShowBackgroundContextMenu;
	QVector3D					m_vStartDraggingPos;
	int							m_nCurrentExtrude;
	Orientation_t				m_nCurrentDraggingDirection;
	IntVector3D					m_ivDraggingDirection;
	float						m_flItemsBlockingExtrusionTimer;
	bool						m_bCanChangeExtrusionDirection;
	CCarat						m_previousCaratState;
	CEditorItemBase				*m_pPickedItem;
	QVector< PickingInfo_t >	m_pickingInfo;
	QVector< CEditorItemBase * > m_SortedItems;
	int							m_nForceBackfaceSurfaceRendering;
	bool						m_bDoubleClickedLMB;
	bool						m_bMoveRevisedToCopy;
	float						m_flSurfaceOffset;
	bool						m_bShouldUpdateCachedVoxelData;
	QVector< QCursor >			m_vCursors;
};

CQP2EditorViewport *GetViewport( void );

#endif // VIEWPORT_H
