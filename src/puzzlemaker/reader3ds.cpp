//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 3DS mesh file reader for selection/editor models
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "reader3ds.h"

//-----------------------------------------------------------------------------
// Constructor / Destructor
//-----------------------------------------------------------------------------
Reader3DS::Reader3DS( void )
	: m_pFile( NULL )
	, m_pInstream( NULL )
	, m_iVersion( 0 )
{
	m_pFile = new QFile( "" );
}

Reader3DS::~Reader3DS( void )
{
}

//-----------------------------------------------------------------------------
// Set and open the 3DS file for reading
//-----------------------------------------------------------------------------
bool Reader3DS::SetFile( const QString &filename )
{
	if ( m_pFile->isOpen() )
	{
		m_pFile->close();
	}

	m_pFile->setFileName( filename );
	if ( !m_pFile->exists() )
	{
		qDebug() << "   *!* 3ds file doesn't exist" << filename;
		return false;
	}

	if ( !m_pFile->open( QIODevice::ReadOnly ) )
	{
		qDebug() << "   *!* can't open 3ds file" << filename;
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Parse all chunks from the opened 3DS file
//-----------------------------------------------------------------------------
bool Reader3DS::ReadFile( void )
{
	m_pInstream = new QDataStream( m_pFile );
	m_pInstream->setVersion( QDataStream::Qt_4_6 );
	m_pInstream->setFloatingPointPrecision( QDataStream::SinglePrecision );
	m_pInstream->setByteOrder( QDataStream::LittleEndian );

	int parseError = 0;
	while ( !m_pInstream->atEnd() && parseError == 0 )
	{
		parseError = ParseChunk();
	}

	if ( m_pFile->isOpen() )
	{
		m_pFile->close();
	}

	if ( parseError != 0 )
	{
		qDebug() << parseError << "Error parsing file File.\n";
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Clear parsed mesh data
//-----------------------------------------------------------------------------
void Reader3DS::UnloadFile( void )
{
	m_vecFaces1.clear();
	m_vecFaces2.clear();
	m_vecFaces3.clear();
	m_vecfvertX.clear();
	m_vecfvertY.clear();
	m_vecfvertZ.clear();
	m_vecfvertU.clear();
	m_vecfvertV.clear();
}

//-----------------------------------------------------------------------------
// Mesh data accessors
//-----------------------------------------------------------------------------
int Reader3DS::TriArraySize( void )
{
	return m_vecFaces1.size();
}

Reader3DS::Vertex_t Reader3DS::VertexCoordsAt( int index )
{
	Vertex_t vertex;
	vertex.x = m_vecfvertX[index];
	vertex.y = m_vecfvertY[index];
	vertex.z = m_vecfvertZ[index];
	vertex.u = m_vecfvertU[index];
	vertex.v = m_vecfvertV[index];
	return vertex;
}

QVector3D Reader3DS::VertexPosAt( int index )
{
	return QVector3D( m_vecfvertX[index], m_vecfvertY[index], m_vecfvertZ[index] );
}

Reader3DS::Face_t Reader3DS::FaceAt( int index )
{
	Face_t face;
	face.v1 = m_vecFaces1[index];
	face.v2 = m_vecFaces2[index];
	face.v3 = m_vecFaces3[index];
	return face;
}

//-----------------------------------------------------------------------------
// Parse a single 3DS binary chunk
//-----------------------------------------------------------------------------
int Reader3DS::ParseChunk( void )
{
	if ( m_pInstream->status() == QDataStream::ReadPastEnd )
	{
		qDebug() << "The data stream has read past the end of the data in the underlying device.";
		return 1;
	}

	unsigned short chunkID = ReadShort();
	unsigned int chunkSize = Read32();

	switch ( chunkID )
	{
	case 0x4D4D: // MAIN3DS
		if ( chunkSize != m_pFile->size() )
		{
			qDebug() << "*** Warning: does not match Size of file" << m_pFile->size();
			return 3;
		}
		break;

	case 0x0002: // M3D_VERSION
		m_iVersion = Read32();
		if ( m_iVersion < 3 )
		{
			qDebug() << "\n*** Warning: This translator can only read 3DS files of version 3.0 and higher\n";
			qDebug() << "*** Warning: The version of the file you want to read is: " << m_iVersion << "\n";
			return 4;
		}
		break;

	case 0x3D3D: // EDIT3DS
		break;

	case 0x4000: // EDIT_OBJECT
		{
			QString name = ReadLongName();
		}
		break;

	case 0x4100: // OBJ_TRIMESH
		break;

	case 0x4110: // TRI_VERTEXL
		{
			int vertexCount = ReadShort();
			m_vecfvertX.resize( vertexCount );
			m_vecfvertY.resize( vertexCount );
			m_vecfvertZ.resize( vertexCount );
			for ( int i = 0; i < vertexCount; ++i )
			{
				m_vecfvertX[i] = ReadFloat();
				m_vecfvertY[i] = ReadFloat();
				m_vecfvertZ[i] = ReadFloat();
			}
		}
		break;

	case 0x4120: // TRI_FACEL1
		{
			int faceCount = ReadShort();
			m_vecFaces1.resize( faceCount );
			m_vecFaces2.resize( faceCount );
			m_vecFaces3.resize( faceCount );
			for ( int i = 0; i < faceCount; ++i )
			{
				m_vecFaces1[i] = ReadShort();
				m_vecFaces2[i] = ReadShort();
				m_vecFaces3[i] = ReadShort();
				ReadShort(); // face flags
			}
		}
		break;

	case 0x4140: // TRI_MAPPINGCOORS
		{
			int vertexCount = ReadShort();
			m_vecfvertU.resize( vertexCount );
			m_vecfvertV.resize( vertexCount );
			for ( int i = 0; i < vertexCount; ++i )
			{
				m_vecfvertU[i] = ReadFloat();
				m_vecfvertV[i] = ReadFloat();
			}
		}
		break;

	default:
		m_pInstream->skipRawData( chunkSize - 6 );
		break;
	}

	return 0;
}

//-----------------------------------------------------------------------------
// Stream read helpers
//-----------------------------------------------------------------------------
unsigned char Reader3DS::ReadChar( void )
{
	unsigned char data = 0;
	*m_pInstream >> data;
	return data;
}

unsigned short Reader3DS::ReadShort( void )
{
	unsigned short data = 0;
	*m_pInstream >> data;
	return qFromLittleEndian( data );
}

unsigned int Reader3DS::Read32( void )
{
	unsigned int data = 0;
	*m_pInstream >> data;
	return qFromLittleEndian( data );
}

float Reader3DS::ReadFloat( void )
{
	float data = 0.0f;
	*m_pInstream >> data;
	return ntohf( data );
}

float Reader3DS::ntohf( const float val )
{
	if ( QSysInfo::ByteOrder == QSysInfo::BigEndian )
	{
		unsigned int uVal;
		memcpy( &uVal, &val, sizeof( float ) );
		uVal = ( ( uVal & 0x000000FFu ) << 24 ) |
			   ( ( uVal & 0x0000FF00u ) << 8  ) |
			   ( ( uVal & 0x00FF0000u ) >> 8  ) |
			   ( ( uVal & 0xFF000000u ) >> 24 );
		float fRet;
		memcpy( &fRet, &uVal, sizeof( float ) );
		return fRet;
	}

	return val;
}

QString Reader3DS::ReadLongName( void )
{
	char letter = (char)ReadChar();
	if ( letter == '\0' )
	{
		return QString( "dummy" );
	}

	QString name( "" );
	while ( letter != '\0' )
	{
		name.append( letter );
		letter = (char)ReadChar();
	}

	return name;
}
