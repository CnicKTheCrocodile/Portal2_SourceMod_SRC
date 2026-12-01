//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Batched geometry submission and picking/frustum helper types
//
//==========================================================================//

#ifndef RENDER_BATCH_H
#define RENDER_BATCH_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"

//-----------------------------------------------------------------------------
// Picking & culling helper types
//-----------------------------------------------------------------------------
enum RenderName_t
{
	RENDER_NAME_NONE = 0,
	RENDER_NAME_BACKGROUND = 1,
	RENDER_NAME_SURFACE = 2,
	RENDER_NAME_HANDLE_EXTRUDE = 3,
	RENDER_NAME_NO_MOVE_MODEL = 4,
	RENDER_NAME_HANDLE_CARAT_MINS = 5,
	RENDER_NAME_HANDLE_CARAT_MAXS = 6,
	RENDER_NAME_ITEM_HANDLE = 7,
	RENDER_NAME_HANDLE_DIR = 8,
	RENDER_NAME_MODEL = 9,
	RENDER_NAME_DEADZONE = 10,
	RENDER_NAME_CENTER = 11,
	RENDER_NAME_GHOST_MODEL = 12,
	RENDER_NAME_ITEM_SURFACE = 13,
	RENDER_NAME_UI = 14,
	RENDER_NAME_COUNT = 15,
};

struct PickingInfo_t
{
	RenderName_t	m_RenderName;
	bool			m_bIgnoreDepth;
	bool			m_bMoveCarat;
	QString			m_strName;
};

enum FrustumPlanes_t
{
	FRUSTUM_NEAR_PLANE = 0,
	FRUSTUM_TOP_PLANE = 1,
	FRUSTUM_LEFT_PLANE = 2,
	FRUSTUM_BOTTOM_PLANE = 3,
	FRUSTUM_RIGHT_PLANE = 4,
	FRUSTUM_NUM_PLANES = 5,
};

enum GeometryTypeFlag_t
{
	GEOMETRY_OPAQUE = 1,
	GEOMETRY_TRANSLUCENT = 2,
	GEOMETRY_GHOST = 4,
	GEOMETRY_DECORATOR = 8,
	GEOMETRY_HIGHLIGHT = 16,
	GEOMETRY_SELECTION = 32,
	GEOMETRY_SHADOWCASTER = 64,
};

enum RenderPass_t
{
	RENDERPASS_NONE = -1,
	RENDERPASS_NORMAL = 0,
	RENDERPASS_HIGHLIGHT = 1,
	RENDERPASS_SELECTION = 2,
	RENDERPASS_SHADOWMAP = 3,
	RENDERPASS_FLASHLIGHT = 4,
	RENDERPASS_NUMPASSES = 5,
};

struct Plane_t
{
	QVector3D	vNormal;
	float		vDist;
};

//-----------------------------------------------------------------------------
// RAII submitter wrapper for batched geometry
//-----------------------------------------------------------------------------
template < class T >
class CBatchGeometrySubmitter
{
public:
	CBatchGeometrySubmitter( void )
	{
	}

	~CBatchGeometrySubmitter( void )
	{
		m_batch.Flush();
	}

	T *operator->( void ) { return &m_batch; }

private:
	T m_batch;
};

//-----------------------------------------------------------------------------
// Base geometry batch class
//-----------------------------------------------------------------------------
class CBatchGeometry
{
public:
	struct Geometry_t
	{
		QVector3D	m_vPositions[4];
		float		m_UVs[4][2];
		QColor		m_colors[5];
	};

	typedef QVector< Geometry_t > GeometryList_t;

	void Add( const QVector3D ( &positions )[4], const QColor ( &colors )[5], const float ( *uvs )[4][2] = NULL, int nTextureIndex = 0 )
	{
		if ( m_nVertsPerItem * ( m_geometryListPerTexture[nTextureIndex].size() + 1 ) >= 32768 )
		{
			Submit( nTextureIndex );
		}

		m_geometryListPerTexture[nTextureIndex].AddToTail();
		Geometry_t &geometry = m_geometryListPerTexture[nTextureIndex].last();
		for ( int i = 0; i < 4; ++i )
		{
			geometry.m_vPositions[i] = positions[i];
			if ( uvs )
			{
				geometry.m_UVs[i][0] = ( *uvs )[i][0];
				geometry.m_UVs[i][1] = ( *uvs )[i][1];
			}
			geometry.m_colors[i] = colors[i];
		}
		geometry.m_colors[4] = colors[4];
	}

protected:
	template < class T >
	friend class CBatchGeometrySubmitter;

	CBatchGeometry( void )
	{
		m_geometryListPerTexture.AddToTail();
	}

	~CBatchGeometry( void )
	{
	}

	virtual void Submit( int nTextureIndex ) = 0;

	void Flush( void )
	{
		for ( int i = 0; i < m_geometryListPerTexture.size(); ++i )
		{
			if ( m_geometryListPerTexture[i].size() != 0 )
			{
				Submit( i );
			}
		}
		m_geometryListPerTexture.clear();
	}

	void SetTextureCount( int nTextureCount )
	{
		m_geometryListPerTexture.resize( nTextureCount );
	}

	QVector< GeometryList_t >	m_geometryListPerTexture;
	int							m_nVertsPerItem;
};

//-----------------------------------------------------------------------------
// Concrete batch implementations
//-----------------------------------------------------------------------------
class CBatchGeometryQuadPrivate : public CBatchGeometry
{
	friend class CBatchGeometrySubmitter< CBatchGeometryQuadPrivate >;

private:
	CBatchGeometryQuadPrivate( void );
	virtual void Submit( int nTextureIndex );
};

class CBatchGeometrySurfaceTexturePrivate : public CBatchGeometry
{
	friend class CBatchGeometrySubmitter< CBatchGeometrySurfaceTexturePrivate >;

private:
	CBatchGeometrySurfaceTexturePrivate( void );
	virtual void Submit( int nTextureIndex );
};

class CBatchGeometryTrianglePrivate : public CBatchGeometry
{
	friend class CBatchGeometrySubmitter< CBatchGeometryTrianglePrivate >;

private:
	CBatchGeometryTrianglePrivate( void );
	virtual void Submit( int nTextureIndex );
};

typedef CBatchGeometrySubmitter< CBatchGeometryQuadPrivate > CBatchGeometryQuad;
typedef CBatchGeometrySubmitter< CBatchGeometrySurfaceTexturePrivate > CBatchGeometrySurfaceTexture;
typedef CBatchGeometrySubmitter< CBatchGeometryTrianglePrivate > CBatchGeometryTriangle;

#endif // RENDER_BATCH_H
