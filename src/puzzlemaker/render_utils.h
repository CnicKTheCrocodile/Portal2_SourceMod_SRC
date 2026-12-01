//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Primitive rendering helper functions
//
//==========================================================================//

#ifndef RENDER_UTILS_H
#define RENDER_UTILS_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "editoritemdeclarations.h"
#include "render_batch.h"

class CEditorItemBase;

bool ClipLineToPlane( QVector3D &vStart, QVector3D &vEnd, const Plane_t &plane );
void DrawLine( const QVector3D &vStart, const QVector3D &vEnd, const QColor &startColor, const QColor &endColor, bool bDoClipping = true );

inline void DrawLine( const QVector3D &vStart, const QVector3D &vEnd, const QColor &color )
{
	DrawLine( vStart, vEnd, color, color, true );
}

QColor QColorLerp( const QColor &col1, const QColor &col2, float flInterp );

void DrawDottedLine_Inner( QVector3D vStart, QVector3D vEnd, QColor startColor, QColor endColor, int nLineWidth, QVector3D vScreenStart, QVector3D vScreenEnd, float flWorldDashLen );
bool ClipDottedLine( QVector3D &vStart, QVector3D &vEnd );
void DrawDottedLine( const QVector3D &vStart, const QVector3D &vEnd, const QColor &startColor, const QColor &endColor, int nLineWidth = 2, int nStippleSize = 6 );

inline void DrawDottedLine( const QVector3D &vStart, const QVector3D &vEnd, const QColor &color, int nlineWidth = 2, int nStippleSize = 6 )
{
	DrawDottedLine( vStart, vEnd, color, color, nlineWidth, nStippleSize );
}

void DrawDottedLine_NumSegments( const QVector3D &vStart, const QVector3D &vEnd, const QColor &color, int nLineWidth, int nNumSegments );
void DrawLineLoop( const QVector3D &v0, const QVector3D &v1, const QVector3D &v2, const QVector3D &v3, const QColor &color, int nLineWidth, int nStippleSize );
void DrawConnectionLine( CEditorItemBase *pSrcItem, const QVector3D &vEndPos );
void DrawConnectionLine( CEditorItemBase *pSrcItem, CEditorItemBase *pDstItem, const QColor &color );
void DrawDottedArc( int nSegments, const QVector3D &vStart, const QVector3D &vEnd, float flHeight, const QColor &color );
void DrawTriangle( const QVector3D &v0, const QVector3D &v1, const QVector3D &v2, const QColor &color );
void InitQuad( const IntVector3D &ivPos, const IntVector3D &ivNormal, float flXOffset, float flYOffset, float flWidth, float flHeight, float flNormalOffset, QVector3D *pVerts );
void DrawQuad( QVector3D *pVerts, const QColor &color );
void DrawQuad( float flX, float flY, float flZ, float flWidth, float flHeight, Orientation_t side, const QColor &color );
void DrawAxes( const QVector3D &vOrigin, const IntVector3D &ivAngles );
void DrawAxes( const QVector3D &vOrigin, const IntVector3D &ivForward, const IntVector3D &ivRight, const IntVector3D &ivUp );
void DrawAABB( const QVector3D &vMins, const QVector3D &vMaxs, const QColor &color, int iSideFlags = 0x3F );
void DrawLineAABB( const QVector3D &vMins, const QVector3D &vMaxs, const QColor &color, float offset = 0.0f, int nLineWidth = 2, int nStippleSize = 0 );
void DrawBox( const QVector3D *pCorners, const QColor &color, int iSideFlags = 0x3F );
void glRotateEulerAngles( const IntVector3D &ivAngles );
void glRotateEulerAngles( const QVector3D &vAngles );
int GetRenderAlphaForItem( const CEditorItemBase *pItem );
IntVector3D GetQuadStartPosition( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivNormal, Orientation_t side );

#endif // RENDER_UTILS_H
