//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VBSP-compatible brush winding & brush-side budget estimator
//
//==========================================================================//

#ifndef VBSP_TEST_H
#define VBSP_TEST_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "keyvalues_qt.h"

class CExportSolid;

struct winding_t
{
	int			numpoints;
	QVector3D	*p;
	int			maxpoints;
	winding_t	*next;
};

struct plane_t
{
	QVector3D	normal;
	float		dist;
};

struct side_t
{
	side_t( void );

	plane_t		plane;
	winding_t	*winding;
	bool		visible;
	bool		bevel;
	bool		thin;
};

struct mapbrush_t
{
	~mapbrush_t( void );

	QVector3D			mins;
	QVector3D			maxs;
	QVector< side_t >	original_sides;
};

void ClearBounds( QVector3D &mins, QVector3D &maxs );
winding_t *AllocWinding( int points );
void FreeWinding( winding_t *w );
winding_t *BaseWindingForPlane( const QVector3D &normal, float dist );
void ChopWindingInPlace( winding_t **inout, const QVector3D &normal, float dist, float epsilon );
void SetBrushSideThickness( side_t *s );
bool MakeBrushWindings( mapbrush_t *ob );
void VectorClear( QVector3D &v );
bool SnapVector( QVector3D &normal );
bool PlaneEqual( plane_t *p, QVector3D &normal, float dist, float normalEpsilon, float distEpsilon );
void SnapPlane( QVector3D &normal, float &dist, const QVector3D &p0, const QVector3D &p1, const QVector3D &p2 );
plane_t CreateNewFloatPlane( QVector3D &normal, float dist );
plane_t PlaneFromPoints( const QVector3D &p0, const QVector3D &p1, const QVector3D &p2 );
void AddBrushBevels( mapbrush_t *b );
int GetBrushSideCountFromInstance( CKeyValues *pKV );
int GetBrushSideCountFromSolid( CExportSolid *pSolid );
int GetKeyNameCountFromKeyValues( CKeyValues *pKV, const QString &strKeyName, bool bRecursive = true );

#endif // VBSP_TEST_H
