//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class for all editor chamber items
//
//==========================================================================//

#ifndef EDITORITEMBASE_H
#define EDITORITEMBASE_H

#ifdef _WIN32
#pragma once
#endif

#include "animation.h"
#include "baserenderable.h"
#include "editoritemdeclarations.h"
#include "editoritemfactory.h"
#include "itemvmfexport.h"

class CEditorItemConnection;

class CEditorItemBase
{
public:
	CEditorItemBase( void );
	~CEditorItemBase( void );

	void Initialize( unsigned int nID, const IntVector3D &ivPos, const IntVector3D &ivNormal, CEditorItemFactory::ItemData *pItemData );
	virtual void Copy( const CEditorItemBase *pSrc );
	void SetNewItemType( CEditorItemFactory::ItemData *pItemData );

	unsigned int GetID( void ) const;
	float GetCreationTime( void ) const;
	ModelHandle_t GetModel( int nModelIndex = 0 ) const;

	void SetPos( const IntVector3D &ivVoxelPos, const QVector3D &vLocalPos );
	void SetVoxelPos( const IntVector3D &ivVoxelPos );
	void SetLocalPos( const QVector3D &vLocalPos );
	bool IsValidNormal( const IntVector3D &ivNormal );

	virtual void SetGroupValidPos( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal );
	virtual void SetValidPos( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal );

	void SetAngles( const IntVector3D &ivAngles );
	QVector3D GetPos( void ) const;
	const IntVector3D &GetVoxelPos( void ) const;
	const QVector3D &GetLocalPos( void ) const;
	const IntVector3D &GetAngles( void ) const;
	const QVector3D &GetFacingOffset( void ) const { return m_vFacingOffset; }
	const IntVector3D &GetUp( void ) const;
	const IntVector3D &GetForward( void ) const;
	IntVector3D GetRight( void ) const;

	virtual HandleType_t GetHandleType( void ) const;
	void SetConfigAction( int nConfig );
	int GetConfig( void ) const { return m_nConfig; }

	void SetSelectState( SelectState_t state );
	SelectState_t GetSelectState( void ) const;
	void SetSubType( int nSubType );
	int GetSubType( void ) const;
	void EmitSound( ItemSoundEvent_t soundEvent );

	void SetItemAcrossFrom( const IntVector3D &ivPos, const IntVector3D &ivAngles );
	IntVector3D GetVoxelAcrossFrom( void ) const;
	bool CheckEmbedsHere( const IntVector3D &ivPos ) const;
	bool IsVoxelWithinExtents( const IntVector3D &ivPos );
	bool IsBoundIntersectingWithAnchorPoint( const IntVector3D &ivMins, const IntVector3D &ivMaxs );
	virtual bool ItemSurfaceBetweenVoxels( const IntVector3D &ivVoxel1, const IntVector3D &ivVoxel2, float &flOffset, int fCollisionFlags ) const
	{
		flOffset = 0.0f;
		return false;
	}

	void Rotate( int nStep );
	bool IsDeletable( void ) const;
	virtual void MarkAsDeleted( bool bDeleted );
	bool IsMarkedAsDeleted( void ) const;

	void SetRenderColor( const QColor &color );
	virtual QColor GetRenderColor( void ) const;
	virtual bool ShouldHighlightValidPlacementSurface( const IntVector3D &ivPos, const IntVector3D &ivNormal ) { return false; }

	const QMap< ItemPropertyType_t, QString > &GetProperties( void ) const;
	QString GetPropertyValue( ItemPropertyType_t propertyType ) const;
	void SetPropertyValue( ItemPropertyType_t propertyType, const QString &strValue, bool bNotify = true );
	int GetItemPropertyCount( void ) const;

	bool CanConnect( void );
	bool CanTakeInputs( bool bCheckPolarity = false );
	bool CanGiveOutputs( bool bCheckPolarity = false );
	void DeleteAllConnectionsOfType( const ConnectionType_t &type );

	virtual void AddInput( CEditorItemConnection *pConnection, bool bDuringLoad = false );
	virtual void RemoveInput( CEditorItemConnection *pConnection );
	const QVector< CEditorItemConnection * > &GetInputs( void ) const;
	int GetInputCount( void ) const;
	int GetInputCountForType( ConnectionType_t type ) const;

	virtual void AddOutput( CEditorItemConnection *pConnection );
	virtual void RemoveOutput( CEditorItemConnection *pConnection );
	const QVector< CEditorItemConnection * > &GetOutputs( void ) const;
	int GetOutputCount( void ) const;
	int GetOutputCountForType( ConnectionType_t type ) const;

	bool IsConnectedTo( const CEditorItemBase *pOther ) const;
	const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &GetTransformedConnectionPriorities( void );
	CEditorItemConnection *GetFirstConnectionOfType( const ConnectionType_t &type );
	virtual CEditorItemBase *GetPartner( void ) { return NULL; }

	CEditorItemFactory::ItemData *m_pItemData;

	void SetInvalidFlag( InvalidItemState_t state, bool bInvalid );
	bool GetInvalidFlag( InvalidItemState_t state ) const;
	bool IsValid( void ) const;
	virtual void Validate( void );

	bool IsDroppedIn( void ) const { return m_bDroppedIn; }
	void GetSubItems( QVector< CEditorItemBase * > &subItems ) const;

	virtual void OnCreated( void ) {}
	void CreateSubItemsBase( void );
	virtual bool IsFullyFormed( void ) const { return true; }
	virtual void OnDeleted( void );
	virtual void OnUnDeleted( void );
	virtual void OnUpdate( void );
	virtual void OnPortalabilityChanged( void ) {}
	virtual void OnWorldChanged( void );
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivOldVoxelPos, const QVector3D &vOldLocalPos, const IntVector3D &ivOldAngles, const IntVector3D &ivNewVoxelPos, const QVector3D &vNewLocalPos, const IntVector3D &ivNewAngles );
	virtual void OnMoveEnd( void );
	void SetDroppedIn( bool bDroppedIn );

	void Render( void );
	virtual void RenderIcons( void );
	void RenderDebugInfo( void );

	virtual void OnPreExport( void ) {}
	virtual void OnPostExport( void ) {}

	const CEditorItemFactory::OccupiedVoxelVector *GetTransformedCollisionVoxels( void );
	void UpdateCollisionTransforms( void );
	void WriteCollisionToDataModel( void );
	bool IsCollidingWith( CEditorItemBase *pOther );
	virtual void InvalidateTransforms( void ) { m_bCollisioVoxelsNeedTransform = true; }
	void InvalidateConnectionPoints( void ) { m_bConnectionPointsNeedTransform = true; }

	void GetInvalidPositions( QVector< IntVector3D > &positions );
	virtual void Export( ExportLimitData_t &exportLimit, QString *pOutput );
	virtual void SaveExtraData( CKeyValues *pKV ) const;
	virtual void LoadExtraData( CKeyValues *pKV );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue ) {}
	virtual bool CanSurfaceChangePortalability( void ) const;

	bool IsAnchoredOntoBarrier( void );
	void ReAnchorOntoBarrier( void );

	virtual void ExportOverlays( ExportLimitData_t &exportLimit, QString *pOutput );
	void ExportWorldSolidsForItem( ExportLimitData_t &exportLimit, QString *pOutput );

	void UpdateAnimations( void );
	virtual void SetAnimation( AnimationSequence_t seq );
	virtual void QueueNextAnimation( AnimationSequence_t seq );
	virtual void QueueAnimation( AnimationSequence_t seq );
	AnimationSequence_t GetAnimation( void ) const;
	virtual void AnimationEvent( AnimationAction_t action ) {}

	void SetHeartAnimation( AnimationSequence_t seq, bool bHideAfterComplete = false );
	void QueueHeartAnimation( AnimationSequence_t seq, bool bHideAfterComplete = false );

	virtual void ConnectItemToConnectionPoint( CEditorItemBase *pItem, int nPriority, int nIndex );
	bool IsConnectionPointAvailable( int nPriority, int nIndex );
	ConnectionVisibility_t GetConnectionVisibility( void ) const;
	void SetConnectionVisibility( ConnectionVisibility_t visibility );

protected:
	virtual void SetConfig( int nConfig );
	virtual void RenderOpaque( void );
	virtual void RenderTranslucent( void ) {}
	virtual void RenderGhost( void ) {}
	virtual void RenderCollision( bool bValid );
	virtual void RenderEmbeddingVoxels( void );
	virtual void RenderPickingHelpers( void ) {}

	int GetSequenceFromAnimation( AnimationSequence_t seq );
	void GetInvalidPositionsOfType( QVector< IntVector3D > &positions );
	bool FindNearestBarrier( float *pflDist = NULL );
	IntVector3D TryToAnchor( const IntVector3D &ivPos );
	void SetupProperties( void );

	virtual void CreateSubItems( void ) {}
	virtual void CopyItemData( const CEditorItemBase *pSrc );
	virtual void CheckValidStartingState( void );

	void SetTransformedCollisionVoxels( const CEditorItemFactory::OccupiedVoxelVector &voxels );
	virtual void RecomputeCollisionVoxels( void );
	void TransformCollisionVoxelStandard( CEditorItemFactory::OccupiedVoxelVector &voxels );

	void SetTransformedConnectionPoints( const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &points, int nPriority );
	virtual void RecomputeConnectionPoints( void );

	bool ShouldHighlightBase( void ) const;
	virtual bool ShouldHighlight( void ) const { return false; }
	bool IsHovered( void ) const;

	unsigned int							m_ID;
	SelectState_t							m_selectState;
	bool									m_bMarkedAsDeleted;
	bool									m_bIsSelectable;
	int										m_nConfig;
	int										m_nCurrentSubType;
	IntVector3D								m_ivVoxelPos;
	QVector3D								m_vecLocalPos;
	IntVector3D								m_ivAng;
	IntVector3D								m_ivUp;
	IntVector3D								m_ivForward;
	QColor									m_RenderColor;
	QVector< CEditorItemConnection * >		m_Inputs;
	QVector< CEditorItemConnection * >		m_Outputs;
	IntVector3D								m_ivItemAcrossPos;
	IntVector3D								m_ivItemAcrossAngles;
	int										m_fInvalidFlags;
	float									m_flCreationTime;
	QMap< ItemPropertyType_t, QString >		m_Properties;
	CAnimationController< CEditorItemBase >	m_animation;
	CBaseRenderable							m_renderErrorState;
	CBaseRenderable							m_renderConnectionHeart;

private:
	void UpdatePropertyConnectionCount( void );
	int GetConnectionPointCount( void );
	void RenderBackFacingSurfaceHint( void );

	CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t	m_transformedConnectionPriorities;
	bool															m_bConnectionPointsNeedTransform;
	CEditorItemFactory::OccupiedVoxelVector							m_transformedCollisionVoxels;
	bool															m_bCollisioVoxelsNeedTransform;
	QVector3D														m_vFacingOffset;
	bool															m_bDroppedIn;
	float															m_flStartMoveTime;
	ConnectionVisibility_t											m_eConnectionVisibility;
};

#endif // EDITORITEMBASE_H
