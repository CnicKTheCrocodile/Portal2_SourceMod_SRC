//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Math, conversion, string, and geometry utility functions
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "utils.h"
#include "datamodel.h"
#include "editoritembase.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"

//-----------------------------------------------------------------------------
// Purpose: Build an orientation matrix from integer forward and up vectors
//-----------------------------------------------------------------------------
void VectorMatrix( const IntVector3D &ivForward, const IntVector3D &ivUp, QMatrix4x4 &matrix )
{
	IntVector3D ivRight = IntVector3D::crossProduct( ivUp, ivForward );

	matrix.setColumn( 0, ivForward.ToQVector3D() );
	matrix.setColumn( 1, ivRight.ToQVector3D() );
	matrix.setColumn( 2, ivUp.ToQVector3D() );
}

//-----------------------------------------------------------------------------
// Purpose: Convert integer Euler angles (pitch, yaw, roll) to basis vectors
//-----------------------------------------------------------------------------
void AngleVectors( const IntVector3D &ivAngles, IntVector3D *ivForward, IntVector3D *ivRight, IntVector3D *ivUp )
{
	float sr = sinf( DEG2RAD( (float)ivAngles.z() ) );
	float sp = sinf( DEG2RAD( (float)ivAngles.x() ) );
	float sy = sinf( DEG2RAD( (float)ivAngles.y() ) );

	float cr = cosf( DEG2RAD( (float)ivAngles.z() ) );
	float cp = cosf( DEG2RAD( (float)ivAngles.x() ) );
	float cy = cosf( DEG2RAD( (float)ivAngles.y() ) );

	if ( ivForward )
	{
		ivForward->setX( cp * cy );
		ivForward->setY( cp * sy );
		ivForward->setZ( -sp );
	}

	if ( ivRight )
	{
		ivRight->setX( ( -1.0f * sr * sp * cy ) + ( -1.0f * cr * -sy ) );
		ivRight->setY( ( -1.0f * sr * sp * sy ) + ( -1.0f * cr * cy ) );
		ivRight->setZ( -1.0f * sr * cp );
	}

	if ( ivUp )
	{
		ivUp->setX( ( cr * sp * cy ) + ( -sr * -sy ) );
		ivUp->setY( ( cr * sp * sy ) + ( -sr * cy ) );
		ivUp->setZ( cr * cp );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Convert integer forward and reference up vectors to integer Euler angles
//-----------------------------------------------------------------------------
void VectorAngles( const IntVector3D &ivInForward, const IntVector3D &ivInPseudoup, IntVector3D &ivAngles )
{
	IntVector3D ivLeft;
	IntVector3D ivForward( ivInForward.x(), ivInForward.y(), ivInForward.z() );
	IntVector3D ivPseudoup( ivInPseudoup.x(), ivInPseudoup.y(), ivInPseudoup.z() );

	ivLeft = IntVector3D::crossProduct( ivPseudoup, ivForward );

	float xyDist = sqrtf( (float)ivForward.x() * (float)ivForward.x() + (float)ivForward.y() * (float)ivForward.y() );

	ivAngles = IntVector3D( 0, 0, 0 );

	if ( xyDist > 0.001f )
	{
		ivAngles.setY( RAD2DEG( (float)atan2( (double)ivForward.y(), (double)ivForward.x() ) ) );
		ivAngles.setX( RAD2DEG( (float)atan2( (double)-ivForward.z(), (double)xyDist ) ) );

		float up_z = ( (float)ivLeft.y() * (float)ivForward.x() ) - ( (float)ivLeft.x() * (float)ivForward.y() );
		ivAngles.setZ( RAD2DEG( (float)atan2( (double)ivLeft.z(), (double)up_z ) ) );
	}
	else
	{
		ivAngles.setY( RAD2DEG( (float)atan2( (double)-ivLeft.x(), (double)ivLeft.y() ) ) );
		ivAngles.setX( RAD2DEG( (float)atan2( (double)-ivForward.z(), (double)xyDist ) ) );
		ivAngles.setZ( 0 );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Convert float forward and reference up vectors to float Euler angles
//-----------------------------------------------------------------------------
void QVectorAngles( const QVector3D &vInForward, const QVector3D &vInPseudoup, QVector3D &vAngles )
{
	QVector3D vForward( vInForward );
	QVector3D vPseudoup( vInPseudoup );
	QVector3D vLeft = QVector3D::crossProduct( vPseudoup, vForward );
	vLeft.normalize();

	float xyDist = sqrtf( vForward.x() * vForward.x() + vForward.y() * vForward.y() );

	vAngles = QVector3D( 0.0f, 0.0f, 0.0f );

	if ( xyDist > 0.001f )
	{
		vAngles.setY( RAD2DEG( (float)atan2( (double)vForward.y(), (double)vForward.x() ) ) );
		vAngles.setX( RAD2DEG( (float)atan2( (double)-vForward.z(), (double)xyDist ) ) );

		float up_z = ( vLeft.y() * vForward.x() ) - ( vLeft.x() * vForward.y() );
		vAngles.setZ( RAD2DEG( (float)atan2( (double)vLeft.z(), (double)up_z ) ) );
	}
	else
	{
		vAngles.setY( RAD2DEG( (float)atan2( (double)-vLeft.x(), (double)vLeft.y() ) ) );
		vAngles.setX( RAD2DEG( (float)atan2( (double)-vForward.z(), (double)xyDist ) ) );
		vAngles.setZ( 0.0f );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parse a space-separated string into a QVector3D
//-----------------------------------------------------------------------------
QVector3D QStringToQVector3D( const QString &string )
{
	QStringList elems = string.split( " " );
	float vec[3] = { 0.0f, 0.0f, 0.0f };

	for ( int i = 0; i < elems.size() && i < 3; ++i )
	{
		vec[i] = elems[i].toFloat();
	}

	return QVector3D( vec[0], vec[1], vec[2] );
}

//-----------------------------------------------------------------------------
// Purpose: Parse a space-separated string into an IntVector3D
//-----------------------------------------------------------------------------
IntVector3D QStringToIntVector3D( const QString &string )
{
	return IntVector3D::FromQVector3D( QStringToQVector3D( string ) );
}

//-----------------------------------------------------------------------------
// Purpose: Convert a cardinal surface normal to an Orientation_t enum
//-----------------------------------------------------------------------------
Orientation_t NormalSurface( const IntVector3D &ivNormal )
{
	Orientation_t orientation = INVALID_ORIENTATION;

	if ( ivNormal.x() == 1 )
	{
		orientation = ORIENTATION_X_POS;
	}
	else if ( ivNormal.x() == -1 )
	{
		orientation = ORIENTATION_X_NEG;
	}
	else if ( ivNormal.y() == 1 )
	{
		orientation = ORIENTATION_Y_POS;
	}
	else if ( ivNormal.y() == -1 )
	{
		orientation = ORIENTATION_Y_NEG;
	}
	else if ( ivNormal.z() == 1 )
	{
		orientation = ORIENTATION_Z_POS;
	}
	else if ( ivNormal.z() == -1 )
	{
		orientation = ORIENTATION_Z_NEG;
	}

	return orientation;
}

//-----------------------------------------------------------------------------
// Purpose: Return true if a cardinal normal points along a positive axis
//-----------------------------------------------------------------------------
bool IsPositiveNormal( const IntVector3D &ivSurfaceNormal )
{
	return ( IntVector3D::dotProduct( ivSurfaceNormal, IntVector3D( 1, 1, 1 ) ) > 0 );
}

bool IsPositiveNormal( const QVector3D &vSurfaceNormal )
{
	return ( QVector3D::dotProduct( vSurfaceNormal, QVector3D( 1.0f, 1.0f, 1.0f ) ) > 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Return the positive-axis-aligned normal equivalent to ivNormal
//-----------------------------------------------------------------------------
IntVector3D GetPositiveNormal( const IntVector3D &ivNormal )
{
	if ( !IsPositiveNormal( ivNormal ) )
	{
		return -ivNormal;
	}

	return ivNormal;
}

//-----------------------------------------------------------------------------
// Purpose: Map a point on a voxel face to its containing void voxel position
//-----------------------------------------------------------------------------
IntVector3D SurfacePosToVoxelPos( const QVector3D &vPos, Orientation_t surfaceSide )
{
	IntVector3D ivVoxelPos = IntVector3D::ApproximateQVector3D_Truncate( vPos );
	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[surfaceSide];
	if ( !IsPositiveNormal( ivSurfaceNormal ) )
	{
		ivVoxelPos += ivSurfaceNormal;
	}

	return ivVoxelPos;
}

//-----------------------------------------------------------------------------
// Purpose: Component-wise mins and maxs helpers
//-----------------------------------------------------------------------------
IntVector3D GetMins( const IntVector3D &iv1, const IntVector3D &iv2 )
{
	return IntVector3D( qMin( iv1.x(), iv2.x() ), qMin( iv1.y(), iv2.y() ), qMin( iv1.z(), iv2.z() ) );
}

IntVector3D GetMaxs( const IntVector3D &iv1, const IntVector3D &iv2 )
{
	return IntVector3D( qMax( iv1.x(), iv2.x() ), qMax( iv1.y(), iv2.y() ), qMax( iv1.z(), iv2.z() ) );
}

QVector3D GetMins( const QVector3D &v1, const QVector3D &v2 )
{
	return QVector3D( qMin( v1.x(), v2.x() ), qMin( v1.y(), v2.y() ), qMin( v1.z(), v2.z() ) );
}

QVector3D GetMaxs( const QVector3D &v1, const QVector3D &v2 )
{
	return QVector3D( qMax( v1.x(), v2.x() ), qMax( v1.y(), v2.y() ), qMax( v1.z(), v2.z() ) );
}

//-----------------------------------------------------------------------------
// Purpose: Find an input or output connection of a given type on an item
//-----------------------------------------------------------------------------
CEditorItemConnection *GetConnectionTypeItems( const CEditorItemBase *pItem, CEditorItemBase **ppSender, CEditorItemBase **ppReceiver, ConnectionType_t type )
{
	bool bFound = false;
	CEditorItemConnection *pConnection = NULL;

	const QVector< CEditorItemConnection * > &inputs = pItem->GetInputs();
	for ( int i = 0; i < inputs.size() && !bFound; ++i )
	{
		if ( inputs[i]->GetType() == type )
		{
			pConnection = inputs[i];
			bFound = true;
		}
	}

	if ( !bFound )
	{
		const QVector< CEditorItemConnection * > &outputs = pItem->GetOutputs();
		for ( int i = 0; i < outputs.size() && !bFound; ++i )
		{
			if ( outputs[i]->GetType() == type )
			{
				pConnection = outputs[i];
				bFound = true;
			}
		}
	}

	if ( ppSender )
	{
		*ppSender = pConnection ? pConnection->GetSender() : NULL;
	}

	if ( ppReceiver )
	{
		*ppReceiver = pConnection ? pConnection->GetReceiver() : NULL;
	}

	return pConnection;
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether two items can be connected together
//-----------------------------------------------------------------------------
bool UTIL_CanConnectItems( CEditorItemBase *pItem1, CEditorItemBase *pItem2, bool bIgnoreCapacity )
{
	if ( ( pItem1->CanGiveOutputs( bIgnoreCapacity ) && pItem2->CanTakeInputs( bIgnoreCapacity ) ) ||
		 ( pItem2->CanGiveOutputs( bIgnoreCapacity ) && pItem1->CanTakeInputs( bIgnoreCapacity ) ) )
	{
		CEditorItemBase *pSender = NULL;
		CEditorItemBase *pReceiver = NULL;
		UTIL_GetSenderReceiver( pItem1, pItem2, &pSender, &pReceiver );

		if ( !g_ItemManager.ConnectionExists( pSender, pReceiver ) )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Resolve which item is the sender and which is the receiver
//-----------------------------------------------------------------------------
void UTIL_GetSenderReceiver( CEditorItemBase *pItem1, CEditorItemBase *pItem2, CEditorItemBase **ppSender, CEditorItemBase **ppReceiver )
{
	if ( pItem1->CanGiveOutputs() && pItem2->CanTakeInputs() )
	{
		*ppSender = pItem1;
		*ppReceiver = pItem2;
	}
	else if ( pItem2->CanGiveOutputs() && pItem1->CanTakeInputs() )
	{
		*ppSender = pItem2;
		*ppReceiver = pItem1;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Voxel center and plane center helpers
//-----------------------------------------------------------------------------
QVector3D AddCenterVoxelOffset( const QVector3D &vPos )
{
	return vPos + QVector3D( 0.5f, 0.5f, 0.5f );
}

QVector3D GetVoxelCenter( const IntVector3D &ivVoxelPos )
{
	return AddCenterVoxelOffset( ivVoxelPos.ToQVector3D() );
}

QVector3D GetCenterOnPlane( const IntVector3D &ivVoxelPos, const IntVector3D &ivSurfaceNormal )
{
	return GetVoxelCenter( ivVoxelPos ) - ( ivSurfaceNormal.ToQVector3D() * 0.5f );
}

QVector3D GetCenterOnPlane( const IntVector3D &ivVoxelPos, Orientation_t side )
{
	return GetCenterOnPlane( ivVoxelPos, g_ivSurfaceNormals[side] );
}

//-----------------------------------------------------------------------------
// Purpose: Get the local tangent X and Y axes lying on a voxel face plane
//-----------------------------------------------------------------------------
void GetXYonPlane( Orientation_t side, IntVector3D &ivX, IntVector3D &ivY )
{
	IntVector3D ivAxis[3] =
	{
		IntVector3D( 1, 0, 0 ),
		IntVector3D( 0, 1, 0 ),
		IntVector3D( 0, 0, 1 ),
	};

	switch ( side )
	{
	case ORIENTATION_X_POS:
		ivX = ivAxis[1];
		ivY = ivAxis[2];
		break;

	case ORIENTATION_Y_POS:
		ivX = -ivAxis[0];
		ivY = ivAxis[2];
		break;

	case ORIENTATION_Z_POS:
		ivX = ivAxis[0];
		ivY = ivAxis[1];
		break;

	case ORIENTATION_X_NEG:
		ivX = -ivAxis[1];
		ivY = ivAxis[2];
		break;

	case ORIENTATION_Y_NEG:
		ivX = ivAxis[0];
		ivY = ivAxis[2];
		break;

	case ORIENTATION_Z_NEG:
		ivX = ivAxis[0];
		ivY = -ivAxis[1];
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute horizontal FOV in degrees from vertical FOV and aspect ratio
//-----------------------------------------------------------------------------
float CalcFovXFromFovY( float flFovY, float flAspectRatio )
{
	return RAD2DEG( (float)atan2( tan( DEG2RAD( flFovY ) * 0.5 ) * flAspectRatio, 1.0 ) ) * 2.0f;
}

//-----------------------------------------------------------------------------
// Purpose: Angled panel type <-> string conversions
//-----------------------------------------------------------------------------
QString GetAngledPanelTypeString( AngledPanelType_t angledPanelType )
{
	switch ( angledPanelType )
	{
	case ANGLED_PANEL_60:	return QString( "60" );
	case ANGLED_PANEL_45:	return QString( "45" );
	case ANGLED_PANEL_30:	return QString( "30" );
	case ANGLED_PANEL_90:
	default:				return QString( "90" );
	}
}

AngledPanelType_t GetAngledPanelTypeFromString( const QString &strAngledPanelType )
{
	if ( strAngledPanelType == "90" )	return ANGLED_PANEL_90;
	if ( strAngledPanelType == "60" )	return ANGLED_PANEL_60;
	if ( strAngledPanelType == "45" )	return ANGLED_PANEL_45;
	if ( strAngledPanelType == "30" )	return ANGLED_PANEL_30;

	return ANGLED_PANEL_90;
}

//-----------------------------------------------------------------------------
// Purpose: Cube type <-> string conversions
//-----------------------------------------------------------------------------
QString GetCubeTypeString( CubeType_t cubeType )
{
	switch ( cubeType )
	{
	case CUBE_COMPANION:	return QString( "Companion" );
	case CUBE_REFLECTOR:	return QString( "Reflector" );
	case CUBE_SPHERE:		return QString( "Sphere" );
	case CUBE_STANDARD:
	default:				return QString( "Standard" );
	}
}

CubeType_t GetCubeTypeFromString( const QString &strCubeType )
{
	if ( strCubeType == "Standard" )	return CUBE_STANDARD;
	if ( strCubeType == "Companion" )	return CUBE_COMPANION;
	if ( strCubeType == "Sphere" )		return CUBE_SPHERE;
	if ( strCubeType == "Reflector" )	return CUBE_REFLECTOR;

	return CUBE_STANDARD;
}

QString GetCubeItemTypeFromCubeType( const QString &strCubeType )
{
	if ( strCubeType == "0" )	return QString( "ITEM_CUBE_WEIGHTED" );
	if ( strCubeType == "1" )	return QString( "ITEM_CUBE_COMPANION" );
	if ( strCubeType == "2" )	return QString( "ITEM_CUBE_REFLECTOR" );
	if ( strCubeType == "3" )	return QString( "ITEM_CUBE_SPHERE" );

	return QString( "ITEM_CUBE_STANDARD" );
}

//-----------------------------------------------------------------------------
// Purpose: Barrier hazard type <-> string conversions
//-----------------------------------------------------------------------------
QString GetHazardTypeString( BarrierHazardType_t hazardType )
{
	if ( hazardType == HAZARD_LASER_FIELD )
	{
		return QString( "Laser Field" );
	}

	return QString( "Fizzler" );
}

BarrierHazardType_t GetHazardTypeFromString( const QString &strHazardType )
{
	if ( strHazardType == "Fizzler" )		return HAZARD_FIZZLER;
	if ( strHazardType == "Laser Field" )	return HAZARD_LASER_FIELD;

	return HAZARD_FIZZLER;
}

//-----------------------------------------------------------------------------
// Purpose: Floor button type <-> string conversions
//-----------------------------------------------------------------------------
QString GetButtonTypeString( ButtonType_t buttonType )
{
	switch ( buttonType )
	{
	case BUTTON_CUBE:		return QString( "Cube" );
	case BUTTON_SPHERE:		return QString( "Sphere" );
	case BUTTON_WEIGHTED:
	default:				return QString( "Weighted" );
	}
}

ButtonType_t GetButtonTypeFromString( QString strButtonType )
{
	if ( strButtonType == "Weighted" )	return BUTTON_WEIGHTED;
	if ( strButtonType == "Cube" )		return BUTTON_CUBE;
	if ( strButtonType == "Sphere" )	return BUTTON_SPHERE;

	return BUTTON_WEIGHTED;
}

QString GetButtonItemTypeFromButtonType( ButtonType_t buttonType )
{
	switch ( buttonType )
	{
	case BUTTON_CUBE:		return QString( "ITEM_BUTTON_CUBE" );
	case BUTTON_SPHERE:		return QString( "ITEM_BUTTON_SPHERE" );
	case BUTTON_WEIGHTED:
	default:				return QString( "ITEM_BUTTON_WEIGHTED" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Paint flow & paint type <-> string conversions
//-----------------------------------------------------------------------------
QString GetPaintFlowTypeString( PaintFlowType_t flowType )
{
	switch ( flowType )
	{
	case PAINT_FLOW_LIGHT:	return QString( "Light" );
	case PAINT_FLOW_MEDIUM:	return QString( "Medium" );
	case PAINT_FLOW_HEAVY:	return QString( "Heavy" );
	case PAINT_FLOW_DRIP:	return QString( "Drip" );
	case PAINT_FLOW_BOMB:	return QString( "Bomb" );
	default:				return QString();
	}
}

PaintFlowType_t GetPaintFlowTypeFromString( const QString &strFlowType )
{
	if ( strFlowType == "Light" )	return PAINT_FLOW_LIGHT;
	if ( strFlowType == "Medium" )	return PAINT_FLOW_MEDIUM;
	if ( strFlowType == "Heavy" )	return PAINT_FLOW_HEAVY;
	if ( strFlowType == "Drip" )	return PAINT_FLOW_DRIP;
	if ( strFlowType == "Bomb" )	return PAINT_FLOW_BOMB;

	return PAINT_FLOW_MEDIUM;
}

QString GetPaintTypeString( PaintType_t paintType )
{
	switch ( paintType )
	{
	case PAINT_BOUNCE:	return QString( "Bounce" );
	case PAINT_SPEED:	return QString( "Speed" );
	case PAINT_PORTAL:	return QString( "Conversion" );
	case PAINT_WATER:	return QString( "Water" );
	default:			return QString();
	}
}

PaintType_t GetPaintTypeFromString( const QString &strPaintType )
{
	if ( strPaintType == "Bounce" )		return PAINT_BOUNCE;
	if ( strPaintType == "Speed" )		return PAINT_SPEED;
	if ( strPaintType == "Conversion" )	return PAINT_PORTAL;
	if ( strPaintType == "Water" )		return PAINT_WATER;

	return PAINT_WATER;
}

//-----------------------------------------------------------------------------
// Purpose: Check if a surface is directly opposite and aligned with an item
//-----------------------------------------------------------------------------
bool IsSurfaceOppositeToItem( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal, CEditorItemBase *pItem )
{
	if ( !pItem )
	{
		return false;
	}

	if ( ivNormal != -pItem->GetUp() )
	{
		return false;
	}

	const IntVector3D &ivItemPos = pItem->GetVoxelPos();
	const IntVector3D &ivItemUp = pItem->GetUp();

	int nDist = IntVector3D::dotProduct( ivVoxelPos - ivItemPos, ivItemUp );
	if ( nDist < 0 )
	{
		return false;
	}

	IntVector3D ivTestPosOnDropperPlane = ivVoxelPos - ( ivItemUp * nDist );
	return ( ivTestPosOnDropperPlane == ivItemPos );
}

//-----------------------------------------------------------------------------
// Purpose: Handle type <-> string conversions
//-----------------------------------------------------------------------------
HandleType_t GetHandleTypeFromString( const QString &strHandle )
{
	if ( strHandle == "HANDLE_4_DIRECTIONS" )	return HANDLE_4_DIRECTIONS;
	if ( strHandle == "HANDLE_36_DIRECTIONS" )	return HANDLE_36_DIRECTIONS;
	if ( strHandle == "HANDLE_8_POSITIONS" )	return HANDLE_8_POSITIONS;
	if ( strHandle == "HANDLE_6_POSITIONS" )	return HANDLE_6_POSITIONS;
	if ( strHandle == "HANDLE_5_POSITIONS" )	return HANDLE_5_POSITIONS;
	if ( strHandle == "HANDLE_CATAPULT" )		return HANDLE_CATAPULT;
	if ( strHandle == "HANDLE_NONE" )			return HANDLE_NONE;

	return HANDLE_NONE;
}

QString GetHandleStringFromType( HandleType_t type )
{
	switch ( type )
	{
	case HANDLE_4_DIRECTIONS:	return QString( "HANDLE_4_DIRECTIONS" );
	case HANDLE_36_DIRECTIONS:	return QString( "HANDLE_36_DIRECTIONS" );
	case HANDLE_6_POSITIONS:	return QString( "HANDLE_6_POSITIONS" );
	case HANDLE_5_POSITIONS:	return QString( "HANDLE_5_POSITIONS" );
	case HANDLE_CATAPULT:		return QString( "HANDLE_CATAPULT" );
	default:					return QString( "HANDLE_NONE" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Material grid type <-> string conversions
//-----------------------------------------------------------------------------
QString GetGridTypeString( MaterialGridType_t grid )
{
	switch ( grid )
	{
	case GRID_1x1:				return QString( "1x1" );
	case GRID_2x1:				return QString( "2x1" );
	case GRID_2x2:				return QString( "2x2" );
	case GRID_4x4:				return QString( "4x4" );
	case GRID_4x4_CHECKERED:	return QString( "4x4_Checkered" );
	default:					return QString( "Grid_Default" );
	}
}

MaterialGridType_t GetGridTypeFromString( const QString &strGrid )
{
	if ( strGrid == "1x1" )				return GRID_1x1;
	if ( strGrid == "2x1" )				return GRID_2x1;
	if ( strGrid == "2x2" )				return GRID_2x2;
	if ( strGrid == "4x4" )				return GRID_4x4;
	if ( strGrid == "4x4_Checkered" )	return GRID_4x4_CHECKERED;

	return GRID_DEFAULT;
}

//-----------------------------------------------------------------------------
// Purpose: Invalid surface bitflags <-> string conversions
//-----------------------------------------------------------------------------
int GetInvalidSurfacesFromString( const QString &strInvalidSurfaces )
{
	if ( strInvalidSurfaces == "CEILING" )	return INVALID_SURFACE_CEILING;
	if ( strInvalidSurfaces == "WALL" )		return INVALID_SURFACE_WALL;
	if ( strInvalidSurfaces == "FLOOR" )	return INVALID_SURFACE_FLOOR;

	return 0;
}

QString GetInvalidSurfacesString( int fInvalidSurfaces )
{
	QString strOut;

	if ( ( fInvalidSurfaces & INVALID_SURFACE_CEILING ) != 0 )
	{
		strOut += "CEILING";
	}

	if ( ( fInvalidSurfaces & INVALID_SURFACE_WALL ) != 0 )
	{
		if ( !strOut.isEmpty() )
		{
			strOut += " ";
		}
		strOut += "WALL";
	}

	if ( ( fInvalidSurfaces & INVALID_SURFACE_FLOOR ) != 0 )
	{
		if ( !strOut.isEmpty() )
		{
			strOut += " ";
		}
		strOut += "FLOOR";
	}

	return strOut;
}

//-----------------------------------------------------------------------------
// Purpose: Desired facing <-> string conversions
//-----------------------------------------------------------------------------
DesiredOrientation_t GetDesiredFacingFromString( const QString strDesiredFacing )
{
	if ( strDesiredFacing == "DESIRES_UP" )			return DESIRES_UP;
	if ( strDesiredFacing == "DESIRES_DOWN" )		return DESIRES_DOWN;
	if ( strDesiredFacing == "DESIRES_HORIZONTAL" )	return DESIRES_HORIZONTAL;
	if ( strDesiredFacing == "DESIRES_ANYTHING" )	return DESIRES_ANYTHING;

	return DESIRES_ANYTHING;
}

QString GetDesiredFacingStringFromType( DesiredOrientation_t facing )
{
	switch ( facing )
	{
	case DESIRES_UP:			return QString( "DESIRES_UP" );
	case DESIRES_DOWN:			return QString( "DESIRES_DOWN" );
	case DESIRES_HORIZONTAL:	return QString( "DESIRES_HORIZONTAL" );
	case DESIRES_ANYTHING:
	default:					return QString( "DESIRES_ANYTHING" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Orientation_t <-> string conversions
//-----------------------------------------------------------------------------
QString GetOrientationString( Orientation_t orientation )
{
	switch ( orientation )
	{
	case ORIENTATION_X_POS:	return QString( "ORIENTATION_X_POS" );
	case ORIENTATION_Y_POS:	return QString( "ORIENTATION_Y_POS" );
	case ORIENTATION_Z_POS:	return QString( "ORIENTATION_Z_POS" );
	case ORIENTATION_X_NEG:	return QString( "ORIENTATION_X_NEG" );
	case ORIENTATION_Y_NEG:	return QString( "ORIENTATION_Y_NEG" );
	case ORIENTATION_Z_NEG:	return QString( "ORIENTATION_Z_NEG" );
	default:				return QString( "UNKNOWN_ORIENTATION!" );
	}
}

Orientation_t GetOrientationFromString( const QString &string )
{
	if ( string == "ORIENTATION_X_POS" )	return ORIENTATION_X_POS;
	if ( string == "ORIENTATION_Y_POS" )	return ORIENTATION_Y_POS;
	if ( string == "ORIENTATION_Z_POS" )	return ORIENTATION_Z_POS;
	if ( string == "ORIENTATION_X_NEG" )	return ORIENTATION_X_NEG;
	if ( string == "ORIENTATION_Y_NEG" )	return ORIENTATION_Y_NEG;
	if ( string == "ORIENTATION_Z_NEG" )	return ORIENTATION_Z_NEG;

	return INVALID_ORIENTATION;
}

//-----------------------------------------------------------------------------
// Purpose: Format vectors for debug display
//-----------------------------------------------------------------------------
QString QVector3DToString( const QVector3D &vVector )
{
	return QString( "QVector3D( " ) + QString::number( vVector.x() ) + ", " + QString::number( vVector.y() ) + ", " + QString::number( vVector.z() ) + " )";
}

QString IntVector3DToString( const IntVector3D &ivVector )
{
	return QString( "IntVector3D( " ) + QString::number( ivVector.x() ) + ", " + QString::number( ivVector.y() ) + ", " + QString::number( ivVector.z() ) + " )";
}

//-----------------------------------------------------------------------------
// Purpose: Convert a voxel collision flag string to its bitmask value
//-----------------------------------------------------------------------------
int GetVoxelCollisionFlagFromString( const QString &strType )
{
	if ( strType == "COLLIDE_EVERYTHING" )	return COLLIDE_EVERYTHING;
	if ( strType == "COLLIDE_NOTHING" )		return COLLIDE_NOTHING;
	if ( strType == "COLLIDE_SOLID" )		return COLLIDE_SOLID;
	if ( strType == "COLLIDE_PHYSICS" )		return COLLIDE_PHYSICS;
	if ( strType == "COLLIDE_ANTLINES" )	return COLLIDE_ANTLINES;
	if ( strType == "COLLIDE_FIZZLER" )		return COLLIDE_FIZZLER;
	if ( strType == "COLLIDE_BRIDGE" )		return COLLIDE_BRIDGE;
	if ( strType == "COLLIDE_GLASS" )		return COLLIDE_GLASS;
	if ( strType == "COLLIDE_GRATING" )		return COLLIDE_GRATING;

	return COLLIDE_NOTHING;
}

//-----------------------------------------------------------------------------
// Purpose: Search along +/-ivAxis for the nearest open voxel in direction ivDir
//-----------------------------------------------------------------------------
bool GetPosInAdjacentLine( const IntVector3D &ivStartPos, const IntVector3D &ivDir, const IntVector3D &ivAxis, IntVector3D &ivPos )
{
	bool bNoEntry = true;
	IntVector3D ivEntryPoint( ivStartPos );
	IntVector3D ivUpOffset( 0, 0, 0 );
	IntVector3D ivDownOffset( 0, 0, 0 );

	while ( ( !g_TestChamber.IsSolid( ivStartPos + ivUpOffset ) || !g_TestChamber.IsSolid( ivStartPos + ivDownOffset ) ) && bNoEntry )
	{
		if ( g_TestChamber.IsSolid( ivStartPos + ivUpOffset + ivDir ) )
		{
			ivUpOffset += ivAxis;
		}
		else
		{
			ivEntryPoint = ivStartPos + ivUpOffset + ivDir;
			bNoEntry = false;
		}

		if ( g_TestChamber.IsSolid( ivStartPos + ivDownOffset + ivDir ) )
		{
			ivDownOffset -= ivAxis;
		}
		else
		{
			ivEntryPoint = ivStartPos + ivDownOffset + ivDir;
			bNoEntry = false;
		}
	}

	ivPos = ivEntryPoint;
	return !bNoEntry;
}

//-----------------------------------------------------------------------------
// Purpose: Check if an integer point lies within [ivMins, ivMaxs] inclusive
//-----------------------------------------------------------------------------
bool IsPointWithinBounds( const IntVector3D &ivPos, const IntVector3D &ivMins, const IntVector3D &ivMaxs )
{
	return ( ivPos.x() >= ivMins.x() && ivPos.x() <= ivMaxs.x() &&
			 ivPos.y() >= ivMins.y() && ivPos.y() <= ivMaxs.y() &&
			 ivPos.z() >= ivMins.z() && ivPos.z() <= ivMaxs.z() );
}

//-----------------------------------------------------------------------------
// Purpose: Print an indented debug line
//-----------------------------------------------------------------------------
void PrintTab( int nNumTabs, const QString &str )
{
	QString strOut;
	for ( int i = 0; i < nNumTabs; ++i )
	{
		strOut.append( "\t" );
	}

	strOut.append( str );
	qDebug() << strOut;
}

//-----------------------------------------------------------------------------
// Purpose: Check if any mouse button is pressed in UI_MouseState_t
//-----------------------------------------------------------------------------
bool AnyButtonDown( const UI_MouseState_t &mouseState )
{
	for ( int i = 0; i < UI_MOUSE_BUTTON_COUNT; ++i )
	{
		if ( mouseState.m_Buttons[i] )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Write raw ASCII bytes of a QString into a QDataStream
//-----------------------------------------------------------------------------
void WriteRawStringToDataStream( QDataStream &outStream, const QString &string )
{
	outStream.writeRawData( string.toAscii(), string.length() );
}

//-----------------------------------------------------------------------------
// Purpose: Return the special ESC separator character used in VMF I/O connections
//-----------------------------------------------------------------------------
const QString &GetSpecialHammerCharacter( void )
{
	static QString strHammerTime( "\x1B" );
	return strHammerTime;
}

//-----------------------------------------------------------------------------
// Purpose: Build a VMF entity I/O connection string
//-----------------------------------------------------------------------------
QString CreateConnectionString( const QString &strEventName, const QString &strInstanceName, const QString &strFuncName )
{
	const QString &strHammer = GetSpecialHammerCharacter();
	return QString( "\"" ) + strEventName + "\" \"" + strInstanceName + strHammer + strFuncName + strHammer + strHammer + "0" + strHammer + "-1" + "\"";
}

//-----------------------------------------------------------------------------
// Purpose: Collect solid voxel coordinates behind a rectangular region on a face
//-----------------------------------------------------------------------------
void UTIL_GetSolidVoxelsBehindSurfaceBounds( const QVector3D &vMinsOnSurface, const QVector3D &vMaxsOnSurface, Orientation_t surfaceSide, QVector< IntVector3D > &voxelVector )
{
	IntVector3D ivX;
	IntVector3D ivY;
	GetXYonPlane( surfaceSide, ivX, ivY );

	ivX = GetPositiveNormal( ivX );
	ivY = GetPositiveNormal( ivY );

	IntVector3D ivMins = SurfacePosToVoxelPos( vMinsOnSurface, surfaceSide );
	QVector3D vSize = vMaxsOnSurface - ivMins.ToQVector3D();

	float flXDot = QVector3D::dotProduct( vSize, ivX.ToQVector3D() );
	float flYDot = QVector3D::dotProduct( vSize, ivY.ToQVector3D() );

	float xFloor = floorf( flXDot );
	float yFloor = floorf( flYDot );

	int xUnit = (int)xFloor;
	if ( NearEnough( flXDot, xFloor, 0.01f ) )
	{
		--xUnit;
	}

	int yUnit = (int)yFloor;
	if ( NearEnough( flYDot, yFloor, 0.01f ) )
	{
		--yUnit;
	}

	IntVector3D ivMaxs = ivMins + ( ivX * xUnit ) + ( ivY * yUnit );
	const IntVector3D &ivNormal = g_ivSurfaceNormals[surfaceSide];

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				voxelVector.push_back( IntVector3D( x, y, z ) - ivNormal );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute pulsing highlight alpha value in [0.5, 1.0]
//-----------------------------------------------------------------------------
float GetPulsingAlpha( void )
{
	float flAlphaPercent = ( cosf( DEG2RAD( (float)( g_flCurTime * 360.0 * 0.5 ) ) ) * 0.5f ) + 0.5f;
	if ( flAlphaPercent < 0.5f )
	{
		flAlphaPercent = 0.5f;
	}

	return flAlphaPercent;
}

//-----------------------------------------------------------------------------
// Purpose: Test whether a 2D point lies within an axis-aligned rectangle
//-----------------------------------------------------------------------------
bool IsPointInQuad( int x, int y, int width, int height, int nPointX, int nPointY )
{
	return ( nPointX >= x && nPointX < ( x + width ) && nPointY >= y && nPointY < ( y + height ) );
}

//-----------------------------------------------------------------------------
// Purpose: Return angle in degrees between two unit vectors
//-----------------------------------------------------------------------------
float AngleBetween( const QVector3D &v1, const QVector3D &v2 )
{
	return RAD2DEG( (float)acos( (double)v1.x() * (double)v2.x() + (double)v1.y() * (double)v2.y() + (double)v1.z() * (double)v2.z() ) );
}

//-----------------------------------------------------------------------------
// Purpose: Clamp an IntVector3D component-wise to [ivMins, ivMaxs]
//-----------------------------------------------------------------------------
void ClampIntVector3D( const IntVector3D &ivMins, IntVector3D &ivCurrent, const IntVector3D &ivMaxs )
{
	if ( ivCurrent.x() < ivMins.x() )
	{
		ivCurrent.setX( ivMins.x() );
	}
	if ( ivCurrent.y() < ivMins.y() )
	{
		ivCurrent.setY( ivMins.y() );
	}
	if ( ivCurrent.z() < ivMins.z() )
	{
		ivCurrent.setZ( ivMins.z() );
	}

	if ( ivCurrent.x() > ivMaxs.x() )
	{
		ivCurrent.setX( ivMaxs.x() );
	}
	if ( ivCurrent.y() > ivMaxs.y() )
	{
		ivCurrent.setY( ivMaxs.y() );
	}
	if ( ivCurrent.z() > ivMaxs.z() )
	{
		ivCurrent.setZ( ivMaxs.z() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return the opposing Orientation_t face side
//-----------------------------------------------------------------------------
Orientation_t GetOppositeSide( Orientation_t side )
{
	return (Orientation_t)( ( side + 3 ) % ORIENTATION_COUNT );
}
