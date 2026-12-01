//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Glass / grating barrier anchor editor item
//
//==========================================================================//

#ifndef ITEMBARRIERANCHOR_H
#define ITEMBARRIERANCHOR_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"
#include "utils.h"

class CItemBarrierExtent;

extern const float g_flFrameHalfWidth;
extern const float g_flFrameEdgeInset;

enum VoxelSideBarrierState_t
{
	BARRIER_NONE = -1,
	BARRIER_GLASS = 0,
	BARRIER_GRATING = 1,
};

class CItemBarrierAnchor : public CEditorItemBase
{
public:
	CItemBarrierAnchor( void );
	~CItemBarrierAnchor( void );

	virtual void CopyItemData( const CEditorItemBase *pOther );
	virtual void CreateSubItems( void );
	virtual bool IsFullyFormed( void ) const;
	virtual void OnDeleted( void );
	virtual void OnWorldChanged( void );
	virtual void AddOutput( CEditorItemConnection *pOutput );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void Validate( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	static void ExportAllFrames( QString *pStrExport );
	virtual bool ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollision ) const;
	bool VoxelWithinExtents( const IntVector3D &ivPos ) const;
	virtual void RenderOpaque( void );
	virtual void RenderTranslucent( void );
	virtual void RenderGhost( void );
	virtual void RenderPickingHelpers( void );

protected:
	virtual void SetConfig( int nConfig );

private:
	void RenderSurface( void );
	void RenderFrames( void );
	void RenderLines( bool bGhost );
	virtual bool ShouldHighlight( void ) const;
	bool AnyPartOfBarrierSelected( void ) const;
	void UpdateExtentBounds( void );
	void GetBarrierExtents( IntVector3D &ivMin, IntVector3D &ivMax ) const;
	int GetHandleIndexWithForward( const IntVector3D &ivDir ) const;
	virtual VoxelSideBarrierState_t GetBarrierType( void ) const { return (VoxelSideBarrierState_t)GetSubType(); }
	static bool VoxelFaceHasBarrier( const QVector< CEditorItemBase * > &items, const IntVector3D &ivAdjacentVoxel, const IntVector3D &ivFace, VoxelSideBarrierState_t barrierType );
	virtual void RecomputeCollisionVoxels( void );
	float GetOffset( void ) const;

	CItemBarrierExtent *m_pHandles[3];

	bool HasExtents( void ) const;
	void ExportSurfaceBrushes( ExportLimitData_t &limit, QString *pStrExport );
	void ExportIndividualBrush( const IntVector3D &ivPos, ExportLimitData_t &limit, QString *pStrExport );
	bool IsGlass( void ) const { return GetSubType() == BARRIER_GLASS; }
	void GetExtentDistances( int *nDists, const IntVector3D &ivPos ) const;
	void UpdateExtentPositions( int *nDists, bool bUseActions );

	static int FacesToEdgeNumber( const IntVector3D &iv1, const IntVector3D &iv2 )
	{
		int nFace1 = NormalSurface( iv1 );
		int nFace2 = NormalSurface( iv2 );
		int nMin = qMin( nFace1, nFace2 );
		int nMax = qMax( nFace1, nFace2 );
		return ( nMin * 10 ) + nMax;
	}

	struct Edge
	{
		bool m_bOccupied;
		int m_nEdgeNumber;
	};

	class EdgeVoxel
	{
	public:
		EdgeVoxel( void ) {}
		EdgeVoxel( const IntVector3D &ivPos ) { m_ivPos = ivPos; }
		~EdgeVoxel( void )
		{
			while ( !m_edges.isEmpty() )
			{
				delete m_edges.last();
				m_edges.pop_back();
			}
		}

		IntVector3D m_ivPos;

		Edge *GetEdge( const IntVector3D &iv1, const IntVector3D &iv2 )
		{
			int nEdgeNumber = FacesToEdgeNumber( iv1, iv2 );

			for ( int i = 0; i < m_edges.size(); ++i )
			{
				if ( m_edges[i]->m_nEdgeNumber == nEdgeNumber )
					return m_edges[i];
			}

			Edge *pNewEdge = new Edge;
			pNewEdge->m_nEdgeNumber = nEdgeNumber;
			pNewEdge->m_bOccupied = false;
			m_edges.push_back( pNewEdge );
			return pNewEdge;
		}

	private:
		QVector< Edge * > m_edges;
	};

	void ExportFrame( const QVector< CEditorItemBase * > &items, QVector< EdgeVoxel * > &edgeVoxels, ExportLimitData_t &limit, QString *pStrExport ) const;
	void ExportFrameEdge( int nInstanceIndex, const IntVector3D &ivPos, const IntVector3D &ivAngles, ExportLimitData_t &limit, QString *pStrExport ) const;

	IntVector3D m_ivMins;
	IntVector3D m_ivMaxs;
};

#endif // ITEMBARRIERANCHOR_H
