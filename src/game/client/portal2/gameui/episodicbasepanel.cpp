//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: 
//
// $NoKeywords: $
//===========================================================================//

#include "episodicbasepanel.h"

#include "EngineInterface.h"
#include "steam/steam_api.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CEpisodicBasePanel	*g_pEpisodicBasePanel = NULL;

//-----------------------------------------------------------------------------
// Purpose: singleton accessor
//-----------------------------------------------------------------------------
CLegacyBasePanel *LegacyBasePanel()
{
	return g_pEpisodicBasePanel;
}

//-----------------------------------------------------------------------------
// Purpose: singleton accessor (constructs)
//-----------------------------------------------------------------------------
CLegacyBasePanel *LegacyBasePanelSingleton()
{
	if ( !g_pEpisodicBasePanel )
	{
		g_pEpisodicBasePanel = new CEpisodicBasePanel();
	}
	return g_pEpisodicBasePanel;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CEpisodicBasePanel::CEpisodicBasePanel()
: BaseClass( "EpisodicBasePanel" )
{
}

//-----------------------------------------------------------------------------
CEpisodicBasePanel::~CEpisodicBasePanel()
{
}

