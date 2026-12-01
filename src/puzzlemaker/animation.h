//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Animation controller template and facing/selection enums
//
//==========================================================================//

#ifndef ANIMATION_H
#define ANIMATION_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"

extern double g_flDeltaTime;

enum AnimationAction_t
{
	ANIM_HIDE_AFTER_COMPLETE = 0,
	ANIM_ACTION_COUNT = 1,
};

enum FacingMethod_t
{
	FACE_SAME_AS_PARENT = 0,
	FACE_CAMERA = 1,
	FACE_CAMERA_XY_ONLY = 2,
};

enum SelectState_t
{
	SELECT_STATE_UNSELECTED = 0,
	SELECT_STATE_HOVER = 1,
	SELECT_STATE_SOLE_SELECTION = 2,
	SELECT_STATE_ONE_OF_MANY = 3,
};

//-----------------------------------------------------------------------------
// CAnimationController - manages studio model animation sequences and queues
//-----------------------------------------------------------------------------
template < class T >
class CAnimationController
{
public:
	typedef void ( T::*AnimCallback_t )( AnimationAction_t );

	struct AnimationEvent_t
	{
		int					m_nSequence;
		T					*m_pObj;
		AnimCallback_t		pFnCallback;
		AnimationAction_t	action;
	};

	CAnimationController( void )
		: m_nModelHandle( 0 )
		, m_flCycle( 0.0f )
		, m_flCycleRate( 1.0f )
		, m_bLooping( false )
	{
		m_currentEvent.m_nSequence = 0;
		m_currentEvent.m_pObj = NULL;
		m_currentEvent.pFnCallback = NULL;
	}

	void SetModelHandle( int nModelHandle )
	{
		m_nModelHandle = nModelHandle;
	}

	void SetSequence( const int &nSequence, T *pObj = NULL, AnimCallback_t func = NULL, AnimationAction_t action = ANIM_ACTION_COUNT )
	{
		m_eventQueue.clear();

		AnimationEvent_t newEvent;
		newEvent.m_nSequence = nSequence;
		newEvent.m_pObj = pObj;
		newEvent.pFnCallback = func;
		newEvent.action = action;

		SetCurrentEvent( newEvent );
	}

	void QueueNextSequence( const int &nSequence, T *pObj = NULL, AnimCallback_t func = NULL, AnimationAction_t action = ANIM_ACTION_COUNT )
	{
		m_eventQueue.clear();
		QueueSequence( nSequence, pObj, func, action );
	}

	void QueueSequence( const int &nSequence, T *pObj = NULL, AnimCallback_t func = NULL, AnimationAction_t action = ANIM_ACTION_COUNT )
	{
		AnimationEvent_t newEvent;
		newEvent.m_nSequence = nSequence;
		newEvent.m_pObj = pObj;
		newEvent.pFnCallback = func;
		newEvent.action = action;

		m_eventQueue.push_back( newEvent );
	}

	void UpdateAnimation( void )
	{
		float flDeltaTime = (float)g_flDeltaTime;
		if ( !m_eventQueue.isEmpty() && m_bLooping )
		{
			if ( m_flCycle < 0.5f )
			{
				flDeltaTime = -flDeltaTime;
			}
			flDeltaTime *= 3.0f;
		}

		if ( UpdateCycle( flDeltaTime ) )
		{
			if ( !m_eventQueue.isEmpty() )
			{
				AnimationEvent_t animEvent = m_eventQueue.front();
				m_eventQueue.pop_front();
				SetCurrentEvent( animEvent );
			}
		}
	}

	void ClearSequenceQueue( void ) { m_eventQueue.clear(); }
	int GetSequence( void ) const { return m_currentEvent.m_nSequence; }
	float GetCycle( void ) const { return m_flCycle; }
	bool IsLooping( void ) const { return m_bLooping; }

private:
	void SetCycle( const float &flCycle ) { m_flCycle = flCycle; }
	bool UpdateCycle( const float &flDeltaTime )
	{
		bool bSequenceNotComplete = ( m_flCycle > 0.0f && m_flCycle < 1.0f );
		m_flCycle += m_flCycleRate * flDeltaTime;

		if ( m_flCycle >= 1.0f || m_flCycle <= 0.0f )
		{
			if ( m_bLooping )
			{
				m_flCycle -= 1.0f;
			}

			if ( bSequenceNotComplete && m_currentEvent.m_pObj != NULL && m_currentEvent.pFnCallback != NULL )
			{
				( m_currentEvent.m_pObj->*( m_currentEvent.pFnCallback ) )( m_currentEvent.action );
			}

			return true;
		}

		return false;
	}

	void SetCurrentEvent( const AnimationEvent_t &event )
	{
		m_currentEvent = event;
		m_flCycle = 0.0f;
		g_PuzzleMaker.GetAnimationInfo( m_nModelHandle, m_currentEvent.m_nSequence, &m_flCycleRate, &m_bLooping );
	}

	QVector< AnimationEvent_t >	m_eventQueue;
	AnimationEvent_t			m_currentEvent;
	int							m_nModelHandle;
	float						m_flCycle;
	float						m_flCycleRate;
	bool						m_bLooping;
};

#endif // ANIMATION_H
