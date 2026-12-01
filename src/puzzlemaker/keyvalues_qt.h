//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: KeyValues wrapper supporting both Engine and standalone Qt builds
//
//==========================================================================//

#ifndef KEYVALUES_QT_H
#define KEYVALUES_QT_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "intvector.h"

extern QVector3D QStringToQVector3D( const QString &string );
extern IntVector3D QStringToIntVector3D( const QString &string );

#if !defined( QT_DLL )

//-----------------------------------------------------------------------------
// CKeyValues - thin subclass of Source KeyValues with PuzzleMaker helpers
//-----------------------------------------------------------------------------
class CKeyValues : public KeyValues
{
public:
	CKeyValues( const char *pName ) : KeyValues( pName ) {}

	bool LoadFromFile( const char *pFileName )
	{
		CUtlBuffer buffer;
		if ( g_pFullFileSystem->ReadFile( pFileName, NULL, buffer ) )
		{
			buffer.SetBufferType( true, true );
			return KeyValues::LoadFromBuffer( pFileName, buffer );
		}
		return false;
	}

	bool SaveToFile( const char *pFileName )
	{
		return KeyValues::SaveToFile( g_pFullFileSystem, pFileName );
	}

	CKeyValues *GetFirstSubKey( void ) { return static_cast< CKeyValues * >( KeyValues::GetFirstSubKey() ); }
	CKeyValues *GetNextKey( void ) { return static_cast< CKeyValues * >( KeyValues::GetNextKey() ); }
	CKeyValues *FindKey( const char *keyName ) { return static_cast< CKeyValues * >( KeyValues::FindKey( keyName, false ) ); }

	CKeyValues *CreateKey( const char *keyName )
	{
		CKeyValues *pKey = new CKeyValues( keyName );
		KeyValues::AddSubKey( pKey );
		return pKey;
	}

	QVector3D GetVector( const char *keyName )
	{
		CKeyValues *pKey = FindKey( keyName );
		if ( pKey )
		{
			return QStringToQVector3D( QString( pKey->GetString() ) );
		}
		return QVector3D( 0.0f, 0.0f, 0.0f );
	}

	IntVector3D GetIntVector( const char *keyName )
	{
		CKeyValues *pKey = FindKey( keyName );
		if ( pKey )
		{
			return QStringToIntVector3D( QString( pKey->GetString() ) );
		}
		return IntVector3D( 0, 0, 0 );
	}

	void SetVector( const char *keyName, const QVector3D &value )
	{
		CFmtStr string( "%g %g %g", value.x(), value.y(), value.z() );
		SetString( keyName, string.Access() );
	}

	void SetIntVector( const char *keyName, const IntVector3D &value )
	{
		CFmtStr string( "%d %d %d", value.x(), value.y(), value.z() );
		SetString( keyName, string.Access() );
	}

private:
	CKeyValues( void );
};

#endif // !QT_DLL

#endif // KEYVALUES_QT_H
