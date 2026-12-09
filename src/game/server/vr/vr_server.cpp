//========= Portal 2 VR ============//
//
// Purpose: Server side storage of the VR controller pose sent by each
//          player in its usercmds.
//
//=============================================================================//

#include "cbase.h"
#include "usercmd.h"
#include "vr/vr_server.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

struct VRServerPlayerPose_t
{
	bool m_bActive;
	Vector m_vecControllerPos;
	QAngle m_angControllerAngles;
};

static VRServerPlayerPose_t s_VRPlayerPoses[MAX_PLAYERS + 1];

void VR_UpdateServerPlayerPose( int nPlayerIndex, const CUserCmd *pCmd )
{
	if ( nPlayerIndex <= 0 || nPlayerIndex > MAX_PLAYERS || !pCmd )
		return;

	VRServerPlayerPose_t &pose = s_VRPlayerPoses[nPlayerIndex];
	pose.m_bActive = pCmd->vr_active;
	pose.m_vecControllerPos = pCmd->vr_controller_pos;
	pose.m_angControllerAngles = pCmd->vr_controller_angles;
}

bool VR_GetServerPlayerPose( int nPlayerIndex, Vector &vecPos, QAngle &angAim )
{
	if ( nPlayerIndex <= 0 || nPlayerIndex > MAX_PLAYERS )
		return false;

	const VRServerPlayerPose_t &pose = s_VRPlayerPoses[nPlayerIndex];
	if ( !pose.m_bActive )
		return false;

	vecPos = pose.m_vecControllerPos;
	angAim = pose.m_angControllerAngles;
	return true;
}
