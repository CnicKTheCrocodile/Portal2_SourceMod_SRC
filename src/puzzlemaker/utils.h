//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Math, conversion, string, and geometry utility functions
//
//==========================================================================//

#ifndef UTILS_H
#define UTILS_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "editoritemdeclarations.h"
#include "editoruideclarations.h"

class CEditorItemBase;
class CEditorItemConnection;

void VectorMatrix( const IntVector3D &ivForward, const IntVector3D &ivUp, QMatrix4x4 &mat );
void AngleVectors( const IntVector3D &ivAngles, IntVector3D *pForward, IntVector3D *pRight, IntVector3D *pUp );
void VectorAngles( const IntVector3D &ivForward, const IntVector3D &ivUp, IntVector3D &ivAngles );
void QVectorAngles( const QVector3D &vForward, const QVector3D &vUp, QVector3D &vAngles );

QVector3D QStringToQVector3D( const QString &str );
IntVector3D QStringToIntVector3D( const QString &str );

Orientation_t NormalSurface( const IntVector3D &ivNormal );
bool IsPositiveNormal( const IntVector3D &ivNormal );
bool IsPositiveNormal( const QVector3D &vNormal );
IntVector3D GetPositiveNormal( const IntVector3D &ivNormal );
IntVector3D SurfacePosToVoxelPos( const QVector3D &vPos, Orientation_t side );

IntVector3D GetMins( const IntVector3D &a, const IntVector3D &b );
IntVector3D GetMaxs( const IntVector3D &a, const IntVector3D &b );
QVector3D GetMins( const QVector3D &a, const QVector3D &b );
QVector3D GetMaxs( const QVector3D &a, const QVector3D &b );

CEditorItemConnection *GetConnectionTypeItems( const CEditorItemBase *pItem, CEditorItemBase **ppSender, CEditorItemBase **ppReceiver, ConnectionType_t type );
bool UTIL_CanConnectItems( CEditorItemBase *pItemA, CEditorItemBase *pItemB, bool bIgnoreCapacity = false );
void UTIL_GetSenderReceiver( CEditorItemBase *pItemA, CEditorItemBase *pItemB, CEditorItemBase **ppSender, CEditorItemBase **ppReceiver );

QVector3D AddCenterVoxelOffset( const QVector3D &vPos );
QVector3D GetVoxelCenter( const IntVector3D &ivVoxelPos );
QVector3D GetCenterOnPlane( const IntVector3D &ivVoxelPos, Orientation_t side );
QVector3D GetCenterOnPlane( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal );
void GetXYonPlane( Orientation_t side, IntVector3D &ivX, IntVector3D &ivY );

float CalcFovXFromFovY( float flFovY, float flAspect );

QString GetAngledPanelTypeString( AngledPanelType_t type );
AngledPanelType_t GetAngledPanelTypeFromString( const QString &str );
QString GetCubeTypeString( CubeType_t type );
CubeType_t GetCubeTypeFromString( const QString &str );
QString GetCubeItemTypeFromCubeType( const QString &strCubeType );
QString GetHazardTypeString( BarrierHazardType_t type );
BarrierHazardType_t GetHazardTypeFromString( const QString &str );
QString GetButtonTypeString( ButtonType_t type );
ButtonType_t GetButtonTypeFromString( QString str );
QString GetButtonItemTypeFromButtonType( ButtonType_t type );
QString GetPaintFlowTypeString( PaintFlowType_t type );
PaintFlowType_t GetPaintFlowTypeFromString( const QString &str );
QString GetPaintTypeString( PaintType_t type );
PaintType_t GetPaintTypeFromString( const QString &str );

bool IsSurfaceOppositeToItem( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal, CEditorItemBase *pItem );

HandleType_t GetHandleTypeFromString( const QString &strHandle );
QString GetHandleStringFromType( HandleType_t type );
QString GetGridTypeString( MaterialGridType_t grid );
MaterialGridType_t GetGridTypeFromString( const QString &strGrid );
int GetInvalidSurfacesFromString( const QString &strInvalidSurfaces );
QString GetInvalidSurfacesString( int fInvalidSurfaces );
DesiredOrientation_t GetDesiredFacingFromString( const QString strDesiredFacing );
QString GetDesiredFacingStringFromType( DesiredOrientation_t facing );
QString GetOrientationString( Orientation_t orientation );
Orientation_t GetOrientationFromString( const QString &str );

QString QVector3DToString( const QVector3D &vVector );
QString IntVector3DToString( const IntVector3D &ivVector );

int GetVoxelCollisionFlagFromString( const QString &strType );
bool GetPosInAdjacentLine( const IntVector3D &ivStartPos, const IntVector3D &ivDir, const IntVector3D &ivAxis, IntVector3D &ivPos );
bool IsPointWithinBounds( const IntVector3D &ivPoint, const IntVector3D &ivMins, const IntVector3D &ivMaxs );
void PrintTab( int nTabs, const QString &strText );
bool AnyButtonDown( const UI_MouseState_t &mouseState );
void WriteRawStringToDataStream( QDataStream &stream, const QString &str );
const QString &GetSpecialHammerCharacter( void );
QString CreateConnectionString( const QString &strEventName, const QString &strInstanceName, const QString &strFuncName );
void UTIL_GetSolidVoxelsBehindSurfaceBounds( const QVector3D &vMins, const QVector3D &vMaxs, Orientation_t side, QVector< IntVector3D > &voxels );
float GetPulsingAlpha( void );
bool IsPointInQuad( int x, int y, int width, int height, int nPointX, int nPointY );
float AngleBetween( const QVector3D &a, const QVector3D &b );
void ClampIntVector3D( const IntVector3D &ivMins, IntVector3D &ivValue, const IntVector3D &ivMaxs );
Orientation_t GetOppositeSide( Orientation_t side );

#endif // UTILS_H
