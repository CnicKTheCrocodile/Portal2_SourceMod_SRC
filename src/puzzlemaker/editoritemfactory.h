//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Editor item factory, item definitions, and item/connection manager
//
//==========================================================================//

#ifndef EDITORITEMFACTORY_H
#define EDITORITEMFACTORY_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "editoritemdeclarations.h"
#include "keyvalues_qt.h"
#include "itemvmfexport.h"

class CBaseRenderable;
class CEditorItemBase;
class CEditorItemConnection;
class CSelectItem;

//-----------------------------------------------------------------------------
// CEditorItemFactory
//-----------------------------------------------------------------------------
class CEditorItemFactory
{
	friend class CSelectItem;

public:
	CEditorItemFactory( void );
	~CEditorItemFactory( void );

	void Init( void );

	struct OccupiedSubSurface
	{
		OccupiedSubSurface( void ) {}
		OccupiedSubSurface( const OccupiedSubSurface &other ) { *this = other; }
		OccupiedSubSurface( const IntVector3D ivNormal, const IntVector3D ivPos )
		{
			m_ivNormal = ivNormal;
			m_ivPos = ivPos;
		}

		IntVector3D	m_ivNormal;
		IntVector3D	m_ivPos;
	};

	class OccupiedVoxel
	{
	public:
		OccupiedVoxel( void )
			: m_ivPos( 0, 0, 0 )
			, m_bOccupiesEntireVoxel( true )
			, m_bIsAnchor( true )
			, m_bIsEmbedded( false )
			, m_fCollisionFlags( 0 )
			, m_fCollisionTypeFlags( 0 )
		{
		}

		OccupiedVoxel( const OccupiedVoxel &other )
		{
			m_ivPos = other.m_ivPos;
			m_fCollisionTypeFlags = other.m_fCollisionTypeFlags;
			m_fCollisionFlags = other.m_fCollisionFlags;
			m_occupiedSurfaces = other.m_occupiedSurfaces;
			m_bOccupiesEntireVoxel = other.m_bOccupiesEntireVoxel;
			m_bIsAnchor = other.m_bIsAnchor;
			m_bIsEmbedded = other.m_bIsEmbedded;
		}

		~OccupiedVoxel( void ) {}

		void Init( const OccupiedVoxel &other )
		{
			m_ivPos = other.m_ivPos;
			m_fCollisionTypeFlags = other.m_fCollisionTypeFlags;
			m_fCollisionFlags = other.m_fCollisionFlags;
			m_bOccupiesEntireVoxel = other.m_bOccupiesEntireVoxel;
			m_bIsAnchor = other.m_bIsAnchor;
			m_bIsEmbedded = other.m_bIsEmbedded;
		}

		void Init( const IntVector3D &ivPos, int fCollisionTypeFlags, int fCollisionFlags, bool bAnchor, bool bEmbed )
		{
			m_ivPos = ivPos;
			m_fCollisionTypeFlags = fCollisionTypeFlags;
			m_fCollisionFlags = fCollisionFlags;
			m_bIsAnchor = bAnchor;
			m_bIsEmbedded = bEmbed;
		}

		IntVector3D m_ivPos;

		void MarkEntireSurface( const IntVector3D &ivNormal );
		void MarkSlice( const IntVector3D &ivNormal, const IntVector3D &ivAxis );
		void MarkPartialSlice( const IntVector3D &ivNormal, const IntVector3D &ivAxis, const IntVector3D &ivStart, int nLength );
		void MarkEntirePosition( const IntVector3D &ivPos );

		void AddSubSurface( const IntVector3D &ivPos, const IntVector3D &ivNormal )
		{
			m_bOccupiesEntireVoxel = false;
			m_occupiedSurfaces.push_back( OccupiedSubSurface( ivNormal, ivPos ) );
		}

		const QVector< OccupiedSubSurface > &GetSurfaces( void ) const { return m_occupiedSurfaces; }
		bool IsAnchorPoint( void ) const { return m_bIsAnchor; }
		bool IsEmbedded( void ) const { return m_bIsEmbedded; }

		bool IsCollisionAt( const IntVector3D &ivCollisionPos, Orientation_t surfaceSide, int fCollisionFlags ) const
		{
			if ( ( fCollisionFlags & m_fCollisionFlags ) == 0 )
			{
				return false;
			}

			if ( m_bOccupiesEntireVoxel )
			{
				return true;
			}

			for ( int i = 0; i < m_occupiedSurfaces.size(); ++i )
			{
				if ( g_ivSurfaceNormals[surfaceSide] == m_occupiedSurfaces[i].m_ivNormal &&
					 ivCollisionPos == m_occupiedSurfaces[i].m_ivPos )
				{
					return true;
				}
			}

			return false;
		}

		bool Intersects( const OccupiedVoxel &otherVox ) const
		{
			if ( m_ivPos != otherVox.m_ivPos )
			{
				return false;
			}

			bool bTypesCollide = TypesCollide( otherVox );

			if ( ( m_bOccupiesEntireVoxel || otherVox.m_bOccupiesEntireVoxel ) && bTypesCollide )
			{
				return true;
			}

			if ( ( m_occupiedSurfaces.size() == 0 || otherVox.m_occupiedSurfaces.size() == 0 ) && bTypesCollide )
			{
				return true;
			}

			for ( int i = 0; i < m_occupiedSurfaces.size(); ++i )
			{
				for ( int j = 0; j < otherVox.m_occupiedSurfaces.size(); ++j )
				{
					if ( TypesCollide( otherVox ) &&
						 m_occupiedSurfaces[i].m_ivPos == otherVox.m_occupiedSurfaces[j].m_ivPos &&
						 m_occupiedSurfaces[i].m_ivNormal == otherVox.m_occupiedSurfaces[j].m_ivNormal )
					{
						return true;
					}
				}
			}

			return false;
		}

		void AddCollisionFlag( int nFlag ) { m_fCollisionFlags |= nFlag; }
		int GetCollisionFlags( void ) const { return m_fCollisionFlags; }
		int GetCollisionTypeFlags( void ) const { return m_fCollisionTypeFlags; }

	private:
		bool TypesCollide( const OccupiedVoxel &otherVox ) const
		{
			return ( ( otherVox.m_fCollisionTypeFlags & m_fCollisionFlags ) != 0 ) ||
				   ( ( otherVox.m_fCollisionFlags & m_fCollisionTypeFlags ) != 0 ) ||
				   m_bIsEmbedded ||
				   otherVox.m_bIsEmbedded;
		}

		bool							m_bOccupiesEntireVoxel;
		bool							m_bIsAnchor;
		bool							m_bIsEmbedded;
		int								m_fCollisionFlags;
		int								m_fCollisionTypeFlags;
		QVector< OccupiedSubSurface >	m_occupiedSurfaces;
	};

	typedef QVector< OccupiedVoxel > OccupiedVoxelVector;

	struct EmbedSolid
	{
		IntVector3D			m_ivCenter;
		IntVector3D			m_ivDimensions;
		MaterialGridType_t	m_Grid;
	};

	struct IOStrings
	{
		QString	m_strActivate;
		QString	m_strDeactivate;
	};

	struct Model
	{
		QString			m_strModelName;
		QString			m_strTextureName;
		ModelHandle_t	m_modelHandle;
	};

	struct ItemPropertyData
	{
		ItemPropertyData( void )
		{
			m_strSaveFileName = QString( "NOT_INITIALIZED" );
			m_strExportName = QString( "NOT_INITIALIZED" );
			m_strDataFileName = QString( "NOT_INITIALIZED" );
			m_strDefaultValue = QString( "NOT_INITIALIZED" );
			m_fUpdateFlags = 0;
		}

		QString	m_strSaveFileName;
		QString	m_strExportName;
		QString	m_strDataFileName;
		QString	m_strDefaultValue;
		int		m_fUpdateFlags;
	};

	struct ItemConnectionPoint_t
	{
		QVector3D	m_vPos;
		IntVector3D	m_ivDir;
		QVector3D	m_vSignageOffset;
		int			m_nGroupID;
	};

	typedef QVector< ItemConnectionPoint_t > ItemConnectionPointVector_t;
	typedef QVector< ItemConnectionPointVector_t > ItemConnectionPriorities_t;

	struct ItemTransformedOffsetConnectionPoints_t
	{
		struct ItemConnectionTransformedStartPoint_t
		{
			QVector3D		m_vPos;
			IntVector3D		m_ivDir;
			QVector3D		m_vSignageOffset;
			IntVector3D		m_ivVoxelPos;
			Orientation_t	m_planeSide;
		};

		struct ItemConnectionTransformedOffsetPoint_t
		{
			QVector3D		m_vPos;
			IntVector3D		m_ivDir;
			IntVector3D		m_ivVoxelPos;
			Orientation_t	m_planeSide;
		};

		bool IsValidPosition( void ) const;

		ItemConnectionTransformedStartPoint_t	m_start;
		ItemConnectionTransformedOffsetPoint_t	m_offset;
		int										m_nGroupID;
		CEditorItemBase							*m_pConnectedItem;
	};

	typedef QVector< ItemTransformedOffsetConnectionPoints_t > ItemTransformedOffsetConnectionPointsVector_t;
	typedef QVector< ItemTransformedOffsetConnectionPointsVector_t > ItemTransformedOffsetConnectionPriorities_t;

	typedef CEditorItemBase *( CEditorItemFactory::*pt2ItemCreateFunc )( void );

	struct ItemSubType
	{
		ItemSubType( void );

		QString			m_strItemName;
		QVector< Model > m_Models;
		QString			m_strPaletteImage;
		IntVector3D		m_ivPalettePosition;
		int				m_animToSequences[ANIM_COUNT];
		QString			m_strToolTip;
		QString			m_strSounds[ITEM_SOUND_EVENT_COUNT];
	};

	struct ItemData
	{
		ItemData( void );

		struct InstanceData_t
		{
			QString				m_strName;
			ExportLimitData_t	m_exportLimit;
		};

		pt2ItemCreateFunc					m_pItemCreateFunc;
		QString								m_strItemClass;
		QString								m_strType;
		QVector< ItemSubType >				m_SubTypes;
		ItemPropertyType_t					m_SubTypeProperty;
		HandleType_t						m_handleType;
		int									m_fInvalidSurfaces;
		QColor								m_renderColor;
		int									m_nItemDataIndex;
		DesiredOrientation_t				m_desiredFacing;
		bool								m_bCopyable;
		bool								m_bDeletable;
		bool								m_bCanAnchorOnBarriers;
		bool								m_bOccupiesVoxel;
		bool								m_bPseudoHandle;
		bool								m_bAnchorsOnGoo;
		QMap< ItemPropertyType_t, QString >	m_Properties;
		int									m_iPropertyIndex[ITEM_PROPERTY_COUNT];
		QVector< InstanceData_t >			m_instances;
		QString								m_strTargetName;
		QVector< IOStrings >				m_outputStrings;
		QVector< IOStrings >				m_inputStrings;
		IntVector3D							m_ivExportOffset;
		OccupiedVoxelVector					m_collisionVoxels;
		QVector< EmbedSolid >				m_embedFaceSolids;
		QVector< OverlayData_t >			m_faceOverlays;
		ItemConnectionPriorities_t			m_connectionPriorities;
	};

	struct RenderableData_t
	{
		QString	m_strType;
		Model	m_model;
		int		m_animToSequences[ANIM_COUNT];
	};

	CEditorItemBase *CreateItem( const QString &strType, const IntVector3D &ivPos, const IntVector3D &ivNormal );
	CEditorItemBase *CreateItemFromPalette( int nItemIndex, int nSubTypeIndex, const IntVector3D &ivPos );
	CEditorItemBase *CopyItem( const CEditorItemBase *pItem );

	void EmitSound( EditorSoundEvent_t soundEvent );
	void EmitSound( const QString &strSound );
	void QueueErrorSound( void );
	void QueueErrorCorrectedSound( void );
	void PrecacheSounds( void );

	bool DeleteItem( CEditorItemBase *pItem, bool bDeleteImmediately = false );
	void MarkItemDeleted( CEditorItemBase *pItem );
	void MarkItemNotDeleted( CEditorItemBase *pItem );
	bool DeleteItemAt( const IntVector3D &ivPos );

	CEditorItemBase *GetFirstItemAt( const IntVector3D &ivPos, const IntVector3D &ivNormal ) const;
	void GetItemsAt( const IntVector3D &ivPos, QVector< CEditorItemBase * > *pItems ) const;
	void GetAnchoredItemsInBound( const IntVector3D &ivMins, const IntVector3D &ivMaxs, QVector< CEditorItemBase * > *pItems ) const;
	CEditorItemBase *GetItemAtIndex( int nIndex ) const;
	CEditorItemBase *GetItemByID( unsigned int nID );
	int ItemCount( void ) const;

	void Transmute( CEditorItemBase *pItem, const QString &strNewType );
	ModelHandle_t GetModelHandleFromIndex( int nItemDataIndex, int nSubTypeIndex );
	void FrameUpdate( void );

	CEditorItemConnection *CreateConnection( CEditorItemBase *pSender, CEditorItemBase *pReceiver, ConnectionType_t type = CONNECTION_STANDARD, bool bDuringLoad = false, bool bUpdateAntlines = true );
	void DeleteConnection( CEditorItemConnection *pConnection );
	bool MarkConnectionDeleted( CEditorItemConnection *pConnection );
	bool MarkConnectionNotDeleted( CEditorItemConnection *pConnection );
	CEditorItemConnection *ConnectionExists( CEditorItemBase *pSender, CEditorItemBase *pReceiver );
	int GetConnectionIndex( CEditorItemConnection *pConnection );
	CEditorItemConnection *GetConnectionAtIndex( int nIndex ) const;
	int ConnectionCount( void ) const;
	void EndConnectingItems( CEditorItemBase *pSender, CEditorItemBase *pReceiver );

	void ClearData( void );
	bool CheckIfItemEmbeds( int x, int y, int z ) const;
	bool DoesItemIntersectWithOtherItems( CEditorItemBase *pItem ) const;

	void SetRenderInfoForItemData( unsigned int nItemDataIndex, int nSubTypeIndex, int nModelIndex, ModelHandle_t modelHandle );
	const ItemData &GetItemDataFromIndex( int nIndex ) const;
	const ItemData &GetItemDataFromType( const QString &strType ) const;
	unsigned int GetItemDataIndexFromType( const QString &strType ) const;
	bool IsValidItemType( const QString &strType ) const;
	unsigned int GetItemDataCount( void ) const;
	void GetItemsOfDataType( const QString &strType, QVector< CEditorItemBase * > &items );

	bool AllItemsValid( void );
	bool HasPaintItems( void ) const;

	void ItemsNeedUpdating( void )
	{
		if ( !m_bDisableItemsNeedUpdating )
		{
			m_bItemsNeedUpdating = true;
		}
	}

	void ConnectionsNeedUpdating( void ) { m_bConnectionsNeedUpdating = true; }
	void WorldChanged( void ) { m_bWorldChanged = true; }
	void OnWorldMoved( const IntVector3D &ivOffset );

	const ItemPropertyData &GetItemPropertyData( ItemPropertyType_t propertyType ) const;
	void GetBackToFrontSortedItems( QVector< CEditorItemBase * > &items );

	CEditorItemBase *GetSelectedItem( void );
	void SetSelectedItem( CEditorItemBase *pItem );
	void SetSelectedItemProperty( ItemPropertyType_t propertyType, const QString &strValue );
	void SetItemProperty( CEditorItemBase *pItem, ItemPropertyType_t propertyType, const QString &strValue );

	void WriteDataToKeyValues( CKeyValues *pKV );
	void ReadDataFromKeyValues( CKeyValues *pKV );
	void ExportItemsToVMF( QString *pOutput );
	void AddLightInstanceItem( int x, int y, int z, QVector< CEditorItemBase * > &lightItems );
	void ExportWorldSolidsForItems( QString *pOutput );
	void SelectItemsInCarat( void );

	void LoadRenderableModels( void );
	void InitializeAnimationData( void );
	CBaseRenderable *CreateRenderable( const QString &strType );
	RenderableData_t *GetRenderableData( QString strType );

private:
	CEditorItemBase *CreateItemFromItemIndex( int nIndex, const IntVector3D &ivPos, const IntVector3D &ivNormal );

	QMap< QString, pt2ItemCreateFunc > m_ItemCreateFunctions;

	void SetUpItemCreationFunctions( void );
	CEditorItemBase *CreateBaseItem( void );
	CEditorItemBase *CreateAngledPanel( void );
	CEditorItemBase *CreateCatapult( void );
	CEditorItemBase *CreateCatapultTarget( void );
	CEditorItemBase *CreateCube( void );
	CEditorItemBase *CreateCubeDropper( void );
	CEditorItemBase *CreateExitDoor( void );
	CEditorItemBase *CreateCoopExitDoor( void );
	CEditorItemBase *CreateEntranceDoor( void );
	CEditorItemBase *CreateCoopEntranceDoor( void );
	CEditorItemBase *CreateBarrierHazard( void );
	CEditorItemBase *CreateGoo( void );
	CEditorItemBase *CreateLaserEmitter( void );
	CEditorItemBase *CreateLightBridge( void );
	CEditorItemBase *CreateLightStrip( void );
	CEditorItemBase *CreatePaintDropper( void );
	CEditorItemBase *CreatePaintSplat( void );
	CEditorItemBase *CreatePedestalButton( void );
	CEditorItemBase *CreateStairs( void );
	CEditorItemBase *CreateTBeam( void );
	CEditorItemBase *CreateBarrier( void );
	CEditorItemBase *CreateBarrierExtent( void );
	CEditorItemBase *CreateBarrierHazardExtent( void );
	CEditorItemBase *CreatePistonPlatform( void );
	CEditorItemBase *CreatePistonPlatformExtent( void );
	CEditorItemBase *CreateRailPlatform( void );
	CEditorItemBase *CreateRailPlatformExtent( void );
	CEditorItemBase *CreatePanelFlip( void );
	CEditorItemBase *CreateButtonFloor( void );
	CEditorItemBase *CreateTurret( void );

	unsigned int GetNextItemID( void );

	unsigned int						m_CurrentItemID;
	CEditorItemBase						*m_pSelectedItem;
	QVector< CEditorItemBase * >		m_EditorItems;
	QVector< CEditorItemConnection * >	m_EditorConnections;
	QVector< CEditorItemBase * >		m_EditorItemsMarkedForDeletion;
	QVector< CEditorItemConnection * >	m_EditorConnnectionsMarkedForDeletion;

	void AddIndicatorItems( QVector< CEditorItemBase * > &items );
	void CreateGooTriggers( const IntVector3D &ivMins, const IntVector3D &ivMaxs, ExportLimitData_t &exportLimit, QString *pOutput );

	QVector< ItemData >			m_ItemData;
	QVector< RenderableData_t >	m_RenderableData;

	void LoadItemData( void );
	bool VerifyAllItems( void );

	QString	m_strEditorSounds[EDITOR_SOUND_EVENT_COUNT];
	bool	m_bErrorSoundQueued;
	bool	m_bErrorCorrectedSoundQueued;

	void SetUpItemPropertyData( void );
	ItemPropertyType_t GetPropertyTypeFromName( const QString &strName );

	ItemPropertyData m_ItemPropertyData[ITEM_PROPERTY_COUNT];

	void SetUpConnectionNames( void );
	ConnectionType_t GetConnectionTypeFromName( const QString &strName );

	QString m_ConnectionSaveNames[CONNECTION_TYPE_COUNT];

	void AddConnectionPoint( const QVector3D &vPos, const IntVector3D &ivDir, const QVector3D &vSignageOffset, int nPriority, int nGroupID, ItemData &itemData );
	int GetItemIndex( CEditorItemBase *pItem );
	void UpdateConnections( void );
	void UpdateItems( void );
	void ItemsOnWorldChanged( void );

	bool	m_bItemsNeedUpdating;
	bool	m_bDisableItemsNeedUpdating;
	bool	m_bConnectionsNeedUpdating;
	bool	m_bWorldChanged;
};

extern CEditorItemFactory g_ItemManager;

#endif // EDITORITEMFACTORY_H
