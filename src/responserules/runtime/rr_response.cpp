//========= portal2_src lite (VS2022) - responserules_runtime rewrite ==========
//
// CRR_Response: the response returned to the server after a lookup.
//
//=============================================================================
#include "rrbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace ResponseRules;

CRR_Response::CRR_Response() : m_fMatchScore( 0 )
{
	m_Type = RESPONSE_NONE;
	m_szResponseName[ 0 ] = 0;
	m_szMatchingRule[ 0 ] = 0;
	m_szContext = NULL;
	m_bApplyContextToWorld = false;
	m_Params.m_pFollowup = NULL;
}

CRR_Response::CRR_Response( const CRR_Response &from ) : m_fMatchScore( 0 )
{
	m_szContext = NULL;
	*this = from;
}

CRR_Response &CRR_Response::operator=( const CRR_Response &from )
{
	if ( this == &from )
		return *this;

	m_Type = from.m_Type;
	V_memcpy( m_szResponseName, from.m_szResponseName, sizeof( m_szResponseName ) );
	V_memcpy( m_szMatchingRule, from.m_szMatchingRule, sizeof( m_szMatchingRule ) );
	m_Params = from.m_Params;
	m_fMatchScore = from.m_fMatchScore;
	SetContext( from.m_szContext );
	m_bApplyContextToWorld = from.m_bApplyContextToWorld;
	return *this;
}

CRR_Response::~CRR_Response()
{
	if ( m_szContext )
	{
		delete[] m_szContext;
		m_szContext = NULL;
	}
}

// Declared private in the header: CRR_Response must not be allocated with new/delete.
void CRR_Response::operator delete( void *p )
{
	AssertMsg( 0, "CRR_Response ne doit pas etre detruite avec delete" );
	::operator delete( p );
}

void CRR_Response::Invalidate()
{
	if ( m_szContext )
	{
		delete[] m_szContext;
		m_szContext = NULL;
	}
	m_Type = RESPONSE_NONE;
	m_szResponseName[ 0 ] = 0;
	m_szMatchingRule[ 0 ] = 0;
	m_bApplyContextToWorld = false;
	m_fMatchScore = 0;
	m_Params.m_pFollowup = NULL;
}

void CRR_Response::GetName( char *buf, size_t buflen ) const
{
	V_strncpy( buf, m_szResponseName, (int)buflen );
}

void CRR_Response::GetResponse( char *buf, size_t buflen ) const
{
	GetName( buf, buflen );
}

const char *CRR_Response::DescribeResponse( ResponseType_t type )
{
	if ( (int)type < 0 || (int)type >= NUM_RESPONSES )
	{
		Assert( 0 );
		return "???CRR_Response bogus index";
	}

	switch ( type )
	{
	default:
	case RESPONSE_NONE:		return "RESPONSE_NONE";
	case RESPONSE_SPEAK:	return "RESPONSE_SPEAK";
	case RESPONSE_SENTENCE:	return "RESPONSE_SENTENCE";
	case RESPONSE_SCENE:	return "RESPONSE_SCENE";
	case RESPONSE_RESPONSE:	return "RESPONSE_RESPONSE";
	case RESPONSE_PRINT:	return "RESPONSE_PRINT";
	case RESPONSE_ENTITYIO:	return "RESPONSE_ENTITYIO";
	}
}

void CRR_Response::Init( ResponseType_t type, const char *responseName, const ResponseParams &responseparams,
						 const char *ruleName, const char *applyContext, bool bApplyContextToWorld )
{
	m_Type = (byte)type;
	V_strncpy( m_szResponseName, responseName ? responseName : "", sizeof( m_szResponseName ) );
	V_strncpy( m_szMatchingRule, ruleName ? ruleName : "NULL", sizeof( m_szMatchingRule ) );
	m_Params = responseparams;
	SetContext( applyContext );
	m_bApplyContextToWorld = bApplyContextToWorld;
}

void CRR_Response::Describe( const CriteriaSet *pDebugCriteria )
{
	if ( pDebugCriteria )
	{
		DevMsg( "Search criteria:\n" );
		pDebugCriteria->Describe();
	}

	if ( m_szMatchingRule[ 0 ] )
	{
		DevMsg( "Matched rule '%s', ", m_szMatchingRule );
	}
	if ( m_szContext )
	{
		DevMsg( "Contexts to set '%s' on %s, ", m_szContext, m_bApplyContextToWorld ? "world" : "speaker" );
	}

	DevMsg( "response %s = '%s'\n", DescribeResponse( (ResponseType_t)m_Type ), m_szResponseName );
}

soundlevel_t CRR_Response::GetSoundLevel() const
{
	if ( m_Params.flags & ResponseParams::RG_SOUNDLEVEL )
		return (soundlevel_t)m_Params.soundlevel;

	return SNDLVL_TALKING;
}

float CRR_Response::GetRespeakDelay() const
{
	if ( m_Params.flags & ResponseParams::RG_RESPEAKDELAY )
	{
		interval_t temp;
		m_Params.respeakdelay.ToInterval( temp );
		return RandomInterval( temp );
	}
	return 0.0f;
}

float CRR_Response::GetWeaponDelay() const
{
	if ( m_Params.flags & ResponseParams::RG_WEAPONDELAY )
	{
		interval_t temp;
		m_Params.weapondelay.ToInterval( temp );
		return RandomInterval( temp );
	}
	return 0.0f;
}

bool CRR_Response::GetSpeakOnce() const
{
	return ( m_Params.flags & ResponseParams::RG_SPEAKONCE ) != 0;
}

bool CRR_Response::ShouldntUseScene() const
{
	return ( m_Params.flags & ResponseParams::RG_DONT_USE_SCENE ) != 0;
}

bool CRR_Response::ShouldBreakOnNonIdle( void ) const
{
	return ( m_Params.flags & ResponseParams::RG_STOP_ON_NONIDLE ) != 0;
}

int CRR_Response::GetOdds() const
{
	if ( m_Params.flags & ResponseParams::RG_ODDS )
		return m_Params.odds;
	return 100;
}

float CRR_Response::GetDelay() const
{
	if ( m_Params.flags & ResponseParams::RG_DELAYAFTERSPEAK )
	{
		interval_t temp;
		m_Params.delay.ToInterval( temp );
		return RandomInterval( temp );
	}
	return 0.0f;
}

float CRR_Response::GetPreDelay() const
{
	if ( m_Params.flags & ResponseParams::RG_DELAYBEFORESPEAK )
	{
		interval_t temp;
		m_Params.predelay.ToInterval( temp );
		return RandomInterval( temp );
	}
	return 0.0f;
}

void CRR_Response::SetContext( const char *context )
{
	if ( m_szContext )
	{
		delete[] m_szContext;
		m_szContext = NULL;
	}

	if ( context )
	{
		int len = V_strlen( context );
		m_szContext = new char[ len + 1 ];
		V_memcpy( m_szContext, context, len );
		m_szContext[ len ] = 0;
	}
}
