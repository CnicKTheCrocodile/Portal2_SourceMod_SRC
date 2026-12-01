//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class for all editor chamber items
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoritembase.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "actionfactory.h"
#include "actions.h"
#include "brushcreation.h"
#include "datamodel.h"
#include "exportsolid.h"
#include "itembarrieranchor.h"
#include "itemvmfexport.h"
#include "mainwindow.h"
#include "render_batch.h"
#include "render_utils.h"
#include "utils.h"
#include "viewcolors.h"
#include "viewport.h"
#include "viewportstate.h"

InvalidItemStateData_t g_InvalidStateData[INVALID_STATE_COUNT] =
{
	{ INVALID_POSITION, STATE_SEVERITY_ERROR },
	{ INVALID_CONNECTION, STATE_SEVERITY_ERROR },
	{ INVALID_SUBMERGED_IN_GOO, STATE_SEVERITY_ERROR },
	{ INVALID_POSITION_NOT_ALLIGNED, STATE_SEVERITY_ERROR },
	{ INVALID_NO_CONNECTIONS, STATE_SEVERITY_WARNING },
};

static bool drawItemAxes = false;

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorItemBase::CEditorItemBase( void )
	: m_pItemData( NULL )
	, m_bMarkedAsDeleted( false )
	, m_nCurrentSubType( 0 )
	, m_vecLocalPos( 0.0f, 0.0f, 0.0f )
	, m_bCollisioVoxelsNeedTransform( false )
	, m_vFacingOffset( 0.0f, 0.0f, 0.0f )
	, m_bDroppedIn( true )
	, m_flStartMoveTime( 0.0f )
	, m_eConnectionVisibility( CONNECTION_VISIBILITY_ANTLINE )
{
	m_vecLocalPos = QVector3D( 0.0f, 0.0f, 0.0f );
	m_ivAng = IntVector3D( 0, 0, 0 );
	m_ivUp = IntVector3D( 0, 0, 1 );
	m_ivForward = IntVector3D( 1, 0, 0 );
	m_selectState = SELECT_STATE_UNSELECTED;
	m_fInvalidFlags = 0;
	m_nConfig = 0;
	m_bConnectionPointsNeedTransform = true;
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorItemBase::~CEditorItemBase( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Initialize item state, renderables, collision, and connection points
//-----------------------------------------------------------------------------
void CEditorItemBase::Initialize( unsigned int nID, const IntVector3D &ivVoxelPos, const IntVector3D &ivAngles, CEditorItemFactory::ItemData *pItemData )
{
	m_ID = nID;
	m_pItemData = pItemData;
	m_ivVoxelPos = ivVoxelPos;
	m_ivAng = ivAngles;
	AngleVectors( m_ivAng, &m_ivForward, NULL, &m_ivUp );
	m_RenderColor = pItemData->m_renderColor;
	m_flCreationTime = (float)g_flCurTime;

	SetupProperties();

	switch ( pItemData->m_handleType )
	{
		case HANDLE_4_DIRECTIONS:
		case HANDLE_36_DIRECTIONS:
			m_nConfig = 0;
			break;
		case HANDLE_5_POSITIONS:
			m_nConfig = 11;
			break;
		default:
			m_nConfig = 4;
			break;
	}

	if ( m_pItemData->m_SubTypes.size() > 0 &&
		 m_pItemData->m_SubTypes[m_nCurrentSubType].m_Models.size() > 0 )
	{
		m_animation.SetModelHandle( GetModel( 0 ).nRenderModel );
	}

	m_renderErrorState.Initialize( g_ItemManager.GetRenderableData( QString( "ErrorState" ) ), this, FACE_CAMERA );
	m_renderConnectionHeart.Initialize( g_ItemManager.GetRenderableData( QString( "ConnectionHeartSolid" ) ), this, FACE_CAMERA );

	RecomputeCollisionVoxels();
	RecomputeConnectionPoints();
}

//-----------------------------------------------------------------------------
// Purpose: Copy this item from a source item
//-----------------------------------------------------------------------------
void CEditorItemBase::Copy( const CEditorItemBase *pSrc )
{
	CreateSubItems();
	CopyItemData( pSrc );
}

//-----------------------------------------------------------------------------
// Purpose: Copy transform, animation, subtype, and property data from source
//-----------------------------------------------------------------------------
void CEditorItemBase::CopyItemData( const CEditorItemBase *pSrc )
{
	m_ivVoxelPos = pSrc->m_ivVoxelPos;
	m_vecLocalPos = pSrc->m_vecLocalPos;
	m_ivAng = pSrc->m_ivAng;
	AngleVectors( m_ivAng, &m_ivForward, NULL, &m_ivUp );
	m_nConfig = pSrc->m_nConfig;
	m_vFacingOffset = pSrc->m_vFacingOffset;
	SetSubType( pSrc->m_nCurrentSubType );
	m_animation = pSrc->m_animation;

	for ( int i = 0; i < ITEM_PROPERTY_COUNT; ++i )
	{
		ItemPropertyType_t propType = (ItemPropertyType_t)i;
		if ( pSrc->m_Properties.contains( propType ) )
		{
			m_Properties[propType] = pSrc->m_Properties[propType];
		}
	}

	RecomputeCollisionVoxels();
}

//-----------------------------------------------------------------------------
// Purpose: Switch this item's type definition and base render color
//-----------------------------------------------------------------------------
void CEditorItemBase::SetNewItemType( CEditorItemFactory::ItemData *pItemData )
{
	m_pItemData = pItemData;
	m_RenderColor = pItemData->m_renderColor;
}

//-----------------------------------------------------------------------------
// Purpose: Get unique item ID
//-----------------------------------------------------------------------------
unsigned int CEditorItemBase::GetID( void ) const
{
	return m_ID;
}

//-----------------------------------------------------------------------------
// Purpose: Get item creation timestamp
//-----------------------------------------------------------------------------
float CEditorItemBase::GetCreationTime( void ) const
{
	return m_flCreationTime;
}

//-----------------------------------------------------------------------------
// Purpose: Get model handle for the current subtype and model index
//-----------------------------------------------------------------------------
ModelHandle_t CEditorItemBase::GetModel( int nModelIndex ) const
{
	if ( m_pItemData->m_SubTypes.size() > 0 &&
		 m_pItemData->m_SubTypes[m_nCurrentSubType].m_Models.size() > 0 )
	{
		return m_pItemData->m_SubTypes[m_nCurrentSubType].m_Models[nModelIndex].m_modelHandle;
	}

	return NullModelHandle;
}

//-----------------------------------------------------------------------------
// Purpose: Set voxel and local offset position
//-----------------------------------------------------------------------------
void CEditorItemBase::SetPos( const IntVector3D &ivVoxelPos, const QVector3D &vLocalPos )
{
	InvalidateTransforms();
	m_ivVoxelPos = ivVoxelPos;
	m_vecLocalPos = vLocalPos;
}

//-----------------------------------------------------------------------------
// Purpose: Set voxel grid position
//-----------------------------------------------------------------------------
void CEditorItemBase::SetVoxelPos( const IntVector3D &ivVoxelPos )
{
	InvalidateTransforms();
	m_ivVoxelPos = ivVoxelPos;
}

//-----------------------------------------------------------------------------
// Purpose: Set sub-voxel local offset position
//-----------------------------------------------------------------------------
void CEditorItemBase::SetLocalPos( const QVector3D &vLocalPos )
{
	m_vecLocalPos = vLocalPos;
}

//-----------------------------------------------------------------------------
// Purpose: Set Euler angles and recompute forward/up basis vectors
//-----------------------------------------------------------------------------
void CEditorItemBase::SetAngles( const IntVector3D &ivAngles )
{
	m_ivAng = ivAngles;
	AngleVectors( m_ivAng, &m_ivForward, NULL, &m_ivUp );
}

//-----------------------------------------------------------------------------
// Purpose: Get combined world position (voxel position + local offset)
//-----------------------------------------------------------------------------
QVector3D CEditorItemBase::GetPos( void ) const
{
	return m_ivVoxelPos.ToQVector3D() + m_vecLocalPos;
}

//-----------------------------------------------------------------------------
// Purpose: Get sub-voxel local offset position
//-----------------------------------------------------------------------------
const QVector3D &CEditorItemBase::GetLocalPos( void ) const
{
	return m_vecLocalPos;
}

//-----------------------------------------------------------------------------
// Purpose: Get voxel grid position
//-----------------------------------------------------------------------------
const IntVector3D &CEditorItemBase::GetVoxelPos( void ) const
{
	return m_ivVoxelPos;
}

//-----------------------------------------------------------------------------
// Purpose: Get Euler angles
//-----------------------------------------------------------------------------
const IntVector3D &CEditorItemBase::GetAngles( void ) const
{
	return m_ivAng;
}

//-----------------------------------------------------------------------------
// Purpose: Get surface normal (up vector)
//-----------------------------------------------------------------------------
const IntVector3D &CEditorItemBase::GetUp( void ) const
{
	return m_ivUp;
}

//-----------------------------------------------------------------------------
// Purpose: Get right basis vector
//-----------------------------------------------------------------------------
IntVector3D CEditorItemBase::GetRight( void ) const
{
	return IntVector3D::crossProduct( m_ivForward, m_ivUp );
}

//-----------------------------------------------------------------------------
// Purpose: Get forward basis vector
//-----------------------------------------------------------------------------
const IntVector3D &CEditorItemBase::GetForward( void ) const
{
	return m_ivForward;
}

//-----------------------------------------------------------------------------
// Purpose: Get manipulation handle type for this item
//-----------------------------------------------------------------------------
HandleType_t CEditorItemBase::GetHandleType( void ) const
{
	return m_pItemData->m_handleType;
}

//-----------------------------------------------------------------------------
// Purpose: Set selection state
//-----------------------------------------------------------------------------
void CEditorItemBase::SetSelectState( SelectState_t state )
{
	m_selectState = state;
}

//-----------------------------------------------------------------------------
// Purpose: Get selection state
//-----------------------------------------------------------------------------
SelectState_t CEditorItemBase::GetSelectState( void ) const
{
	return m_selectState;
}

//-----------------------------------------------------------------------------
// Purpose: Apply configuration change and flag transforms/items dirty
//-----------------------------------------------------------------------------
void CEditorItemBase::SetConfigAction( int nConfig )
{
	SetConfig( nConfig );
	InvalidateTransforms();
	g_ItemManager.ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Apply handle-specific orientation/offset/transmute configuration
//-----------------------------------------------------------------------------
void CEditorItemBase::SetConfig( int nConfig )
{
	switch ( GetHandleType() )
	{
		case HANDLE_NONE:
			return;

		case HANDLE_4_DIRECTIONS:
			if ( nConfig % 9 == 0 )
			{
				Rotate( nConfig * 10 );
				m_nConfig = nConfig;
			}
			return;

		case HANDLE_36_DIRECTIONS:
		{
			QMatrix4x4 mtxAxisAngle;
			mtxAxisAngle.rotate( (float)( -5 * nConfig ), m_ivUp.ToQVector3D() );
			QVector3D vForward = mtxAxisAngle * m_ivForward.ToQVector3D();
			QVectorAngles( vForward, m_ivUp.ToQVector3D(), m_vFacingOffset );
			m_nConfig = nConfig;
			return;
		}

		case HANDLE_8_POSITIONS:
			if ( nConfig % 9 == 0 )
			{
				Rotate( nConfig * 10 );
				m_vecLocalPos = m_ivForward.ToQVector3D() * -0.375f;
				m_nConfig = nConfig;
			}
			else if ( ( nConfig - 4 ) % 9 == 0 )
			{
				Rotate( ( nConfig - 4 ) * 10 );
				m_vecLocalPos = m_ivForward.ToQVector3D() * -0.125f;
				m_nConfig = nConfig;
			}
			return;

		case HANDLE_6_POSITIONS:
			if ( nConfig % 9 == 0 )
			{
				Rotate( nConfig * 10 );
				m_vecLocalPos = m_ivForward.ToQVector3D() * -0.375f;
				m_nConfig = nConfig;
			}
			else if ( ( nConfig - 4 ) % 9 == 0 )
			{
				m_vecLocalPos = QVector3D( 0.0f, 0.0f, 0.0f );
				Rotate( ( nConfig - 4 ) * 10 );
				m_nConfig = nConfig;
			}
			return;

		case HANDLE_5_POSITIONS:
			if ( nConfig % 9 == 0 )
			{
				if ( m_pItemData->m_strType == "ITEM_LASER_EMITTER_CENTER" )
				{
					g_ItemManager.Transmute( this, QString( "ITEM_LASER_EMITTER_OFFSET" ) );
				}
				else if ( m_pItemData->m_strType == "ITEM_LASER_CATCHER_CENTER" )
				{
					g_ItemManager.Transmute( this, QString( "ITEM_LASER_CATCHER_OFFSET" ) );
				}
				else if ( m_pItemData->m_strType == "ITEM_LASER_RELAY_CENTER" )
				{
					g_ItemManager.Transmute( this, QString( "ITEM_LASER_RELAY_OFFSET" ) );
				}

				Rotate( nConfig * 10 );
				m_nConfig = nConfig;
				return;
			}
			else if ( nConfig == 11 )
			{
				if ( m_pItemData->m_strType == "ITEM_LASER_EMITTER_OFFSET" )
				{
					g_ItemManager.Transmute( this, QString( "ITEM_LASER_EMITTER_CENTER" ) );
					m_nConfig = 11;
					return;
				}
				else if ( m_pItemData->m_strType == "ITEM_LASER_CATCHER_OFFSET" )
				{
					g_ItemManager.Transmute( this, QString( "ITEM_LASER_CATCHER_CENTER" ) );
					m_nConfig = 11;
					return;
				}
				else if ( m_pItemData->m_strType == "ITEM_LASER_RELAY_OFFSET" )
				{
					g_ItemManager.Transmute( this, QString( "ITEM_LASER_RELAY_CENTER" ) );
					m_nConfig = 11;
					return;
				}
			}
			m_nConfig = nConfig;
			return;

		default:
			m_nConfig = nConfig;
			return;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Rotate item forward vector around its up axis by iTheta degrees
//-----------------------------------------------------------------------------
void CEditorItemBase::Rotate( int iTheta )
{
	QMatrix4x4 mtxAxisAngle;
	mtxAxisAngle.rotate( (float)-iTheta, m_ivUp.ToQVector3D() );
	m_ivForward = mtxAxisAngle * m_ivForward;
	VectorAngles( m_ivForward, m_ivUp, m_ivAng );
	InvalidateTransforms();
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the user is allowed to delete this item
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsDeletable( void ) const
{
	return m_pItemData->m_bDeletable && !m_pItemData->m_bPseudoHandle;
}

//-----------------------------------------------------------------------------
// Purpose: Set base render color
//-----------------------------------------------------------------------------
void CEditorItemBase::SetRenderColor( const QColor &color )
{
	m_RenderColor = color;
}

//-----------------------------------------------------------------------------
// Purpose: Determine render color based on validity, selection, hover, and pass
//-----------------------------------------------------------------------------
QColor CEditorItemBase::GetRenderColor( void ) const
{
	bool bGlow = GetViewport()->IsGeometryEnabled( GEOMETRY_HIGHLIGHT );
	bool bSelected = ( m_selectState == SELECT_STATE_SOLE_SELECTION || m_selectState == SELECT_STATE_ONE_OF_MANY );
	bool bHovered = IsHovered();
	bool bOnPortalable = g_TestChamber.IsPortalableSide( m_ivVoxelPos, NormalSurface( m_ivUp ) );

	if ( !IsValid() )
	{
		if ( bSelected )
		{
			if ( bHovered )
			{
				return bGlow ? ITEM_COLOR_INVALID_SELECTED_GLOW_ROLLOVER : ITEM_COLOR_INVALID_SELECTED_ROLLOVER;
			}
			else
			{
				return bGlow ? ITEM_COLOR_INVALID_SELECTED_GLOW : ITEM_COLOR_INVALID_SELECTED;
			}
		}
		else if ( bHovered )
		{
			return bGlow ? ITEM_COLOR_INVALID_HOVERED_GLOW : ITEM_COLOR_INVALID_HOVERED;
		}
		else
		{
			return bGlow ? ITEM_COLOR_INVALID_GLOW : ITEM_COLOR_INVALID;
		}
	}
	else
	{
		if ( bSelected )
		{
			if ( bHovered )
			{
				if ( bGlow )
				{
					return bOnPortalable ? ITEM_COLOR_SELECTED_GLOW_ROLLOVER_PO : ITEM_COLOR_SELECTED_GLOW_ROLLOVER_NP;
				}
				else
				{
					return ITEM_COLOR_SELECTED_ROLLOVER;
				}
			}
			else if ( bGlow )
			{
				return bOnPortalable ? ITEM_COLOR_SELECTED_GLOW_PO : ITEM_COLOR_SELECTED_GLOW_NP;
			}
			else
			{
				return ITEM_COLOR_SELECTED;
			}
		}
		else if ( bHovered )
		{
			if ( bGlow )
			{
				return bOnPortalable ? ITEM_COLOR_HOVERED_GLOW_PO : ITEM_COLOR_HOVERED_GLOW_NP;
			}
			else
			{
				return ITEM_COLOR_HOVERED;
			}
		}
		else
		{
			return ITEM_COLOR_NORMAL;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Populate initial property values from the item's ItemData template
//-----------------------------------------------------------------------------
void CEditorItemBase::SetupProperties( void )
{
	for ( int i = 0; i < ITEM_PROPERTY_COUNT; ++i )
	{
		ItemPropertyType_t propType = (ItemPropertyType_t)i;
		if ( m_pItemData->m_Properties.contains( propType ) )
		{
			m_Properties.insert( propType, m_pItemData->m_Properties[propType] );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get the property map
//-----------------------------------------------------------------------------
const QMap< ItemPropertyType_t, QString > &CEditorItemBase::GetProperties( void ) const
{
	return m_Properties;
}

//-----------------------------------------------------------------------------
// Purpose: Get a property value as string (empty if not present)
//-----------------------------------------------------------------------------
QString CEditorItemBase::GetPropertyValue( ItemPropertyType_t propertyType ) const
{
	if ( m_Properties.contains( propertyType ) )
	{
		return m_Properties[propertyType];
	}
	return QString();
}

//-----------------------------------------------------------------------------
// Purpose: Set a property value, update subtype/validity, and trigger flags
//-----------------------------------------------------------------------------
void CEditorItemBase::SetPropertyValue( ItemPropertyType_t propertyType, const QString &strValue, bool bRaiseEvent )
{
	if ( !m_Properties.contains( propertyType ) )
		return;

	QString strOldValue = m_Properties[propertyType];
	m_Properties[propertyType] = strValue;

	CheckValidStartingState();

	if ( propertyType == m_pItemData->m_SubTypeProperty && propertyType != INVALID_ITEM_PROPERTY )
	{
		SetSubType( strValue.toInt() );
	}

	if ( bRaiseEvent )
	{
		OnPropertyChanged( propertyType, strOldValue, strValue );
	}

	int fUpdateFlag = g_ItemManager.GetItemPropertyData( propertyType ).m_fUpdateFlags;
	if ( ( fUpdateFlag & PROP_UPDATE_WORLD ) != 0 )
	{
		g_ItemManager.ItemsNeedUpdating();
	}

	if ( ( fUpdateFlag & PROP_UPDATE_CONNECTIONS ) != 0 )
	{
		g_TestChamber.AntLineNeedsUpdate();
	}

	if ( ( fUpdateFlag & PROP_UPDATE_ITEMS ) != 0 )
	{
		InvalidateTransforms();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get number of properties defined on this item
//-----------------------------------------------------------------------------
int CEditorItemBase::GetItemPropertyCount( void ) const
{
	return m_Properties.count();
}

//-----------------------------------------------------------------------------
// Purpose: Synchronize ITEM_PROPERTY_CONNECTION_COUNT with standard input count
//-----------------------------------------------------------------------------
void CEditorItemBase::UpdatePropertyConnectionCount( void )
{
	if ( m_pItemData->m_Properties.contains( ITEM_PROPERTY_CONNECTION_COUNT ) )
	{
		SetPropertyValue( ITEM_PROPERTY_CONNECTION_COUNT, QString::number( GetInputCountForType( CONNECTION_STANDARD ) ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Attach an input connection to this item
//-----------------------------------------------------------------------------
void CEditorItemBase::AddInput( CEditorItemConnection *pInput, bool bUpdateCount )
{
	m_Inputs.push_back( pInput );
	CheckValidStartingState();
	UpdatePropertyConnectionCount();
}

//-----------------------------------------------------------------------------
// Purpose: Detach an input connection from this item
//-----------------------------------------------------------------------------
void CEditorItemBase::RemoveInput( CEditorItemConnection *pInput )
{
	int index = m_Inputs.indexOf( pInput );
	if ( index != -1 )
	{
		m_Inputs.remove( index );
	}
	CheckValidStartingState();
	UpdatePropertyConnectionCount();
}

//-----------------------------------------------------------------------------
// Purpose: Get input connections list
//-----------------------------------------------------------------------------
const QVector< CEditorItemConnection * > &CEditorItemBase::GetInputs( void ) const
{
	return m_Inputs;
}

//-----------------------------------------------------------------------------
// Purpose: Get total input connection count
//-----------------------------------------------------------------------------
int CEditorItemBase::GetInputCount( void ) const
{
	return m_Inputs.size();
}

//-----------------------------------------------------------------------------
// Purpose: Attach an output connection to this item
//-----------------------------------------------------------------------------
void CEditorItemBase::AddOutput( CEditorItemConnection *pOutput )
{
	m_Outputs.push_back( pOutput );
	UpdatePropertyConnectionCount();
}

//-----------------------------------------------------------------------------
// Purpose: Detach an output connection from this item
//-----------------------------------------------------------------------------
void CEditorItemBase::RemoveOutput( CEditorItemConnection *pOutput )
{
	int index = m_Outputs.indexOf( pOutput );
	if ( index != -1 )
	{
		m_Outputs.remove( index );
	}
	UpdatePropertyConnectionCount();
}

//-----------------------------------------------------------------------------
// Purpose: Get output connections list
//-----------------------------------------------------------------------------
const QVector< CEditorItemConnection * > &CEditorItemBase::GetOutputs( void ) const
{
	return m_Outputs;
}

//-----------------------------------------------------------------------------
// Purpose: Get total output connection count
//-----------------------------------------------------------------------------
int CEditorItemBase::GetOutputCount( void ) const
{
	return m_Outputs.size();
}

//-----------------------------------------------------------------------------
// Purpose: Count output connections matching a connection type
//-----------------------------------------------------------------------------
int CEditorItemBase::GetOutputCountForType( ConnectionType_t type ) const
{
	int nCount = 0;
	for ( int i = 0; i < m_Outputs.size(); ++i )
	{
		if ( m_Outputs[i]->GetType() == type )
		{
			++nCount;
		}
	}
	return nCount;
}

//-----------------------------------------------------------------------------
// Purpose: Check if a standard connection exists between this item and pOther
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsConnectedTo( const CEditorItemBase *pOther ) const
{
	for ( int i = 0; i < m_Outputs.size(); ++i )
	{
		if ( m_Outputs[i]->GetType() == CONNECTION_STANDARD && m_Outputs[i]->GetReceiver() == pOther )
		{
			return true;
		}
	}

	for ( int i = 0; i < m_Inputs.size(); ++i )
	{
		if ( m_Inputs[i]->GetType() == CONNECTION_STANDARD && m_Inputs[i]->GetSender() == pOther )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Count input connections matching a connection type
//-----------------------------------------------------------------------------
int CEditorItemBase::GetInputCountForType( ConnectionType_t type ) const
{
	int nCount = 0;
	for ( int i = 0; i < m_Inputs.size(); ++i )
	{
		if ( m_Inputs[i]->GetType() == type )
		{
			++nCount;
		}
	}
	return nCount;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether ivNormal is an allowed placement surface for this item
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsValidNormal( const IntVector3D &ivNormal )
{
	if ( ivNormal.lengthSquared() == 0 )
		return false;

	if ( ( m_pItemData->m_fInvalidSurfaces & INVALID_SURFACE_FLOOR ) != 0 && ivNormal == IntVector3D( 0, 0, 1 ) )
		return false;

	if ( ( m_pItemData->m_fInvalidSurfaces & INVALID_SURFACE_CEILING ) != 0 && ivNormal == IntVector3D( 0, 0, -1 ) )
		return false;

	if ( ( m_pItemData->m_fInvalidSurfaces & INVALID_SURFACE_WALL ) != 0 &&
		 ivNormal != IntVector3D( 0, 0, 1 ) &&
		 ivNormal != IntVector3D( 0, 0, -1 ) )
	{
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Attempt to find a valid solid surface normal to anchor at ivNewPos
//-----------------------------------------------------------------------------
IntVector3D CEditorItemBase::TryToAnchor( const IntVector3D &ivNewPos )
{
	if ( IsValidNormal( m_ivUp ) && g_TestChamber.IsSolid( ivNewPos - m_ivUp ) )
	{
		return m_ivUp;
	}

	for ( int i = 0; i < ORIENTATION_COUNT; ++i )
	{
		if ( IsValidNormal( g_ivSurfaceNormals[i] ) && g_TestChamber.IsSolid( ivNewPos - g_ivSurfaceNormals[i] ) )
		{
			return g_ivSurfaceNormals[i];
		}
	}

	return IntVector3D( 0, 0, 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Set valid position for a group-moved item
//-----------------------------------------------------------------------------
void CEditorItemBase::SetGroupValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	SetValidPos( ivPos, ivNormal );
}

//-----------------------------------------------------------------------------
// Purpose: Position and orient the item onto a valid surface normal at ivPos
//-----------------------------------------------------------------------------
void CEditorItemBase::SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	IntVector3D ivNewNormal( ivNormal );
	bool bIsValidPos = IsValidNormal( ivNewNormal ) &&
		( g_TestChamber.IsSolid( ivPos - ivNewNormal ) ||
		  ( m_pItemData->m_bAnchorsOnGoo && g_TestChamber.IsGoo( ivPos - ivNormal ) ) );

	if ( !bIsValidPos )
	{
		ivNewNormal = TryToAnchor( ivPos );
		bIsValidPos = IsValidNormal( ivNewNormal );
	}

	if ( bIsValidPos )
	{
		if ( ivNewNormal != m_ivUp || !GetInvalidFlag( INVALID_POSITION ) )
		{
			if ( m_ivForward == ivNewNormal || m_ivForward == -ivNewNormal )
			{
				IntVector3D ivRotationAxis = IntVector3D::crossProduct( m_ivUp, ivNewNormal );
				if ( !ivRotationAxis.isNull() )
				{
					QMatrix4x4 mtxAxisAngle;
					mtxAxisAngle.rotate( 90.0f, ivRotationAxis.ToQVector3D() );
					m_ivForward = mtxAxisAngle * m_ivForward;
					m_vecLocalPos = mtxAxisAngle * m_vecLocalPos;
				}
			}

			if ( ivNewNormal.z() == 0 && m_ivUp.z() != 0 )
			{
				int forwardDotAbsUp = IntVector3D::dotProduct( m_ivForward, IntVector3D( 0, 0, 1 ) );
				int rotationAngle = 0;

				if ( m_pItemData->m_desiredFacing == DESIRES_UP && forwardDotAbsUp != 1 )
				{
					rotationAngle = (int)( RAD2DEG( acosf( (float)forwardDotAbsUp ) ) );
					if ( IntVector3D::dotProduct( ivNewNormal, IntVector3D::crossProduct( m_ivForward, IntVector3D( 0, 0, 1 ) ) ) > 0 )
					{
						rotationAngle = -rotationAngle;
					}
				}
				else if ( m_pItemData->m_desiredFacing == DESIRES_DOWN && forwardDotAbsUp != -1 )
				{
					rotationAngle = (int)( RAD2DEG( acosf( (float)-forwardDotAbsUp ) ) );
					if ( IntVector3D::dotProduct( ivNewNormal, IntVector3D::crossProduct( m_ivForward, IntVector3D( 0, 0, 1 ) ) ) < 0 )
					{
						rotationAngle = -rotationAngle;
					}
				}
				else if ( m_pItemData->m_desiredFacing == DESIRES_HORIZONTAL && forwardDotAbsUp != 0 )
				{
					rotationAngle = 90;
				}

				QMatrix4x4 mtxAxisAngle;
				mtxAxisAngle.rotate( (float)-rotationAngle, ivNewNormal.ToQVector3D() );
				m_ivForward = mtxAxisAngle * m_ivForward;
				m_vecLocalPos = mtxAxisAngle * m_vecLocalPos;
			}

			m_ivUp = ivNewNormal;
		}
	}

	VectorAngles( m_ivForward, m_ivUp, m_ivAng );
	InvalidateTransforms();
	m_ivVoxelPos = ivPos;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether this item embeds into the given voxel position
//-----------------------------------------------------------------------------
bool CEditorItemBase::CheckEmbedsHere( const IntVector3D &ivVoxelPos ) const
{
	for ( int i = 0; i < m_transformedCollisionVoxels.size(); ++i )
	{
		const CEditorItemFactory::OccupiedVoxel &vox = m_transformedCollisionVoxels[i];
		if ( vox.IsEmbedded() && ivVoxelPos == vox.m_ivPos )
		{
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the given voxel is within this item's collision voxels
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsVoxelWithinExtents( const IntVector3D &ivVoxelPos )
{
	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}

	for ( int i = 0; i < m_transformedCollisionVoxels.size(); ++i )
	{
		if ( ivVoxelPos == m_transformedCollisionVoxels[i].m_ivPos )
		{
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Check if any anchor collision voxel lies within [ivBoundMins, ivBoundMaxs]
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsBoundIntersectingWithAnchorPoint( const IntVector3D &ivBoundMins, const IntVector3D &ivBoundMaxs )
{
	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}

	for ( int i = 0; i < m_transformedCollisionVoxels.size(); ++i )
	{
		const CEditorItemFactory::OccupiedVoxel &vox = m_transformedCollisionVoxels[i];
		if ( vox.IsAnchorPoint() &&
			 vox.m_ivPos.x() >= ivBoundMins.x() && vox.m_ivPos.x() <= ivBoundMaxs.x() &&
			 vox.m_ivPos.y() >= ivBoundMins.y() && vox.m_ivPos.y() <= ivBoundMaxs.y() &&
			 vox.m_ivPos.z() >= ivBoundMins.z() && vox.m_ivPos.z() <= ivBoundMaxs.z() )
		{
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Record position and angles of the surface across from this item
//-----------------------------------------------------------------------------
void CEditorItemBase::SetItemAcrossFrom( const IntVector3D &ivPos, const IntVector3D &ivAngles )
{
	m_ivItemAcrossPos = ivPos;
	m_ivItemAcrossAngles = ivAngles;
}

//-----------------------------------------------------------------------------
// Purpose: Get voxel position of the surface across from this item
//-----------------------------------------------------------------------------
IntVector3D CEditorItemBase::GetVoxelAcrossFrom( void ) const
{
	return m_ivItemAcrossPos;
}

//-----------------------------------------------------------------------------
// Purpose: Return first output or input connection matching type (or ANY)
//-----------------------------------------------------------------------------
CEditorItemConnection *CEditorItemBase::GetFirstConnectionOfType( const ConnectionType_t &type )
{
	for ( int i = 0; i < m_Outputs.size(); ++i )
	{
		if ( m_Outputs[i]->GetType() == type || type == CONNECTION_TYPE_ANY )
		{
			return m_Outputs[i];
		}
	}

	for ( int i = 0; i < m_Inputs.size(); ++i )
	{
		if ( m_Inputs[i]->GetType() == type || type == CONNECTION_TYPE_ANY )
		{
			return m_Inputs[i];
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Remove all connections matching type through undoable actions
//-----------------------------------------------------------------------------
void CEditorItemBase::DeleteAllConnectionsOfType( const ConnectionType_t &type )
{
	CEditorItemConnection *pConnection = GetFirstConnectionOfType( type );
	while ( pConnection != NULL )
	{
		CPlaceConnection *pRemoveConnection = new CPlaceConnection( pConnection, false );
		pRemoveConnection->SetConnection( pConnection );
		CActionFactory::Get()->AddAction( pRemoveConnection );

		pConnection = GetFirstConnectionOfType( type );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Mark or unmark this item as deleted and invoke lifecycle hook
//-----------------------------------------------------------------------------
void CEditorItemBase::MarkAsDeleted( bool bDeleted )
{
	m_bMarkedAsDeleted = bDeleted;
	if ( bDeleted )
	{
		OnDeleted();
	}
	else
	{
		OnUnDeleted();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check if this item is marked as deleted
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsMarkedAsDeleted( void ) const
{
	return m_bMarkedAsDeleted;
}

//-----------------------------------------------------------------------------
// Purpose: Set or clear an invalid state bit
//-----------------------------------------------------------------------------
void CEditorItemBase::SetInvalidFlag( InvalidItemState_t state, bool bState )
{
	int fMask = 1 << state;
	if ( bState )
	{
		m_fInvalidFlags |= fMask;
	}
	else
	{
		m_fInvalidFlags &= ~fMask;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Query an invalid state bit
//-----------------------------------------------------------------------------
bool CEditorItemBase::GetInvalidFlag( InvalidItemState_t state ) const
{
	return ( m_fInvalidFlags & ( 1 << state ) ) != 0;
}

//-----------------------------------------------------------------------------
// Purpose: Return true if no error-severity invalid flags are set
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsValid( void ) const
{
	if ( m_fInvalidFlags == 0 )
		return true;

	for ( int i = 0; i < INVALID_STATE_COUNT; ++i )
	{
		if ( ( m_fInvalidFlags & ( 1 << i ) ) != 0 &&
			 g_InvalidStateData[i].m_severity == STATE_SEVERITY_ERROR )
		{
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Validate goo submersion, anchoring, and collision against world/items
//-----------------------------------------------------------------------------
void CEditorItemBase::Validate( void )
{
	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}

	bool bInGoo = false;
	for ( int i = 0; i < m_transformedCollisionVoxels.size() && !bInGoo; ++i )
	{
		if ( !m_transformedCollisionVoxels[i].IsEmbedded() )
		{
			bInGoo = g_TestChamber.IsGoo( m_transformedCollisionVoxels[i].m_ivPos );
		}
	}

	SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, bInGoo );

	if ( bInGoo && ( GetHandleType() == HANDLE_6_POSITIONS || GetHandleType() == HANDLE_8_POSITIONS ) )
	{
		if ( !g_TestChamber.IsGoo( m_ivVoxelPos + IntVector3D( 0, 0, 1 ) ) && m_vecLocalPos.z() > 0.25f )
		{
			SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );
		}
	}

	bool bInvalidPos = false;
	if ( !m_pItemData->m_bPseudoHandle )
	{
		bool bNotOnBarrier = !FindNearestBarrier() || !m_pItemData->m_bCanAnchorOnBarriers;
		bool bAnchorInBound = g_TestChamber.IsPositionInBound( m_ivVoxelPos - m_ivUp ) && bNotOnBarrier;
		if ( ( !g_TestChamber.IsSolid( m_ivVoxelPos - m_ivUp ) && bAnchorInBound ) ||
			 g_ItemManager.DoesItemIntersectWithOtherItems( this ) )
		{
			bInvalidPos = true;
		}
		else
		{
			for ( int i = 0; i < m_transformedCollisionVoxels.size() && !bInvalidPos; ++i )
			{
				bool bSolid = g_TestChamber.IsSolid( m_transformedCollisionVoxels[i].m_ivPos );
				bInvalidPos = ( bSolid != m_transformedCollisionVoxels[i].IsEmbedded() );
			}
		}
	}

	SetInvalidFlag( INVALID_POSITION, bInvalidPos );
}

//-----------------------------------------------------------------------------
// Purpose: Collect non-standard connected sub-items
//-----------------------------------------------------------------------------
void CEditorItemBase::GetSubItems( QVector< CEditorItemBase * > &subItems ) const
{
	for ( int i = 0; i < m_Outputs.size(); ++i )
	{
		if ( m_Outputs[i]->GetType() != CONNECTION_STANDARD )
		{
			subItems.push_back( m_Outputs[i]->GetReceiver() );
		}
	}

	for ( int i = 0; i < m_Inputs.size(); ++i )
	{
		if ( m_Inputs[i]->GetType() != CONNECTION_STANDARD )
		{
			// Matches original binary (calls GetReceiver on input connections)
			subItems.push_back( m_Inputs[i]->GetReceiver() );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Delete existing sub-items and recreate them
//-----------------------------------------------------------------------------
void CEditorItemBase::CreateSubItemsBase( void )
{
	QVector< CEditorItemBase * > subItems;
	GetSubItems( subItems );

	for ( int i = 0; i < subItems.size(); ++i )
	{
		CEditorItemBase *pItem = subItems[i];
		pItem->DeleteAllConnectionsOfType( CONNECTION_TYPE_ANY );
		g_ItemManager.DeleteItem( pItem, true );
	}

	CreateSubItems();
}

//-----------------------------------------------------------------------------
// Purpose: Handle item deletion
//-----------------------------------------------------------------------------
void CEditorItemBase::OnDeleted( void )
{
	InvalidateTransforms();
	g_ItemManager.ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Handle item restoration from undo stack
//-----------------------------------------------------------------------------
void CEditorItemBase::OnUnDeleted( void )
{
	InvalidateTransforms();
	g_ItemManager.ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Record timestamp when item dragging starts
//-----------------------------------------------------------------------------
void CEditorItemBase::OnMoveStart( void )
{
	m_flStartMoveTime = (float)Plat_FloatTime();
}

//-----------------------------------------------------------------------------
// Purpose: Emit pseudo-handle movement feedback sound while dragging
//-----------------------------------------------------------------------------
void CEditorItemBase::OnMoved( const IntVector3D &ivOldVoxelPos, const QVector3D &vOldLocalPos, const IntVector3D &ivOldAngles, const IntVector3D &ivNewVoxelPos, const QVector3D &vNewLocalPos, const IntVector3D &ivNewAngles )
{
	if ( m_pItemData->m_bPseudoHandle &&
		 g_nOpState == VWPT_PRESS_PIECE &&
		 m_selectState == SELECT_STATE_SOLE_SELECTION &&
		 !CActionFactory::Get()->IsUndoingOrRedoing() )
	{
		g_ItemManager.EmitSound( SOUND_CONFIG_PSEUDO_HANDLE_CHANGED );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Finalize initial drop-in placement after dragging ends
//-----------------------------------------------------------------------------
void CEditorItemBase::OnMoveEnd( void )
{
	if ( !m_bDroppedIn )
	{
		EmitSound( SOUND_CREATED );
		m_bDroppedIn = true;
		CActionFactory::Get()->MarkUndoPointAtFrameEnd();
		g_ItemManager.ItemsNeedUpdating();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set whether the item has finished initial drop-in
//-----------------------------------------------------------------------------
void CEditorItemBase::SetDroppedIn( bool bDroppedIn )
{
	m_bDroppedIn = bDroppedIn;
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether this item renders in the highlight glow pass
//-----------------------------------------------------------------------------
bool CEditorItemBase::ShouldHighlightBase( void ) const
{
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION ||
		 m_selectState == SELECT_STATE_ONE_OF_MANY ||
		 IsHovered() ||
		 !IsValid() ||
		 ShouldHighlight() )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Check if the viewport cursor is currently hovering over this item
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsHovered( void ) const
{
	return GetViewport()->GetHoveringItem() == this;
}

//-----------------------------------------------------------------------------
// Purpose: Dispatch item rendering across active viewport geometry flags
//-----------------------------------------------------------------------------
void CEditorItemBase::Render( void )
{
	CQP2EditorViewport *pViewport = GetViewport();

	if ( pViewport->IsGeometryEnabled( GEOMETRY_SELECTION ) &&
		 ( g_nOpState == VWPT_ROTATING ||
		   g_nOpState == VWPT_PRESS_PIECE ||
		   g_nOpState == VWPT_PRESS_PIECE_LOCK ||
		   g_nOpState == VWPT_PRESS_SURFACE ) )
	{
		if ( pViewport->IsGeometryEnabled( GEOMETRY_OPAQUE ) )
		{
			RenderPickingHelpers();
		}
		return;
	}

	if ( pViewport->IsGeometryEnabled( GEOMETRY_OPAQUE ) &&
		 ( !pViewport->IsGeometryEnabled( GEOMETRY_HIGHLIGHT ) || ShouldHighlightBase() ) )
	{
		RenderOpaque();
	}

	if ( pViewport->IsGeometryEnabled( GEOMETRY_DECORATOR ) &&
		 ( pViewport->IsGeometryEnabled( GEOMETRY_TRANSLUCENT ) || pViewport->IsGeometryEnabled( GEOMETRY_GHOST ) ) )
	{
		RenderCollision( pViewport->IsGeometryEnabled( GEOMETRY_GHOST ) );
		RenderEmbeddingVoxels();
	}

	if ( pViewport->IsGeometryEnabled( GEOMETRY_TRANSLUCENT ) )
	{
		RenderTranslucent();
	}

	if ( pViewport->IsGeometryEnabled( GEOMETRY_GHOST ) )
	{
		RenderGhost();
	}

	if ( pViewport->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderBackFacingSurfaceHint();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render the item's primary opaque studio model
//-----------------------------------------------------------------------------
void CEditorItemBase::RenderOpaque( void )
{
	if ( drawItemAxes )
	{
		QVector3D vPos = GetPos() + QVector3D( 0.5f, 0.5f, 0.5f );
		DrawAxes( vPos, GetRight(), m_ivForward, m_ivUp );
	}

	QColor renderColor = GetRenderColor();
	GetViewport()->DrawDisplayListModel(
		GetModel( 0 ),
		renderColor,
		GetPos(),
		m_ivAng + IntVector3D::ApproximateQVector3D_Round( m_vFacingOffset ),
		RENDER_NAME_MODEL,
		m_ID,
		m_animation.GetSequence(),
		m_animation.GetCycle() );
}

//-----------------------------------------------------------------------------
// Purpose: Render translucent grid hints on back-facing chamber surfaces while dragging
//-----------------------------------------------------------------------------
void CEditorItemBase::RenderBackFacingSurfaceHint( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( m_selectState != SELECT_STATE_SOLE_SELECTION ||
		 ( g_nOpState != VWPT_PRESS_PIECE && g_nOpState != VWPT_PRESS_PIECE_LOCK ) ||
		 !pViewport->ShouldDrawItemBackfaceHint() )
	{
		return;
	}

	float flFadeScale = (float)( ( Plat_FloatTime() - m_flStartMoveTime - 0.1f ) / 0.1f );
	flFadeScale = clamp( flFadeScale, 0.0f, 1.0f );

	Orientation_t itemSurfaceSide = NormalSurface( m_ivUp );
	IntVector3D ivSelectionMins( 0, 0, 0 );
	IntVector3D ivSelectionMaxs = g_TestChamber.GetChamberSize() - IntVector3D( 1, 1, 1 );

	glDepthMask( false );
	glEnable( GL_BLEND );

	QColor outlineColor( 75, 75, 75, 255 );

	for ( int o = 0; o < ORIENTATION_COUNT; ++o )
	{
		const IntVector3D &ivNormal = g_ivSurfaceNormals[o];
		bool bMajorAxis = ( itemSurfaceSide == o );
		if ( !IsValidNormal( ivNormal ) )
			continue;

		IntVector3D ivMins = m_ivVoxelPos - ( IntVector3D( 1, 1, 1 ) * 3 );
		IntVector3D ivMaxs = m_ivVoxelPos + ( IntVector3D( 1, 1, 1 ) * 3 );

		if ( bMajorAxis )
		{
			ivMins = ivMins - ( ivNormal * IntVector3D::dotProduct( ivMins, ivNormal ) );
			ivMaxs = ivMaxs + ( ivNormal * IntVector3D::dotProduct( ivSelectionMaxs - m_ivVoxelPos, ivNormal ) );
		}

		ClampIntVector3D( ivSelectionMins, ivMins, ivSelectionMaxs );
		ClampIntVector3D( ivSelectionMins, ivMaxs, ivSelectionMaxs );

		IntVector3D ivX, ivY;
		GetXYonPlane( (Orientation_t)o, ivX, ivY );

		QVector3D vHalfUp = g_vSurfaceNormals[o] * 0.5f;
		QVector3D vHalfRight = ivX.ToQVector3D() * 0.5f;
		QVector3D vHalfForward = ivY.ToQVector3D() * 0.5f;

		QColor hintColor;
		if ( ivNormal.y() != 0 )
		{
			hintColor = QColor( 210, 230, 230, 255 );
		}
		else if ( ivNormal.z() != 0 )
		{
			hintColor = QColor( 190, 210, 230, 255 );
		}
		else
		{
			hintColor = QColor( 200, 220, 230, 255 );
		}

		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					IntVector3D ivVoxelPos( x, y, z );
					if ( !g_TestChamber.IsSolid( ivVoxelPos ) &&
						 g_TestChamber.IsSolid( ivVoxelPos - ivNormal ) &&
						 !pViewport->IsSurfaceVisible( ivVoxelPos, (Orientation_t)o ) )
					{
						IntVector3D ivItemVoxelPos = m_ivVoxelPos;
						float flExtraAlphaScale = 1.0f;
						if ( bMajorAxis )
						{
							int nNormalDist = IntVector3D::dotProduct( ivVoxelPos - ivItemVoxelPos, ivNormal );
							if ( nNormalDist != 0 )
							{
								ivItemVoxelPos += ivNormal * nNormalDist;
								flExtraAlphaScale = 0.5f;
							}
						}

						QVector3D vDist = GetCenterOnPlane( ivVoxelPos, (Orientation_t)o ) - GetCenterOnPlane( ivItemVoxelPos, (Orientation_t)o );
						float flAlpha = ( 1.0f - ( vDist.length() * 0.25f ) ) * ( flExtraAlphaScale * flFadeScale );
						flAlpha = clamp( flAlpha, 0.0f, 1.0f );
						if ( flAlpha != 0.0f )
						{
							int nAlpha = (int)( flAlpha * 64.0f );
							QVector3D vVoxelCenter = GetVoxelCenter( ivVoxelPos );
							QVector3D v0 = vVoxelCenter - vHalfUp + vHalfRight + vHalfForward;
							QVector3D v1 = vVoxelCenter - vHalfUp + vHalfRight - vHalfForward;
							QVector3D v2 = vVoxelCenter - vHalfUp - vHalfRight - vHalfForward;
							QVector3D v3 = vVoxelCenter - vHalfUp - vHalfRight + vHalfForward;

							outlineColor.setAlpha( nAlpha );
							DrawLineLoop( v0, v1, v2, v3, outlineColor, 3, 0 );

							hintColor.setAlpha( nAlpha );
							QVector3D quad[4] = { v0, v1, v2, v3 };
							DrawQuad( quad, hintColor );
						}
					}
				}
			}
		}
	}

	glDisable( GL_BLEND );
	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Render status icons (error badge and connection heart)
//-----------------------------------------------------------------------------
void CEditorItemBase::RenderIcons( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) &&
		 !GetViewport()->IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		m_renderErrorState.Render();
		m_renderConnectionHeart.Render();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render pulsing red collision boxes for invalid item placements
//-----------------------------------------------------------------------------
void CEditorItemBase::RenderCollision( bool bGhost )
{
	if ( IsValid() )
		return;

	QVector< IntVector3D > vCollisions;
	GetInvalidPositionsOfType( vCollisions );

	float flAlphaScale = bGhost ? 0.35f : 1.0f;
	QColor collisionColor( 255, 0, 0, 75 );
	collisionColor.setAlphaF( collisionColor.alphaF() * GetPulsingAlpha() * flAlphaScale );

	glDepthMask( false );

	for ( int i = 0; i < vCollisions.size(); ++i )
	{
		const IntVector3D &ivPos = vCollisions[i];
		int nSides = 0;
		for ( int j = 0; j < ORIENTATION_COUNT; ++j )
		{
			const IntVector3D &ivNormal = g_ivSurfaceNormals[j];
			if ( ( !g_TestChamber.ItemEmbedsAtVoxel( ivPos + ivNormal, this ) || g_TestChamber.IsSolid( ivPos + ivNormal ) ) &&
				 ( !g_TestChamber.IsSolid( ivPos ) || g_TestChamber.IsSolid( ivPos + ivNormal ) || bGhost ) &&
				 ( !g_TestChamber.IsSolid( ivPos ) || !g_TestChamber.IsSolid( ivPos + ivNormal ) ||
				   !g_TestChamber.ItemEmbedsAtVoxel( ivPos + ivNormal, this ) || !g_TestChamber.ItemEmbedsAtVoxel( ivPos, this ) ) )
			{
				nSides |= ( 1 << j );
			}
		}

		QVector3D vMins = ivPos.ToQVector3D();
		QVector3D vMaxs = vMins + QVector3D( 1.0f, 1.0f, 1.0f );
		DrawAABB( vMins, vMaxs, collisionColor, nSides );
	}

	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Render backface outlines around embedded voxels while dragging or invalid
//-----------------------------------------------------------------------------
void CEditorItemBase::RenderEmbeddingVoxels( void )
{
	if ( IsValid() &&
		 ( m_selectState != SELECT_STATE_SOLE_SELECTION ||
		   ( g_nOpState != VWPT_PRESS_PIECE && g_nOpState != VWPT_PRESS_PIECE_LOCK ) ) )
	{
		return;
	}

	QColor color = !IsValid()
		? QColor( 255, 0, 0, (int)( GetPulsingAlpha() * 200.0f ) )
		: QColor( 0, 0, 0, 60 );
	color.setAlphaF( color.alphaF() * 0.35f );

	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}

	CQP2EditorViewport *pViewport = GetViewport();
	for ( int i = 0; i < m_transformedCollisionVoxels.size(); ++i )
	{
		if ( m_transformedCollisionVoxels[i].IsEmbedded() )
		{
			for ( int side = 0; side < ORIENTATION_COUNT; ++side )
			{
				pViewport->DrawBackfaceOutline( m_transformedCollisionVoxels[i].m_ivPos, (Orientation_t)side, this, color );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render debug visualization for connection points and collision voxels
//-----------------------------------------------------------------------------
void CEditorItemBase::RenderDebugInfo( void )
{
	if ( !GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
		return;

	QColor validColor( 0, 0, 255, 255 );
	QColor connectedPointColor( 255, 255, 0, 255 );
	QColor invalidColor( 255, 0, 0, 255 );
	QColor signageOffsetColor( 255, 0, 255, 255 );

	glLoadName( RENDER_NAME_NONE );

	CBatchGeometryTriangle triangleBatch;
	const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &connectionPriorities = GetTransformedConnectionPriorities();

	for ( int nPriority = 0; nPriority < connectionPriorities.size(); ++nPriority )
	{
		const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &pointVector = connectionPriorities[nPriority];
		for ( int i = 0; i < pointVector.size(); ++i )
		{
			const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &point = pointVector[i];
			if ( !point.IsValidPosition() )
				continue;

			QColor renderColor = IsConnectionPointAvailable( nPriority, i )
				? validColor.lighter( 100 + nPriority * 20 )
				: connectedPointColor;

			IntVector3D ivUp = g_ivSurfaceNormals[point.m_start.m_planeSide];
			IntVector3D vRight, vForward;
			GetXYonPlane( point.m_start.m_planeSide, vRight, vForward );

			QVector3D vHalfForward = point.m_start.m_ivDir.ToQVector3D() * 0.45f * 0.125f;
			QVector3D vHalfRight = IntVector3D::crossProduct( point.m_start.m_ivDir, ivUp ).ToQVector3D() * 0.45f * 0.125f;
			QVector3D vOffSurface = ivUp.ToQVector3D() * 0.01f;

			// Start connection point arrow
			{
				QVector3D v0 = point.m_start.m_vPos + vOffSurface + vHalfForward;
				QVector3D v1 = point.m_start.m_vPos + vOffSurface - vHalfForward - vHalfRight;
				QVector3D v2 = point.m_start.m_vPos + vOffSurface - vHalfForward + vHalfRight;

				QColor startColor = g_TestChamber.IsValidAntLinePosition( point.m_start.m_ivVoxelPos, point.m_start.m_planeSide, point.m_start.m_vPos )
					? renderColor
					: invalidColor;

				QColor colors[5] = { startColor, startColor, startColor, startColor, startColor };
				QVector3D frontPositions[4] = { v0, v1, v2, v0 };
				QVector3D backPositions[4] = { v0, v2, v1, v0 };
				triangleBatch->Add( frontPositions, colors );
				triangleBatch->Add( backPositions, colors );
			}

			// Signage offset arrow
			{
				QVector3D v0 = point.m_start.m_vSignageOffset + vOffSurface + vHalfForward;
				QVector3D v1 = point.m_start.m_vSignageOffset + vOffSurface - vHalfForward - vHalfRight;
				QVector3D v2 = point.m_start.m_vSignageOffset + vOffSurface - vHalfForward + vHalfRight;

				QColor colors[5] = { signageOffsetColor, signageOffsetColor, signageOffsetColor, signageOffsetColor, signageOffsetColor };
				QVector3D frontPositions[4] = { v0, v1, v2, v0 };
				QVector3D backPositions[4] = { v0, v2, v1, v0 };
				triangleBatch->Add( frontPositions, colors );
				triangleBatch->Add( backPositions, colors );
			}

			// Offset connection point arrow
			{
				GetXYonPlane( point.m_offset.m_planeSide, vRight, vForward );
				ivUp = g_ivSurfaceNormals[point.m_offset.m_planeSide];

				vHalfForward = point.m_offset.m_ivDir.ToQVector3D() * 0.45f * 0.125f;
				vHalfRight = IntVector3D::crossProduct( point.m_offset.m_ivDir, ivUp ).ToQVector3D() * 0.45f * 0.125f;

				QVector3D v0 = point.m_offset.m_vPos + vOffSurface + vHalfForward;
				QVector3D v1 = point.m_offset.m_vPos + vOffSurface - vHalfForward - vHalfRight;
				QVector3D v2 = point.m_offset.m_vPos + vOffSurface - vHalfForward + vHalfRight;

				QColor offsetColor = g_TestChamber.IsValidAntLinePosition( point.m_offset.m_ivVoxelPos, point.m_offset.m_planeSide, point.m_offset.m_vPos )
					? renderColor
					: invalidColor;

				QColor colors[5] = { offsetColor, offsetColor, offsetColor, offsetColor, offsetColor };
				QVector3D frontPositions[4] = { v0, v1, v2, v0 };
				QVector3D backPositions[4] = { v0, v2, v1, v0 };
				triangleBatch->Add( frontPositions, colors );
				triangleBatch->Add( backPositions, colors );
			}
		}
	}

	CBatchGeometryQuad quadBatch;
	for ( int i = 0; i < m_transformedCollisionVoxels.size(); ++i )
	{
		const CEditorItemFactory::OccupiedVoxel &vox = m_transformedCollisionVoxels[i];
		QColor color;
		if ( vox.IsEmbedded() )
		{
			color = QColor( 175, 100, 255, 75 );
		}
		else if ( vox.IsAnchorPoint() )
		{
			color = QColor( 255, 25, 25, 150 );
		}
		else
		{
			color = QColor( 255, 100, 100, 75 );
		}

		const QVector< CEditorItemFactory::OccupiedSubSurface > &surfaces = vox.GetSurfaces();
		if ( surfaces.size() == 0 )
		{
			QVector3D vMins = vox.m_ivPos.ToQVector3D() + QVector3D( 0.05f, 0.05f, 0.05f );
			QVector3D vMaxs = vox.m_ivPos.ToQVector3D() + QVector3D( 1.0f, 1.0f, 1.0f ) - QVector3D( 0.05f, 0.05f, 0.05f );
			DrawAABB( vMins, vMaxs, color, 63 );
		}
		else
		{
			QColor renderColorBatch[5] = { color, color, color, color, color };
			for ( int j = 0; j < surfaces.size(); ++j )
			{
				const CEditorItemFactory::OccupiedSubSurface &surface = surfaces[j];
				QVector3D vOffset = vox.m_ivPos.ToQVector3D() + ( surface.m_ivPos.ToQVector3D() * 0.25f ) + QVector3D( 0.125f, 0.125f, 0.125f );
				QVector3D vUp = surface.m_ivNormal.ToQVector3D() * 0.45f * 0.25f;

				IntVector3D ivRight, ivForward;
				GetXYonPlane( NormalSurface( surface.m_ivNormal ), ivRight, ivForward );

				QVector3D vRight = ivRight.ToQVector3D() * 0.45f * 0.25f;
				QVector3D vForward = ivForward.ToQVector3D() * 0.45f * 0.25f;

				QVector3D v0 = vOffset - vUp + vForward + vRight;
				QVector3D v1 = vOffset - vUp + vForward - vRight;
				QVector3D v2 = vOffset - vUp - vForward - vRight;
				QVector3D v3 = vOffset - vUp - vForward + vRight;

				QVector3D frontPositions[4] = { v0, v1, v2, v3 };
				QVector3D backPositions[4] = { v0, v3, v2, v1 };
				quadBatch->Add( frontPositions, renderColorBatch );
				quadBatch->Add( backPositions, renderColorBatch );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Validate item and update error badge animation and sound cues
//-----------------------------------------------------------------------------
void CEditorItemBase::OnUpdate( void )
{
	Validate();

	if ( !IsValid() )
	{
		if ( g_nOpState != VWPT_PRESS_PIECE && g_nOpState != VWPT_PRESS_PIECE_LOCK )
		{
			if ( m_renderErrorState.GetAnimation() != ANIM_ICON_SHOW &&
				 m_renderErrorState.GetAnimation() != ANIM_ICON_IDLE )
			{
				m_renderErrorState.SetAnimation( ANIM_ICON_SHOW, false );
				m_renderErrorState.QueueAnimation( ANIM_ICON_IDLE, false );
				g_ItemManager.QueueErrorSound();
			}
		}
	}
	else
	{
		if ( m_renderErrorState.IsVisible() && m_renderErrorState.GetAnimation() != ANIM_ICON_HIDE )
		{
			m_renderErrorState.SetAnimation( ANIM_ICON_HIDE, true );
			g_ItemManager.QueueErrorCorrectedSound();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export this item's default VMF instance entity
//-----------------------------------------------------------------------------
void CEditorItemBase::Export( ExportLimitData_t &exportLimit, QString *pOutput )
{
	VMFInstanceDefault( this, exportLimit, pOutput, 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Flag warning if an unconnected item starts disabled/closed/retracted
//-----------------------------------------------------------------------------
void CEditorItemBase::CheckValidStartingState( void )
{
	g_ItemManager.ItemsNeedUpdating();

	SetInvalidFlag( INVALID_NO_CONNECTIONS, false );
	if ( GetInputCountForType( CONNECTION_STANDARD ) == 0 && CanTakeInputs() )
	{
		if ( GetPropertyValue( ITEM_PROPERTY_START_ENABLED ) == "0" ||
			 GetPropertyValue( ITEM_PROPERTY_START_DEPLOYED ) == "0" ||
			 GetPropertyValue( ITEM_PROPERTY_START_OPEN ) == "0" )
		{
			SetInvalidFlag( INVALID_NO_CONNECTIONS, true );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Whether the surface beneath this item can toggle portalability
//-----------------------------------------------------------------------------
bool CEditorItemBase::CanSurfaceChangePortalability( void ) const
{
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Respond to world/barrier geometry changes
//-----------------------------------------------------------------------------
void CEditorItemBase::OnWorldChanged( void )
{
	ReAnchorOntoBarrier();
}

//-----------------------------------------------------------------------------
// Purpose: Check if this item can accept input connections
//-----------------------------------------------------------------------------
bool CEditorItemBase::CanTakeInputs( bool bIgnoreCapacity )
{
	return ( bIgnoreCapacity || ( m_Inputs.size() != GetConnectionPointCount() && m_Inputs.size() != 8 ) ) &&
		   ( m_pItemData->m_inputStrings[0].m_strActivate.length() != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Check if this item can provide output connections
//-----------------------------------------------------------------------------
bool CEditorItemBase::CanGiveOutputs( bool bIgnoreCapacity )
{
	return ( bIgnoreCapacity || ( m_Outputs.size() != GetConnectionPointCount() && m_Outputs.size() != 8 ) ) &&
		   ( m_pItemData->m_outputStrings[0].m_strActivate.length() != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Check if this item can participate in any new connection
//-----------------------------------------------------------------------------
bool CEditorItemBase::CanConnect( void )
{
	return CanTakeInputs() || CanGiveOutputs();
}

//-----------------------------------------------------------------------------
// Purpose: Return world-space transformed collision voxels (recomputing if dirty)
//-----------------------------------------------------------------------------
const CEditorItemFactory::OccupiedVoxelVector *CEditorItemBase::GetTransformedCollisionVoxels( void )
{
	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}
	return &m_transformedCollisionVoxels;
}

//-----------------------------------------------------------------------------
// Purpose: Ensure collision voxels are transformed and register them in data model
//-----------------------------------------------------------------------------
void CEditorItemBase::UpdateCollisionTransforms( void )
{
	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}
	WriteCollisionToDataModel();
}

//-----------------------------------------------------------------------------
// Purpose: Check whether this item collides with pOther
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsCollidingWith( CEditorItemBase *pOther )
{
	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}

	for ( int i = 0; i < m_transformedCollisionVoxels.size(); ++i )
	{
		const CEditorItemFactory::OccupiedVoxel &vox = m_transformedCollisionVoxels[i];
		const QVector< CollisionEntry_t > *entries = g_TestChamber.GetVoxelExtraData( vox.m_ivPos ).GetCollisionEntries();
		if ( entries != NULL )
		{
			for ( int j = 0; j < entries->size(); ++j )
			{
				const CollisionEntry_t &collision = entries->at( j );
				if ( collision.m_pItem == pOther && vox.Intersects( *collision.m_pVox ) )
				{
					return true;
				}
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Collect voxel positions where this item has invalid collisions
//-----------------------------------------------------------------------------
void CEditorItemBase::GetInvalidPositions( QVector< IntVector3D > &vCollisions )
{
	GetInvalidPositionsOfType( vCollisions );
}

//-----------------------------------------------------------------------------
// Purpose: Populate vCollisions with colliding or unembedded invalid voxels
//-----------------------------------------------------------------------------
void CEditorItemBase::GetInvalidPositionsOfType( QVector< IntVector3D > &vCollisions )
{
	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}

	for ( int i = 0; i < m_transformedCollisionVoxels.size(); ++i )
	{
		const CEditorItemFactory::OccupiedVoxel &vox = m_transformedCollisionVoxels[i];
		const QVector< CollisionEntry_t > *entries = g_TestChamber.GetVoxelExtraData( vox.m_ivPos ).GetCollisionEntries();
		if ( entries != NULL )
		{
			for ( int j = 0; j < entries->size(); ++j )
			{
				const CollisionEntry_t &collision = entries->at( j );
				if ( collision.m_pItem == this )
				{
					if ( collision.m_pVox->IsEmbedded() && !g_TestChamber.IsSolid( vox.m_ivPos ) )
					{
						vCollisions.push_back( vox.m_ivPos );
					}
				}
				else if ( vox.Intersects( *collision.m_pVox ) )
				{
					vCollisions.push_back( vox.m_ivPos );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Transform template collision voxels and sub-surfaces into world space
//-----------------------------------------------------------------------------
void CEditorItemBase::TransformCollisionVoxelStandard( CEditorItemFactory::OccupiedVoxelVector &voxels )
{
	const CEditorItemFactory::OccupiedVoxelVector *pMyOccVox = &m_pItemData->m_collisionVoxels;
	QMatrix4x4 matrix;
	VectorMatrix( m_ivForward, m_ivUp, matrix );

	for ( int i = 0; i < pMyOccVox->size(); ++i )
	{
		const CEditorItemFactory::OccupiedVoxel &occupiedVoxel = pMyOccVox->at( i );
		CEditorItemFactory::OccupiedVoxel occVox;
		occVox.Init( occupiedVoxel );
		occVox.m_ivPos = m_ivVoxelPos + ( matrix * occupiedVoxel.m_ivPos );

		const QVector< CEditorItemFactory::OccupiedSubSurface > &surfaces = occupiedVoxel.GetSurfaces();
		for ( int j = 0; j < surfaces.size(); ++j )
		{
			IntVector3D ivNormal = matrix * surfaces[j].m_ivNormal;
			QVector3D vPos = surfaces[j].m_ivPos.ToQVector3D();

			vPos = ( matrix * ( vPos - QVector3D( 1.5f, 1.5f, 1.5f ) ) ) + QVector3D( 1.5f, 1.5f, 1.5f );
			if ( QVector3D::dotProduct( m_vecLocalPos, m_ivUp.ToQVector3D() ) > ( 1.0f / 3.0f ) )
			{
				vPos += m_ivUp.ToQVector3D();
			}

			occVox.AddSubSurface( IntVector3D::ApproximateQVector3D_Round( vPos ), ivNormal );
		}

		voxels.push_back( occVox );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recompute transformed collision voxels using the standard transform
//-----------------------------------------------------------------------------
void CEditorItemBase::RecomputeCollisionVoxels( void )
{
	CEditorItemFactory::OccupiedVoxelVector voxels;
	TransformCollisionVoxelStandard( voxels );
	SetTransformedCollisionVoxels( voxels );
}

//-----------------------------------------------------------------------------
// Purpose: Register this item's transformed collision voxels in the chamber grid
//-----------------------------------------------------------------------------
void CEditorItemBase::WriteCollisionToDataModel( void )
{
	if ( !m_bMarkedAsDeleted )
	{
		for ( int i = 0; i < m_transformedCollisionVoxels.size(); ++i )
		{
			CollisionEntry_t collision;
			collision.m_pItem = this;
			collision.m_pVox = &m_transformedCollisionVoxels[i];
			g_TestChamber.AddCollisionEntry( m_transformedCollisionVoxels[i].m_ivPos, collision );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Store transformed collision voxels and clear dirty flag
//-----------------------------------------------------------------------------
void CEditorItemBase::SetTransformedCollisionVoxels( const CEditorItemFactory::OccupiedVoxelVector &voxels )
{
	m_bCollisioVoxelsNeedTransform = false;
	m_transformedCollisionVoxels = voxels;
}

//-----------------------------------------------------------------------------
// Purpose: Return transformed connection point priority buckets (recomputing if dirty)
//-----------------------------------------------------------------------------
const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &CEditorItemBase::GetTransformedConnectionPriorities( void )
{
	if ( m_bConnectionPointsNeedTransform )
	{
		m_transformedConnectionPriorities.clear();
		RecomputeConnectionPoints();
	}
	return m_transformedConnectionPriorities;
}

//-----------------------------------------------------------------------------
// Purpose: Store transformed connection points for a priority level
//-----------------------------------------------------------------------------
void CEditorItemBase::SetTransformedConnectionPoints( const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &points, int nPriority )
{
	if ( m_transformedConnectionPriorities.size() <= nPriority )
	{
		m_transformedConnectionPriorities.resize( nPriority + 1 );
	}

	m_transformedConnectionPriorities[nPriority].clear();

	if ( !m_bMarkedAsDeleted )
	{
		for ( int i = 0; i < points.size(); ++i )
		{
			m_transformedConnectionPriorities[nPriority].push_back( points[i] );
		}
	}

	m_bConnectionPointsNeedTransform = false;
}

//-----------------------------------------------------------------------------
// Purpose: Transform template connection points into chamber surface coordinates
//-----------------------------------------------------------------------------
void CEditorItemBase::RecomputeConnectionPoints( void )
{
	QMatrix4x4 matrix;
	VectorMatrix( m_ivForward, m_ivUp, matrix );
	QVector3D vCenterOnPlane = GetCenterOnPlane( m_ivVoxelPos, m_ivUp );

	for ( int nPriority = 0; nPriority < m_pItemData->m_connectionPriorities.size(); ++nPriority )
	{
		const CEditorItemFactory::ItemConnectionPointVector_t &pointVector = m_pItemData->m_connectionPriorities[nPriority];
		CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t transformedPointVector( pointVector.size() );

		for ( int nPointIndex = 0; nPointIndex < pointVector.size(); ++nPointIndex )
		{
			const CEditorItemFactory::ItemConnectionPoint_t &srcPoint = pointVector[nPointIndex];
			CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &point = transformedPointVector[nPointIndex];

			point.m_nGroupID = srcPoint.m_nGroupID;
			point.m_pConnectedItem = NULL;

			QVector3D vOffsetFromItem = srcPoint.m_vPos;
			vOffsetFromItem = QVector3D( vOffsetFromItem.x() * 0.125f - 0.4375f, vOffsetFromItem.y() * 0.125f - 0.4375f, vOffsetFromItem.z() * 0.125f );
			vOffsetFromItem = ( matrix * vOffsetFromItem ) + m_vecLocalPos;
			point.m_start.m_vPos = vCenterOnPlane + vOffsetFromItem;

			QVector3D vSignageOffset = srcPoint.m_vSignageOffset;
			vSignageOffset = QVector3D( vSignageOffset.x() * 0.125f - 0.4375f, vSignageOffset.y() * 0.125f - 0.4375f, vSignageOffset.z() * 0.125f );
			vSignageOffset = ( matrix * vSignageOffset ) + m_vecLocalPos;
			point.m_start.m_vSignageOffset = vCenterOnPlane + vSignageOffset;

			IntVector3D ivDir = matrix * srcPoint.m_ivDir;
			point.m_start.m_ivDir = ivDir;

			float flDistAwayFromCenter = QVector3D::dotProduct( vOffsetFromItem, ( -point.m_start.m_ivDir ).ToQVector3D() ) + 0.5f;
			float flFloorDist = floorf( flDistAwayFromCenter );
			point.m_start.m_ivVoxelPos = m_ivVoxelPos - ( point.m_start.m_ivDir * (int)flFloorDist );
			point.m_start.m_planeSide = NormalSurface( m_ivUp );

			if ( flDistAwayFromCenter > 1.0f )
			{
				float flDistOntoWall = flDistAwayFromCenter - flFloorDist;
				if ( g_TestChamber.IsSolid( point.m_start.m_ivVoxelPos ) )
				{
					QVector3D vOffsetUpWall = point.m_start.m_ivDir.ToQVector3D() + m_ivUp.ToQVector3D();
					point.m_start.m_vPos += vOffsetUpWall * flDistOntoWall;
					point.m_start.m_vSignageOffset += vOffsetUpWall * ( flDistOntoWall + 0.125f );
					point.m_start.m_ivDir = -m_ivUp;
					point.m_start.m_ivVoxelPos = point.m_start.m_ivVoxelPos + ivDir;
					point.m_start.m_planeSide = NormalSurface( ivDir );
				}
				else if ( !g_TestChamber.IsSolid( point.m_start.m_ivVoxelPos - m_ivUp ) )
				{
					QVector3D vOffsetDownWall = point.m_start.m_ivDir.ToQVector3D() - m_ivUp.ToQVector3D();
					point.m_start.m_vPos += vOffsetDownWall * flDistOntoWall;
					point.m_start.m_vSignageOffset += vOffsetDownWall * ( flDistOntoWall + 0.125f );
					point.m_start.m_ivDir = m_ivUp;
					point.m_start.m_ivVoxelPos = point.m_start.m_ivVoxelPos - m_ivUp;
					point.m_start.m_planeSide = NormalSurface( -ivDir );
				}

				point.m_offset.m_ivDir = point.m_start.m_ivDir;
				point.m_offset.m_ivVoxelPos = point.m_start.m_ivVoxelPos;
				point.m_offset.m_planeSide = point.m_start.m_planeSide;
				point.m_offset.m_vPos = point.m_start.m_vPos - ( point.m_start.m_ivDir.ToQVector3D() * 0.375f );
			}
			else
			{
				float flDistFromSurface = QVector3D::dotProduct(
					point.m_start.m_vPos - point.m_start.m_ivVoxelPos.ToQVector3D(),
					GetPositiveNormal( point.m_start.m_ivDir ).ToQVector3D() );

				if ( IsPositiveNormal( -point.m_start.m_ivDir ) )
				{
					flDistFromSurface = 1.0f - flDistFromSurface;
				}

				float flDistFromPointToOffsetPos = flDistFromSurface + 0.0625f;
				point.m_offset.m_vPos = point.m_start.m_vPos - ( point.m_start.m_ivDir.ToQVector3D() * flDistFromPointToOffsetPos );

				IntVector3D ivNextVoxel = m_ivVoxelPos - ivDir;
				if ( g_TestChamber.IsSolid( ivNextVoxel ) )
				{
					point.m_offset.m_vPos += ( point.m_start.m_ivDir.ToQVector3D() + m_ivUp.ToQVector3D() ) * 0.0625f;
					point.m_offset.m_ivDir = -m_ivUp;
					point.m_offset.m_ivVoxelPos = point.m_start.m_ivVoxelPos;
					point.m_offset.m_planeSide = NormalSurface( ivDir );
				}
				else if ( g_TestChamber.IsSolid( ivNextVoxel - m_ivUp ) )
				{
					point.m_offset.m_ivDir = point.m_start.m_ivDir;
					point.m_offset.m_ivVoxelPos = ivNextVoxel;
					point.m_offset.m_planeSide = point.m_start.m_planeSide;
				}
				else
				{
					point.m_offset.m_vPos += ( point.m_start.m_ivDir.ToQVector3D() - m_ivUp.ToQVector3D() ) * 0.0625f;
					point.m_offset.m_ivDir = m_ivUp;
					point.m_offset.m_ivVoxelPos = ivNextVoxel - m_ivUp;
					point.m_offset.m_planeSide = NormalSurface( -ivDir );
				}
			}

			if ( !g_TestChamber.IsValidAntLinePosition( point.m_start.m_ivVoxelPos, point.m_start.m_planeSide, point.m_start.m_vPos ) )
			{
				QVector3D vOffset = ( -point.m_start.m_ivDir ).ToQVector3D() * 0.125f;
				point.m_start.m_vPos += vOffset;
				point.m_start.m_vSignageOffset += vOffset;
			}
		}

		SetTransformedConnectionPoints( transformedPointVector, nPriority );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Save extra item-specific keys to KeyValues
//-----------------------------------------------------------------------------
void CEditorItemBase::SaveExtraData( CKeyValues *pItemKey ) const
{
	pItemKey->SetVector( "Facing", m_vFacingOffset );
	pItemKey->SetInt( "ConnectionVisiblity", (int)m_eConnectionVisibility );
}

//-----------------------------------------------------------------------------
// Purpose: Load extra item-specific keys from KeyValues
//-----------------------------------------------------------------------------
void CEditorItemBase::LoadExtraData( CKeyValues *pItemKey )
{
	m_vFacingOffset = pItemKey->GetVector( "Facing" );
	m_eConnectionVisibility = (ConnectionVisibility_t)pItemKey->GetInt( "ConnectionVisiblity", 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Search barrier/bridge/platform items for a valid anchoring surface
//-----------------------------------------------------------------------------
bool CEditorItemBase::FindNearestBarrier( float *pflOffset )
{
	if ( !m_pItemData->m_bCanAnchorOnBarriers )
		return false;

	float flOffset = 0.0f;
	bool bIsOnBarrier = false;

	QVector< CEditorItemBase * > items;
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_BARRIER" ), items );
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_LIGHT_BRIDGE" ), items );
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_PANEL_CLEAR" ), items );
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_PANEL_ANGLED" ), items );
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_PISTON_PLATFORM" ), items );
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_RAIL_PLATFORM" ), items );

	int fCollisionFlags = COLLIDE_SOLID | COLLIDE_BRIDGE | COLLIDE_GLASS | COLLIDE_GRATING;

	for ( int i = 0; i < items.size() && !bIsOnBarrier; ++i )
	{
		bool bHasSurface = items[i]->ItemSurfaceBetweenVoxels( m_ivVoxelPos, m_ivVoxelPos - m_ivUp, flOffset, fCollisionFlags );
		float flLocalOffset = QVector3D::dotProduct( m_vecLocalPos, m_ivUp.ToQVector3D() );
		bIsOnBarrier = ( qAbs( flOffset - flLocalOffset ) <= 0.5f ) && bHasSurface;
	}

	if ( pflOffset != NULL && bIsOnBarrier )
	{
		*pflOffset = flOffset;
	}

	return bIsOnBarrier;
}

//-----------------------------------------------------------------------------
// Purpose: Check if this item is currently anchored onto a barrier surface
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsAnchoredOntoBarrier( void )
{
	return FindNearestBarrier();
}

//-----------------------------------------------------------------------------
// Purpose: Recompute local position offset to stay anchored onto a barrier
//-----------------------------------------------------------------------------
void CEditorItemBase::ReAnchorOntoBarrier( void )
{
	if ( !m_pItemData->m_bCanAnchorOnBarriers )
		return;

	float flOffset = 0.0f;
	if ( FindNearestBarrier( &flOffset ) )
	{
		m_vecLocalPos = m_ivUp.ToQVector3D() * flOffset;
	}
	else
	{
		m_vecLocalPos = QVector3D( 0.0f, 0.0f, 0.0f );
	}

	InvalidateTransforms();
}

//-----------------------------------------------------------------------------
// Purpose: Export embedding hull and embed face solids for embedded items
//-----------------------------------------------------------------------------
void CEditorItemBase::ExportWorldSolidsForItem( ExportLimitData_t &exportLimit, QString *pOutput )
{
	if ( m_bCollisioVoxelsNeedTransform )
	{
		RecomputeCollisionVoxels();
	}

	bool bHasEmbeds = false;
	for ( int i = 0; i < m_transformedCollisionVoxels.size() && !bHasEmbeds; ++i )
	{
		bHasEmbeds = m_transformedCollisionVoxels[i].IsEmbedded();
	}

	if ( !bHasEmbeds )
		return;

	GenerateEmbeddingHull( this, exportLimit, pOutput );

	if ( m_pItemData->m_embedFaceSolids.size() <= 0 )
		return;

	IntVector3D ivVoxelCenter = ( m_ivVoxelPos - m_ivUp ) * 128;
	Orientation_t side = NormalSurface( m_ivUp );

	bool bSmallGrid = g_TestChamber.IsGoo( m_ivVoxelPos + g_ivSurfaceNormals[side] );
	if ( g_TestChamber.HasSmallGridItem( m_ivVoxelPos, side ) )
	{
		bSmallGrid = true;
	}

	IntVector3D ivOffset( 64.0f, 64.0f, 64.0f );
	QMatrix4x4 matrix;
	VectorMatrix( m_ivForward, m_ivUp, matrix );
	IntVector3D ivForward = matrix * IntVector3D( 0, 1, 0 );

	for ( int i = 0; i < m_pItemData->m_embedFaceSolids.size(); ++i )
	{
		const CEditorItemFactory::EmbedSolid &embedSolid = m_pItemData->m_embedFaceSolids[i];

		IntVector3D ivGameCenter = embedSolid.m_ivCenter;
		ivGameCenter -= ivOffset;
		ivGameCenter = matrix * ivGameCenter;
		ivGameCenter += ivOffset;
		ivGameCenter += ivVoxelCenter;

		QVector3D vBrushVoxelPos = ( ( ivGameCenter.ToQVector3D() + ( m_ivUp.ToQVector3D() * 64.0f ) ) - QVector3D( 64.0f, 64.0f, 64.0f ) ) * ( 1.0f / 128.0f );
		IntVector3D ivBrushVoxelPos = IntVector3D::FromQVector3D( vBrushVoxelPos );

		bool bPortalable = g_TestChamber.IsPortalableSide( ivBrushVoxelPos, side );
		QString strMaterial;
		if ( bSmallGrid )
		{
			strMaterial = g_TestChamber.GetSurfaceMaterial( side, false, GRID_4x4 );
		}
		else
		{
			strMaterial = g_TestChamber.GetSurfaceMaterial( side, bPortalable, embedSolid.m_Grid );
		}

		CExportSolid beveledSolid;
		GenerateEmbeddingHullSolid( ivGameCenter, m_ivUp, ivForward, embedSolid.m_ivDimensions, strMaterial, m_ivVoxelPos - m_ivUp, beveledSolid );
		beveledSolid.Export( exportLimit, pOutput );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export face overlays defined on this item's ItemData
//-----------------------------------------------------------------------------
void CEditorItemBase::ExportOverlays( ExportLimitData_t &exportLimit, QString *pOutput )
{
	if ( m_pItemData->m_faceOverlays.size() <= 0 )
		return;

	IntVector3D ivVoxelCorner = m_ivVoxelPos * 128;
	IntVector3D ivOffset( 64.0f, 64.0f, 64.0f );
	QMatrix4x4 matrix;
	VectorMatrix( m_ivForward, m_ivUp, matrix );

	for ( int i = 0; i < m_pItemData->m_faceOverlays.size(); ++i )
	{
		IntVector3D ivGameCenter = m_pItemData->m_faceOverlays[i].m_ivCenter;
		ivGameCenter -= ivOffset;
		ivGameCenter = matrix * ivGameCenter;
		ivGameCenter += ivOffset;
		ivGameCenter += ivVoxelCorner;

		VMFOverlay( m_pItemData->m_faceOverlays[i], ivGameCenter, m_ivUp, m_ivForward, QVector2D( 1.0f, 1.0f ), exportLimit, pOutput );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Advance item and icon renderable animations
//-----------------------------------------------------------------------------
void CEditorItemBase::UpdateAnimations( void )
{
	m_animation.UpdateAnimation();
	m_renderErrorState.UpdateAnimation();
	m_renderConnectionHeart.UpdateAnimation();
}

//-----------------------------------------------------------------------------
// Purpose: Map logical AnimationSequence_t to the current subtype's model sequence
//-----------------------------------------------------------------------------
int CEditorItemBase::GetSequenceFromAnimation( AnimationSequence_t anim )
{
	return m_pItemData->m_SubTypes[m_nCurrentSubType].m_animToSequences[anim];
}

//-----------------------------------------------------------------------------
// Purpose: Immediately play an animation sequence on this item
//-----------------------------------------------------------------------------
void CEditorItemBase::SetAnimation( AnimationSequence_t anim )
{
	m_animation.SetSequence( GetSequenceFromAnimation( anim ) );
}

//-----------------------------------------------------------------------------
// Purpose: Replace queued animations with anim
//-----------------------------------------------------------------------------
void CEditorItemBase::QueueNextAnimation( AnimationSequence_t anim )
{
	m_animation.QueueNextSequence( GetSequenceFromAnimation( anim ) );
}

//-----------------------------------------------------------------------------
// Purpose: Append anim to the animation queue
//-----------------------------------------------------------------------------
void CEditorItemBase::QueueAnimation( AnimationSequence_t anim )
{
	m_animation.QueueSequence( GetSequenceFromAnimation( anim ) );
}

//-----------------------------------------------------------------------------
// Purpose: Reverse-lookup the active AnimationSequence_t from current model sequence
//-----------------------------------------------------------------------------
AnimationSequence_t CEditorItemBase::GetAnimation( void ) const
{
	int nSequence = m_animation.GetSequence();
	for ( int i = 0; i < ANIM_COUNT; ++i )
	{
		if ( m_pItemData->m_SubTypes[m_nCurrentSubType].m_animToSequences[i] == nSequence )
		{
			return (AnimationSequence_t)i;
		}
	}
	return ANIM_COUNT;
}

//-----------------------------------------------------------------------------
// Purpose: Set animation on the connection heart icon renderable
//-----------------------------------------------------------------------------
void CEditorItemBase::SetHeartAnimation( AnimationSequence_t anim, bool bHideAfter )
{
	m_renderConnectionHeart.SetAnimation( anim, bHideAfter );
}

//-----------------------------------------------------------------------------
// Purpose: Queue animation on the connection heart icon renderable
//-----------------------------------------------------------------------------
void CEditorItemBase::QueueHeartAnimation( AnimationSequence_t anim, bool bHideAfter )
{
	m_renderConnectionHeart.QueueAnimation( anim, bHideAfter );
}

//-----------------------------------------------------------------------------
// Purpose: Claim a connection point and promote sibling points in the same group
//-----------------------------------------------------------------------------
void CEditorItemBase::ConnectItemToConnectionPoint( CEditorItemBase *pItem, int nPriority, int nPointIndex )
{
	CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &point = m_transformedConnectionPriorities[nPriority][nPointIndex];
	point.m_pConnectedItem = pItem;
	int nGroupID = point.m_nGroupID;

	for ( int i = 1; i < m_transformedConnectionPriorities.size(); ++i )
	{
		for ( int j = 0; j < m_transformedConnectionPriorities[i].size(); )
		{
			if ( ( i == nPriority && j == nPointIndex ) || m_transformedConnectionPriorities[i][j].m_nGroupID != nGroupID )
			{
				++j;
			}
			else
			{
				CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t movingPoint = m_transformedConnectionPriorities[i][j];
				m_transformedConnectionPriorities[i - 1].push_back( movingPoint );
				m_transformedConnectionPriorities[i].remove( j );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Count total transformed connection points across all priorities
//-----------------------------------------------------------------------------
int CEditorItemBase::GetConnectionPointCount( void )
{
	int nCount = 0;
	const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &connectionPriorities = GetTransformedConnectionPriorities();
	for ( int i = 0; i < connectionPriorities.size(); ++i )
	{
		nCount += connectionPriorities[i].size();
	}
	return nCount;
}

//-----------------------------------------------------------------------------
// Purpose: Check if a connection point at (nPriority, nPointIndex) is unclaimed
//-----------------------------------------------------------------------------
bool CEditorItemBase::IsConnectionPointAvailable( int nPriority, int nPointIndex )
{
	return nPriority < m_transformedConnectionPriorities.size() &&
		   nPointIndex < m_transformedConnectionPriorities[nPriority].size() &&
		   m_transformedConnectionPriorities[nPriority][nPointIndex].m_pConnectedItem == NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Switch item subtype and update animation controller model handle
//-----------------------------------------------------------------------------
void CEditorItemBase::SetSubType( int nSubType )
{
	m_nCurrentSubType = nSubType;
	m_animation.SetModelHandle( GetModel( 0 ).nRenderModel );
}

//-----------------------------------------------------------------------------
// Purpose: Get current item subtype index
//-----------------------------------------------------------------------------
int CEditorItemBase::GetSubType( void ) const
{
	return m_nCurrentSubType;
}

//-----------------------------------------------------------------------------
// Purpose: Emit an item-specific sound event for the current subtype
//-----------------------------------------------------------------------------
void CEditorItemBase::EmitSound( ItemSoundEvent_t soundEvent )
{
	if ( m_pItemData->m_SubTypes[m_nCurrentSubType].m_strSounds[soundEvent].length() != 0 )
	{
		g_ItemManager.EmitSound( m_pItemData->m_SubTypes[m_nCurrentSubType].m_strSounds[soundEvent] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get connection visibility mode (antline, signage, or none)
//-----------------------------------------------------------------------------
ConnectionVisibility_t CEditorItemBase::GetConnectionVisibility( void ) const
{
	return m_eConnectionVisibility;
}

//-----------------------------------------------------------------------------
// Purpose: Set connection visibility mode
//-----------------------------------------------------------------------------
void CEditorItemBase::SetConnectionVisibility( ConnectionVisibility_t eConnectionVisibility )
{
	m_eConnectionVisibility = eConnectionVisibility;
}
