//========= Portal 2 VR ============//
//
// Purpose: Server side storage of the VR controller pose sent by each
//          player in its usercmds.
//
//=============================================================================//

#ifndef VR_SERVER_H
#define VR_SERVER_H
#ifdef _WIN32
#pragma once
#endif

class CUserCmd;

// Stores the VR data of a usercmd for the player with this entity index
void VR_UpdateServerPlayerPose( int nPlayerIndex, const CUserCmd *pCmd );

// Returns true when the player is using VR; vecPos/angAim receive its controller pose
bool VR_GetServerPlayerPose( int nPlayerIndex, Vector &vecPos, QAngle &angAim );

#endif // VR_SERVER_H
