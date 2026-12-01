//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Primitive rendering helper functions
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "render_utils.h"
#include "editoritembase.h"
#include "utils.h"
#include "viewport.h"

int g_glLineWidth = 1;

//-----------------------------------------------------------------------------
// Clip a 3D line segment against a plane (positive half-space is kept)
//-----------------------------------------------------------------------------
bool ClipLineToPlane( QVector3D &vStart, QVector3D &vEnd, const Plane_t &plane )
{
	float flZStart = QVector3D::dotProduct( vStart, plane.vNormal ) - plane.vDist;
	float flZEnd = QVector3D::dotProduct( vEnd, plane.vNormal ) - plane.vDist;

	if ( flZStart > 0.0f && flZEnd > 0.0f )
	{
		return true;
	}

	if ( flZStart <= 0.0f && flZEnd <= 0.0f )
	{
		return false;
	}

	if ( fabsf( flZStart - flZEnd ) < 0.001f )
	{
		return false;
	}

	QVector3D vDepthUnit = ( vEnd - vStart ) / ( flZStart - flZEnd );

	if ( flZEnd < 0.0f )
	{
		vEnd = vEnd + vDepthUnit * flZEnd;
	}
	else
	{
		vStart = vStart + vDepthUnit * flZStart;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Draw a 3D line segment (1px GL_LINES or screen-space thick quad)
//-----------------------------------------------------------------------------
void DrawLine( const QVector3D &_Start, const QVector3D &_End, const QColor &startColor, const QColor &endColor, bool bDoClipping )
{
	if ( g_glLineWidth <= 1 )
	{
		glColor4ub( startColor.red(), startColor.green(), startColor.blue(), startColor.alpha() );
		qglVertex( _Start );
		glColor4ub( endColor.red(), endColor.green(), endColor.blue(), endColor.alpha() );
		qglVertex( _End );
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();
	QVector3D vStart = _Start;
	QVector3D vEnd = _End;
	Camera_t *pCamera = pViewport->GetCurrentCamera();

	if ( !bDoClipping || ClipLineToPlane( vStart, vEnd, pCamera->frustum[FRUSTUM_NEAR_PLANE] ) )
	{
		float flWidthStart = pViewport->ComputePixelWidthAtPoint( vStart ) * (float)g_glLineWidth;
		float flWidthEnd = pViewport->ComputePixelWidthAtPoint( vEnd ) * (float)g_glLineWidth;

		QVector3D vPerpStart = QVector3D::crossProduct( vEnd - vStart, vStart - pCamera->vPos );
		QVector3D vPerpEnd = QVector3D::crossProduct( vEnd - vStart, vEnd - pCamera->vPos );

		if ( vPerpStart.lengthSquared() > 0.00001f )
		{
			vPerpStart.normalize();
		}

		if ( vPerpEnd.lengthSquared() > 0.00001f )
		{
			vPerpEnd.normalize();
		}

		vPerpStart *= flWidthStart * 0.5f;
		vPerpEnd *= flWidthEnd * 0.5f;

		QVector3D v0 = vStart + vPerpStart;
		QVector3D v1 = vStart - vPerpStart;
		QVector3D v2 = vEnd - vPerpEnd;
		QVector3D v3 = vEnd + vPerpEnd;

		glColor4ub( startColor.red(), startColor.green(), startColor.blue(), startColor.alpha() );
		qglVertex( v0 );
		qglVertex( v1 );
		glColor4ub( endColor.red(), endColor.green(), endColor.blue(), endColor.alpha() );
		qglVertex( v2 );
		qglVertex( v3 );
	}
	else
	{
		for ( int i = 0; i < 4; ++i )
		{
			glVertex3f( 0.0f, 0.0f, 0.0f );
		}
	}
}

//-----------------------------------------------------------------------------
// Linearly interpolate between two QColors
//-----------------------------------------------------------------------------
QColor QColorLerp( const QColor &c1, const QColor &c2, float frac )
{
	int r = qRound( (float)c1.red() + (float)( c2.red() - c1.red() ) * frac );
	int g = qRound( (float)c1.green() + (float)( c2.green() - c1.green() ) * frac );
	int b = qRound( (float)c1.blue() + (float)( c2.blue() - c1.blue() ) * frac );
	int a = qRound( (float)c1.alpha() + (float)( c2.alpha() - c1.alpha() ) * frac );
	return QColor( r, g, b, a );
}

//-----------------------------------------------------------------------------
// Internal helper for drawing a dotted 3D line with uniform world dash length
//-----------------------------------------------------------------------------
void DrawDottedLine_Inner( QVector3D vStart, QVector3D vEnd, QColor startColor, QColor endColor, int nLineWidth, QVector3D vScreenStart, QVector3D vScreenEnd, float flSegLength )
{
	float flTotalLen = ( vEnd - vStart ).length();
	if ( flTotalLen <= flSegLength )
	{
		flSegLength = flTotalLen;
	}

	if ( flSegLength <= flTotalLen * 0.0001f )
	{
		return;
	}

	if ( ( vScreenEnd.y() > vScreenStart.y() ) ||
		 ( ( vScreenStart.y() == vScreenEnd.y() ) && ( vScreenStart.x() > vScreenEnd.x() ) ) )
	{
		QVector3D vTemp = vStart;
		vStart = vEnd;
		vEnd = vTemp;

		QColor colTemp = startColor;
		startColor = endColor;
		endColor = colTemp;

		vTemp = vScreenStart;
		vScreenStart = vScreenEnd;
		vScreenEnd = vTemp;
	}

	float flSegFrac = flSegLength / flTotalLen;
	int nSegCount = (int)ceil( 1.0f / flSegFrac );
	int nLineCount = ( nSegCount + 1 ) / 2;

	glBeginLines( nLineCount, nLineWidth );

	QVector3D vDelta = ( vEnd - vStart ) * flSegFrac;
	QVector3D vCurPos = vStart;
	QColor curColor = startColor;
	float flFracDone = 0.0f;

	for ( int i = 0; i < nSegCount - 1; ++i )
	{
		flFracDone += flSegFrac;
		if ( flFracDone >= 1.0f )
		{
			flFracDone = 1.0f;
		}

		QVector3D vNextPos = vCurPos + vDelta;
		QColor nextColor = QColorLerp( startColor, endColor, flFracDone );

		if ( ( i & 1 ) == 0 )
		{
			DrawLine( vCurPos, vNextPos, curColor, nextColor, false );
		}

		vCurPos = vNextPos;
		curColor = nextColor;
	}

	if ( ( nSegCount & 1 ) != 0 )
	{
		DrawLine( vCurPos, vEnd, curColor, endColor, false );
	}

	glEnd();
}

//-----------------------------------------------------------------------------
// Clip a 3D line against all camera frustum planes
//-----------------------------------------------------------------------------
bool ClipDottedLine( QVector3D &vStart, QVector3D &vEnd )
{
	Camera_t *pCamera = GetViewport()->GetCurrentCamera();
	for ( int i = 0; i < FRUSTUM_NUM_PLANES; ++i )
	{
		if ( !ClipLineToPlane( vStart, vEnd, pCamera->frustum[i] ) )
		{
			return false;
		}
	}
	return true;
}

//-----------------------------------------------------------------------------
// Draw a dotted 3D line with screen-space stipple size
//-----------------------------------------------------------------------------
void DrawDottedLine( const QVector3D &_Start, const QVector3D &_End, const QColor &startColor, const QColor &endColor, int nLineWidth, int nStippleSize )
{
	QVector3D vStart = _Start;
	QVector3D vEnd = _End;
	if ( !ClipDottedLine( vStart, vEnd ) )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();
	QVector3D vScreenStart = pViewport->ProjectPointToScreen( vStart );
	QVector3D vScreenEnd = pViewport->ProjectPointToScreen( vEnd );

	QVector3D vScreenDelta( vScreenEnd.x() - vScreenStart.x(), vScreenEnd.y() - vScreenStart.y(), 0.0f );
	float flScreenLen = vScreenDelta.length();
	if ( flScreenLen < 0.1f )
	{
		return;
	}

	float flSegLength = ( (float)nStippleSize / flScreenLen ) * ( vEnd - vStart ).length();
	DrawDottedLine_Inner( vStart, vEnd, startColor, endColor, nLineWidth, vScreenStart, vScreenEnd, flSegLength );
}

//-----------------------------------------------------------------------------
// Draw a dotted 3D line split into a fixed number of segments
//-----------------------------------------------------------------------------
void DrawDottedLine_NumSegments( const QVector3D &_Start, const QVector3D &_End, const QColor &color, int nLineWidth, int numSegments )
{
	QVector3D vStart = _Start;
	QVector3D vEnd = _End;
	if ( !ClipDottedLine( vStart, vEnd ) )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();
	QVector3D vScreenStart = pViewport->ProjectPointToScreen( vStart );
	QVector3D vScreenEnd = pViewport->ProjectPointToScreen( vEnd );

	float flSegLength = ( _End - _Start ).length() / (float)numSegments;
	DrawDottedLine_Inner( vStart, vEnd, color, color, nLineWidth, vScreenStart, vScreenEnd, flSegLength );
}

//-----------------------------------------------------------------------------
// Draw a closed 4-vertex line loop (solid or dotted)
//-----------------------------------------------------------------------------
void DrawLineLoop( const QVector3D &v0, const QVector3D &v1, const QVector3D &v2, const QVector3D &v3, const QColor &color, int nLineWidth, int nStippleSize )
{
	if ( nStippleSize <= 0 )
	{
		glBeginLines( 4, nLineWidth );
		DrawLine( v0, v1, color );
		DrawLine( v1, v2, color );
		DrawLine( v2, v3, color );
		DrawLine( v3, v0, color );
		glEnd();
	}
	else
	{
		DrawDottedLine( v0, v1, color, nLineWidth, nStippleSize );
		DrawDottedLine( v1, v2, color, nLineWidth, nStippleSize );
		DrawDottedLine( v2, v3, color, nLineWidth, nStippleSize );
		DrawDottedLine( v3, v0, color, nLineWidth, nStippleSize );
	}
}

//-----------------------------------------------------------------------------
// Draw connection drag preview line from an item to a 3D world point
//-----------------------------------------------------------------------------
void DrawConnectionLine( CEditorItemBase *pItem, const QVector3D &vEndPos )
{
	glPushMatrix();
	QVector3D vecPos = GetCenterOnPlane( pItem->GetVoxelPos(), pItem->GetUp() );
	DrawDottedLine( vecPos, vEndPos, QColor( 85, 91, 99, 255 ), QColor( 94, 94, 94, 34 ), 3, 10 );

	glBeginLines( 1, 3 );
	DrawLine( vecPos, vEndPos, QColor( 177, 190, 203, 188 ), QColor( 163, 171, 179, 38 ), true );
	glEnd();
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Draw a solid connection line between two editor items
//-----------------------------------------------------------------------------
void DrawConnectionLine( CEditorItemBase *pSender, CEditorItemBase *pReceiver, const QColor &color )
{
	QVector3D vecSenderPos = AddCenterVoxelOffset( pSender->GetPos() ) - pSender->GetUp().ToQVector3D() * 0.5f;
	QVector3D vecReceiverPos = AddCenterVoxelOffset( pReceiver->GetPos() ) - pReceiver->GetUp().ToQVector3D() * 0.5f;

	glBeginLines( 1, 3 );
	DrawLine( vecSenderPos, vecReceiverPos, color );
	glEnd();
}

//-----------------------------------------------------------------------------
// Draw a ballistic dotted arc (catapult trajectory)
//-----------------------------------------------------------------------------
void DrawDottedArc( int nSections, const QVector3D &vArcStart, const QVector3D &vVelocity, float flDuration, const QColor &color )
{
	static const float flVoxelGravity = 600.0f / 128.0f; // 4.6875 voxels/s^2

	QVector3D vSegStart = vArcStart;
	glBeginLines( ( nSections + 1 ) / 2, 3 );
	for ( int i = 0; i < nSections; ++i )
	{
		float flTime = ( (float)( i + 1 ) * flDuration ) / (float)nSections;
		QVector3D vSegEnd = vArcStart + vVelocity * flTime;
		vSegEnd.setZ( vSegEnd.z() - ( 0.5f * flTime * flTime * flVoxelGravity ) );

		if ( ( i & 1 ) == 0 )
		{
			DrawLine( vSegStart, vSegEnd, color );
		}

		vSegStart = vSegEnd;
	}
	glEnd();
}

//-----------------------------------------------------------------------------
// Emit a colored triangle inside an active GL_TRIANGLES batch
//-----------------------------------------------------------------------------
void DrawTriangle( const QVector3D &v0, const QVector3D &v1, const QVector3D &v2, const QColor &color )
{
	glColor4ub( color.red(), color.green(), color.blue(), color.alpha() );
	qglVertex( v0 );
	qglVertex( v1 );
	qglVertex( v2 );
}

//-----------------------------------------------------------------------------
// Initialize 4 quad corner positions on a plane defined by (ivecX, ivecY)
//-----------------------------------------------------------------------------
void InitQuad( const IntVector3D &ivecX, const IntVector3D &ivecY, float left, float top, float right, float bottom, float depth, QVector3D *quad )
{
	QVector3D qX = ivecX.ToQVector3D();
	QVector3D qY = ivecY.ToQVector3D();
	QVector3D qZ = QVector3D::crossProduct( qX, qY );

	quad[0] = qX * left  + qY * top    + qZ * depth;
	quad[1] = qX * left  + qY * bottom + qZ * depth;
	quad[2] = qX * right + qY * bottom + qZ * depth;
	quad[3] = qX * right + qY * top    + qZ * depth;
}

//-----------------------------------------------------------------------------
// Draw a colored quad from 4 vertices
//-----------------------------------------------------------------------------
void DrawQuad( QVector3D *quad, const QColor &color )
{
	glColor4ub( color.red(), color.green(), color.blue(), color.alpha() );
	glBegin( GL_QUADS, 1 );
	for ( int i = 0; i < 4; ++i )
	{
		qglVertex( quad[i] );
	}
	glEnd();
}

//-----------------------------------------------------------------------------
// Draw a colored quad on the specified voxel orientation plane
//-----------------------------------------------------------------------------
void DrawQuad( float left, float top, float right, float bottom, float depth, Orientation_t side, const QColor &color )
{
	IntVector3D ivecX, ivecY;
	GetXYonPlane( side, ivecX, ivecY );

	QVector3D quad[4];
	InitQuad( ivecX, ivecY, left, top, right, bottom, depth, quad );
	DrawQuad( quad, color );
}

//-----------------------------------------------------------------------------
// Draw RGB coordinate axes at vPos
//-----------------------------------------------------------------------------
void DrawAxes( const QVector3D &vPos, const IntVector3D &ivAngles )
{
	IntVector3D ivForward, ivRight, ivUp;
	AngleVectors( ivAngles, &ivForward, &ivRight, &ivUp );
	DrawAxes( vPos, ivRight, ivForward, ivUp );
}

void DrawAxes( const QVector3D &vPos, const IntVector3D &ivRight, const IntVector3D &ivForward, const IntVector3D &ivUp )
{
	glBeginLines( 3, 2 );
	DrawLine( vPos, vPos + ivRight.ToQVector3D(), QColor( 255, 0, 0, 255 ) );
	DrawLine( vPos, vPos + ivForward.ToQVector3D(), QColor( 0, 255, 0, 255 ) );
	DrawLine( vPos, vPos + ivUp.ToQVector3D(), QColor( 0, 0, 255, 255 ) );
	glEnd();
}

//-----------------------------------------------------------------------------
// Draw a solid axis-aligned bounding box
//-----------------------------------------------------------------------------
void DrawAABB( const QVector3D &vMins, const QVector3D &vMaxs, const QColor &color, int iSideFlags )
{
	float xmin = qMin( vMins.x(), vMaxs.x() );
	float ymin = qMin( vMins.y(), vMaxs.y() );
	float zmin = qMin( vMins.z(), vMaxs.z() );
	float xmax = qMax( vMins.x(), vMaxs.x() );
	float ymax = qMax( vMins.y(), vMaxs.y() );
	float zmax = qMax( vMins.z(), vMaxs.z() );

	QVector3D corners[8];
	corners[0] = QVector3D( xmin, ymin, zmin );
	corners[1] = QVector3D( xmin, ymin, zmax );
	corners[2] = QVector3D( xmin, ymax, zmin );
	corners[3] = QVector3D( xmin, ymax, zmax );
	corners[4] = QVector3D( xmax, ymin, zmin );
	corners[5] = QVector3D( xmax, ymin, zmax );
	corners[6] = QVector3D( xmax, ymax, zmin );
	corners[7] = QVector3D( xmax, ymax, zmax );

	DrawBox( corners, color, iSideFlags );
}

//-----------------------------------------------------------------------------
// Draw a wireframe axis-aligned bounding box expanded by offset
//-----------------------------------------------------------------------------
void DrawLineAABB( const QVector3D &vMins, const QVector3D &vMaxs, const QColor &color, float offset, int nLineWidth, int nStippleSize )
{
	float xmin = vMins.x() - offset;
	float ymin = vMins.y() - offset;
	float zmin = vMins.z() - offset;
	float xmax = vMaxs.x() + offset;
	float ymax = vMaxs.y() + offset;
	float zmax = vMaxs.z() + offset;

	// Z min face
	{
		QVector3D v0( xmin, ymin, zmin );
		QVector3D v1( xmax, ymin, zmin );
		QVector3D v2( xmax, ymax, zmin );
		QVector3D v3( xmin, ymax, zmin );
		DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
	}

	// X min face
	{
		QVector3D v0( xmin, ymin, zmin );
		QVector3D v1( xmin, ymax, zmin );
		QVector3D v2( xmin, ymax, zmax );
		QVector3D v3( xmin, ymin, zmax );
		DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
	}

	// Y max face
	{
		QVector3D v0( xmin, ymax, zmin );
		QVector3D v1( xmax, ymax, zmin );
		QVector3D v2( xmax, ymax, zmax );
		QVector3D v3( xmin, ymax, zmax );
		DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
	}

	// Z max face
	{
		QVector3D v0( xmin, ymax, zmax );
		QVector3D v1( xmax, ymax, zmax );
		QVector3D v2( xmax, ymin, zmax );
		QVector3D v3( xmin, ymin, zmax );
		DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
	}

	// X max face
	{
		QVector3D v0( xmax, ymin, zmin );
		QVector3D v1( xmax, ymin, zmax );
		QVector3D v2( xmax, ymax, zmax );
		QVector3D v3( xmax, ymax, zmin );
		DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
	}

	// Y min face
	{
		QVector3D v0( xmin, ymin, zmin );
		QVector3D v1( xmin, ymin, zmax );
		QVector3D v2( xmax, ymin, zmax );
		QVector3D v3( xmax, ymin, zmin );
		DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
	}
}

//-----------------------------------------------------------------------------
// Draw selected faces of an 8-corner box
//-----------------------------------------------------------------------------
void DrawBox( const QVector3D *pCorners, const QColor &color, int iSideFlags )
{
	int indices[6][4] =
	{
		{ 5, 4, 6, 7 }, // ORIENTATION_X_POS
		{ 7, 6, 2, 3 }, // ORIENTATION_Y_POS
		{ 1, 5, 7, 3 }, // ORIENTATION_Z_POS
		{ 3, 2, 0, 1 }, // ORIENTATION_X_NEG
		{ 1, 0, 4, 5 }, // ORIENTATION_Y_NEG
		{ 2, 6, 4, 0 }, // ORIENTATION_Z_NEG
	};

	int nSides = 0;
	for ( int i = 0; i < 6; ++i )
	{
		if ( iSideFlags & ( 1 << i ) )
		{
			++nSides;
		}
	}

	glColor4ub( color.red(), color.green(), color.blue(), color.alpha() );
	glBegin( GL_QUADS, nSides );
	for ( int i = 0; i < 6; ++i )
	{
		if ( iSideFlags & ( 1 << i ) )
		{
			for ( int j = 0; j < 4; ++j )
			{
				qglVertex( pCorners[indices[i][j]] );
			}
		}
	}
	glEnd();
}

//-----------------------------------------------------------------------------
// Apply Euler angle rotations (Yaw about Z, Pitch about Y, Roll about X)
//-----------------------------------------------------------------------------
void glRotateEulerAngles( const IntVector3D &ivAngles )
{
	glRotatef( (float)ivAngles.y(), 0.0f, 0.0f, 1.0f );
	glRotatef( (float)ivAngles.x(), 0.0f, 1.0f, 0.0f );
	glRotatef( (float)ivAngles.z(), 1.0f, 0.0f, 0.0f );
}

void glRotateEulerAngles( const QVector3D &vAngles )
{
	glRotatef( vAngles.y(), 0.0f, 0.0f, 1.0f );
	glRotatef( vAngles.x(), 0.0f, 1.0f, 0.0f );
	glRotatef( vAngles.z(), 1.0f, 0.0f, 0.0f );
}

//-----------------------------------------------------------------------------
// Determine item alpha based on ghost pass and selection state
//-----------------------------------------------------------------------------
int GetRenderAlphaForItem( const CEditorItemBase *pItem )
{
	CQP2EditorViewport *pViewport = GetViewport();
	bool bSelected = ( pItem->GetSelectState() == SELECT_STATE_SOLE_SELECTION );

	int nAlpha;
	if ( pViewport->IsGeometryEnabled( GEOMETRY_GHOST ) )
	{
		nAlpha = bSelected ? 155 : 100;
	}
	else
	{
		nAlpha = bSelected ? 255 : 155;
	}

	return nAlpha;
}

//-----------------------------------------------------------------------------
// Compute quad-space start coordinates for a voxel face
//-----------------------------------------------------------------------------
IntVector3D GetQuadStartPosition( const IntVector3D &ivecX, const IntVector3D &ivecY, const IntVector3D &ivPos, Orientation_t side )
{
	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[side];

	int x = IntVector3D::dotProduct( ivPos, ivecX );
	int y = IntVector3D::dotProduct( ivPos, ivecY );
	int z = IntVector3D::dotProduct( ivPos, ivSurfaceNormal );

	IntVector3D ivPositive( 1, 1, 1 );
	if ( IntVector3D::dotProduct( ivecX, ivPositive ) < 0 )
	{
		--x;
	}
	if ( IntVector3D::dotProduct( ivecY, ivPositive ) < 0 )
	{
		--y;
	}
	if ( IntVector3D::dotProduct( ivSurfaceNormal, ivPositive ) < 0 )
	{
		--z;
	}

	return IntVector3D( x, y, z );
}
