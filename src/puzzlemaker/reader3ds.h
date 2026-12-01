//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 3DS mesh file reader for selection/editor models
//
//==========================================================================//

#ifndef READER3DS_H
#define READER3DS_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"

//-----------------------------------------------------------------------------
// Reader3DS - parses binary .3ds geometry files into vertex/face arrays
//-----------------------------------------------------------------------------
class CPuzzleModel;

class Reader3DS
{
	friend class CPuzzleModel;

public:
	struct Vertex_t
	{
		float x;
		float y;
		float z;
		float u;
		float v;
	};

	struct Face_t
	{
		int v1;
		int v2;
		int v3;
	};

	Reader3DS( void );
	~Reader3DS( void );

	bool SetFile( const QString &filename );
	bool ReadFile( void );
	void UnloadFile( void );

	int TriArraySize( void );
	Vertex_t VertexCoordsAt( int index );
	QVector3D VertexPosAt( int index );
	Face_t FaceAt( int index );

private:
	int ParseChunk( void );
	unsigned char ReadChar( void );
	unsigned short ReadShort( void );
	unsigned int Read32( void );
	QString ReadLongName( void );
	float ReadFloat( void );
	float ntohf( const float val );

	QFile					*m_pFile;
	QDataStream				*m_pInstream;
	QVector< float >		m_vecfvertX;
	QVector< float >		m_vecfvertY;
	QVector< float >		m_vecfvertZ;
	QVector< float >		m_vecfvertU;
	QVector< float >		m_vecfvertV;
	QVector< unsigned short > m_vecFaces1;
	QVector< unsigned short > m_vecFaces2;
	QVector< unsigned short > m_vecFaces3;
	int						m_iVersion;
};

#endif // READER3DS_H
