//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Integer 3D grid vector class
//
//==========================================================================//

#ifndef INTVECTOR_H
#define INTVECTOR_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"

//-----------------------------------------------------------------------------
// IntVector3D - 3D integer vector for voxel coordinates and grid directions
//-----------------------------------------------------------------------------
class IntVector3D
{
public:
	IntVector3D( void );
	IntVector3D( const IntVector3D &v );
	IntVector3D( int ix, int iy, int iz );
	IntVector3D( float x, float y, float z );

	static IntVector3D FromQVector3D( const QVector3D &v ) { return IntVector3D( v.x(), v.y(), v.z() ); }
	QVector3D ToQVector3D( void ) const { return QVector3D( (float)m_nX, (float)m_nY, (float)m_nZ ); }

	static IntVector3D ApproximateQVector3D_Round( const QVector3D &v );
	static IntVector3D ApproximateQVector3D_Truncate( const QVector3D &v );

	void Init( int ix, int iy, int iz );
	void Init( float x, float y, float z );

	int x( void ) const { return m_nX; }
	int y( void ) const { return m_nY; }
	int z( void ) const { return m_nZ; }

	void setX( int ix ) { m_nX = ix; }
	void setY( int iy ) { m_nY = iy; }
	void setZ( int iz ) { m_nZ = iz; }
	void setX( float x ) { m_nX = SnapFloat( x ); }
	void setY( float y ) { m_nY = SnapFloat( y ); }
	void setZ( float z ) { m_nZ = SnapFloat( z ); }

	bool isNull( void ) const;
	int lengthSquared( void ) const;
	void normalizeInPlace( void );

	static int dotProduct( const IntVector3D &a, const IntVector3D &b );
	static const IntVector3D crossProduct( const IntVector3D &a, const IntVector3D &b );

	bool operator==( const IntVector3D &src ) const;
	bool operator!=( const IntVector3D &src ) const;
	bool operator<( const IntVector3D &v ) const;
	bool operator>( const IntVector3D &v ) const;
	bool operator<=( const IntVector3D &v ) const;
	bool operator>=( const IntVector3D &v ) const;

	IntVector3D &operator+=( const IntVector3D &v );
	IntVector3D &operator-=( const IntVector3D &v );
	IntVector3D &operator*=( const int s );

	IntVector3D operator+( const IntVector3D &v ) const;
	IntVector3D operator-( const IntVector3D &v ) const;
	IntVector3D operator-( void ) const;

private:
	// Explicitly disabled implicit float conversions / divisions
	IntVector3D &operator+=( const QVector3D &v );
	IntVector3D &operator-=( const QVector3D &v );
	QVector3D operator+( const QVector3D &v ) const;
	QVector3D operator-( const QVector3D &v ) const;

	int SnapFloat( float f ) { return ( f < 0.0f ) ? (int)( f - 0.5f ) : (int)( f + 0.5f ); }
	operator const QVector3D( void ) const;
	IntVector3D &operator/=( const int s );
	IntVector3D operator/( const int s ) const;
	float length( void ) const;

	int m_nX;
	int m_nY;
	int m_nZ;
};

inline IntVector3D operator*( const IntVector3D &iv, int s )
{
	IntVector3D result( iv );
	result *= s;
	return result;
}

inline IntVector3D operator*( int s, const IntVector3D &iv )
{
	IntVector3D result( iv );
	result *= s;
	return result;
}

IntVector3D operator*( const QMatrix4x4 &m, const IntVector3D &iv );

inline bool NearEnough( float a, float b, float epsilon = 0.001f )
{
	return qAbs( a - b ) <= epsilon;
}

inline bool NearEnough( const QVector3D &a, const QVector3D &b, float epsilon = 0.001f )
{
	return ( qAbs( a.x() - b.x() ) <= epsilon ) &&
		   ( qAbs( a.y() - b.y() ) <= epsilon ) &&
		   ( qAbs( a.z() - b.z() ) <= epsilon );
}

#endif // INTVECTOR_H
