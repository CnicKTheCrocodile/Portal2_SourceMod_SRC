//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VBSP-compatible brush winding & brush-side budget estimator
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "vbsp_test.h"
#include "exportsolid.h"
#include "editoritembase.h"
#include "utils.h"

extern QString basepath;

//-----------------------------------------------------------------------------
// VBSP polylib / map plane constants
//-----------------------------------------------------------------------------
#define MAX_POINTS_ON_WINDING	64
#define SIDE_FRONT				0
#define SIDE_BACK				1
#define SIDE_ON					2

#define NORMAL_EPSILON			0.00001
#undef DIST_EPSILON
#define DIST_EPSILON			0.01f

//-----------------------------------------------------------------------------
// Global winding free-list pool indexed by maxpoints
//-----------------------------------------------------------------------------
winding_t *winding_pool[MAX_POINTS_ON_WINDING + 4];

//-----------------------------------------------------------------------------
// Purpose: side_t constructor
//-----------------------------------------------------------------------------
side_t::side_t( void )
{
	winding = NULL;
	visible = false;
	bevel = false;
	thin = false;
}

//-----------------------------------------------------------------------------
// Purpose: mapbrush_t destructor - return all windings to winding_pool
//-----------------------------------------------------------------------------
mapbrush_t::~mapbrush_t( void )
{
	for ( int i = 0; i < original_sides.size(); ++i )
	{
		if ( original_sides[i].winding )
		{
			FreeWinding( original_sides[i].winding );
		}
	}
	original_sides.clear();
}

//-----------------------------------------------------------------------------
// Purpose: Initialize AABB bounds to inverted extremes
//-----------------------------------------------------------------------------
void ClearBounds( QVector3D &mins, QVector3D &maxs )
{
	mins.setX( FLT_MAX );
	mins.setY( FLT_MAX );
	mins.setZ( FLT_MAX );
	maxs.setX( -FLT_MAX );
	maxs.setY( -FLT_MAX );
	maxs.setZ( -FLT_MAX );
}

//-----------------------------------------------------------------------------
// Purpose: Allocate a winding from the free-list pool (or heap if pool empty)
//-----------------------------------------------------------------------------
winding_t *AllocWinding( int points )
{
	winding_t *w = winding_pool[points];
	if ( w )
	{
		winding_pool[points] = w->next;
	}
	else
	{
		w = new winding_t;
		w->p = new QVector3D[points];
	}

	w->maxpoints = points;
	w->numpoints = 0;
	w->next = NULL;
	return w;
}

//-----------------------------------------------------------------------------
// Purpose: Return a winding to the free-list pool
//-----------------------------------------------------------------------------
void FreeWinding( winding_t *w )
{
	w->numpoints = 0xdeaddead;
	w->next = winding_pool[w->maxpoints];
	winding_pool[w->maxpoints] = w;
}

//-----------------------------------------------------------------------------
// Purpose: Create a huge initial quad winding lying on the given plane
//-----------------------------------------------------------------------------
winding_t *BaseWindingForPlane( const QVector3D &normal, float dist )
{
	float max = -1.0f;
	int x = -1;

	if ( fabs( normal.x() ) > max )
	{
		x = 0;
		max = fabs( normal.x() );
	}
	if ( fabs( normal.y() ) > max )
	{
		x = 1;
		max = fabs( normal.y() );
	}
	if ( fabs( normal.z() ) > max )
	{
		x = 2;
		max = fabs( normal.z() );
	}

	QVector3D vup( 0.0f, 0.0f, 0.0f );
	switch ( x )
	{
	case 0:
	case 1:
		vup.setZ( 1.0f );
		break;
	case 2:
		vup.setX( 1.0f );
		break;
	}

	float v = QVector3D::dotProduct( vup, normal );
	vup = vup - ( normal * v );
	vup.normalize();

	QVector3D org = normal * dist;
	QVector3D vright = QVector3D::crossProduct( vup, normal );

	vup *= 65536.0f;
	vright *= 65536.0f;

	winding_t *w = AllocWinding( 4 );
	w->p[0] = ( org - vright ) + vup;
	w->p[1] = ( org + vright ) + vup;
	w->p[2] = ( org + vright ) - vup;
	w->p[3] = ( org - vright ) - vup;
	w->numpoints = 4;

	return w;
}

//-----------------------------------------------------------------------------
// Purpose: Clip a winding in place to the front side of a plane
//-----------------------------------------------------------------------------
void ChopWindingInPlace( winding_t **inout, const QVector3D &normal, float dist, float epsilon )
{
	winding_t *in = *inout;
	float dists[MAX_POINTS_ON_WINDING + 4];
	int sides[MAX_POINTS_ON_WINDING + 4];
	int counts[3];
	counts[0] = counts[1] = counts[2] = 0;

	int i;
	for ( i = 0; i < in->numpoints; ++i )
	{
		float dot = QVector3D::dotProduct( in->p[i], normal ) - dist;
		dists[i] = dot;
		if ( dot > epsilon )
		{
			sides[i] = SIDE_FRONT;
		}
		else if ( dot < -epsilon )
		{
			sides[i] = SIDE_BACK;
		}
		else
		{
			sides[i] = SIDE_ON;
		}
		counts[sides[i]]++;
	}
	sides[i] = sides[0];
	dists[i] = dists[0];

	if ( !counts[0] )
	{
		FreeWinding( in );
		*inout = NULL;
		return;
	}
	if ( !counts[1] )
	{
		return;
	}

	int maxpts = in->numpoints + 4;
	winding_t *f = AllocWinding( maxpts );

	for ( i = 0; i < in->numpoints; ++i )
	{
		QVector3D &p1 = in->p[i];

		if ( sides[i] == SIDE_ON )
		{
			f->p[f->numpoints] = p1;
			f->numpoints++;
			continue;
		}

		if ( sides[i] == SIDE_FRONT )
		{
			f->p[f->numpoints] = p1;
			f->numpoints++;
		}

		if ( sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i] )
		{
			continue;
		}

		QVector3D &p2 = in->p[( i + 1 ) % in->numpoints];
		float dot = dists[i] / ( dists[i] - dists[i + 1] );
		QVector3D mid;

		if ( normal.x() == 1.0f )
			mid.setX( dist );
		else if ( normal.x() == -1.0f )
			mid.setX( -dist );
		else
			mid.setX( p1.x() + dot * ( p2.x() - p1.x() ) );

		if ( normal.y() == 1.0f )
			mid.setY( dist );
		else if ( normal.y() == -1.0f )
			mid.setY( -dist );
		else
			mid.setY( p1.y() + dot * ( p2.y() - p1.y() ) );

		if ( normal.z() == 1.0f )
			mid.setZ( dist );
		else if ( normal.z() == -1.0f )
			mid.setZ( -dist );
		else
			mid.setZ( p1.z() + dot * ( p2.z() - p1.z() ) );

		f->p[f->numpoints] = mid;
		f->numpoints++;
	}

	FreeWinding( in );
	*inout = f;
}

//-----------------------------------------------------------------------------
// Purpose: Mark a brush side as thin if any winding edge is <= 16 units long
//-----------------------------------------------------------------------------
void SetBrushSideThickness( side_t *s )
{
	QVector3D *points = s->winding->p;
	int numPoints = s->winding->numpoints;

	s->thin = false;
	for ( int i = 1; i < numPoints && !s->thin; ++i )
	{
		if ( ( ( points[i] - points[i - 1] ).lengthSquared() - 256.0f ) < 0.001f )
		{
			s->thin = true;
		}
	}
	if ( ( ( points[0] - points[numPoints - 1] ).lengthSquared() - 256.0f ) < 0.001f )
	{
		s->thin = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Generate clipped windings and bounding box for a map brush
//-----------------------------------------------------------------------------
bool MakeBrushWindings( mapbrush_t *ob )
{
	ClearBounds( ob->mins, ob->maxs );

	for ( int i = 0; i < ob->original_sides.size(); ++i )
	{
		side_t *side = &ob->original_sides[i];
		plane_t *plane = &side->plane;
		winding_t *w = BaseWindingForPlane( plane->normal, plane->dist );

		for ( int j = 0; j < ob->original_sides.size() && w; ++j )
		{
			if ( i == j )
			{
				continue;
			}

			if ( ob->original_sides[j].bevel )
			{
				continue;
			}

			// Matches retail Portal 2 binary: `plane` is not reassigned to &ob->original_sides[j].plane
			ChopWindingInPlace( &w, QVector3D( -plane->normal ), -plane->dist, 0.01f );
		}

		side->winding = w;
		if ( w )
		{
			side->visible = true;
			for ( int j = 0; j < w->numpoints; ++j )
			{
				ob->mins = GetMins( w->p[j], ob->mins );
				ob->maxs = GetMaxs( w->p[j], ob->maxs );
			}
			SetBrushSideThickness( side );
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Zero out a QVector3D
//-----------------------------------------------------------------------------
void VectorClear( QVector3D &v )
{
	v.setX( 0.0f );
	v.setY( 0.0f );
	v.setZ( 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Snap a unit normal to a cardinal axis if within NORMAL_EPSILON
//-----------------------------------------------------------------------------
bool SnapVector( QVector3D &normal )
{
	if ( fabs( normal.x() - 1.0 ) < NORMAL_EPSILON )
	{
		VectorClear( normal );
		normal.setX( 1.0f );
		return true;
	}
	if ( fabs( normal.x() + 1.0 ) < NORMAL_EPSILON )
	{
		VectorClear( normal );
		normal.setX( -1.0f );
		return true;
	}
	if ( fabs( normal.y() - 1.0 ) < NORMAL_EPSILON )
	{
		VectorClear( normal );
		normal.setY( 1.0f );
		return true;
	}
	if ( fabs( normal.y() + 1.0 ) < NORMAL_EPSILON )
	{
		VectorClear( normal );
		normal.setY( -1.0f );
		return true;
	}
	if ( fabs( normal.z() - 1.0 ) < NORMAL_EPSILON )
	{
		VectorClear( normal );
		normal.setZ( 1.0f );
		return true;
	}
	if ( fabs( normal.z() + 1.0 ) < NORMAL_EPSILON )
	{
		VectorClear( normal );
		normal.setZ( -1.0f );
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Test whether a plane matches a normal and distance within epsilons
//-----------------------------------------------------------------------------
bool PlaneEqual( plane_t *p, QVector3D &normal, float dist, float normalEpsilon, float distEpsilon )
{
	if ( fabs( p->normal.x() - normal.x() ) < normalEpsilon &&
		 fabs( p->normal.y() - normal.y() ) < normalEpsilon &&
		 fabs( p->normal.z() - normal.z() ) < normalEpsilon &&
		 fabs( p->dist - dist ) < distEpsilon )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Snap plane normal to cardinal axes and near-integer distances
//-----------------------------------------------------------------------------
void SnapPlane( QVector3D &normal, float &dist, const QVector3D &p0, const QVector3D &p1, const QVector3D &p2 )
{
	if ( SnapVector( normal ) )
	{
		QVector3D p3 = ( p0 + p1 + p2 ) / 3.0f;
		dist = QVector3D::dotProduct( normal, p3 );
	}

	if ( fabs( dist - (float)qRound( dist ) ) < DIST_EPSILON )
	{
		dist = (float)qRound( dist );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Construct a plane_t from normal and distance
//-----------------------------------------------------------------------------
plane_t CreateNewFloatPlane( QVector3D &normal, float dist )
{
	plane_t plane;
	plane.normal = normal;
	plane.dist = dist;
	return plane;
}

//-----------------------------------------------------------------------------
// Purpose: Compute a snapped plane_t from three non-collinear points
//-----------------------------------------------------------------------------
plane_t PlaneFromPoints( const QVector3D &p0, const QVector3D &p1, const QVector3D &p2 )
{
	QVector3D normal = QVector3D::crossProduct( p0 - p1, p2 - p1 );
	normal.normalize();

	float dist = QVector3D::dotProduct( p0, normal );
	SnapPlane( normal, dist, p0, p1, p2 );

	return CreateNewFloatPlane( normal, dist );
}

//-----------------------------------------------------------------------------
// Purpose: Add axial and edge bevel planes to a map brush (matching VBSP)
//-----------------------------------------------------------------------------
void AddBrushBevels( mapbrush_t *b )
{
	// Add the axial planes
	int order = 0;
	for ( int axis = 0; axis < 3; ++axis )
	{
		for ( int dir = -1; dir <= 1; dir += 2, ++order )
		{
			QVector3D vAxisAlignedNormal = g_vSurfaceNormals[axis] * (float)dir;

			int i;
			for ( i = 0; i < b->original_sides.size(); ++i )
			{
				if ( NearEnough( b->original_sides[i].plane.normal, vAxisAlignedNormal, 0.01f ) )
				{
					break;
				}
			}

			if ( i == b->original_sides.size() )
			{
				QVector3D normal = vAxisAlignedNormal;
				float dist;
				if ( dir == 1 )
				{
					dist = QVector3D::dotProduct( b->maxs, g_vSurfaceNormals[axis] );
				}
				else
				{
					dist = -QVector3D::dotProduct( b->mins, g_vSurfaceNormals[axis] );
				}

				side_t newSide;
				newSide.plane = CreateNewFloatPlane( normal, dist );
				newSide.bevel = true;
				b->original_sides.push_back( newSide );
			}

			// If the plane is not in its canonical order, swap it
			if ( i != order )
			{
				side_t sidetemp = b->original_sides[order];
				b->original_sides[order] = b->original_sides[i];
				b->original_sides[i] = sidetemp;
			}
		}
	}

	// If the brush is purely axial, we are done
	if ( b->original_sides.size() == 6 )
	{
		return;
	}

	// Add the edge bevels
	for ( int i = 6; i < b->original_sides.size(); ++i )
	{
		winding_t *w = b->original_sides[i].winding;
		if ( !w )
		{
			continue;
		}

		for ( int j = 0; j < w->numpoints; ++j )
		{
			int k = ( j + 1 ) % w->numpoints;
			QVector3D vec = w->p[j] - w->p[k];
			if ( vec.length() < 0.5f )
			{
				continue;
			}

			vec.normalize();
			if ( SnapVector( vec ) )
			{
				continue;
			}

			for ( int axis = 0; axis < 3; ++axis )
			{
				for ( int dir = -1; dir <= 1; dir += 2 )
				{
					QVector3D vec2 = g_vSurfaceNormals[axis] * (float)dir;
					QVector3D normal = QVector3D::crossProduct( vec, vec2 );
					if ( normal.length() < 0.5f )
					{
						continue;
					}

					normal.normalize();
					float dist = QVector3D::dotProduct( w->p[j], normal );

					int l;
					for ( l = 0; l < b->original_sides.size(); ++l )
					{
						if ( PlaneEqual( &b->original_sides[l].plane, normal, dist, 0.01f, 0.01f ) )
						{
							break;
						}

						winding_t *w2 = b->original_sides[l].winding;
						if ( !w2 )
						{
							continue;
						}

						int m;
						for ( m = 0; m < w2->numpoints; ++m )
						{
							float d = QVector3D::dotProduct( w2->p[m], normal ) - dist;
							if ( d > 0.1f )
							{
								break;
							}
						}
						if ( m != w2->numpoints )
						{
							break;
						}
					}

					if ( l != b->original_sides.size() )
					{
						continue;
					}

					side_t newSide;
					newSide.plane = CreateNewFloatPlane( normal, dist );
					newSide.bevel = true;
					b->original_sides.push_back( newSide );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recursively count VBSP brush sides (including bevels) in a VMF instance
//-----------------------------------------------------------------------------
int GetBrushSideCountFromInstance( CKeyValues *pKV )
{
	int nBrushSideCount = 0;

	for ( CKeyValues *pCurrentKey = pKV; pCurrentKey != NULL; pCurrentKey = pCurrentKey->GetNextKey() )
	{
		QString strCurrentKeyName( pCurrentKey->GetName() );
		if ( strCurrentKeyName != QString( "hidden" ) )
		{
			CKeyValues *pSubKey = pCurrentKey->GetFirstSubKey();
			if ( pSubKey )
			{
				nBrushSideCount += GetBrushSideCountFromInstance( pSubKey );

				if ( strCurrentKeyName == QString( "entity" ) )
				{
					QString className( pCurrentKey->GetString( "classname", "" ) );
					if ( className == QString( "func_instance" ) )
					{
						QString strInstancePath = basepath + "sdk_content/maps/" + pCurrentKey->GetString( "file", "" );
						CKeyValues *pInstanceKey = new CKeyValues( "InstanceData" );
						if ( pInstanceKey->LoadFromFile( strInstancePath ) )
						{
							nBrushSideCount += GetBrushSideCountFromInstance( pInstanceKey );
						}
						pInstanceKey->deleteThis();
					}
				}
				else if ( strCurrentKeyName == "solid" )
				{
					mapbrush_t brush;
					for ( CKeyValues *pSideKey = pCurrentKey->GetFirstSubKey(); pSideKey != NULL; pSideKey = pSideKey->GetNextKey() )
					{
						if ( QString( "side" ) == pSideKey->GetName() )
						{
							QString strPlane( pSideKey->GetString( "plane", "" ) );
							float x1 = 0.0f, y1 = 0.0f, z1 = 0.0f;
							float x2 = 0.0f, y2 = 0.0f, z2 = 0.0f;
							float x3 = 0.0f, y3 = 0.0f, z3 = 0.0f;
							int nRead = sscanf( strPlane.Get(), "(%f %f %f) (%f %f %f) (%f %f %f)", &x1, &y1, &z1, &x2, &y2, &z2, &x3, &y3, &z3 );
							if ( nRead != 9 )
							{
								Warning( "Failed to read plane." );
							}

							QVector3D p0( x1, y1, z1 );
							QVector3D p1( x2, y2, z2 );
							QVector3D p2( x3, y3, z3 );

							side_t side;
							side.plane = PlaneFromPoints( p0, p1, p2 );
							brush.original_sides.push_back( side );
						}
					}

					MakeBrushWindings( &brush );
					AddBrushBevels( &brush );
					nBrushSideCount += brush.original_sides.size();
				}
			}
		}
	}

	return nBrushSideCount;
}

//-----------------------------------------------------------------------------
// Purpose: Count VBSP brush sides (including bevels) for a CExportSolid
//-----------------------------------------------------------------------------
int GetBrushSideCountFromSolid( CExportSolid *pSolid )
{
	if ( !pSolid->m_bBeveled )
	{
		return 6;
	}

	mapbrush_t brush;
	for ( int i = 0; i < 6; ++i )
	{
		side_t side;
		side.plane = PlaneFromPoints( pSolid->planes[i].m_vecPlanePoints[0], pSolid->planes[i].m_vecPlanePoints[1], pSolid->planes[i].m_vecPlanePoints[2] );
		brush.original_sides.push_back( side );
	}

	MakeBrushWindings( &brush );
	AddBrushBevels( &brush );
	return brush.original_sides.size();
}

//-----------------------------------------------------------------------------
// Purpose: Recursively count occurrences of a key name (following func_instances)
//-----------------------------------------------------------------------------
int GetKeyNameCountFromKeyValues( CKeyValues *pKV, const QString &strKeyName, bool bIgnoreLeaf )
{
	int nKeyNameCount = 0;

	for ( CKeyValues *pCurrentKey = pKV; pCurrentKey != NULL; pCurrentKey = pCurrentKey->GetNextKey() )
	{
		QString strCurrentKeyName( pCurrentKey->GetName() );
		if ( strCurrentKeyName != QString( "hidden" ) )
		{
			CKeyValues *pSubKey = pCurrentKey->GetFirstSubKey();
			if ( pSubKey )
			{
				nKeyNameCount += GetKeyNameCountFromKeyValues( pSubKey, strKeyName, bIgnoreLeaf );
			}
			else if ( bIgnoreLeaf )
			{
				continue;
			}

			if ( strCurrentKeyName == QString( "entity" ) )
			{
				QString className( pCurrentKey->GetString( "classname", "" ) );
				if ( className == QString( "func_instance" ) )
				{
					QString strInstancePath = basepath + "sdk_content/maps/" + pCurrentKey->GetString( "file", "" );
					CKeyValues *pInstanceKey = new CKeyValues( "InstanceData" );
					if ( pInstanceKey->LoadFromFile( strInstancePath ) )
					{
						nKeyNameCount += GetKeyNameCountFromKeyValues( pInstanceKey, strKeyName, bIgnoreLeaf );
					}
					pInstanceKey->deleteThis();
				}
			}

			if ( strCurrentKeyName == strKeyName )
			{
				++nKeyNameCount;
			}
		}
	}

	return nKeyNameCount;
}
