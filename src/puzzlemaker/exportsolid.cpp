//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VMF 6-sided convex solid brush export helper
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "exportsolid.h"
#include "datamodel.h"
#include "utils.h"
#include "vbsp_test.h"

//-----------------------------------------------------------------------------
// Purpose: Export solid brush to VMF output string and update budget counters
//-----------------------------------------------------------------------------
void CExportSolid::Export( ExportLimitData_t &exportLimit, QString *pOutput )
{
	if ( pOutput )
	{
		*pOutput += "\tsolid\n\t{\n\t\t\"id\" \"" + QString::number( g_TestChamber.GetNextExportID() ) + "\"\n";
		for ( int i = 0; i < 6; ++i )
		{
			*pOutput += planes[i].Export();
		}
		*pOutput += "\t\teditor\n"
					"\t\t{\n"
					"\t\t\t\"color\" \"255 255 255\"\n"
					"\t\t\t\"visgroupshown\" \"1\"\n"
					"\t\t\t\"visgroupautoshown\" \"1\"\n"
					"\t\t}\n"
					"\t}\n";
	}

	exportLimit.m_nBrushCount++;
	exportLimit.m_nBrushSideCount += GetBrushSideCountFromSolid( this );
}

//-----------------------------------------------------------------------------
// Purpose: Build an axis-aligned rectangular solid from two corner points
//-----------------------------------------------------------------------------
void CExportSolid::GenerateRectangularSolid( const QVector3D &vecStart, const QVector3D &vecEnd )
{
	m_vecMins = GetMins( vecStart, vecEnd );
	m_vecMaxs = GetMaxs( vecStart, vecEnd );

	QVector3D vecDimensions = m_vecMaxs - m_vecMins;
	QVector3D vecSolidCenter = m_vecMins + ( vecDimensions * 0.5f );

	QVector3D vecNormal = g_vSurfaceNormals[ORIENTATION_Z_POS];
	QVector3D vecForward = g_vSurfaceNormals[ORIENTATION_Y_POS];
	QVector3D vecOutwardCenter = vecSolidCenter + ( vecNormal * ( vecDimensions.z() * 0.5f ) );

	GenerateRectangularSolid( vecOutwardCenter, vecNormal, vecForward, vecDimensions, false );
}

//-----------------------------------------------------------------------------
// Purpose: Build an oriented (optionally beveled) rectangular solid from a
//          front face center, outward normal, forward axis, and dimensions
//-----------------------------------------------------------------------------
void CExportSolid::GenerateRectangularSolid( const QVector3D &vecCenterPos, const QVector3D &vecNormal, const QVector3D &vecForward, const QVector3D &vecDimensions, bool bBeveled )
{
	float flOutwardHalfWidth = vecDimensions.x() * 0.5f;
	float flOutwardHalfHeight = vecDimensions.y() * 0.5f;

	QVector3D vecOutwardRight = QVector3D::crossProduct( vecForward, vecNormal );
	QVector3D vecOutwardPts[4];
	ComputePlanePoints( vecForward, vecOutwardRight, vecCenterPos, flOutwardHalfWidth, flOutwardHalfHeight, vecOutwardPts );

	float flInwardHalfWidth = flOutwardHalfWidth;
	float flInwardHalfHeight = flOutwardHalfHeight;
	if ( bBeveled )
	{
		flInwardHalfWidth = ( vecDimensions.x() - ( vecDimensions.z() * 2.0f ) ) * 0.5f;
		flInwardHalfHeight = ( vecDimensions.y() - ( vecDimensions.z() * 2.0f ) ) * 0.5f;
	}

	QVector3D vecInwardNormal( -vecNormal );
	QVector3D vecInwardRight = QVector3D::crossProduct( vecForward, vecInwardNormal );
	QVector3D vecInwardCenter = vecCenterPos + ( vecInwardNormal * vecDimensions.z() );
	QVector3D vecInwardPts[4];
	ComputePlanePoints( vecForward, vecInwardRight, vecInwardCenter, flInwardHalfWidth, flInwardHalfHeight, vecInwardPts );

	InitializePlanes( vecOutwardPts, vecInwardPts );
	m_bBeveled = bBeveled;
}

//-----------------------------------------------------------------------------
// Purpose: Initialize all 6 brush planes from outward and inward quad corners
//-----------------------------------------------------------------------------
void CExportSolid::InitializePlanes( const QVector3D *vecOutwardPts, const QVector3D *vecInwardPts )
{
	planes[0].Initialize( vecOutwardPts[1], vecOutwardPts[2], vecOutwardPts[3], vecOutwardPts[0] );
	planes[1].Initialize( vecInwardPts[1], vecInwardPts[2], vecInwardPts[3], vecInwardPts[0] );
	planes[2].Initialize( vecInwardPts[0], vecInwardPts[3], vecOutwardPts[0], vecOutwardPts[3] );
	planes[3].Initialize( vecOutwardPts[2], vecOutwardPts[1], vecInwardPts[2], vecInwardPts[1] );
	planes[4].Initialize( vecOutwardPts[3], vecOutwardPts[2], vecInwardPts[1], vecInwardPts[0] );
	planes[5].Initialize( vecInwardPts[3], vecInwardPts[2], vecOutwardPts[1], vecOutwardPts[0] );
}

//-----------------------------------------------------------------------------
// Purpose: Compute the 4 corner points of a rectangular face quad
//-----------------------------------------------------------------------------
void CExportSolid::ComputePlanePoints( const QVector3D &vecForward, const QVector3D &vecRight, const QVector3D &vecCenter, float flHalfWidth, float flHalfHeight, QVector3D *vecPts )
{
	vecPts[0] = vecCenter + ( vecRight * flHalfWidth ) + ( vecForward * flHalfHeight );
	vecPts[1] = vecCenter + ( vecRight * flHalfWidth ) - ( vecForward * flHalfHeight );
	vecPts[2] = vecCenter - ( vecRight * flHalfWidth ) - ( vecForward * flHalfHeight );
	vecPts[3] = vecCenter - ( vecRight * flHalfWidth ) + ( vecForward * flHalfHeight );
}
