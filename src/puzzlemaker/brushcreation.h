//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VMF brush & trigger solid builders for editor items and goo
//
//==========================================================================//

#ifndef BRUSHCREATION_H
#define BRUSHCREATION_H

#ifdef _WIN32
#pragma once
#endif

#include "exportsolid.h"

class CEditorItemBase;

void CreateGooTrigger( const IntVector3D &ivMins, const IntVector3D &ivMaxs, float flDepth, ExportLimitData_t &exportLimit, QString *pOutput );
void CreateGooSolid( const IntVector3D &ivMins, const IntVector3D &ivMaxs, bool bHasFloor, bool bWaterBrush, ExportLimitData_t &exportLimit, QString *pOutput );
const IntVector3D &GetForwardForEmbeddingHullPlane( const IntVector3D &ivNormal );
void GenerateEmbeddingHull( CEditorItemBase *pItem, ExportLimitData_t &exportLimit, QString *pOutput );
void GenerateEmbeddingHullSolid( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivCenter, const QString &strMaterial, const IntVector3D &ivDimensions, CExportSolid &solid );
void GenerateFlipPanelBrush( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivCenter, const IntVector3D &ivDimensions, CExportSolid &solid );
void GenerateFizzlerSolid( const IntVector3D &ivStart, const IntVector3D &ivEnd, const IntVector3D &ivNormal, const IntVector3D &ivForward, const QString &strMaterial, CExportSolid &solid );
void GenerateBarrierSolid( const IntVector3D &ivStart, const IntVector3D &ivEnd, const IntVector3D &ivNormal, const QVector3D &vOffset, const QString &strMaterial, CExportSolid &solid, PlaneTextureAlignment_t alignment );
void GeneratePedestalSolid( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivDimensions, CExportSolid &solid );
void GenerateLaserFieldSolid( const IntVector3D &ivStart, const IntVector3D &ivEnd, const IntVector3D &ivNormal, const IntVector3D &ivForward, const QString &strMaterial, CExportSolid &solid, bool bCenter );
void GenerateInvisibleTriggerSolid( const IntVector3D &ivStart, const IntVector3D &ivEnd, const IntVector3D &ivNormal, const IntVector3D &ivForward, CExportSolid &solid );

#endif // BRUSHCREATION_H
