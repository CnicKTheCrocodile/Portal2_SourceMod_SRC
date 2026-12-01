//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VMF item export utilities and map budget limit tracking
//
//==========================================================================//

#ifndef ITEMVMFEXPORT_H
#define ITEMVMFEXPORT_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "editoritemdeclarations.h"

class CEditorItemBase;

//-----------------------------------------------------------------------------
// VMF export budget limits
//-----------------------------------------------------------------------------
struct ExportLimitData_t
{
	ExportLimitData_t( void )
		: m_nEntityCount( 0 )
		, m_nBrushCount( 0 )
		, m_nBrushSideCount( 0 )
		, m_nOverlayCount( 0 )
	{
	}

	int	m_nEntityCount;
	int	m_nBrushCount;
	int	m_nBrushSideCount;
	int	m_nOverlayCount;

	void AddLimit( const ExportLimitData_t &other )
	{
		m_nEntityCount += other.m_nEntityCount;
		m_nBrushCount += other.m_nBrushCount;
		m_nBrushSideCount += other.m_nBrushSideCount;
		m_nOverlayCount += other.m_nOverlayCount;
	}
};

struct ExportLimitDetailedData_t
{
	void Reset( void );
	ExportLimitData_t &GetItemExportLimit( const QString &strType );
	ExportLimitData_t &GetItemExportLimit( unsigned int nIndex );

	QVector< ExportLimitData_t >	m_items;
	ExportLimitData_t				m_world;
	ExportLimitData_t				m_antlines;
};

extern ExportLimitDetailedData_t g_ExportLimitDetailedData;

//-----------------------------------------------------------------------------
// VMF export helper functions
//-----------------------------------------------------------------------------
void VMFEntityGenericHeader( const QString &strClassName, const QString &strTargetName, ExportLimitData_t &exportLimit, QString *pOutput );
void VMFEntityInstanceHeader( const CEditorItemBase *pItem, int nInstanceIndex, const QString &strTargetName, unsigned int nID, ExportLimitData_t &exportLimit, QString *pOutput );
QString VMFEntityOrigin( const CEditorItemBase *pItem );
QString VMFEntityAngles( const CEditorItemBase *pItem );
QString VMFEntityOutputs( const CEditorItemBase *pItem );
QString VMFEntityProperties( const CEditorItemBase *pItem );
const QString &VMFEntityFooter( void );
void VMFInstanceDefault( const CEditorItemBase *pItem, ExportLimitData_t &exportLimit, QString *pOutput, int nInstanceIndex = 0 );
void VMFInstance( const CEditorItemBase *pItem, ExportLimitData_t &exportLimit, QString *pOutput, int nInstanceIndex = 0 );
QString VMFQVector3D( const QString &strKey, const QVector3D &vec, int nTabs = 1 );
QString VMFIntVector3D( const QString &strKey, const IntVector3D &vec, int nTabs = 1 );
void VMFOverlay( const OverlayData_t &overlay, const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal, const IntVector3D &ivForward, const QVector2D &vUVScale, ExportLimitData_t &exportLimit, QString *pOutput );

void EnumerateTagsForCurrentPuzzle( CUtlVector< const char * > &tags );

#endif // ITEMVMFEXPORT_H
