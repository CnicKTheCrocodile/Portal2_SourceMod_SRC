//========= Portal 2 VR ============//
//
// Purpose: VR helpers shared by client.dll and server.dll.
//
//=============================================================================//

#include "cbase.h"
#include "vr/vr_shared.h"

#ifdef CLIENT_DLL
#include "vr/vr_system.h"
#else
#include "vr/vr_server.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

bool VR_GetPlayerControllerPose( CBasePlayer *pPlayer, Vector &vecPos, QAngle &angAim )
{
	if ( !pPlayer )
		return false;

#ifdef CLIENT_DLL
	CVRSystem *pVR = VRSystem();
	if ( !pVR || !pVR->IsActive() || !pPlayer->IsLocalPlayer() )
		return false;

	vecPos = pVR->GetRightControllerAbsPos();
	angAim = pVR->GetRightControllerAbsAngle();
	return true;
#else
	return VR_GetServerPlayerPose( pPlayer->entindex(), vecPos, angAim );
#endif
}

QAngle VR_GetPlayerAimAngles( CBasePlayer *pPlayer )
{
	Vector vecPos;
	QAngle angAim;
	if ( VR_GetPlayerControllerPose( pPlayer, vecPos, angAim ) )
		return angAim;

	return pPlayer->EyeAngles();
}
