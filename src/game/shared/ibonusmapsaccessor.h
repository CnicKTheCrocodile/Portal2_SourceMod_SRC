//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Bridge between the server and the bonus maps database that lives
//          in client.dll (classic GameUI). Replaces the Portal 1 IGameUI calls
//          (BonusMapChallengeUpdate, BonusMapChallengeObjectives, ...) which
//          do not exist in the Portal 2 GameUI interface.
//
//=============================================================================//

#ifndef IBONUSMAPSACCESSOR_H
#define IBONUSMAPSACCESSOR_H
#ifdef _WIN32
#pragma once
#endif

#define BONUSMAPSACCESSOR_INTERFACE_VERSION "BonusMapsAccessor001"

abstract_class IBonusMapsAccessor
{
public:
	virtual void ChallengeNames( char *pchFileName, char *pchMapName, char *pchChallengeName ) = 0;
	virtual void ChallengeObjectives( int &iBronze, int &iSilver, int &iGold ) = 0;
	virtual void ChallengeUpdate( const char *pchFileName, const char *pchMapName, const char *pchChallengeName, int iBest ) = 0;
	virtual void NumMedals( int piNumMedals[ 3 ] ) = 0;
	virtual void Unlock( const char *pchFileName, const char *pchMapName ) = 0;
	virtual void Complete( const char *pchFileName, const char *pchMapName ) = 0;
	virtual int  NumAdvancedCompleted( void ) = 0;
	virtual void Save( void ) = 0;
};

#endif // IBONUSMAPSACCESSOR_H
