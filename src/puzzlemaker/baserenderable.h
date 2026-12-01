//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base animated studio model renderable
//
//==========================================================================//

#ifndef BASERENDERABLE_H
#define BASERENDERABLE_H

#ifdef _WIN32
#pragma once
#endif

#include "animation.h"
#include "editoritemfactory.h"

class CEditorItemBase;

class CBaseRenderable
{
public:
	CBaseRenderable( CEditorItemFactory::RenderableData_t *pData );
	CBaseRenderable( void );
	virtual ~CBaseRenderable( void );

	void Initialize( CEditorItemFactory::RenderableData_t *pData, CEditorItemBase *pParentItem, FacingMethod_t facingMethod = FACE_SAME_AS_PARENT );
	void Render( void );

	void SetAnimation( AnimationSequence_t seq, bool bHideAfterComplete = false );
	void QueueAnimation( AnimationSequence_t seq, bool bHideAfterComplete = false );
	void SetVisible( bool bVisible );
	void SetWorldPosition( const QVector3D vPos );
	void SetAngles( const IntVector3D ivAngles );

	bool IsVisible( void ) const { return m_bVisible; }
	AnimationSequence_t GetAnimation( void ) const;
	void UpdateAnimation( void );
	void AnimationCallback( AnimationAction_t action );

private:
	CEditorItemFactory::RenderableData_t	*m_pData;
	unsigned int							m_nModel;
	CAnimationController< CBaseRenderable >	m_animation;
	bool									m_bVisible;
	FacingMethod_t							m_eFacingMethod;
	CEditorItemBase							*m_pParentItem;
	QVector3D								m_vPos;
	IntVector3D								m_ivAngles;
};

#endif // BASERENDERABLE_H
