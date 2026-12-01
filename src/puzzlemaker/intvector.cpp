//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Integer 3D grid vector class implementation
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "intvector.h"

//-----------------------------------------------------------------------------
// Constructors
//-----------------------------------------------------------------------------
IntVector3D::IntVector3D( void )
	: m_nX( 0 )
	, m_nY( 0 )
	, m_nZ( 0 )
{
}

IntVector3D::IntVector3D( const IntVector3D &v )
	: m_nX( v.m_nX )
	, m_nY( v.m_nY )
	, m_nZ( v.m_nZ )
{
}

IntVector3D::IntVector3D( int ix, int iy, int iz )
	: m_nX( ix )
	, m_nY( iy )
	, m_nZ( iz )
{
}

IntVector3D::IntVector3D( float x, float y, float z )
{
	m_nX = SnapFloat( x );
	m_nY = SnapFloat( y );
	m_nZ = SnapFloat( z );
}

//-----------------------------------------------------------------------------
// Initialization
//-----------------------------------------------------------------------------
void IntVector3D::Init( int ix, int iy, int iz )
{
	m_nX = ix;
	m_nY = iy;
	m_nZ = iz;
}

void IntVector3D::Init( float x, float y, float z )
{
	m_nX = SnapFloat( x );
	m_nY = SnapFloat( y );
	m_nZ = SnapFloat( z );
}

//-----------------------------------------------------------------------------
// Static approximation helpers
//-----------------------------------------------------------------------------
IntVector3D IntVector3D::ApproximateQVector3D_Round( const QVector3D &v )
{
	return IntVector3D( qRound( v.x() ), qRound( v.y() ), qRound( v.z() ) );
}

IntVector3D IntVector3D::ApproximateQVector3D_Truncate( const QVector3D &v )
{
	return IntVector3D( floorf( v.x() ), floorf( v.y() ), floorf( v.z() ) );
}

//-----------------------------------------------------------------------------
// Vector properties and operations
//-----------------------------------------------------------------------------
bool IntVector3D::isNull( void ) const
{
	return ( ( m_nX | m_nY | m_nZ ) == 0 );
}

int IntVector3D::lengthSquared( void ) const
{
	return ( m_nX * m_nX + m_nY * m_nY + m_nZ * m_nZ );
}

void IntVector3D::normalizeInPlace( void )
{
	if ( !isNull() )
	{
		if ( m_nX != 0 )
		{
			m_nX = ( m_nX > 0 ) ? 1 : -1;
		}
		if ( m_nY != 0 )
		{
			m_nY = ( m_nY > 0 ) ? 1 : -1;
		}
		if ( m_nZ != 0 )
		{
			m_nZ = ( m_nZ > 0 ) ? 1 : -1;
		}
	}
}

int IntVector3D::dotProduct( const IntVector3D &a, const IntVector3D &b )
{
	return ( a.m_nX * b.m_nX + a.m_nY * b.m_nY + a.m_nZ * b.m_nZ );
}

const IntVector3D IntVector3D::crossProduct( const IntVector3D &a, const IntVector3D &b )
{
	return IntVector3D(
		a.m_nY * b.m_nZ - a.m_nZ * b.m_nY,
		a.m_nZ * b.m_nX - a.m_nX * b.m_nZ,
		a.m_nX * b.m_nY - a.m_nY * b.m_nX );
}

//-----------------------------------------------------------------------------
// Comparison operators
//-----------------------------------------------------------------------------
bool IntVector3D::operator==( const IntVector3D &src ) const
{
	return ( m_nX == src.m_nX && m_nY == src.m_nY && m_nZ == src.m_nZ );
}

bool IntVector3D::operator!=( const IntVector3D &src ) const
{
	return ( m_nX != src.m_nX || m_nY != src.m_nY || m_nZ != src.m_nZ );
}

bool IntVector3D::operator<( const IntVector3D &v ) const
{
	return ( m_nX < v.m_nX && m_nY < v.m_nY && m_nZ < v.m_nZ );
}

bool IntVector3D::operator>( const IntVector3D &v ) const
{
	return ( m_nX > v.m_nX && m_nY > v.m_nY && m_nZ > v.m_nZ );
}

bool IntVector3D::operator<=( const IntVector3D &v ) const
{
	return ( m_nX <= v.m_nX && m_nY <= v.m_nY && m_nZ <= v.m_nZ );
}

bool IntVector3D::operator>=( const IntVector3D &v ) const
{
	return ( m_nX >= v.m_nX && m_nY >= v.m_nY && m_nZ >= v.m_nZ );
}

//-----------------------------------------------------------------------------
// Compound assignment operators
//-----------------------------------------------------------------------------
IntVector3D &IntVector3D::operator+=( const IntVector3D &v )
{
	m_nX += v.m_nX;
	m_nY += v.m_nY;
	m_nZ += v.m_nZ;
	return *this;
}

IntVector3D &IntVector3D::operator-=( const IntVector3D &v )
{
	m_nX -= v.m_nX;
	m_nY -= v.m_nY;
	m_nZ -= v.m_nZ;
	return *this;
}

IntVector3D &IntVector3D::operator*=( const int s )
{
	m_nX *= s;
	m_nY *= s;
	m_nZ *= s;
	return *this;
}

//-----------------------------------------------------------------------------
// Arithmetic operators
//-----------------------------------------------------------------------------
IntVector3D IntVector3D::operator-( void ) const
{
	return IntVector3D( -m_nX, -m_nY, -m_nZ );
}

IntVector3D IntVector3D::operator-( const IntVector3D &v ) const
{
	return IntVector3D( m_nX - v.m_nX, m_nY - v.m_nY, m_nZ - v.m_nZ );
}

IntVector3D IntVector3D::operator+( const IntVector3D &v ) const
{
	return IntVector3D( m_nX + v.m_nX, m_nY + v.m_nY, m_nZ + v.m_nZ );
}

//-----------------------------------------------------------------------------
// Matrix multiplication
//-----------------------------------------------------------------------------
IntVector3D operator*( const QMatrix4x4 &m, const IntVector3D &iv )
{
	return IntVector3D::FromQVector3D( m * iv.ToQVector3D() );
}
