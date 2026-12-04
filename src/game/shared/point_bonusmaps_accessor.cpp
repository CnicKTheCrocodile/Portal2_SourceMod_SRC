//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: Bonus maps accessor entity + challenge helpers. The Portal 2 GameUI
//          interface has no bonus maps functions, so these go through
//          IBonusMapsAccessor exposed by client.dll (classic GameUI database).
//
// $NoKeywords: $
//
//=============================================================================//

#include "cbase.h"

#include "ibonusmapsaccessor.h"
#include "fmtstr.h"
#include "igameevents.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Finds the bonus maps database living in client.dll (listen server only)
//-----------------------------------------------------------------------------
static IBonusMapsAccessor *GetBonusMapsAccessor( void )
{
	static IBonusMapsAccessor *s_pAccessor = NULL;
	if ( s_pAccessor )
		return s_pAccessor;

#ifndef CLIENT_DLL
	if ( engine->IsDedicatedServer() )
		return NULL;
#endif

	CreateInterfaceFn clientFactory = Sys_GetFactory( "client.dll" );
	if ( clientFactory )
	{
		s_pAccessor = (IBonusMapsAccessor *) clientFactory( BONUSMAPSACCESSOR_INTERFACE_VERSION, NULL );
	}

	return s_pAccessor;
}

#ifndef CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CPointBonusMapsAccessor : public CPointEntity
{
public:
	DECLARE_CLASS( CPointBonusMapsAccessor, CPointEntity );
	DECLARE_DATADESC();

	void InputUnlock( inputdata_t& inputdata );
	void InputComplete( inputdata_t& inputdata );
	void InputSave( inputdata_t& inputdata );

private:
	string_t	m_String_tFileName;
	string_t	m_String_tMapName;
};

BEGIN_DATADESC( CPointBonusMapsAccessor )
	DEFINE_KEYFIELD( m_String_tFileName, FIELD_STRING, "filename" ),
	DEFINE_KEYFIELD( m_String_tMapName, FIELD_STRING, "mapname" ),

	DEFINE_INPUTFUNC( FIELD_VOID, "Unlock", InputUnlock ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Complete", InputComplete ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Save", InputSave ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( point_bonusmaps_accessor, CPointBonusMapsAccessor );

void CPointBonusMapsAccessor::InputUnlock( inputdata_t& inputdata )
{
	IBonusMapsAccessor *pAccessor = GetBonusMapsAccessor();
	if ( pAccessor )
		pAccessor->Unlock( m_String_tFileName.ToCStr(), m_String_tMapName.ToCStr() );
}

void CPointBonusMapsAccessor::InputComplete( inputdata_t& inputdata )
{
	int iNumAdvancedComplete = 0;

	IBonusMapsAccessor *pAccessor = GetBonusMapsAccessor();
	if ( pAccessor )
	{
		pAccessor->Complete( m_String_tFileName.ToCStr(), m_String_tMapName.ToCStr() );
		iNumAdvancedComplete = pAccessor->NumAdvancedCompleted();
	}

	IGameEvent *event = gameeventmanager->CreateEvent( "advanced_map_complete" );
	if ( event )
	{
		event->SetInt( "numadvanced", iNumAdvancedComplete );
		gameeventmanager->FireEvent( event );
	}
}

void CPointBonusMapsAccessor::InputSave( inputdata_t& inputdata )
{
	IBonusMapsAccessor *pAccessor = GetBonusMapsAccessor();
	if ( pAccessor )
		pAccessor->Save();
}

#endif

void BonusMapChallengeUpdate( const char *pchFileName, const char *pchMapName, const char *pchChallengeName, int iBest )
{
	int piNumMedals[ 3 ] = {0};

	IBonusMapsAccessor *pAccessor = GetBonusMapsAccessor();
	if ( pAccessor )
	{
		pAccessor->ChallengeUpdate( pchFileName, pchMapName, pchChallengeName, iBest );
		pAccessor->NumMedals( piNumMedals );
	}

	IGameEvent *event = gameeventmanager->CreateEvent( "challenge_map_complete" );
	if ( event )
	{
		event->SetInt( "numbronze", piNumMedals[ 0 ] );
		event->SetInt( "numsilver", piNumMedals[ 1 ] );
		event->SetInt( "numgold", piNumMedals[ 2 ] );
		gameeventmanager->FireEvent( event );
	}
}

void BonusMapChallengeNames( char *pchFileName, char *pchMapName, char *pchChallengeName )
{
	IBonusMapsAccessor *pAccessor = GetBonusMapsAccessor();
	if ( pAccessor )
		pAccessor->ChallengeNames( pchFileName, pchMapName, pchChallengeName );
}

void BonusMapChallengeObjectives( int &iBronze, int &iSilver, int &iGold )
{
	IBonusMapsAccessor *pAccessor = GetBonusMapsAccessor();
	if ( pAccessor )
		pAccessor->ChallengeObjectives( iBronze, iSilver, iGold );
}
