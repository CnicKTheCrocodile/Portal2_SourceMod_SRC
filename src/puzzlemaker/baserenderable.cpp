//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base animated studio model renderable
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "baserenderable.h"
#include "editoritembase.h"
#include "mainwindow.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
// Constructors / Destructor
//-----------------------------------------------------------------------------
CBaseRenderable::CBaseRenderable( void )
	: m_pData( NULL )
	, m_nModel( 0 )
	, m_bVisible( false )
	, m_eFacingMethod( FACE_CAMERA )
	, m_pParentItem( NULL )
	, m_vPos( 0.0f, 0.0f, 0.0f )
	, m_ivAngles( 0.0f, 0.0f, 0.0f )
{
}

CBaseRenderable::CBaseRenderable( CEditorItemFactory::RenderableData_t *pData )
	: m_pData( pData )
	, m_nModel( 0 )
	, m_bVisible( false )
	, m_eFacingMethod( FACE_CAMERA )
	, m_pParentItem( NULL )
	, m_vPos( 0.0f, 0.0f, 0.0f )
	, m_ivAngles( 0.0f, 0.0f, 0.0f )
{
}

CBaseRenderable::~CBaseRenderable( void )
{
}

//-----------------------------------------------------------------------------
// Initialization
//-----------------------------------------------------------------------------
void CBaseRenderable::Initialize( CEditorItemFactory::RenderableData_t *pData, CEditorItemBase *pParentItem, FacingMethod_t eFacingMethod )
{
	m_pParentItem = pParentItem;
	m_pData = pData;
	m_animation.SetModelHandle( pData->m_model.m_modelHandle.nRenderModel );
	m_eFacingMethod = eFacingMethod;
}

//-----------------------------------------------------------------------------
// Render the model
//-----------------------------------------------------------------------------
void CBaseRenderable::Render( void )
{
	if ( !m_bVisible )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetMainWindow()->GetViewport();
	QVector3D vAngles( 0.0f, 0.0f, 0.0f );

	switch ( m_eFacingMethod )
	{
	case FACE_SAME_AS_PARENT:
		vAngles = m_pParentItem->GetAngles().ToQVector3D();
		break;

	case FACE_CAMERA:
		QVectorAngles( pViewport->GetMainCamera()->vForward, pViewport->GetMainCamera()->vUp, vAngles );
		break;

	case FACE_CAMERA_XY_ONLY:
		{
			QVector3D vXYForward = pViewport->GetMainCamera()->vForward;
			vXYForward.setZ( 0.0f );
			vXYForward.normalize();
			QVectorAngles( vXYForward, QVector3D( 0.0f, 0.0f, 1.0f ), vAngles );
		}
		break;
	}

	QVector3D vPos = m_vPos;
	if ( m_pParentItem != NULL )
	{
		vPos += m_pParentItem->GetPos();
		if ( m_pParentItem->GetUp().z() == 0 )
		{
			vPos -= m_pParentItem->GetUp().ToQVector3D() * 0.45f;
		}
	}

	glPushMatrix();
	QVector3D vCenterPos = AddCenterVoxelOffset( vPos );
	glDepthFunc( GL_ALWAYS );
	glTranslatef( vCenterPos.x(), vCenterPos.y(), vCenterPos.z() );
	glRotateEulerAngles( vAngles );
	glColor4ub( 255, 255, 255, 255 );
	glCallList( m_pData->m_model.m_modelHandle.nRenderModel, m_animation.GetSequence(), m_animation.GetCycle(), false );
	glDisable( GL_TEXTURE_2D );
	glDepthFunc( GL_LESS );
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Animation control
//-----------------------------------------------------------------------------
AnimationSequence_t CBaseRenderable::GetAnimation( void ) const
{
	int nSequence = m_animation.GetSequence();
	for ( int i = 0; i < ANIM_COUNT; ++i )
	{
		if ( m_pData->m_animToSequences[i] == nSequence )
		{
			return (AnimationSequence_t)i;
		}
	}
	return ANIM_COUNT;
}

void CBaseRenderable::SetAnimation( AnimationSequence_t anim, bool bHideAfterAnimationComplete )
{
	m_bVisible = true;
	m_animation.SetSequence(
		m_pData->m_animToSequences[anim],
		this,
		bHideAfterAnimationComplete ? &CBaseRenderable::AnimationCallback : NULL,
		ANIM_HIDE_AFTER_COMPLETE );
}

void CBaseRenderable::QueueAnimation( AnimationSequence_t anim, bool bHideAfterAnimationComplete )
{
	m_animation.QueueSequence(
		m_pData->m_animToSequences[anim],
		this,
		bHideAfterAnimationComplete ? &CBaseRenderable::AnimationCallback : NULL,
		ANIM_HIDE_AFTER_COMPLETE );
}

void CBaseRenderable::SetVisible( bool bVisible )
{
	m_bVisible = bVisible;
}

void CBaseRenderable::AnimationCallback( AnimationAction_t action )
{
	if ( action == ANIM_HIDE_AFTER_COMPLETE )
	{
		m_bVisible = false;
	}
}

void CBaseRenderable::SetWorldPosition( const QVector3D vPos )
{
	m_vPos = vPos;
}

void CBaseRenderable::SetAngles( const IntVector3D ivAngles )
{
	m_ivAngles = ivAngles;
}

void CBaseRenderable::UpdateAnimation( void )
{
	m_animation.UpdateAnimation();
}
