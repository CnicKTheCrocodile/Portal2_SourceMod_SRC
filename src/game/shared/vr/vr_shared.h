//========= Portal 2 VR ============//
//
// Purpose: VR helpers shared by client.dll and server.dll.
//
//          On the client the data comes from the local VR system, on the
//          server from the VR fields of the player's usercmds.
//
//=============================================================================//

#ifndef VR_SHARED_H
#define VR_SHARED_H
#ifdef _WIN32
#pragma once
#endif

// Must be included after cbase.h (CBasePlayer is C_BasePlayer on the client)
class CBasePlayer;

// Particle system used for the VR laser sight
#define VR_LASER_PARTICLE "robot_point_beam"

// Returns true when the player aims with a tracked VR controller.
// vecPos and angAim receive the aiming controller pose (world space).
bool VR_GetPlayerControllerPose( CBasePlayer *pPlayer, Vector &vecPos, QAngle &angAim );

// Aim angles of the player: the VR controller angles when the player uses VR,
// the regular eye angles otherwise.
QAngle VR_GetPlayerAimAngles( CBasePlayer *pPlayer );

#endif // VR_SHARED_H
