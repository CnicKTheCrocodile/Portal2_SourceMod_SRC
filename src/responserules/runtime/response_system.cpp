//========= portal2_src lite (VS2022) - responserules_runtime rewrite ==========
//
// CResponseSystem: parses the rule scripts (scripts/talker/*.txt)
// and finds the best response for a set of criteria.
//
// Rewritten from the Portal 2 headers (common/responserules) and the
// documented behavior of the Source response system.
//
//=============================================================================
#include "rrbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace ResponseRules;

CResponseSystem::ExcludeList_t CResponseSystem::m_DebugExcludeList( 4, 0 );

//-----------------------------------------------------------------------------
// Utilities
//-----------------------------------------------------------------------------
ResponseType_t ComputeResponseType( const char *s )
{
	if ( !s )
		return RESPONSE_NONE;

	switch ( s[ 0 ] )
	{
	default:
		break;
	case 's':
		switch ( s[ 1 ] )
		{
		default:
			break;
		case 'c':
			return RESPONSE_SCENE;
		case 'e':
			return RESPONSE_SENTENCE;
		case 'p':
			return RESPONSE_SPEAK;
		}
		break;
	case 'r':
		return RESPONSE_RESPONSE;
	case 'p':
		return RESPONSE_PRINT;
	case 'e':
		return RESPONSE_ENTITYIO;
	}

	return RESPONSE_NONE;
}

static bool RR_IsNumeric( const char *s )
{
	if ( !s || !*s )
		return false;

	bool bSeenDigit = false;
	bool bSeenDot = false;
	if ( *s == '-' || *s == '+' )
		s++;

	for ( ; *s; s++ )
	{
		if ( *s >= '0' && *s <= '9' )
		{
			bSeenDigit = true;
		}
		else if ( *s == '.' && !bSeenDot )
		{
			bSeenDot = true;
		}
		else
		{
			return false;
		}
	}
	return bSeenDigit;
}

// Local equivalent of TextToSoundLevel (tokens are already lowercase)
static soundlevel_t RR_TextToSoundLevel( const char *key )
{
	if ( !key || !key[ 0 ] )
		return SNDLVL_NORM;

	if ( RR_IsNumeric( key ) )
		return (soundlevel_t)atoi( key );

	if ( !V_strnicmp( key, "sndlvl_", 7 ) )
	{
		const char *p = key + 7;
		if ( !V_stricmp( p, "none" ) )			return SNDLVL_NONE;
		if ( !V_stricmp( p, "norm" ) )			return SNDLVL_NORM;
		if ( !V_stricmp( p, "idle" ) )			return SNDLVL_IDLE;
		if ( !V_stricmp( p, "static" ) )		return SNDLVL_STATIC;
		if ( !V_stricmp( p, "statement" ) )		return (soundlevel_t)70; // "statement"
		if ( !V_stricmp( p, "talking" ) )		return SNDLVL_TALKING;
		if ( !V_stricmp( p, "gunfire" ) )		return SNDLVL_GUNFIRE;
		int db = atoi( p ); // "75db" -> 75
		if ( db > 0 )
			return (soundlevel_t)db;
	}

	DevMsg( "ResponseSystem: niveau sonore inconnu '%s', SNDLVL_NORM utilise\n", key );
	return SNDLVL_NORM;
}

//-----------------------------------------------------------------------------
// Construction
//-----------------------------------------------------------------------------
CResponseSystem::CResponseSystem() :
	m_FileDispatch( 0, 0, DefLessFunc( unsigned int ) ),
	m_RuleDispatch( 0, 0, DefLessFunc( unsigned int ) ),
	m_ResponseDispatch( 0, 0, DefLessFunc( unsigned int ) ),
	m_ResponseGroupDispatch( 0, 0, DefLessFunc( unsigned int ) ),
	m_RootCommandHashes( 0, 0, DefLessFunc( unsigned int ) )
{
	token[ 0 ] = 0;
	m_bUnget = false;
	m_bCustomManagable = false;
	m_pParseRuleName = NULL;
	m_bParseRuleValid = false;

	BuildDispatchTables();
}

CResponseSystem::~CResponseSystem()
{
}

void CResponseSystem::BuildDispatchTables()
{
	// Top-level commands of a file
	m_RootCommandHashes.Insert( RR_HASH( "#include" ) );
	m_RootCommandHashes.Insert( RR_HASH( "response" ) );
	m_RootCommandHashes.Insert( RR_HASH( "enumeration" ) );
	m_RootCommandHashes.Insert( RR_HASH( "criterion" ) );
	m_RootCommandHashes.Insert( RR_HASH( "criteria" ) );
	m_RootCommandHashes.Insert( RR_HASH( "rule" ) );

	m_FileDispatch.Insert( RR_HASH( "#include" ), &CResponseSystem::ParseInclude );
	m_FileDispatch.Insert( RR_HASH( "response" ), &CResponseSystem::ParseResponse );
	m_FileDispatch.Insert( RR_HASH( "criterion" ), &CResponseSystem::ParseCriterion );
	m_FileDispatch.Insert( RR_HASH( "criteria" ), &CResponseSystem::ParseCriterion );
	m_FileDispatch.Insert( RR_HASH( "rule" ), &CResponseSystem::ParseRule );
	m_FileDispatch.Insert( RR_HASH( "enumeration" ), &CResponseSystem::ParseEnumeration );

	m_RuleDispatch.Insert( RR_HASH( "matchonce" ), &CResponseSystem::ParseRule_MatchOnce );
	m_RuleDispatch.Insert( RR_HASH( "applycontexttoworld" ), &CResponseSystem::ParseRule_ApplyContextToWorld );
	m_RuleDispatch.Insert( RR_HASH( "applycontext" ), &CResponseSystem::ParseRule_ApplyContext );
	m_RuleDispatch.Insert( RR_HASH( "response" ), &CResponseSystem::ParseRule_Response );
	m_RuleDispatch.Insert( RR_HASH( "criteria" ), &CResponseSystem::ParseRule_Criteria );
	m_RuleDispatch.Insert( RR_HASH( "criterion" ), &CResponseSystem::ParseRule_Criteria );

	m_ResponseDispatch.Insert( RR_HASH( "weight" ), &CResponseSystem::ParseResponse_Weight );
	m_ResponseDispatch.Insert( RR_HASH( "predelay" ), &CResponseSystem::ParseResponse_PreDelay );
	m_ResponseDispatch.Insert( RR_HASH( "nodelay" ), &CResponseSystem::ParseResponse_NoDelay );
	m_ResponseDispatch.Insert( RR_HASH( "defaultdelay" ), &CResponseSystem::ParseResponse_DefaultDelay );
	m_ResponseDispatch.Insert( RR_HASH( "delay" ), &CResponseSystem::ParseResponse_Delay );
	m_ResponseDispatch.Insert( RR_HASH( "speakonce" ), &CResponseSystem::ParseResponse_SpeakOnce );
	m_ResponseDispatch.Insert( RR_HASH( "noscene" ), &CResponseSystem::ParseResponse_NoScene );
	m_ResponseDispatch.Insert( RR_HASH( "stop_on_nonidle" ), &CResponseSystem::ParseResponse_StopOnNonIdle );
	m_ResponseDispatch.Insert( RR_HASH( "odds" ), &CResponseSystem::ParseResponse_Odds );
	m_ResponseDispatch.Insert( RR_HASH( "respeakdelay" ), &CResponseSystem::ParseResponse_RespeakDelay );
	m_ResponseDispatch.Insert( RR_HASH( "weapondelay" ), &CResponseSystem::ParseResponse_WeaponDelay );
	m_ResponseDispatch.Insert( RR_HASH( "soundlevel" ), &CResponseSystem::ParseResponse_Soundlevel );
	m_ResponseDispatch.Insert( RR_HASH( "displayfirst" ), &CResponseSystem::ParseResponse_DisplayFirst );
	m_ResponseDispatch.Insert( RR_HASH( "displaylast" ), &CResponseSystem::ParseResponse_DisplayLast );
	m_ResponseDispatch.Insert( RR_HASH( "fire" ), &CResponseSystem::ParseResponse_Fire );
	m_ResponseDispatch.Insert( RR_HASH( "then" ), &CResponseSystem::ParseResponse_Then );

	m_ResponseGroupDispatch.Insert( RR_HASH( "{" ), &CResponseSystem::ParseResponseGroup_Start );
	m_ResponseGroupDispatch.Insert( RR_HASH( "predelay" ), &CResponseSystem::ParseResponseGroup_PreDelay );
	m_ResponseGroupDispatch.Insert( RR_HASH( "nodelay" ), &CResponseSystem::ParseResponseGroup_NoDelay );
	m_ResponseGroupDispatch.Insert( RR_HASH( "defaultdelay" ), &CResponseSystem::ParseResponseGroup_DefaultDelay );
	m_ResponseGroupDispatch.Insert( RR_HASH( "delay" ), &CResponseSystem::ParseResponseGroup_Delay );
	m_ResponseGroupDispatch.Insert( RR_HASH( "speakonce" ), &CResponseSystem::ParseResponseGroup_SpeakOnce );
	m_ResponseGroupDispatch.Insert( RR_HASH( "noscene" ), &CResponseSystem::ParseResponseGroup_NoScene );
	m_ResponseGroupDispatch.Insert( RR_HASH( "stop_on_nonidle" ), &CResponseSystem::ParseResponseGroup_StopOnNonIdle );
	m_ResponseGroupDispatch.Insert( RR_HASH( "odds" ), &CResponseSystem::ParseResponseGroup_Odds );
	m_ResponseGroupDispatch.Insert( RR_HASH( "respeakdelay" ), &CResponseSystem::ParseResponseGroup_RespeakDelay );
	m_ResponseGroupDispatch.Insert( RR_HASH( "weapondelay" ), &CResponseSystem::ParseResponseGroup_WeaponDelay );
	m_ResponseGroupDispatch.Insert( RR_HASH( "soundlevel" ), &CResponseSystem::ParseResponseGroup_Soundlevel );
}

bool CResponseSystem::Dispatch( char const *pToken, unsigned int uiHash, DispatchMap_t &rMap )
{
	NOTE_UNUSED( pToken );
	int slot = rMap.Find( uiHash );
	if ( slot != rMap.InvalidIndex() )
	{
		pfnResponseDispatch dispatch = rMap[ slot ];
		( this->*dispatch )();
		return true;
	}
	return false;
}

bool CResponseSystem::DispatchParseRule( char const *pToken, unsigned int uiHash, ParseRuleDispatchMap_t &rMap, Rule &newRule )
{
	NOTE_UNUSED( pToken );
	int slot = rMap.Find( uiHash );
	if ( slot != rMap.InvalidIndex() )
	{
		pfnParseRuleDispatch dispatch = rMap[ slot ];
		( this->*dispatch )( newRule );
		return true;
	}
	return false;
}

bool CResponseSystem::DispatchParseResponse( char const *pToken, unsigned int uiHash, ParseResponseDispatchMap_t &rMap, ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	NOTE_UNUSED( pToken );
	int slot = rMap.Find( uiHash );
	if ( slot != rMap.InvalidIndex() )
	{
		pfnParseResponseDispatch dispatch = rMap[ slot ];
		( this->*dispatch )( newResponse, group, rp );
		return true;
	}
	return false;
}

bool CResponseSystem::DispatchParseResponseGroup( char const *pToken, unsigned int uiHash, ParseResponseGroupDispatchMap_t &rMap, char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	NOTE_UNUSED( pToken );
	int slot = rMap.Find( uiHash );
	if ( slot != rMap.InvalidIndex() )
	{
		pfnParseResponseGroupDispatch dispatch = rMap[ slot ];
		( this->*dispatch )( responseGroupName, newGroup, groupResponseParams );
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// General management
//-----------------------------------------------------------------------------
void CResponseSystem::Clear()
{
	m_Responses.RemoveAll();
	m_Criteria.RemoveAll();
	m_RulePartitions.RemoveAll();
	m_Enumerations.RemoveAll();
	m_IncludedFiles.FreeAll();
	m_FakedDepletes.RemoveAll();
	m_ScriptStack.Purge();
	m_bUnget = false;
}

void CResponseSystem::ResetResponseGroups()
{
	int c = m_Responses.Count();
	for ( int i = 0; i < c; i++ )
	{
		m_Responses[ i ].Reset();
	}
}

void CResponseSystem::DebugPrint( int depth, const char *fmt, ... )
{
	int indentchars = 3 * depth;
	char *indent = (char *)stackalloc( indentchars + 1 );
	indent[ indentchars ] = 0;
	while ( --indentchars >= 0 )
	{
		indent[ indentchars ] = ' ';
	}

	va_list argptr;
	char szText[ 1024 ];
	va_start( argptr, fmt );
	V_vsnprintf( szText, sizeof( szText ), fmt, argptr );
	va_end( argptr );

	DevMsg( "%s%s", indent, szText );
}

void CResponseSystem::ResponseWarning( const char *fmt, ... )
{
	va_list argptr;
	char string[ 1024 ];
	va_start( argptr, fmt );
	V_vsnprintf( string, sizeof( string ), fmt, argptr );
	va_end( argptr );

	char cur[ 256 ];
	GetCurrentScript( cur, sizeof( cur ) );
	DevMsg( 1, "%s(token %i) : %s", cur, GetCurrentToken(), string );
}

void CResponseSystem::GetCurrentScript( char *buf, size_t buflen )
{
	Assert( buf );
	buf[ 0 ] = 0;
	if ( m_ScriptStack.Count() <= 0 )
		return;

	IFileSystem *pFS = IEngineEmulator::Get()->GetFilesystem();
	if ( !pFS || !pFS->String( m_ScriptStack[ 0 ].name, buf, (int)buflen ) )
	{
		buf[ 0 ] = 0;
	}
}

int CResponseSystem::GetCurrentToken() const
{
	if ( m_ScriptStack.Count() <= 0 )
		return -1;
	return m_ScriptStack[ 0 ].tokencount;
}

void CResponseSystem::SetCurrentScript( const char *script )
{
	NOTE_UNUSED( script );
}

void CResponseSystem::PushScript( const char *scriptfile, unsigned char *buffer )
{
	ScriptEntry e;
	e.name = IEngineEmulator::Get()->GetFilesystem()->FindOrAddFileName( scriptfile );
	e.buffer = buffer;
	e.currenttoken = (char *)e.buffer;
	e.tokencount = 0;
	m_ScriptStack.AddToHead( e );
}

void CResponseSystem::PopScript( void )
{
	Assert( m_ScriptStack.Count() >= 1 );
	if ( m_ScriptStack.Count() <= 0 )
		return;

	m_ScriptStack.Remove( 0 );
}

//-----------------------------------------------------------------------------
// File loading
//-----------------------------------------------------------------------------
void CResponseSystem::LoadRuleSet( const char *basescript )
{
	float flStart = Plat_FloatTime();

	int length = 0;
	unsigned char *buffer = (unsigned char *)IEngineEmulator::Get()->LoadFileForMe( basescript, &length );
	if ( length <= 0 || !buffer )
	{
		DevMsg( 1, "CResponseSystem:  failed to load %s\n", basescript );
		if ( buffer )
		{
			IEngineEmulator::Get()->FreeFile( buffer );
		}
		return;
	}

	m_IncludedFiles.Allocate( basescript );
	LoadFromBuffer( basescript, (const char *)buffer );

	IEngineEmulator::Get()->FreeFile( buffer );

	Assert( m_ScriptStack.Count() == 0 );

	float flEnd = Plat_FloatTime();
	COM_TimestampedLog( "CResponseSystem:  took %g msec to load %s", 1000.0f * ( flEnd - flStart ), basescript );
}

void CResponseSystem::LoadFromBuffer( const char *scriptfile, const char *buffer )
{
	COM_TimestampedLog( "CResponseSystem::LoadFromBuffer [%s] - Start", scriptfile );

	PushScript( scriptfile, (unsigned char *)buffer );

	if ( rr_dumpresponses.GetBool() )
	{
		DevMsg( "Reading: %s\n", scriptfile );
	}

	while ( 1 )
	{
		ParseToken();
		if ( !token[ 0 ] )
			break;

		unsigned int hash = RR_HASH( token );
		if ( !Dispatch( token, hash, m_FileDispatch ) )
		{
			int byteoffset = m_ScriptStack[ 0 ].currenttoken ? ( m_ScriptStack[ 0 ].currenttoken - (const char *)m_ScriptStack[ 0 ].buffer ) : -1;
			Warning( "CResponseSystem::LoadFromBuffer:  Unknown entry type '%s', expecting 'response', 'criterion', 'enumeration' or 'rules' in file %s(offset:%i)\n", token, scriptfile, byteoffset );
			break;
		}
	}

	if ( m_ScriptStack.Count() == 1 )
	{
		char cur[ 256 ];
		GetCurrentScript( cur, sizeof( cur ) );
		DevMsg( 1, "CResponseSystem:  %s (%i rules, %i criteria, and %i responses)\n",
				cur, m_RulePartitions.Count(), m_Criteria.Count(), m_Responses.Count() );

		if ( rr_dumpresponses.GetBool() )
		{
			DumpRules();
		}
	}

	PopScript();
	m_bUnget = false;
	token[ 0 ] = 0;

	COM_TimestampedLog( "CResponseSystem::LoadFromBuffer [%s] - Finish", scriptfile );
}

void CResponseSystem::ParseInclude( void )
{
	char includefile[ 256 ];
	ParseToken();
	V_snprintf( includefile, sizeof( includefile ), "scripts/%s", token );

	// Already included?
	if ( m_IncludedFiles.Find( includefile ) != NULL )
		return;

	int length = 0;
	unsigned char *buffer = (unsigned char *)IEngineEmulator::Get()->LoadFileForMe( includefile, &length );
	if ( length <= 0 || !buffer )
	{
		DevMsg( "CResponseSystem::ParseInclude:  Unable to load #included script %s\n", includefile );
		if ( buffer )
		{
			IEngineEmulator::Get()->FreeFile( buffer );
		}
		return;
	}

	m_IncludedFiles.Allocate( includefile );
	LoadFromBuffer( includefile, (const char *)buffer );
	IEngineEmulator::Get()->FreeFile( buffer );
}

//-----------------------------------------------------------------------------
// Enumerations:   enumeration "name" { "key" "value" ... }
// Used in criteria as [name::key]
//-----------------------------------------------------------------------------
void CResponseSystem::ParseEnumeration( void )
{
	char enumerationName[ 128 ];
	ParseToken();
	V_strncpy( enumerationName, token, sizeof( enumerationName ) );

	ParseToken();
	if ( V_stricmp( token, "{" ) )
	{
		ResponseWarning( "Expecting '{' in enumeration '%s', got '%s'\n", enumerationName, token );
		return;
	}

	while ( 1 )
	{
		ParseToken();
		if ( !V_stricmp( token, "}" ) )
			break;

		if ( V_strlen( token ) <= 0 )
		{
			ResponseWarning( "Expecting more tokens in enumeration '%s'\n", enumerationName );
			break;
		}

		char key[ 128 ];
		V_strncpy( key, token, sizeof( key ) );
		ParseToken();
		float value = (float)atof( token );

		char sz[ 128 ];
		V_snprintf( sz, sizeof( sz ), "[%s::%s]", enumerationName, key );
		V_strlower( sz );

		Enumeration newEnum;
		newEnum.value = value;

		if ( m_Enumerations.Find( sz ) == m_Enumerations.InvalidIndex() )
		{
			m_Enumerations.Insert( sz, newEnum );
		}
	}
}

float CResponseSystem::LookupEnumeration( const char *name, bool &found )
{
	found = false;
	if ( !name )
		return 0.0f;

	char sz[ 128 ];
	V_strncpy( sz, name, sizeof( sz ) );
	V_strlower( sz );

	int idx = m_Enumerations.Find( sz );
	if ( idx == m_Enumerations.InvalidIndex() )
		return 0.0f;

	found = true;
	return m_Enumerations[ idx ].value;
}

//-----------------------------------------------------------------------------
// Criteria:   criterion "name" "key" "value" [required] [weight N]
//             criterion "name" { subcriterion1 subcriterion2 } [required]
//-----------------------------------------------------------------------------
void CResponseSystem::ParseCriterion( void )
{
	ParseToken();
	char criterionName[ 128 ];
	V_strncpy( criterionName, token, sizeof( criterionName ) );
	ParseOneCriterion( criterionName );
}

int CResponseSystem::ParseOneCriterion( const char *criterionName )
{
	char key[ 128 ];
	char value[ 128 ];

	Criteria *pNewCriterion = NULL;
	Criteria dummy;
	int idx;

	if ( m_Criteria.Find( criterionName ) != m_Criteria.InvalidIndex() )
	{
		pNewCriterion = &dummy;
		ResponseWarning( "Multiple definitions for criteria '%s' [%d]\n", criterionName, RR_HASH( criterionName ) );
		idx = m_Criteria.InvalidIndex();
	}
	else
	{
		idx = m_Criteria.Insert( criterionName );
		pNewCriterion = &m_Criteria[ idx ];
	}

	bool gotbody = false;

	while ( TokenWaiting() || !gotbody )
	{
		if ( !ParseToken() )
			break;

		// Start of the next definition
		if ( IsRootCommand() )
		{
			Unget();
			break;
		}

		if ( !V_stricmp( token, "{" ) )
		{
			gotbody = true;

			while ( 1 )
			{
				if ( !ParseToken() )
					break;
				if ( !V_stricmp( token, "}" ) )
					break;

				int subidx = m_Criteria.Find( token );
				if ( subidx != m_Criteria.InvalidIndex() )
				{
					// m_Criteria may have been reallocated: fetch the pointer again
					if ( idx != m_Criteria.InvalidIndex() )
						pNewCriterion = &m_Criteria[ idx ];
					pNewCriterion->subcriteria.AddToTail( subidx );
				}
				else
				{
					ResponseWarning( "Skipping unrecongized subcriterion '%s' in '%s'\n", token, criterionName );
				}
			}
			continue;
		}
		else if ( !V_stricmp( token, "required" ) )
		{
			pNewCriterion->required = true;
		}
		else if ( !V_stricmp( token, "weight" ) )
		{
			ParseToken();
			pNewCriterion->weight.SetFloat( (float)atof( token ) );
		}
		else
		{
			Assert( pNewCriterion->subcriteria.Count() == 0 );

			// Key + value of a simple criterion
			V_strncpy( key, token, sizeof( key ) );
			ParseToken();
			V_strncpy( value, token, sizeof( value ) );

			pNewCriterion->nameSym = CriteriaSet::ComputeCriteriaSymbol( key );
			pNewCriterion->value = ResponseCopyString( value );

			gotbody = true;
		}
	}

	if ( !pNewCriterion->IsSubCriteriaType() )
	{
		ComputeMatcher( pNewCriterion, pNewCriterion->matcher );
	}

	return idx;
}

void CResponseSystem::ResolveToken( Matcher &matcher, char *outtoken, size_t bufsize, char const *rawtoken )
{
	NOTE_UNUSED( matcher );

	if ( rawtoken[ 0 ] != '[' )
	{
		V_strncpy( outtoken, rawtoken, (int)bufsize );
		return;
	}

	// Enumeration value
	bool found = false;
	float f = LookupEnumeration( rawtoken, found );
	if ( !found )
	{
		V_strncpy( outtoken, rawtoken, (int)bufsize );
		ResponseWarning( "No such enumeration '%s'\n", outtoken );
		return;
	}

	V_snprintf( outtoken, (int)bufsize, "%f", f );
}

void CResponseSystem::ComputeMatcher( Criteria *c, Matcher &matcher )
{
	const char *s = c->value;
	if ( !s )
	{
		matcher.valid = false;
		return;
	}

	const char *in = s;

	char outtoken[ 128 ];
	char rawtoken[ 128 ];
	outtoken[ 0 ] = 0;
	rawtoken[ 0 ] = 0;

	int n = 0;
	bool gt = false;
	bool lt = false;
	bool eq = false;
	bool nt = false;

	bool done = false;
	while ( !done )
	{
		switch ( *in )
		{
		case '>':
			gt = true;
			break;
		case '<':
			lt = true;
			break;
		case '=':
			eq = true;
			break;
		case '!':
			nt = true;
			break;
		case ',':
		case '\0':
			{
				rawtoken[ n ] = 0;
				n = 0;

				// Replace an enumeration value with its number
				ResolveToken( matcher, outtoken, sizeof( outtoken ), rawtoken );

				if ( gt )
				{
					matcher.usemin = true;
					matcher.minequals = eq;
					matcher.minval = (float)atof( outtoken );
					matcher.isnumeric = true;
				}
				else if ( lt )
				{
					matcher.usemax = true;
					matcher.maxequals = eq;
					matcher.maxval = (float)atof( outtoken );
					matcher.isnumeric = true;
				}
				else
				{
					if ( *in == ',' )
					{
						// A comma only makes sense with > or <
						ResponseWarning( "Criterion value '%s': ',' only valid with '>' or '<'\n", s );
					}

					matcher.notequal = nt;
					matcher.isnumeric = RR_IsNumeric( outtoken );
					matcher.SetToken( outtoken );
				}

				gt = lt = eq = nt = false;

				if ( !( *in ) )
				{
					done = true;
				}
			}
			break;
		default:
			if ( n < (int)sizeof( rawtoken ) - 1 )
			{
				rawtoken[ n++ ] = *in;
			}
			break;
		}

		in++;
	}

	matcher.SetRaw( s );
	matcher.valid = true;
}

//-----------------------------------------------------------------------------
// Responses:   response "name" speak "sound" [options]
//              response "name" { [permitrepeats|sequential|norepeat] speak "a" ... }
//-----------------------------------------------------------------------------
void CResponseSystem::ParseResponse( void )
{
	AI_ResponseParams groupResponseParams;
	groupResponseParams.m_pFollowup = NULL;

	ResponseGroup newGroup;

	// Group name
	ParseToken();
	char responseGroupName[ 128 ];
	V_strncpy( responseGroupName, token, sizeof( responseGroupName ) );

	while ( 1 )
	{
		if ( !ParseToken() )
			break;

		unsigned int hash = RR_HASH( token );

		// Start of the next definition
		if ( IsRootCommand( hash ) )
		{
			Unget();
			break;
		}

		if ( DispatchParseResponseGroup( token, hash, m_ResponseGroupDispatch, responseGroupName, newGroup, groupResponseParams ) )
		{
			if ( !V_stricmp( token, "{" ) || !V_stricmp( token, "}" ) )
				break; // the { ... } block contains the whole group
			continue;
		}

		ParseOneResponse( responseGroupName, newGroup, &groupResponseParams );
		break;
	}

	if ( m_Responses.Find( responseGroupName ) != m_Responses.InvalidIndex() )
	{
		ResponseWarning( "Multiple definitions for response group '%s'\n", responseGroupName );
		return;
	}

	m_Responses.Insert( responseGroupName, newGroup );
}

void CResponseSystem::ParseOneResponse( const char *responseGroupName, ResponseGroup &group, ResponseParams *defaultParams )
{
	ResponseType_t type = ComputeResponseType( token );
	if ( RESPONSE_NONE == type )
	{
		ResponseWarning( "response entry '%s' with unknown response type '%s'\n", responseGroupName, token );
		return;
	}

	int idx = group.group.AddToTail();
	ParserResponse &newResponse = group.group[ idx ];
	newResponse.weight.SetFloat( 1.0f );

	// Inherit the group parameters
	if ( defaultParams )
	{
		newResponse.params = *defaultParams;
	}
	newResponse.params.m_pFollowup = NULL;

	ResponseParams *rp = &newResponse.params;
	newResponse.type = type;

	ParseToken();
	newResponse.value = ResponseCopyString( token );

	while ( TokenWaiting() )
	{
		ParseToken();

		unsigned int hash = RR_HASH( token );
		if ( DispatchParseResponse( token, hash, m_ResponseDispatch, group.group[ idx ], group, rp ) )
			continue;

		ResponseWarning( "response entry '%s' with unknown command '%s'\n", responseGroupName, token );
	}
}

// --- response options ---
void CResponseSystem::ParseResponse_Weight( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	ParseToken();
	newResponse.weight.SetFloat( (float)atof( token ) );
}

void CResponseSystem::ParseResponse_PreDelay( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	ParseToken();
	rp->flags |= AI_ResponseParams::RG_DELAYBEFORESPEAK;
	rp->predelay.FromInterval( ReadInterval( token ) );
}

void CResponseSystem::ParseResponse_NoDelay( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	rp->flags |= AI_ResponseParams::RG_DELAYAFTERSPEAK;
	rp->delay.start = 0;
	rp->delay.range = 0;
}

void CResponseSystem::ParseResponse_DefaultDelay( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	rp->flags |= AI_ResponseParams::RG_DELAYAFTERSPEAK;
	rp->delay.start = AIS_DEF_MIN_DELAY;
	rp->delay.range = ( AIS_DEF_MAX_DELAY - AIS_DEF_MIN_DELAY );
}

void CResponseSystem::ParseResponse_Delay( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	ParseToken();
	rp->flags |= AI_ResponseParams::RG_DELAYAFTERSPEAK;
	rp->delay.FromInterval( ReadInterval( token ) );
}

void CResponseSystem::ParseResponse_SpeakOnce( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	rp->flags |= AI_ResponseParams::RG_SPEAKONCE;
}

void CResponseSystem::ParseResponse_NoScene( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	rp->flags |= AI_ResponseParams::RG_DONT_USE_SCENE;
}

void CResponseSystem::ParseResponse_StopOnNonIdle( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	rp->flags |= AI_ResponseParams::RG_STOP_ON_NONIDLE;
}

void CResponseSystem::ParseResponse_Odds( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	ParseToken();
	rp->flags |= AI_ResponseParams::RG_ODDS;
	rp->odds = (short)clamp( atoi( token ), 0, 100 );
}

void CResponseSystem::ParseResponse_RespeakDelay( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	ParseToken();
	rp->flags |= AI_ResponseParams::RG_RESPEAKDELAY;
	rp->respeakdelay.FromInterval( ReadInterval( token ) );
}

void CResponseSystem::ParseResponse_WeaponDelay( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	ParseToken();
	rp->flags |= AI_ResponseParams::RG_WEAPONDELAY;
	rp->weapondelay.FromInterval( ReadInterval( token ) );
}

void CResponseSystem::ParseResponse_Soundlevel( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	ParseToken();
	rp->flags |= AI_ResponseParams::RG_SOUNDLEVEL;
	rp->soundlevel = (byte)RR_TextToSoundLevel( token );
}

void CResponseSystem::ParseResponse_DisplayFirst( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	newResponse.first = true;
	group.m_bHasFirst = true;
}

void CResponseSystem::ParseResponse_DisplayLast( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	newResponse.last = true;
	group.m_bHasLast = true;
}

// fire <target> <input> <delay>
void CResponseSystem::ParseResponse_Fire( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	if ( !ParseToken() || !token[ 0 ] )
	{
		ResponseWarning( "FIRE token in response needs exactly three parameters.\n" );
		return;
	}
	newResponse.m_followup.followup_entityiotarget = ResponseCopyString( token );

	if ( !ParseToken() || !token[ 0 ] )
	{
		ResponseWarning( "FIRE token in response needs exactly three parameters.\n" );
		return;
	}
	newResponse.m_followup.followup_entityioinput = ResponseCopyString( token );

	if ( !ParseToken() || !token[ 0 ] )
	{
		ResponseWarning( "FIRE token in response needs exactly three parameters.\n" );
		return;
	}
	newResponse.m_followup.followup_entityiodelay = (float)atof( token );
}

// then <target> <concept> <contexts> <delay>
void CResponseSystem::ParseResponse_Then( ParserResponse &newResponse, ResponseGroup &group, AI_ResponseParams *rp )
{
	if ( newResponse.m_followup.followup_concept )
	{
		ResponseWarning( "Response '%s' has multiple 'then' clauses\n", newResponse.value );
	}

	const char *pszTarget = NULL;
	const char *pszConcept = NULL;
	const char *pszContexts = NULL;

	if ( ParseToken() && token[ 0 ] )	pszTarget = ResponseCopyString( token );
	if ( ParseToken() && token[ 0 ] )	pszConcept = ResponseCopyString( token );
	if ( ParseToken() && token[ 0 ] )	pszContexts = ResponseCopyString( token );
	if ( !ParseToken() || !pszTarget || !pszConcept || !pszContexts )
	{
		ResponseWarning( "THEN token in response needs exactly four parameters.\n" );
		return;
	}

	newResponse.m_followup.followup_target = pszTarget;
	newResponse.m_followup.followup_concept = pszConcept;
	newResponse.m_followup.followup_contexts = pszContexts;
	newResponse.m_followup.followup_delay = (float)atof( token );
}

// --- response group options ---
void CResponseSystem::ParseResponseGroup_Start( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	while ( 1 )
	{
		if ( !ParseToken() )
			break;

		if ( !V_stricmp( token, "}" ) )
			break;

		if ( !V_stricmp( token, "permitrepeats" ) )
		{
			newGroup.m_bDepleteBeforeRepeat = false;
			continue;
		}
		else if ( !V_stricmp( token, "sequential" ) )
		{
			newGroup.SetSequential( true );
			continue;
		}
		else if ( !V_stricmp( token, "norepeat" ) )
		{
			newGroup.SetNoRepeat( true );
			continue;
		}

		ParseOneResponse( responseGroupName, newGroup, &groupResponseParams );
	}
	// '}' consumed: ParseResponse stops there
	V_strncpy( token, "}", sizeof( token ) );
}

void CResponseSystem::ParseResponseGroup_PreDelay( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	ParseToken();
	groupResponseParams.flags |= AI_ResponseParams::RG_DELAYBEFORESPEAK;
	groupResponseParams.predelay.FromInterval( ReadInterval( token ) );
}

void CResponseSystem::ParseResponseGroup_NoDelay( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	groupResponseParams.flags |= AI_ResponseParams::RG_DELAYAFTERSPEAK;
	groupResponseParams.delay.start = 0;
	groupResponseParams.delay.range = 0;
}

void CResponseSystem::ParseResponseGroup_DefaultDelay( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	groupResponseParams.flags |= AI_ResponseParams::RG_DELAYAFTERSPEAK;
	groupResponseParams.delay.start = AIS_DEF_MIN_DELAY;
	groupResponseParams.delay.range = ( AIS_DEF_MAX_DELAY - AIS_DEF_MIN_DELAY );
}

void CResponseSystem::ParseResponseGroup_Delay( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	ParseToken();
	groupResponseParams.flags |= AI_ResponseParams::RG_DELAYAFTERSPEAK;
	groupResponseParams.delay.FromInterval( ReadInterval( token ) );
}

void CResponseSystem::ParseResponseGroup_SpeakOnce( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	groupResponseParams.flags |= AI_ResponseParams::RG_SPEAKONCE;
}

void CResponseSystem::ParseResponseGroup_NoScene( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	groupResponseParams.flags |= AI_ResponseParams::RG_DONT_USE_SCENE;
}

void CResponseSystem::ParseResponseGroup_StopOnNonIdle( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	groupResponseParams.flags |= AI_ResponseParams::RG_STOP_ON_NONIDLE;
}

void CResponseSystem::ParseResponseGroup_Odds( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	ParseToken();
	groupResponseParams.flags |= AI_ResponseParams::RG_ODDS;
	groupResponseParams.odds = (short)clamp( atoi( token ), 0, 100 );
}

void CResponseSystem::ParseResponseGroup_RespeakDelay( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	ParseToken();
	groupResponseParams.flags |= AI_ResponseParams::RG_RESPEAKDELAY;
	groupResponseParams.respeakdelay.FromInterval( ReadInterval( token ) );
}

void CResponseSystem::ParseResponseGroup_WeaponDelay( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	ParseToken();
	groupResponseParams.flags |= AI_ResponseParams::RG_WEAPONDELAY;
	groupResponseParams.weapondelay.FromInterval( ReadInterval( token ) );
}

void CResponseSystem::ParseResponseGroup_Soundlevel( char const *responseGroupName, ResponseGroup &newGroup, AI_ResponseParams &groupResponseParams )
{
	ParseToken();
	groupResponseParams.flags |= AI_ResponseParams::RG_SOUNDLEVEL;
	groupResponseParams.soundlevel = (byte)RR_TextToSoundLevel( token );
}

//-----------------------------------------------------------------------------
// Rules:   rule "name" { criteria c1 c2 ... response r1 ... [matchonce]
//                         [applycontext "k:v"] [applycontexttoworld] }
//-----------------------------------------------------------------------------
void CResponseSystem::ParseRule( void )
{
	static int instancedCriteria = 0;

	char ruleName[ 128 ];
	ParseToken();
	V_strncpy( ruleName, token, sizeof( ruleName ) );

	ParseToken();
	if ( V_stricmp( token, "{" ) )
	{
		ResponseWarning( "Expecting '{' in rule '%s', got '%s'\n", ruleName, token );
		return;
	}

	Rule *newRule = new Rule;
	m_pParseRuleName = ruleName;
	m_bParseRuleValid = true;

	char sz[ 160 ];

	while ( 1 )
	{
		if ( !ParseToken() )
			break;

		if ( !V_stricmp( token, "}" ) )
			break;

		if ( V_strlen( token ) <= 0 )
		{
			ResponseWarning( "Expecting more tokens in rule '%s'\n", ruleName );
			break;
		}

		unsigned int hash = RR_HASH( token );
		if ( DispatchParseRule( token, hash, m_RuleDispatch, *newRule ) )
			continue;

		// Inline criterion: generate a name for it and parse it
		V_snprintf( sz, sizeof( sz ), "[%s%03i]", ruleName, ++instancedCriteria );
		Unget();
		int idx = ParseOneCriterion( sz );
		if ( idx != m_Criteria.InvalidIndex() )
		{
			newRule->m_Criteria.AddToTail( idx );
		}
	}

	if ( m_bParseRuleValid )
	{
		ResponseRulePartition::tRuleDict &dict = m_RulePartitions.GetDictForRule( this, newRule );
		if ( dict.Find( ruleName ) != dict.InvalidIndex() )
		{
			ResponseWarning( "Multiple definitions for rule '%s'\n", ruleName );
		}
		dict.Insert( ruleName, newRule );
	}
	else
	{
		DevMsg( "Discarded rule %s\n", ruleName );
		delete newRule;
	}

	m_pParseRuleName = NULL;
}

void CResponseSystem::ParseRule_MatchOnce( Rule &newRule )
{
	newRule.m_bMatchOnce = true;
}

void CResponseSystem::ParseRule_ApplyContextToWorld( Rule &newRule )
{
	newRule.m_bApplyContextToWorld = true;
}

void CResponseSystem::ParseRule_ApplyContext( Rule &newRule )
{
	ParseToken();
	if ( newRule.GetContext() == NULL )
	{
		newRule.SetContext( token );
	}
	else
	{
		CFmtStrN< 1024 > newContext( "%s,%s", newRule.GetContext(), token );
		newRule.SetContext( newContext );
	}
}

void CResponseSystem::ParseRule_Response( Rule &newRule )
{
	while ( TokenWaiting() )
	{
		ParseToken();
		int idx = m_Responses.Find( token );
		if ( idx != m_Responses.InvalidIndex() )
		{
			newRule.m_Responses.AddToTail( idx );
		}
		else
		{
			m_bParseRuleValid = false;
			ResponseWarning( "No such response '%s' for rule '%s'\n", token, m_pParseRuleName ? m_pParseRuleName : "" );
		}
	}
}

void CResponseSystem::ParseRule_Criteria( Rule &newRule )
{
	while ( TokenWaiting() )
	{
		ParseToken();
		int idx = m_Criteria.Find( token );
		if ( idx != m_Criteria.InvalidIndex() )
		{
			newRule.m_Criteria.AddToTail( idx );
		}
		else
		{
			m_bParseRuleValid = false;
			ResponseWarning( "Skipping unrecongized criterion '%s' in rule '%s'\n", token, m_pParseRuleName ? m_pParseRuleName : "" );
		}
	}
}

//-----------------------------------------------------------------------------
// Compare a value against a criterion
//-----------------------------------------------------------------------------
bool CResponseSystem::Compare( const char *setValue, Criteria *c, bool verbose )
{
	Assert( c );
	Assert( setValue );

	bool bret = CompareUsingMatcher( setValue, c->matcher, verbose );

	if ( verbose )
	{
		DevMsg( "'%20s' vs. '%20s' = ", setValue, c->value ? c->value : "" );
		DevMsg( "%s\n", bret ? "matched" : "failed" );
	}

	return bret;
}

bool CResponseSystem::CompareUsingMatcher( const char *setValue, Matcher &m, bool verbose )
{
	if ( !m.valid )
		return false;

	if ( !setValue )
		setValue = "";

	float v = (float)atof( setValue );
	if ( setValue[ 0 ] == '[' )
	{
		bool found = false;
		v = LookupEnumeration( setValue, found );
	}

	int minmaxcount = 0;

	if ( m.usemin )
	{
		if ( m.minequals )
		{
			if ( v < m.minval )
				return false;
		}
		else
		{
			if ( v <= m.minval )
				return false;
		}
		++minmaxcount;
	}

	if ( m.usemax )
	{
		if ( m.maxequals )
		{
			if ( v > m.maxval )
				return false;
		}
		else
		{
			if ( v >= m.maxval )
				return false;
		}
		++minmaxcount;
	}

	// One or two bounds, all satisfied
	if ( minmaxcount >= 1 )
		return true;

	if ( m.notequal )
	{
		if ( m.isnumeric )
		{
			if ( v == (float)atof( m.GetToken() ) )
				return false;
		}
		else
		{
			if ( !V_stricmp( setValue, m.GetToken() ) )
				return false;
		}
		return true;
	}

	if ( m.isnumeric )
	{
		// Missing value: do not match "0"
		if ( !setValue[ 0 ] )
			return false;
		return v == (float)atof( m.GetToken() );
	}

	return !V_stricmp( setValue, m.GetToken() ) ? true : false;
}

//-----------------------------------------------------------------------------
// Rule score
//-----------------------------------------------------------------------------
float CResponseSystem::RecursiveScoreSubcriteriaAgainstRule( const CriteriaSet &set, Criteria *parent, bool &exclude, bool verbose )
{
	float score = 0.0f;
	int subcount = parent->subcriteria.Count();
	for ( int i = 0; i < subcount; i++ )
	{
		int icriterion = parent->subcriteria[ i ];
		bool excludesubrule = false;
		if ( verbose )
		{
			DevMsg( "\n" );
		}
		score += ScoreCriteriaAgainstRuleCriteria( set, icriterion, excludesubrule, verbose );
	}

	exclude = ( parent->required && score == 0.0f ) ? true : false;

	return score * parent->weight.GetFloat();
}

float CResponseSystem::ScoreCriteriaAgainstRuleCriteria( const CriteriaSet &set, int icriterion, bool &exclude, bool verbose )
{
	Criteria *c = &m_Criteria[ icriterion ];

	if ( c->IsSubCriteriaType() )
	{
		return RecursiveScoreSubcriteriaAgainstRule( set, c, exclude, verbose );
	}

	if ( verbose )
	{
		DevMsg( "  criterion '%25s':'%15s' ", m_Criteria.GetElementName( icriterion ), CriteriaSet::SymbolToStr( c->nameSym ) );
	}

	exclude = false;

	float score = 0.0f;

	const char *actualValue = "";

	int found = set.FindCriterionIndex( c->nameSym );
	if ( found != -1 )
	{
		actualValue = set.GetValue( found );
		if ( !actualValue )
		{
			Assert( 0 );
			return score;
		}
	}

	if ( Compare( actualValue, c, verbose ) )
	{
		float w = set.GetWeight( found );
		score = w * c->weight.GetFloat();

		if ( verbose )
		{
			DevMsg( "matched, weight %4.2f (s %4.2f x c %4.2f)", score, w, c->weight.GetFloat() );
		}
	}
	else
	{
		if ( c->required )
		{
			exclude = true;
			if ( verbose )
			{
				DevMsg( "failed (+exclude rule)" );
			}
		}
		else
		{
			if ( verbose )
			{
				DevMsg( "failed" );
			}
		}
	}

	return score;
}

float CResponseSystem::ScoreCriteriaAgainstRule( const CriteriaSet &set, ResponseRulePartition::tRuleDict &dict, int irule, bool verbose )
{
	Rule *rule = dict[ irule ];
	float score = 0.0f;

	bool bBeingWatched = false;

	// Rule watched with rr_debugrule?
	const char *pszText = rr_debugrule.GetString();
	if ( pszText && pszText[ 0 ] && !V_stricmp( pszText, dict.GetElementName( irule ) ) )
	{
		bBeingWatched = true;
	}

	if ( !rule->IsEnabled() )
	{
		if ( bBeingWatched )
		{
			DevMsg( "Rule '%s' is disabled.\n", dict.GetElementName( irule ) );
		}
		return 0.0f;
	}

	if ( bBeingWatched )
	{
		verbose = true;
	}

	if ( verbose )
	{
		DevMsg( "Scoring rule '%s' (%i)\n{\n", dict.GetElementName( irule ), irule + 1 );
	}

	int count = rule->m_Criteria.Count();
	for ( int i = 0; i < count; i++ )
	{
		int icriterion = rule->m_Criteria[ i ];

		bool exclude = false;
		score += ScoreCriteriaAgainstRuleCriteria( set, icriterion, exclude, verbose );

		if ( verbose )
		{
			DevMsg( ", score %4.2f\n", score );
		}

		if ( exclude )
		{
			score = 0.0f;
			break;
		}
	}

	if ( verbose )
	{
		DevMsg( "}\n" );
	}

	if ( rule->m_nForceWeight > 0 )
	{
		// Forces the rule's total score, if it matches
		return MIN( score, 1.0f ) * rule->m_nForceWeight;
	}

	return score;
}

ResponseRulePartition::tIndex CResponseSystem::FindBestMatchingRule( const CriteriaSet &set, bool verbose, float &scoreOfBestMatchingRule )
{
	CUtlVector< ResponseRulePartition::tIndex > bestrules( 16, 4 );
	float bestscore = 0.001f;
	scoreOfBestMatchingRule = 0;

	CUtlVectorFixed< ResponseRulePartition::tRuleDict *, 2 > buckets( 0, 2 );
	m_RulePartitions.GetDictsForCriteria( &buckets, set );

	for ( int b = 0; b < buckets.Count(); ++b )
	{
		ResponseRulePartition::tRuleDict *prules = buckets[ b ];
		for ( int i = prules->FirstInorder(); prules->IsValidIndex( i ); i = prules->NextInorder( i ) )
		{
			float score = ScoreCriteriaAgainstRule( set, *prules, i, verbose );

			// >= to keep all tied rules
			if ( score >= bestscore )
			{
				if ( score != bestscore )
				{
					bestscore = score;
					bestrules.RemoveAll();
				}
				bestrules.AddToTail( m_RulePartitions.IndexFromDictElem( prules, i ) );
			}
		}
	}

	int bestCount = bestrules.Count();
	if ( bestCount <= 0 )
		return m_RulePartitions.InvalidIdx();

	scoreOfBestMatchingRule = bestscore;

	if ( bestCount == 1 )
		return bestrules[ 0 ];

	// Random pick among tied rules
	int idx = IEngineEmulator::Get()->GetRandomStream()->RandomInt( 0, bestCount - 1 );
	if ( verbose )
	{
		DevMsg( "Found %i matching rules, selecting slot %i\n", bestCount, idx );
	}
	return bestrules[ idx ];
}

//-----------------------------------------------------------------------------
// Pick a response from a group
//-----------------------------------------------------------------------------
void CResponseSystem::FakeDepletes( ResponseGroup *g, IResponseFilter *pFilter )
{
	m_FakedDepletes.RemoveAll();

	int c = g->group.Count();

	// Simulate exhausting the choices rejected by the filter
	if ( pFilter && g->ShouldCheckRepeats() )
	{
		for ( int i = 0; i < c; i++ )
		{
			ParserResponse *r = &g->group[ i ];
			if ( r->depletioncount != g->GetDepletionCount() && !pFilter->IsValidResponse( r->GetType(), r->value ) )
			{
				m_FakedDepletes.AddToTail( i );
				g->MarkResponseUsed( i );
			}
		}
	}

	// ... and those that fail the "odds" roll
	for ( int i = 0; i < c; i++ )
	{
		ParserResponse *r = &g->group[ i ];
		if ( RandomInt( 1, 100 ) > r->params.odds )
		{
			m_FakedDepletes.AddToTail( i );
			g->MarkResponseUsed( i );
		}
	}
}

void CResponseSystem::RevertFakedDepletes( ResponseGroup *g )
{
	for ( int i = 0; i < m_FakedDepletes.Count(); i++ )
	{
		g->group[ m_FakedDepletes[ i ] ].depletioncount = 0;
	}
	m_FakedDepletes.RemoveAll();
}

int CResponseSystem::SelectWeightedResponseFromResponseGroup( ResponseGroup *g, IResponseFilter *pFilter )
{
	int c = g->group.Count();
	if ( !c )
	{
		Assert( !"Expecting response group with >= 1 elements" );
		return -1;
	}

	FakeDepletes( g, pFilter );

	if ( !g->HasUndepletedChoices() )
	{
		g->ResetDepletionCount();

		FakeDepletes( g, pFilter );

		if ( !g->HasUndepletedChoices() )
		{
			RevertFakedDepletes( g );
			return -1;
		}

		// "norepeat" group: fully used, so disable it
		if ( g->IsNoRepeat() )
		{
			g->SetEnabled( false );
			RevertFakedDepletes( g );
			return -1;
		}
	}

	bool checkrepeats = g->ShouldCheckRepeats();
	int depletioncount = g->GetDepletionCount();

	float totalweight = 0.0f;
	int slot = -1;

	if ( checkrepeats )
	{
		int check = -1;
		// "displayfirst" goes first
		if ( g->HasUndepletedFirst( check ) && check != -1 )
		{
			slot = check;
		}

		if ( slot == -1 && g->HasUndepletedLast( check ) && check != -1 )
		{
			// "displaylast" only when it is the only one left
			int i;
			for ( i = 0; i < c; i++ )
			{
				ParserResponse *r = &g->group[ i ];
				if ( r->depletioncount == depletioncount )
					continue;
				if ( r->last )
					continue;
				break;
			}

			if ( i >= c )
			{
				slot = check;
			}
		}
	}

	if ( slot == -1 )
	{
		for ( int i = 0; i < c; i++ )
		{
			ParserResponse *r = &g->group[ i ];
			if ( checkrepeats && ( r->depletioncount == depletioncount ) )
				continue;

			// "displaylast" is handled above
			if ( checkrepeats && r->last )
				continue;

			int prevSlot = slot;

			if ( !totalweight )
			{
				slot = i;
			}

			totalweight += r->weight.GetFloat();
			if ( !totalweight || IEngineEmulator::Get()->GetRandomStream()->RandomFloat( 0, totalweight ) < r->weight.GetFloat() )
			{
				slot = i;
			}

			if ( !checkrepeats && slot != prevSlot && pFilter && !pFilter->IsValidResponse( r->GetType(), r->value ) )
			{
				slot = prevSlot;
				totalweight -= r->weight.GetFloat();
			}
		}
	}

	if ( slot != -1 )
	{
		g->MarkResponseUsed( slot );
	}

	RevertFakedDepletes( g );

	return slot;
}

static int SelectSequentialResponse( ResponseGroup *g, IResponseFilter *pFilter )
{
	int count = g->group.Count();
	int initialIndex = g->GetCurrentIndex();
	if ( initialIndex >= count )
		initialIndex = 0;

	int tries = 0;
	while ( tries++ <= count )
	{
		int idx = g->GetCurrentIndex();
		g->SetCurrentIndex( (byte)( idx + 1 ) );

		if ( idx >= count )
		{
			if ( g->IsNoRepeat() )
			{
				g->SetEnabled( false );
				return -1;
			}
			g->SetCurrentIndex( 1 );
			idx = 0;
		}

		if ( !pFilter || pFilter->IsValidResponse( g->group[ idx ].GetType(), g->group[ idx ].value ) )
			return idx;

		if ( g->GetCurrentIndex() == initialIndex )
			break;
	}

	return -1;
}

void CResponseSystem::DescribeResponseGroup( ResponseGroup *group, int selected, int depth )
{
	int c = group->group.Count();

	for ( int i = 0; i < c; i++ )
	{
		ParserResponse *r = &group->group[ i ];
		DebugPrint( depth + 1, "%s%20s : %40s %5.3f\n",
					i == selected ? "-> " : "   ",
					CRR_Response::DescribeResponse( r->GetType() ),
					r->value ? r->value : "",
					r->weight.GetFloat() );
	}
}

bool CResponseSystem::ResolveResponse( ResponseSearchResult &searchResult, int depth, const char *name, bool verbose, IResponseFilter *pFilter )
{
	if ( depth > 16 )
	{
		Warning( "CResponseSystem::ResolveResponse : boucle de reponses (%s) ?\n", name ? name : "" );
		return false;
	}

	int responseIndex = m_Responses.Find( name );
	if ( responseIndex == m_Responses.InvalidIndex() )
		return false;

	ResponseGroup *g = &m_Responses[ responseIndex ];
	if ( !g->IsEnabled() )
		return false;

	int c = g->group.Count();
	if ( !c )
		return false;

	int idx = g->IsSequential() ? SelectSequentialResponse( g, pFilter ) : SelectWeightedResponseFromResponseGroup( g, pFilter );
	if ( idx < 0 )
		return false;

	if ( verbose )
	{
		DebugPrint( depth, "%s\n", m_Responses.GetElementName( responseIndex ) );
		DebugPrint( depth, "{\n" );
		DescribeResponseGroup( g, idx, depth );
	}

	bool bret = true;

	ParserResponse *result = &g->group[ idx ];
	if ( result->type == RESPONSE_RESPONSE )
	{
		// Response that points to another group
		bret = ResolveResponse( searchResult, depth + 1, result->value, verbose, pFilter );
	}
	else
	{
		searchResult.action = result;
		searchResult.group = g;
	}

	if ( verbose )
	{
		DebugPrint( depth, "}\n" );
	}

	return bret;
}

bool CResponseSystem::GetBestResponse( ResponseSearchResult &searchResult, Rule *rule, bool verbose, IResponseFilter *pFilter )
{
	int c = rule->m_Responses.Count();
	if ( !c )
		return false;

	int index = IEngineEmulator::Get()->GetRandomStream()->RandomInt( 0, c - 1 );
	int groupIndex = rule->m_Responses[ index ];

	ResponseGroup *g = &m_Responses[ groupIndex ];
	if ( !g->IsEnabled() )
		return false;

	int count = g->group.Count();
	if ( !count )
		return false;

	int responseIndex = g->IsSequential() ? SelectSequentialResponse( g, pFilter ) : SelectWeightedResponseFromResponseGroup( g, pFilter );
	if ( responseIndex < 0 )
		return false;

	ParserResponse *r = &g->group[ responseIndex ];

	int depth = 0;
	if ( verbose )
	{
		DebugPrint( depth, "%s\n", m_Responses.GetElementName( groupIndex ) );
		DebugPrint( depth, "{\n" );
		DescribeResponseGroup( g, responseIndex, depth );
	}

	bool bret = true;

	if ( r->GetType() == RESPONSE_RESPONSE )
	{
		bret = ResolveResponse( searchResult, depth + 1, r->value, verbose, pFilter );
	}
	else
	{
		searchResult.action = r;
		searchResult.group = g;
	}

	if ( verbose )
	{
		DebugPrint( depth, "}\n" );
	}

	return bret;
}

//-----------------------------------------------------------------------------
// IResponseSystem
//-----------------------------------------------------------------------------
bool CResponseSystem::FindBestResponse( const CriteriaSet &set, CRR_Response &response, IResponseFilter *pFilter )
{
	bool valid = false;

	int iDbgResponse = rr_debugresponses.GetInt();
	bool showRules = ( iDbgResponse >= 2 && iDbgResponse < RR_DEBUGRESPONSES_SPECIALCASE );
	bool showResult = ( iDbgResponse >= 1 && iDbgResponse < RR_DEBUGRESPONSES_SPECIALCASE );
	bool showNoisy = ( iDbgResponse >= 3 && iDbgResponse < RR_DEBUGRESPONSES_SPECIALCASE );

	// rr_debugresponseconcept: limit output to one concept
	const char *pszDbgConcept = rr_debugresponseconcept.GetString();
	if ( ( showResult || showRules ) && pszDbgConcept && pszDbgConcept[ 0 ] )
	{
		int ci = set.FindCriterionIndex( "concept" );
		if ( ci == -1 || V_stricmp( set.GetValue( ci ), pszDbgConcept ) )
		{
			showResult = showRules = showNoisy = false;
		}
	}

	float bestscore = 0.0f;
	ResponseRulePartition::tIndex bestRule = FindBestMatchingRule( set, showNoisy, bestscore );

	ResponseType_t responseType = RESPONSE_NONE;
	ResponseParams rp;
	rp.m_pFollowup = NULL;

	char ruleName[ 128 ];
	char responseName[ 128 ];
	const char *context = NULL;
	bool bcontexttoworld = false;
	ruleName[ 0 ] = 0;
	responseName[ 0 ] = 0;

	if ( m_RulePartitions.IsValid( bestRule ) )
	{
		Rule *r = &m_RulePartitions[ bestRule ];

		ResponseSearchResult result;
		if ( GetBestResponse( result, r, showRules, pFilter ) && result.action )
		{
			V_strncpy( responseName, result.action->value ? result.action->value : "", sizeof( responseName ) );
			responseType = result.action->GetType();
			rp = result.action->params;
			rp.m_pFollowup = &result.action->m_followup;
		}

		V_strncpy( ruleName, m_RulePartitions.GetElementName( bestRule ), sizeof( ruleName ) );

		// "matchonce" rule: disabled after use
		if ( r->IsMatchOnce() )
		{
			r->Disable();
		}

		context = r->GetContext();
		bcontexttoworld = r->IsApplyContextToWorld();

		response.SetMatchScore( bestscore );
		valid = true;
	}

	response.Init( responseType, responseName, rp, ruleName, context, bcontexttoworld );

	if ( showResult )
	{
		if ( valid )
		{
			response.Describe( &set );
		}
		else
		{
			DevMsg( "No matching rule for:\n" );
			set.Describe();
		}
	}

	return valid;
}

void CResponseSystem::GetAllResponses( CUtlVector< CRR_Response > *pResponses )
{
	for ( int i = 0; i < (int)m_Responses.Count(); i++ )
	{
		ResponseGroup &group = m_Responses[ i ];

		for ( int j = 0; j < group.group.Count(); j++ )
		{
			ParserResponse &response = group.group[ j ];
			if ( response.type != RESPONSE_RESPONSE )
			{
				ResponseParams rp = response.params;
				rp.m_pFollowup = &response.m_followup;

				int k = pResponses->AddToTail();
				( *pResponses )[ k ].Init( response.GetType(), response.value, rp, m_Responses.GetElementName( i ), NULL, false );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// "Custom" systems (copy of part of the rules)
//-----------------------------------------------------------------------------
float CResponseSystem::LookForCriteria( const CriteriaSet &criteriaSet, int iCriteria )
{
	Criteria *pCriteria = &m_Criteria[ iCriteria ];
	if ( pCriteria->IsSubCriteriaType() )
	{
		return RecursiveLookForCriteria( criteriaSet, pCriteria );
	}

	const char *pszName = CriteriaSet::SymbolToStr( pCriteria->nameSym );
	for ( int i = criteriaSet.Head(); i != -1; i = criteriaSet.Next( i ) )
	{
		if ( pCriteria->value && !V_stricmp( criteriaSet.GetName( i ), pszName ) && !V_stricmp( criteriaSet.GetValue( i ), pCriteria->value ) )
			return 1.0f;
	}

	return 0.0f;
}

float CResponseSystem::RecursiveLookForCriteria( const CriteriaSet &criteriaSet, Criteria *pParent )
{
	float flScore = 0.0f;
	int nSubCriteriaCount = pParent->subcriteria.Count();
	for ( int iSubCriteria = 0; iSubCriteria < nSubCriteriaCount; ++iSubCriteria )
	{
		int iCriteria = pParent->subcriteria[ iSubCriteria ];
		flScore += LookForCriteria( criteriaSet, iCriteria );
	}
	return flScore;
}

// Copies a criterion (and its sub-criteria) into another system, returns its index
static int CopyCriterionRecursive( CResponseSystem *pSrc, int iSrc, CResponseSystem *pDst )
{
	const char *pszName = pSrc->m_Criteria.GetElementName( iSrc );
	int iDst = pDst->m_Criteria.Find( pszName );
	if ( iDst != pDst->m_Criteria.InvalidIndex() )
		return iDst;

	// Copy the sub-criteria first (to know their new indices)
	CUtlVector< unsigned short > newSub;
	const Criteria &src = pSrc->m_Criteria[ iSrc ];
	for ( int i = 0; i < src.subcriteria.Count(); i++ )
	{
		newSub.AddToTail( (unsigned short)CopyCriterionRecursive( pSrc, src.subcriteria[ i ], pDst ) );
	}

	iDst = pDst->m_Criteria.Insert( pszName );
	Criteria &dst = pDst->m_Criteria[ iDst ];
	dst = pSrc->m_Criteria[ iSrc ];
	dst.subcriteria.Purge();
	for ( int i = 0; i < newSub.Count(); i++ )
	{
		dst.subcriteria.AddToTail( newSub[ i ] );
	}
	return iDst;
}

void CResponseSystem::CopyRuleFrom( Rule *pSrcRule, ResponseRulePartition::tIndex iRule, CResponseSystem *pCustomSystem )
{
	Assert( pSrcRule && pCustomSystem );
	if ( !pSrcRule || !pCustomSystem )
		return;

	Rule *dstRule = new Rule;

	dstRule->SetContext( pSrcRule->GetContext() );
	dstRule->m_bMatchOnce = pSrcRule->m_bMatchOnce;
	dstRule->m_bEnabled = pSrcRule->m_bEnabled;
	dstRule->m_bApplyContextToWorld = pSrcRule->m_bApplyContextToWorld;
	dstRule->m_nForceWeight = pSrcRule->m_nForceWeight;

	CopyCriteriaFrom( pSrcRule, dstRule, pCustomSystem );
	CopyResponsesFrom( pSrcRule, dstRule, pCustomSystem );

	pCustomSystem->m_RulePartitions.GetDictForRule( pCustomSystem, dstRule ).Insert( m_RulePartitions.GetElementName( iRule ), dstRule );
}

void CResponseSystem::CopyCriteriaFrom( Rule *pSrcRule, Rule *pDstRule, CResponseSystem *pCustomSystem )
{
	int nCriteriaCount = pSrcRule->m_Criteria.Count();
	for ( int iCriteria = 0; iCriteria < nCriteriaCount; ++iCriteria )
	{
		int iDst = CopyCriterionRecursive( this, pSrcRule->m_Criteria[ iCriteria ], pCustomSystem );
		pDstRule->m_Criteria.AddToTail( (unsigned short)iDst );
	}
}

void CResponseSystem::CopyResponsesFrom( Rule *pSrcRule, Rule *pDstRule, CResponseSystem *pCustomSystem )
{
	int nResponseGroupCount = pSrcRule->m_Responses.Count();
	for ( int iResponseGroup = 0; iResponseGroup < nResponseGroupCount; ++iResponseGroup )
	{
		int iSrcResponseGroup = pSrcRule->m_Responses[ iResponseGroup ];
		const char *pszName = m_Responses.GetElementName( iSrcResponseGroup );

		int iDst = pCustomSystem->m_Responses.Find( pszName );
		if ( iDst == pCustomSystem->m_Responses.InvalidIndex() )
		{
			ResponseGroup dstResponseGroup( m_Responses[ iSrcResponseGroup ] );
			iDst = pCustomSystem->m_Responses.Insert( pszName, dstResponseGroup );
		}

		if ( iDst != pCustomSystem->m_Responses.InvalidIndex() )
		{
			pDstRule->m_Responses.AddToTail( (unsigned short)iDst );
		}
	}
}

void CResponseSystem::CopyEnumerationsFrom( CResponseSystem *pCustomSystem )
{
	int nEnumerationCount = m_Enumerations.Count();
	for ( int i = 0; i < nEnumerationCount; ++i )
	{
		const char *pszName = m_Enumerations.GetElementName( i );
		if ( pCustomSystem->m_Enumerations.Find( pszName ) == pCustomSystem->m_Enumerations.InvalidIndex() )
		{
			pCustomSystem->m_Enumerations.Insert( pszName, m_Enumerations[ i ] );
		}
	}
}

//-----------------------------------------------------------------------------
// Debugging
//-----------------------------------------------------------------------------
void CResponseSystem::DumpRules()
{
	for ( ResponseRulePartition::tIndex idx = m_RulePartitions.First();
		  m_RulePartitions.IsValid( idx );
		  idx = m_RulePartitions.Next( idx ) )
	{
		Msg( "%s\n", m_RulePartitions.GetElementName( idx ) );
	}
}

void CResponseSystem::DumpDictionary( const char *pszName )
{
	Msg( "\nDictionary: %s\n", pszName );

	Msg( "\n" );
	Msg( "Rules:\n" );
	DumpRules();

	Msg( "\n" );
	Msg( "Criteria:\n" );
	for ( int i = 0; i < (int)m_Criteria.Count(); i++ )
	{
		Msg( "  %s\n", m_Criteria.GetElementName( i ) );
	}

	Msg( "\n" );
	Msg( "Responses:\n" );
	for ( int i = 0; i < (int)m_Responses.Count(); i++ )
	{
		Msg( "  %s\n", m_Responses.GetElementName( i ) );
	}
}
