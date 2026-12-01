//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Voxel test chamber data model, antline graph, and export limits
//
//==========================================================================//

#ifndef DATAMODEL_H
#define DATAMODEL_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "carat.h"
#include "editoritembase.h"
#include "itemvmfexport.h"

#define MAX_VOXEL_DIM			26
#define EXTRA_VOXEL_OFFSET		35
#define EXTRA_VOXEL_DIM			95

#define MAX_ENTITY_LIMIT		1750.0f
#define MAX_BRUSH_LIMIT			8192.0f
#define MAX_BRUSH_SIDE_LIMIT	65536.0f
#define MAX_OVERLAY_LIMIT		512.0f

static IntVector3D g_ivExtraVoxelOffset( EXTRA_VOXEL_OFFSET, EXTRA_VOXEL_OFFSET, EXTRA_VOXEL_OFFSET );

struct VoxelData_t;
struct VoxelSurface_t;

enum VoxelGooState_t
{
	GOO_NONE = 0,
	GOO_FILLED = 1,
	GOO_TOP = 2,
};

struct CollisionEntry_t
{
	CEditorItemBase						*m_pItem;
	CEditorItemFactory::OccupiedVoxel	*m_pVox;
};

class ExtraVoxelData_t
{
public:
	ExtraVoxelData_t( void ) : m_pCollisionEntries( NULL ) {}
	~ExtraVoxelData_t( void )
	{
		if ( m_pCollisionEntries )
		{
			delete m_pCollisionEntries;
		}
	}

	void Clear( void )
	{
		if ( m_pCollisionEntries )
		{
			delete m_pCollisionEntries;
		}
		m_pCollisionEntries = NULL;
	}

	void AddCollisionEntry( const CollisionEntry_t &entry )
	{
		if ( !m_pCollisionEntries )
		{
			m_pCollisionEntries = new QVector< CollisionEntry_t >();
		}
		m_pCollisionEntries->push_back( entry );
	}

	const QVector< CollisionEntry_t > *GetCollisionEntries( void ) const
	{
		return m_pCollisionEntries;
	}

private:
	QVector< CollisionEntry_t > *m_pCollisionEntries;
};

struct AntLineNode_t
{
	void ResetTempData( void )
	{
		m_bProcessed = false;
		m_nCost = INT_MAX;
		m_fromDir = INVALID_ORIENTATION;
		m_pFrom = NULL;
	}

	void ResetAllData( void )
	{
		m_bProcessed = false;
		m_nCost = INT_MAX;
		m_bAntLineX = false;
		m_bAntLineY = false;
		m_fromDir = INVALID_ORIENTATION;
		m_pFrom = NULL;
		for ( int i = 0; i < 4; ++i )
		{
			m_neighborNodes[i] = NULL;
		}
	}

	int				m_nCost;
	bool			m_bProcessed;
	Orientation_t	m_fromDir;
	AntLineNode_t	*m_pFrom;
	bool			m_bAntLineX;
	bool			m_bAntLineY;
	AntLineNode_t	*m_neighborNodes[4];
	VoxelSurface_t	*m_pParentSurface;
	QVector3D		m_vPos;
};

struct VoxelSurface_t
{
	void Initialize( Orientation_t surfaceSide, VoxelData_t *pParentVoxel )
	{
		for ( int i = 0; i < 4; ++i )
		{
			m_neighborSurfaces[i] = NULL;
		}
		m_surfaceSide = surfaceSide;
		m_pParentVoxel = pParentVoxel;
	}

	void ResetAntLineTempData( void )
	{
		if ( m_antLines.size() > 0 )
		{
			for ( int i = 0; i < 8; ++i )
			{
				for ( int j = 0; j < 8; ++j )
				{
					m_antLines[i][j].ResetTempData();
				}
			}
		}
	}

	bool HasAntLineNodes( void ) const { return m_antLines.size() > 0; }

	bool operator==( const VoxelSurface_t &other ) const
	{
		return ( m_surfaceSide == other.m_surfaceSide ) && ( m_pParentVoxel == other.m_pParentVoxel );
	}

	Orientation_t						m_surfaceSide;
	QVector< QVector< AntLineNode_t > >	m_antLines;
	VoxelSurface_t						*m_neighborSurfaces[4];
	VoxelData_t							*m_pParentVoxel;
};

struct VoxelData_t
{
	bool			m_bSolid;
	VoxelGooState_t	m_gooState;
	bool			m_bSurfacePortalable[3];
	bool			m_bDK[3];
	char			m_nMaterial[3];
	char			m_iCachedVisibleSurfaceFlag;
	char			m_iCachedVertexShading[6];
	VoxelSurface_t	*m_surfaces[6];
};

struct AdditionalFace_t
{
	unsigned int	m_FaceID;
	IntVector3D		m_ivVoxelPos;
	Orientation_t	orientation;
};

class CVoxelTestChamber
{
public:
	CVoxelTestChamber( void );

	void NewChamber( void );
	void InitializeDefaultChamber( void );
	void InitializeEmpty( void );
	void InitializeAxes( void );
	void InitializeRandom( void );
	void InitializeBox( void );

	void UpdateVoxelCachedData( void );
	void GetCachedVertexShading( const IntVector3D &ivPos, Orientation_t side, int &c0, int &c1, int &c2, int &c3 );
	void FrameUpdate( void );

	bool IsPositionInBound( const IntVector3D &ivPos );
	bool IsBoxInBound( const IntVector3D &ivMins, const IntVector3D &ivMaxs );
	bool IsSolid( const IntVector3D &ivPos );
	bool IsGoo( const IntVector3D &ivPos );
	bool HasSurface( const IntVector3D &ivPos, Orientation_t side );
	float SelectionSolidity( void );
	float SelectionPortalabilityFactor( bool volume );
	float PortalabilityFactor( const IntVector3D &ivMins, const IntVector3D &ivMaxs, bool volume );
	bool IsSideAllSolid( Orientation_t side );
	bool IsPortalableSide( const IntVector3D &ivPos, Orientation_t side );
	void GetMaterial( const IntVector3D &ivPos, Orientation_t side, unsigned int &nMaterial, bool &bDK );
	QString voxelMap( void );

	void PieceAcrossFrom( const CEditorItemBase *pItem, const IntVector3D &ivPos, const IntVector3D &ivDir, IntVector3D *pOutPos, int fCollisionFlags = COLLIDE_SOLID, bool bCheckItems = true );
	void PieceAcrossFrom( const CEditorItemBase *pItem, IntVector3D *pOutPos, int fCollisionFlags = COLLIDE_SOLID, bool bCheckItems = true );
	int SelectionItemCount( void );

	void MarkAllDirty( void );
	void MarkChamberDirty( bool bDirty );
	void MarkPreviewDirty( bool bDirty );
	void SetHasPreviewed( bool bPreviewed );
	bool GetChamberDirty( void ) const;
	bool GetPreviewDirty( void ) const;
	bool GetHasPreviewed( void ) const;

	const IntVector3D &GetChamberSize( void ) { return m_ivChamberSize; }
	void SetChamberSize( const IntVector3D &ivSize );

	void SetSolid( const IntVector3D &ivPos, bool bSolid );
	void SetPortalable( const IntVector3D &ivPos, Orientation_t side, bool bPortalable );
	void SetPortalableAction( const IntVector3D &ivPos, Orientation_t side, bool bPortalable );

	CEditorItemBase *AddPieceAtCarat( const QString &strItemType );
	void InsertPieceType( int nType );
	bool MovePiece( CEditorItemBase *pItem, const IntVector3D &ivVoxelPos, const QVector3D &vLocalPos, const IntVector3D &ivAngles );
	void SetPieceConfigValue( CEditorItemBase *pItem, int nConfig );
	bool RemovePiece( const IntVector3D &ivPos );
	void AddConnection( CEditorItemBase *pSender, CEditorItemBase *pReceiver, ConnectionType_t type = CONNECTION_STANDARD );

	bool ShouldExportVoxel( int x, int y, int z );
	bool WriteP2CFile( const QString &strFileName );
	bool ReadP2CFile( const QString &strFileName );
	bool ExportVMFFile( const QString &strFileName );
	void GetVMFExportString( QString *pOutput );

	bool IsInSelection( const IntVector3D &ivPos );
	bool IsInSelectionBoundary( const IntVector3D &ivPos, Orientation_t side );
	bool IsSelectionAllSolid( void );
	bool IsAtCurrentCarat( const IntVector3D &ivPos );
	bool IsSelectingEverything( void );
	void SetSelectionAllVolume( void );
	void DeleteSelection( bool bItemsOnly = false );
	void MoveCarat( const IntVector3D &ivStartPos, Orientation_t startSide, const IntVector3D &ivCurPos, Orientation_t curSide );

	CCarat m_carat;

	void MoveItems( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivOffset, bool bAnchoredOnly = false, IntVector3D *pOutBounds = NULL );
	bool IsValidSolid( const IntVector3D &ivPos );
	bool ShouldCopyVoxel( const IntVector3D &ivPos );
	void CopyVoxel( const IntVector3D &ivSrc, const IntVector3D &ivDst );
	void CopyVolume( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivOffset );
	void ShiftCarat( const IntVector3D &ivOffset );

	int GetExtrudeOffset( const IntVector3D &ivMins, const IntVector3D &ivDir );
	int GetCurrentMaxSizeOnAxis( const IntVector3D &ivDir );
	bool CanExtrudeSolid( void );
	bool ExtrudeSolid( void );
	void ExtrudeSolid( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDir );
	void FixUpWorldSize( void );
	bool CanExpandWorld( const IntVector3D &ivMins, const IntVector3D &ivMaxs );
	bool CanExtrudeVoid( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDir );
	bool ExtrudeVoid( void );
	void ExtrudeVoid( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDir, bool bForceVoid = false );
	bool ExpandWorldSize( const IntVector3D &ivMins, const IntVector3D &ivMaxs );
	void GetVolumePlanes( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDir, IntVector3D *pFrontMins, IntVector3D *pFrontMaxs, IntVector3D *pBackMins, IntVector3D *pBackMaxs );
	bool CanMoveAnchoredItems( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivOffset, const IntVector3D &ivDir );
	bool CanExtrudeVolume( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDir );
	bool ExtrudeVolume( const IntVector3D &ivDir );
	void ExtrudeVolume( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDir, bool bSolid );
	void ChangeChamberSize( const IntVector3D &ivOffset );

	void SetSelectionTo( const IntVector3D &ivMins, const IntVector3D &ivMaxs, bool bSolid, bool bShouldDeleteItems = true, bool bItemsOnly = false );
	void SetVoxelTo( const IntVector3D &ivPos, bool bSolid, bool bCheckItems = true );
	void PreservePortalability( const IntVector3D &ivMins, const IntVector3D &ivMaxs, Orientation_t side );
	void SetSelectionSurfacePortalable( bool bPortalable );
	void SetSelectionVolumePortalable( bool bPortalable );
	void SetSelectionSurfacePortalableInvert( void );
	void SetSelectionVolumePortalableInvert( void );

	void OnDoubleClicked( void );
	void FloodFillSurfaceSelection( void );

	unsigned int GetNextExportID( void );
	unsigned int GetExportIDForVoxelSurface( int x, int y, int z, Orientation_t side );
	unsigned int AddAdditionalFace( const IntVector3D &ivPos, Orientation_t side );
	void GetAllFaceIDsForSurface( const IntVector3D &ivPos, Orientation_t side, QVector< unsigned int > &faceIDs );

	int GetLastCompileTimeMS( void );
	void SetLastCompileTime( float flTime );

	void ClearAllGoo( void );
	void FloodFillGoo( const IntVector3D &ivStart );
	void RenderGooSurfaces( void );

	VoxelData_t &GetVoxel( const IntVector3D &ivPos ) { return m_voxels[ivPos.x()][ivPos.y()][ivPos.z()]; }
	VoxelData_t &GetVoxel( int x, int y, int z ) { return m_voxels[x][y][z]; }
	const ExtraVoxelData_t &GetVoxelExtraData( const IntVector3D &ivPos ) const { return m_extraVoxelData[ivPos.x() + EXTRA_VOXEL_OFFSET][ivPos.y() + EXTRA_VOXEL_OFFSET][ivPos.z() + EXTRA_VOXEL_OFFSET]; }
	const ExtraVoxelData_t &GetVoxelExtraData( int x, int y, int z ) const { return m_extraVoxelData[x + EXTRA_VOXEL_OFFSET][y + EXTRA_VOXEL_OFFSET][z + EXTRA_VOXEL_OFFSET]; }

	bool ItemEmbedsAtVoxel( const IntVector3D &ivPos, const CEditorItemBase *pItem = NULL ) const;
	QString GetSurfaceMaterial( Orientation_t side, bool bPortalable, MaterialGridType_t gridType );
	void AddCollisionEntry( const IntVector3D &ivPos, const CollisionEntry_t &entry );
	void ClearAllCollisioEntries( void );

	VoxelSurface_t *GetSurface( const IntVector3D &ivPos, Orientation_t side );
	AntLineNode_t *GetAntLineNode( const IntVector3D &ivPos, Orientation_t side, const QVector3D &vPos );
	void AntLineNeedsUpdate( void );
	bool CanUpdateAntLine( void );
	bool IsAntLineMapReady( void ) const { return m_bDoneGeneratingAntLineMap && m_bDoneNeighboringSurfaces; }
	void ResetAntLineTempData( void );
	void RenderAntLineMap( void );
	void SetMaxAntLineCost( int nMaxCost ) { m_nMaxCost = nMaxCost; }
	bool IsValidAntLineNode( AntLineNode_t *pNode );
	bool IsValidAntLinePosition( const IntVector3D &ivVoxelPos, Orientation_t surfaceSide, const QVector3D &vAntLinePos );
	bool HasSmallGridItem( const IntVector3D &ivPos, Orientation_t side );

	float GetEntityLimitScale( void ) const { return (float)m_cachedExportLimit.m_nEntityCount / MAX_ENTITY_LIMIT; }
	float GetBrushLimitScale( void ) const { return (float)m_cachedExportLimit.m_nBrushCount / MAX_BRUSH_LIMIT; }
	float GetBrushSideLimitScale( void ) const { return (float)m_cachedExportLimit.m_nBrushSideCount / MAX_BRUSH_SIDE_LIMIT; }
	float GetOverlayLimitScale( void ) const { return (float)m_cachedExportLimit.m_nOverlayCount / MAX_OVERLAY_LIMIT; }

protected:
	virtual void BroadcastModifiedStatusChanged( void );

private:
	bool ValidFloodPos( const IntVector3D &ivPos, const IntVector3D &ivNormal );
	void FloodConvex( const IntVector3D &ivStart, const IntVector3D &ivNormal, const IntVector3D &ivDir, bool bSolid );
	void FindExtents( IntVector3D &ivMins, IntVector3D &ivMaxs, const IntVector3D &ivNormal, bool bSolid );

	const QString &VMFHeader( void );
	void VMFWorld( QString *pOutput );
	void VMFSolid( int x, int y, int z, ExportLimitData_t &exportLimit, QString *pOutput );
	QString VMFFace( int x, int y, int z, Orientation_t side, bool bPortalable, bool bEmbed );
	void AutoLightAmbient( QString *pOutput );
	void VMFLight( int x, int y, int z, const QColor &color, int nBrightness, ExportLimitData_t &exportLimit, QString *pOutput );
	const QString &VMFFooter( void );

	float							m_flLastCompileTime;

	void GenerateSurfaces( void );
	void NeighboringSurfaces( void );
	void UpdateAntLineSurfaceTopology( void );
	void UpdateCachedExportLimit( void );

	QVector< CEditorItemBase * >	m_vSmallGridItems;

	void ResetExportID( void );
	unsigned int					m_uiExportID;
	VoxelData_t						m_voxels[MAX_VOXEL_DIM][MAX_VOXEL_DIM][MAX_VOXEL_DIM];
	ExtraVoxelData_t				m_extraVoxelData[EXTRA_VOXEL_DIM][EXTRA_VOXEL_DIM][EXTRA_VOXEL_DIM];
	QVector< IntVector3D >			m_markedExtraVoxels;
	QVector< AdditionalFace_t >		m_AdditionalFaces;
	IntVector3D						m_ivChamberSize;

	void ResetDirty( void );
	bool							m_bChamberDirty;
	bool							m_bPreviewDirty;
	bool							m_bHasPreviewed;
	int								m_previousTarget;
	bool							m_bAntLineNeedsUpdate;
	bool							m_bDoneGeneratingAntLineMap;
	bool							m_bDoneNeighboringSurfaces;
	int								m_nCurrentAntLineX;
	int								m_nCurrentAntLineY;
	int								m_nCurrentAntLineZ;
	int								m_nMaxCost;
	double							m_flStartTime;
	int								m_nNumSurfaces;
	int								m_nNumFrames;
	ExportLimitData_t				m_cachedExportLimit;
};

extern CVoxelTestChamber g_TestChamber;

#endif // DATAMODEL_H
