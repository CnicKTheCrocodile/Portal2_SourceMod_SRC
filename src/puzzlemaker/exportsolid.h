//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VMF 6-sided convex solid brush export helper
//
//==========================================================================//

#ifndef EXPORTSOLID_H
#define EXPORTSOLID_H

#ifdef _WIN32
#pragma once
#endif

#include "exportplane.h"
#include "itemvmfexport.h"

class CExportSolid
{
public:
	void Export( ExportLimitData_t &exportLimit, QString *pOutput );
	void GenerateRectangularSolid( const QVector3D &vCenter, const QVector3D &vForward, const QVector3D &vUp, const QVector3D &vDimensions, bool bBeveled = false );
	void GenerateRectangularSolid( const QVector3D &vMins, const QVector3D &vMaxs );

	CExportPlane	planes[6];
	QVector3D		m_vecMins;
	QVector3D		m_vecMaxs;
	bool			m_bBeveled;

private:
	void ComputePlanePoints( const QVector3D &vCenter, const QVector3D &vAxis1, const QVector3D &vAxis2, float flHalf1, float flHalf2, QVector3D *pOutPoints );
	void InitializePlanes( const QVector3D *pTopPoints, const QVector3D *pBottomPoints );
};

#endif // EXPORTSOLID_H
