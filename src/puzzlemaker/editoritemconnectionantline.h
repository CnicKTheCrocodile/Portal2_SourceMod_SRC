//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Visual antline and indicator signage connection between items
//
//==========================================================================//

#ifndef EDITORITEMCONNECTIONANTLINE_H
#define EDITORITEMCONNECTIONANTLINE_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritemconnection.h"
#include "antline_texture_manager.h"
#include "datamodel.h"
#include "utils.h"

struct AntLinePath_t
{
	AntLinePath_t( void ) {}
	AntLinePath_t( const AntLinePath_t &path ) { *this = path; }
	AntLinePath_t( const QVector3D &vStart, const QVector3D &vEnd, Orientation_t side, IndicatorDotType_t indicatorType )
		: m_vStart( vStart )
		, m_vEnd( vEnd )
		, m_surfaceSide( side )
		, m_indicatorDotType( indicatorType )
	{
	}

	QVector3D			m_vStart;
	QVector3D			m_vEnd;
	Orientation_t		m_surfaceSide;
	IndicatorDotType_t	m_indicatorDotType;
};

struct SignagePanel_t
{
	SignagePanel_t( void )
	{
		m_SignagePlane = INVALID_ORIENTATION;
		m_panelPlane = INVALID_ORIENTATION;
		m_indicatorSignageType = INDICATOR_SIGNAGE_NONE;
		m_indicatorPanelType = INDICATOR_PANEL_NONE;
	}

	void Reset( void )
	{
		m_indicatorSignageType = INDICATOR_SIGNAGE_NONE;
		m_indicatorPanelType = INDICATOR_PANEL_NONE;
		m_SignagePlane = INVALID_ORIENTATION;
		m_panelPlane = INVALID_ORIENTATION;
	}

	void Init( IndicatorSignageType_t signageType, IndicatorPanelType_t panelType, const QVector3D &v1, const QVector3D &v2, const IntVector3D &ivVoxelPos, Orientation_t plane, const IntVector3D &ivFromDir )
	{
		m_indicatorSignageType = signageType;
		m_indicatorPanelType = panelType;
		m_ivPanelVoxelPos = ivVoxelPos;
		m_SignagePlane = plane;
		m_panelPlane = plane;

		IntVector3D ivX, ivY;
		GetXYonPlane( m_SignagePlane, ivX, ivY );

		QVector3D vRight = ivX.ToQVector3D() * 0.1125f;
		QVector3D vUp = ivY.ToQVector3D() * 0.1125f;
		QVector3D vCenter = ( v1 + v2 ) * 0.5f;

		if ( panelType == INDICATOR_PANEL_NONE )
		{
			m_signageQuad[0] = vCenter - vRight + vUp;
			m_signageQuad[1] = vCenter - vRight - vUp;
			m_signageQuad[2] = vCenter + vRight - vUp;
			m_signageQuad[3] = vCenter + vRight + vUp;
			return;
		}

		m_panelQuad[0] = vCenter - vRight + vUp;
		m_panelQuad[1] = vCenter - vRight - vUp;
		m_panelQuad[2] = vCenter + vRight - vUp;
		m_panelQuad[3] = vCenter + vRight + vUp;

		IntVector3D ivOutwardDir = -ivFromDir;
		QVector3D vOutwardDir = ivOutwardDir.ToQVector3D();
		QVector3D vOffset = vOutwardDir * 0.25f;

		QVector3D vSignage1 = v1 + vOffset;
		QVector3D vSignage2 = v2 + vOffset;

		QVector3D vVoxelCenterOnPlane = GetCenterOnPlane( ivVoxelPos, plane );
		float flDistAwayFromCenterOnPlane = QVector3D::dotProduct( vSignage2 - vVoxelCenterOnPlane, vOutwardDir ) + 0.5f;
		if ( flDistAwayFromCenterOnPlane > 1.0f )
		{
			IntVector3D ivNextVoxel = ivVoxelPos + ivOutwardDir;
			int nWalkDir = 0;
			if ( g_TestChamber.IsSolid( ivNextVoxel ) )
			{
				nWalkDir = 1;
			}
			else if ( !g_TestChamber.IsSolid( ivNextVoxel - g_ivSurfaceNormals[plane] ) )
			{
				nWalkDir = -1;
			}

			if ( nWalkDir != 0 )
			{
				QVector3D vWalkDir = g_vSurfaceNormals[plane] * (float)nWalkDir;
				float flDistToWall1 = 0.5f - QVector3D::dotProduct( v1 - vVoxelCenterOnPlane, vOutwardDir );
				vSignage1 = v1 + ( vOutwardDir * flDistToWall1 ) + ( vWalkDir * 0.0625f );

				float flDistToWall2 = 0.5f - QVector3D::dotProduct( v2 - vVoxelCenterOnPlane, vOutwardDir );
				vSignage2 = v2 + ( vOutwardDir * flDistToWall2 ) + ( vWalkDir * 0.125f );

				m_SignagePlane = NormalSurface( ivOutwardDir * ( -nWalkDir ) );
			}
		}

		if ( g_TestChamber.IsValidAntLinePosition( ivVoxelPos, m_SignagePlane, vSignage1 ) &&
			 g_TestChamber.IsValidAntLinePosition( ivVoxelPos, m_SignagePlane, vSignage2 ) )
		{
			GetXYonPlane( m_SignagePlane, ivX, ivY );
			vRight = ivX.ToQVector3D() * 0.1125f;
			vUp = ivY.ToQVector3D() * 0.1125f;
			vCenter = ( vSignage1 + vSignage2 ) * 0.5f;

			m_signageQuad[0] = vCenter - vRight + vUp;
			m_signageQuad[1] = vCenter - vRight - vUp;
			m_signageQuad[2] = vCenter + vRight - vUp;
			m_signageQuad[3] = vCenter + vRight + vUp;
		}
		else
		{
			m_indicatorSignageType = INDICATOR_SIGNAGE_NONE;
		}
	}

	IndicatorSignageType_t	m_indicatorSignageType;
	IndicatorPanelType_t	m_indicatorPanelType;
	IntVector3D				m_ivPanelVoxelPos;
	Orientation_t			m_panelPlane;
	Orientation_t			m_SignagePlane;
	QVector3D				m_signageQuad[4];
	QVector3D				m_panelQuad[4];
};

class CEditorItemConnectionAntLine : public CEditorItemConnection
{
public:
	CEditorItemConnectionAntLine( void );
	~CEditorItemConnectionAntLine( void );

	virtual void OnUpdate( void );
	virtual bool ShouldFrameUpdate( void ) const;
	virtual void FrameUpdate( void );
	virtual void Render( void );
	virtual void Export( ExportLimitData_t &exportLimit, QString *pOutput );

	CEditorItemBase *CreateIndicatorPanelItem( void );
	void Highlight( bool bHighlight );
	IndicatorPanelType_t GetEndPanelIndicatorType( void ) const;
	void OnWorldMoved( const IntVector3D &ivOffset );
	bool IsReady( void ) { return m_bDoneFloodMap; }

private:
	void ResetAntLine( void );
	void FloodMap( void );
	void RecomputeAntLine( void );
	void AddAntLinePathSegment( const QVector3D &vStart, const QVector3D &vEnd, Orientation_t side, IndicatorDotType_t indicatorType );
	IndicatorPanelType_t GetIndicatorPanelType( void );
	void ComputeAntLinePath( void );
	void ComputeRenderPath( void );
	void DrawAntLine( const AntLinePath_t &path, const QColor &color );
	void DrawSignage( const SignagePanel_t &panel );
	void ExportIndicatorDotOverlay( const AntLinePath_t &path, const QString &strTargetName, ExportLimitData_t &exportLimit, QString *pOutput );
	void ExportIndicatorSignageOverlay( const SignagePanel_t &panel, const QString &strTargetName, ExportLimitData_t &exportLimit, QString *pOutput );
	ConnectionVisibility_t GetConnectionVisibility( void ) const;

	QVector< AntLinePath_t >			m_AntLinePath;
	QVector< AntLinePath_t >			m_RenderPath;
	bool								m_bNeedsRecomputeAntLine;
	bool								m_bDoneFloodMap;
	int									m_nCurrentPriority;
	int									m_nCurrentQueueIndex;
	QVector< QVector< AntLineNode_t * > > m_queueVector;
	bool								m_bHighlight;
	SignagePanel_t						m_senderPanel;
	SignagePanel_t						m_receiverPanel;
	int									m_nIteration;
};

#endif // EDITORITEMCONNECTIONANTLINE_H
