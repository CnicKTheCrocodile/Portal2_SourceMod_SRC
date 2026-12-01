//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Carat selection state and bounds computation
//
//==========================================================================//

#ifndef CARAT_H
#define CARAT_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritemdeclarations.h"

struct CaratData_t
{
	IntVector3D		m_ivVoxelPos;
	Orientation_t	m_planeSide;

	bool operator==( const CaratData_t &other ) const
	{
		return ( m_ivVoxelPos == other.m_ivVoxelPos ) && ( m_planeSide == other.m_planeSide );
	}
};

class CCarat
{
public:
	CCarat( void );

	const CaratData_t &GetCurrentCarat( void );
	const CaratData_t &GetStartCarat( void );
	const IntVector3D &GetMins( void );
	const IntVector3D &GetMaxs( void );
	bool IsSurfaceSelection( void );
	bool IsValid( void );

	void SetCurrentCarat( const CaratData_t &carat );
	void SetStartCarat( const CaratData_t &carat );
	void RecomputeCaratBounds( void );

private:
	CaratData_t	m_start;
	CaratData_t	m_current;
	IntVector3D	m_ivMins;
	IntVector3D	m_ivMaxs;
	bool		m_bSurfaceSelection;
	bool		m_bNeedsRecomputeBounds;
};

#endif // CARAT_H
