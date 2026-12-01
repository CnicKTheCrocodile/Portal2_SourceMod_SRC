//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Cube editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemcube.h"
#include "itemcubedropper.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "itemvmfexport.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemCube::CItemCube( void )
	: m_pDropper( NULL )
	, m_bDropperEnabled( false )
	, m_ivLandingVoxel( 0, 0, 0 )
	, m_flLandingOffset( 0.0f )
	, m_bLandsEarly( false )
{
	IntVector3D ivRight;
	IntVector3D ivUp;
	GetXYonPlane( NormalSurface( m_ivUp ), ivRight, ivUp );
	ivRight = ( IntVector3D::dotProduct( ivRight, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? ivRight : -ivRight;
	ivUp = ( IntVector3D::dotProduct( ivUp, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? ivUp : -ivUp;

	for ( int i = 0; i < 4; ++i )
	{
		m_fallingCollisionTestVoxels[i].AddCollisionFlag( COLLIDE_EVERYTHING );
		for ( int j = 1; j < 3; ++j )
		{
			for ( int k = 1; k < 3; ++k )
			{
				m_fallingCollisionTestVoxels[i].MarkEntirePosition( m_ivUp * i + ivRight * j + ivUp * k );
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemCube::~CItemCube( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::Copy( const CEditorItemBase *pItem )
{
	CEditorItemBase::Copy( pItem );

	const CItemCube *pOther = static_cast< const CItemCube * >( pItem );
	m_pDropper->CopyItemData( pOther->m_pDropper );
	m_bDropperEnabled = pOther->m_bDropperEnabled;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::CreateSubItems( void )
{
	m_pDropper = CreateCubeDropper();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemCube::IsFullyFormed( void ) const
{
	return ( m_pDropper != NULL );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();

	if ( m_pDropper != NULL )
	{
		m_pDropper->m_bEnabled = false;
		m_pDropper->DeleteAllConnectionsOfType( CONNECTION_STANDARD );

		CAddObject *pRemoveObject = new CAddObject( false, m_pDropper );
		CActionFactory::Get()->AddAction( pRemoveObject );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::OnUnDeleted( void )
{
	CEditorItemBase::OnUnDeleted();

	if ( m_pDropper != NULL )
	{
		m_pDropper->m_bEnabled = m_bDropperEnabled;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	switch ( propertyType )
	{
	case ITEM_PROPERTY_CUBE_TYPE:
		if ( m_pDropper != NULL && m_pDropper->GetPropertyValue( propertyType ) != strNewValue )
		{
			m_pDropper->SetPropertyValue( propertyType, strNewValue, true );
		}
		break;

	case ITEM_PROPERTY_DROPPER_ENABLED:
	case ITEM_PROPERTY_AUTO_DROP_CUBE:
	case ITEM_PROPERTY_AUTO_RESPAWN_CUBE:
		{
			if ( m_pDropper != NULL && m_pDropper->GetPropertyValue( propertyType ) != strNewValue )
			{
				m_pDropper->SetPropertyValue( propertyType, strNewValue, true );
			}

			bool bOldDropperEnabled = m_bDropperEnabled;
			m_bDropperEnabled = ( m_pDropper->GetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED ) == "1" );
			if ( bOldDropperEnabled != m_bDropperEnabled )
			{
				AnimationSequence_t anim = GetAnimation();
				AnimationSequence_t nextAnim;

				if ( m_bDropperEnabled )
				{
					if ( anim == ANIM_EDITING_ACTIVATE ||
						 anim == ANIM_FALLING_EDITING_ACTIVATE ||
						 anim == ANIM_GROUND_TO_FALLING_EDITING ||
						 anim == ANIM_FALLING_TO_GROUND_EDITING )
					{
						nextAnim = ANIM_GROUND_TO_FALLING_EDITING;
					}
					else
					{
						nextAnim = ANIM_GROUND_TO_FALLING;
					}
				}
				else
				{
					if ( anim == ANIM_EDITING_ACTIVATE ||
						 anim == ANIM_FALLING_EDITING_ACTIVATE ||
						 anim == ANIM_GROUND_TO_FALLING_EDITING ||
						 anim == ANIM_FALLING_TO_GROUND_EDITING )
					{
						nextAnim = ANIM_FALLING_TO_GROUND_EDITING;
					}
					else
					{
						nextAnim = ANIM_FALLING_TO_GROUND;
					}
				}

				m_animation.ClearSequenceQueue();
				if ( RemapAnimation( nextAnim ) != anim )
				{
					QueueAnimation( nextAnim );
				}
			}
		}
		break;

	default:
		break;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
HandleType_t CItemCube::GetHandleType( void ) const
{
	if ( m_bDropperEnabled )
	{
		return HANDLE_NONE;
	}

	if ( GetPropertyValue( ITEM_PROPERTY_CUBE_TYPE ).toInt() == CUBE_REFLECTOR )
	{
		return HANDLE_36_DIRECTIONS;
	}

	return m_pItemData->m_handleType;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
AnimationSequence_t CItemCube::RemapAnimation( AnimationSequence_t anim ) const
{
	if ( m_bDropperEnabled )
	{
		switch ( anim )
		{
		case ANIM_IDLE:
			return ANIM_FALLING_IDLE;
		case ANIM_EDITING_ACTIVATE:
			return ANIM_FALLING_EDITING_ACTIVATE;
		case ANIM_EDITING_DEACTIVATE:
			return ANIM_FALLING_EDITING_DEACTIVATE;
		default:
			break;
		}
	}

	return anim;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::QueueAnimation( AnimationSequence_t anim )
{
	CEditorItemBase::QueueAnimation( RemapAnimation( anim ) );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::SetAnimation( AnimationSequence_t anim )
{
	CEditorItemBase::SetAnimation( RemapAnimation( anim ) );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( !m_bDropperEnabled )
	{
		int nCubeType = GetPropertyValue( ITEM_PROPERTY_CUBE_TYPE ).toInt();
		VMFInstanceDefault( this, limit, pStrExport, nCubeType );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CItemCubeDropper *CItemCube::CreateCubeDropper( void )
{
	IntVector3D ivOppositeAngles( 0, 180, 180 );
	IntVector3D ivOppositePos;
	g_TestChamber.PieceAcrossFrom( this, &ivOppositePos, COLLIDE_NOTHING, false );

	CEditorItemBase *pDropper = g_ItemManager.CreateItem( QString( "ITEM_DROPPER_CUBE" ), ivOppositePos, ivOppositeAngles );
	if ( ivOppositePos == GetVoxelPos() )
	{
		g_TestChamber.PieceAcrossFrom( pDropper, &ivOppositePos, COLLIDE_EVERYTHING, false );
		SetValidPos( ivOppositePos, GetUp() );
	}

	pDropper->SetPropertyValue( ITEM_PROPERTY_CUBE_TYPE, GetPropertyValue( ITEM_PROPERTY_CUBE_TYPE ), true );

	CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, pDropper, CONNECTION_BOX_DROPPER, false, true );

	CAddObject *pAddObject = new CAddObject( true, pDropper );
	CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

	CActionFactory::Get()->AddAction( pAddObject );
	CActionFactory::Get()->AddAction( pPlaceConnection );

	pDropper->Validate();

	pDropper->SetPropertyValue( ITEM_PROPERTY_AUTO_DROP_CUBE, m_Properties[ITEM_PROPERTY_AUTO_DROP_CUBE], false );
	pDropper->SetPropertyValue( ITEM_PROPERTY_AUTO_RESPAWN_CUBE, m_Properties[ITEM_PROPERTY_AUTO_RESPAWN_CUBE], false );
	pDropper->SetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED, m_Properties[ITEM_PROPERTY_DROPPER_ENABLED], true );
	SetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED, m_Properties[ITEM_PROPERTY_DROPPER_ENABLED], true );

	return static_cast< CItemCubeDropper * >( pDropper );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::FindLandingVoxel( void )
{
	m_bLandsEarly = false;
	m_flLandingOffset = 0.0f;

	if ( m_pDropper == NULL )
	{
		return;
	}

	const IntVector3D &ivStartPos = m_pDropper->GetVoxelPos();
	const IntVector3D &ivEndPos = m_ivVoxelPos;

	IntVector3D ivTestPos( ivStartPos );
	IntVector3D ivDir = ivEndPos - ivStartPos;
	if ( ivDir.isNull() )
	{
		return;
	}

	ivDir.normalizeInPlace();
	m_bLandsEarly = false;

	while ( ivTestPos != ivEndPos + ivDir )
	{
		const ExtraVoxelData_t &voxData = g_TestChamber.GetVoxelExtraData( ivTestPos );
		const QVector< CollisionEntry_t > *pCollisionEntries = voxData.GetCollisionEntries();
		if ( pCollisionEntries != NULL )
		{
			for ( int entry = 0; entry < pCollisionEntries->size(); ++entry )
			{
				const CollisionEntry_t &collision = pCollisionEntries->at( entry );
				if ( collision.m_pItem == this || collision.m_pItem == m_pDropper )
				{
					continue;
				}

				const CEditorItemFactory::OccupiedVoxel *vox = collision.m_pVox;
				for ( int i = 3; i >= 0; --i )
				{
					m_fallingCollisionTestVoxels[i].m_ivPos = ivTestPos;
					if ( m_fallingCollisionTestVoxels[i].Intersects( *vox ) )
					{
						m_flLandingOffset = (float)i * 0.25f;
						m_ivLandingVoxel = ivTestPos;
						m_bLandsEarly = true;
						return;
					}
				}
			}
		}

		ivTestPos += ivDir;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::MoveDropper( void )
{
	if ( m_pDropper != NULL )
	{
		IntVector3D ivOpposite;
		g_TestChamber.PieceAcrossFrom( this, &ivOpposite, COLLIDE_NOTHING, false );

		CMoveObject *pMove = new CMoveObject( m_pDropper, false );
		m_pDropper->SetValidPos( ivOpposite, -m_ivUp );
		pMove->SetEndData();
		CActionFactory::Get()->AddAction( pMove );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );
	MoveDropper();
	FindLandingVoxel();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::AddOutput( CEditorItemConnection *pOutput )
{
	CEditorItemBase::AddOutput( pOutput );

	if ( pOutput->GetType() == CONNECTION_BOX_DROPPER )
	{
		m_pDropper = static_cast< CItemCubeDropper * >( pOutput->GetReceiver() );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CEditorItemBase *CItemCube::GetPartner( void )
{
	return m_pDropper;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::OnUpdate( void )
{
	CEditorItemBase::OnUpdate();
	FindLandingVoxel();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();
	MoveDropper();
	FindLandingVoxel();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::Validate( void )
{
	bool bInvalidPos = g_ItemManager.DoesItemIntersectWithOtherItems( this );
	if ( !bInvalidPos )
	{
		const CEditorItemFactory::OccupiedVoxelVector *embeddedVoxels = GetTransformedCollisionVoxels();
		for ( int i = 0; i < embeddedVoxels->size() && !bInvalidPos; ++i )
		{
			bool bSolid = g_TestChamber.IsSolid( embeddedVoxels->at( i ).m_ivPos );
			bInvalidPos = ( bSolid != embeddedVoxels->at( i ).IsEmbedded() );
		}
	}

	SetInvalidFlag( INVALID_POSITION, bInvalidPos );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::RenderOpaque( void )
{
	RenderBox();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::RenderTranslucent( void )
{
	if ( !GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) || m_pDropper == NULL )
	{
		return;
	}

	if ( GetCubeType() == CUBE_REFLECTOR && !m_bDropperEnabled )
	{
		CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
		if ( pItem != NULL && pItem == this )
		{
			RenderRedirectionLine();
		}
	}
	else if ( m_bDropperEnabled )
	{
		RenderLineFromDropperToBox();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::RenderBox( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	QColor renderColor = GetRenderColor();

	if ( m_bDropperEnabled && pViewport->IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		pViewport->DrawDisplayListModel( GetModel( 1 ), renderColor, GetPos(), m_ivAng + IntVector3D::ApproximateQVector3D_Round( GetFacingOffset() ), RENDER_NAME_MODEL, m_ID, m_animation.GetSequence(), m_animation.GetCycle() );
	}
	else
	{
		pViewport->DrawDisplayListModel( GetModel( 0 ), renderColor, GetPos(), m_ivAng + IntVector3D::ApproximateQVector3D_Round( GetFacingOffset() ), RENDER_NAME_MODEL, m_ID, m_animation.GetSequence(), m_animation.GetCycle() );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::RenderLineFromDropperToBox( void )
{
	QColor color;
	if ( GetSelectState() == SELECT_STATE_SOLE_SELECTION || m_pDropper->GetSelectState() == SELECT_STATE_SOLE_SELECTION )
	{
		color = QColor( 225, 225, 115, 128 );
	}
	else
	{
		color = QColor( 115, 115, 115, 75 );
	}

	QVector3D vStartPos = m_pDropper->GetVoxelPos().ToQVector3D() + QVector3D( 0.5f, 0.5f, 0.5f );
	QVector3D vLandingPos = m_ivLandingVoxel.ToQVector3D() + QVector3D( 0.5f, 0.5f, 0.5f ) + m_ivUp.ToQVector3D() * ( m_flLandingOffset - 0.15f );
	QVector3D vEndPos = GetPos() + QVector3D( 0.5f, 0.5f, 0.5f );

	if ( !m_bLandsEarly )
	{
		glBeginLines( 1, 2 );
		DrawLine( vStartPos, vEndPos, color );
		glEnd();
	}
	else
	{
		glBeginLines( 1, 2 );
		DrawLine( vStartPos, vLandingPos, color );
		glEnd();

		DrawDottedLine( vLandingPos, vEndPos, color, color, 2, 10 );

		QVector3D vScaledRight = GetRight().ToQVector3D() * 0.15f;
		QVector3D vScaledForward = m_ivForward.ToQVector3D() * 0.15f;

		glBeginLines( 2, 2 );
		DrawLine( vLandingPos + vScaledRight + vScaledForward, vLandingPos - vScaledRight - vScaledForward, color );
		DrawLine( vLandingPos + vScaledRight - vScaledForward, vLandingPos - vScaledRight + vScaledForward, color );
		glEnd();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::RenderRedirectionLine( void )
{
	int nSize = qMax( g_TestChamber.GetChamberSize().x(), g_TestChamber.GetChamberSize().y() );

	QMatrix4x4 mtxAxisAngle;
	mtxAxisAngle.setToIdentity();
	mtxAxisAngle.rotate( GetFacingOffset().y(), QVector3D( 0.0f, 0.0f, 1.0f ) );

	QVector3D vBeam = mtxAxisAngle * QVector3D( (float)-nSize, 0.0f, 0.0f );
	QVector3D vStartOffset = vBeam * 0.0095f;
	QVector3D vStartPos = GetPos() + QVector3D( 0.5f, 0.5f, 0.1625f ) + vStartOffset;
	QVector3D vEndPos = GetPos() + QVector3D( 0.5f, 0.5f, 0.1625f ) + vBeam;

	QColor colorBeam( 225, 24, 24, 110 );
	glBeginLines( 1, 2 );
	DrawLine( vStartPos, vEndPos, colorBeam );
	glEnd();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::RecomputeCollisionVoxels( void )
{
	QVector< CEditorItemFactory::OccupiedVoxel > voxels;
	TransformCollisionVoxelStandard( voxels );

	int nCollision = m_bDropperEnabled ? COLLIDE_NOTHING : COLLIDE_PHYSICS;
	for ( int i = 0; i < voxels.size(); ++i )
	{
		voxels[i].Init( voxels[i].m_ivPos, nCollision, nCollision, voxels[i].IsAnchorPoint(), voxels[i].IsEmbedded() );
	}

	SetTransformedCollisionVoxels( voxels );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CubeType_t CItemCube::GetCubeType( void ) const
{
	QString strCubeType = GetPropertyValue( ITEM_PROPERTY_CUBE_TYPE );
	return (CubeType_t)strCubeType.toInt();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCube::LoadExtraData( CKeyValues *pItemKey )
{
	CEditorItemBase::LoadExtraData( pItemKey );

	m_bDropperEnabled = ( GetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED ) == "1" );
	if ( m_bDropperEnabled )
	{
		SetAnimation( ANIM_FALLING_IDLE );
	}
}
