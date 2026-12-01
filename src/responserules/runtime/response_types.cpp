//========= portal2_src lite (VS2022) - responserules_runtime rewrite ==========
//
// Internal types: Matcher, Criteria, ParserResponse, Rule, rule partitions.
//
//=============================================================================
#include "rrbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace ResponseRules
{
	/// Symbol table owned by the response system (criterion tokens)
	CUtlSymbolTable g_RS( 0, 0, true );

	//-------------------------------------------------------------------------
	// String copies: shared pool, pointers stay valid
	// for the whole lifetime of the module (as in the original library).
	//-------------------------------------------------------------------------
	static CStringPool &ResponseStringPool()
	{
		static CStringPool s_Pool( StringPoolCaseSensitive );
		return s_Pool;
	}

	const char *ResponseCopyString( const char *in )
	{
		if ( !in )
			return NULL;
		if ( !in[ 0 ] )
			return "";
		return ResponseStringPool().Allocate( in );
	}

	//-------------------------------------------------------------------------
	IEngineEmulator *IEngineEmulator::Get()
	{
		AssertMsg( s_pSingleton, "IEngineEmulator::s_pSingleton doit etre defini par la DLL hote (server.dll)" );
		return s_pSingleton;
	}
}

using namespace ResponseRules;

//-----------------------------------------------------------------------------
// Matcher
//-----------------------------------------------------------------------------
Matcher::Matcher()
{
	valid = false;
	isnumeric = false;
	notequal = false;
	usemin = false;
	minequals = false;
	usemax = false;
	maxequals = false;
	maxval = 0.0f;
	minval = 0.0f;
	token = UTL_INVAL_SYMBOL;
	rawtoken = UTL_INVAL_SYMBOL;
}

void Matcher::Describe( void )
{
	if ( !valid )
	{
		DevMsg( "    invalid!\n" );
		return;
	}

	char sz[ 128 ];
	sz[ 0 ] = 0;
	int minmaxcount = 0;

	if ( usemin )
	{
		V_snprintf( sz, sizeof( sz ), ">%s%.3f", minequals ? "=" : "", minval );
		minmaxcount++;
	}
	if ( usemax )
	{
		char sz2[ 128 ];
		V_snprintf( sz2, sizeof( sz2 ), "<%s%.3f", maxequals ? "=" : "", maxval );
		if ( minmaxcount > 0 )
			V_strncat( sz, " and ", sizeof( sz ) );
		V_strncat( sz, sz2, sizeof( sz ) );
		minmaxcount++;
	}

	if ( minmaxcount >= 1 )
	{
		DevMsg( "    matcher:  %s\n", sz );
		return;
	}

	if ( notequal )
	{
		DevMsg( "    matcher:  !=%s\n", GetToken() );
		return;
	}

	DevMsg( "    matcher:  ==%s\n", GetToken() );
}

void Matcher::SetToken( char const *s )
{
	token = g_RS.AddString( s ? s : "" );
}

char const *Matcher::GetToken()
{
	if ( token.IsValid() )
		return g_RS.String( token );
	return "";
}

void Matcher::SetRaw( char const *raw )
{
	rawtoken = g_RS.AddString( raw ? raw : "" );
}

char const *Matcher::GetRaw()
{
	if ( rawtoken.IsValid() )
		return g_RS.String( rawtoken );
	return "";
}

//-----------------------------------------------------------------------------
// Criteria
//-----------------------------------------------------------------------------
Criteria::Criteria()
{
	nameSym = UTL_INVAL_SYMBOL;
	value = NULL;
	weight.SetFloat( 1.0f );
	required = false;
}

Criteria::Criteria( const Criteria &src )
{
	nameSym = UTL_INVAL_SYMBOL;
	value = NULL;
	weight.SetFloat( 1.0f );
	required = false;
	*this = src;
}

Criteria &Criteria::operator=( const Criteria &src )
{
	if ( this == &src )
		return *this;

	nameSym = src.nameSym;
	value = ResponseCopyString( src.value );
	weight = src.weight;
	required = src.required;
	matcher = src.matcher;

	subcriteria.Purge();
	int c = src.subcriteria.Count();
	subcriteria.EnsureCapacity( c );
	for ( int i = 0; i < c; i++ )
	{
		subcriteria.AddToTail( src.subcriteria[ i ] );
	}
	return *this;
}

Criteria::~Criteria()
{
	// value comes from the string pool: nothing to free
}

//-----------------------------------------------------------------------------
// ParserResponse
//-----------------------------------------------------------------------------
ParserResponse::ParserResponse() : m_followup()
{
	type = RESPONSE_NONE;
	value = NULL;
	weight.SetFloat( 1.0f );
	depletioncount = 0;
	first = false;
	last = false;
	params.m_pFollowup = NULL;
}

ParserResponse::ParserResponse( const ParserResponse &src )
{
	*this = src;
}

ParserResponse &ParserResponse::operator=( const ParserResponse &src )
{
	if ( this == &src )
		return *this;

	params = src.params;
	params.m_pFollowup = NULL; // recomputed when responding
	value = src.value;
	weight = src.weight;
	depletioncount = src.depletioncount;
	type = src.type;
	first = src.first;
	last = src.last;
	m_followup = src.m_followup;
	return *this;
}

ParserResponse::~ParserResponse()
{
	// all strings come from the pool: nothing to free
}

//-----------------------------------------------------------------------------
// Rule
//-----------------------------------------------------------------------------
Rule::Rule() : m_nForceWeight( 0 )
{
	m_bMatchOnce = false;
	m_bEnabled = true;
	m_szContext = NULL;
	m_bApplyContextToWorld = false;
}

Rule::Rule( const Rule &src ) : m_nForceWeight( 0 )
{
	m_bMatchOnce = false;
	m_bEnabled = true;
	m_szContext = NULL;
	m_bApplyContextToWorld = false;
	*this = src;
}

Rule &Rule::operator=( const Rule &src )
{
	if ( this == &src )
		return *this;

	m_Criteria.Purge();
	int c = src.m_Criteria.Count();
	m_Criteria.EnsureCapacity( c );
	for ( int i = 0; i < c; i++ )
	{
		m_Criteria.AddToTail( src.m_Criteria[ i ] );
	}

	m_Responses.Purge();
	c = src.m_Responses.Count();
	m_Responses.EnsureCapacity( c );
	for ( int i = 0; i < c; i++ )
	{
		m_Responses.AddToTail( src.m_Responses[ i ] );
	}

	SetContext( src.m_szContext );
	m_bMatchOnce = src.m_bMatchOnce;
	m_bEnabled = src.m_bEnabled;
	m_bApplyContextToWorld = src.m_bApplyContextToWorld;
	m_nForceWeight = src.m_nForceWeight;
	return *this;
}

Rule::~Rule()
{
	// m_szContext comes from the string pool
}

void Rule::SetContext( const char *context )
{
	m_szContext = ResponseCopyString( context );
}

const char *Rule::GetValueForRuleCriterionByName( CResponseSystem *pSystem, const CUtlSymbol &pCritNameSym )
{
	for ( int i = 0; i < m_Criteria.Count(); ++i )
	{
		const char *retval = RecursiveGetValueForRuleCriterionByName( pSystem, &pSystem->m_Criteria[ m_Criteria[ i ] ], pCritNameSym );
		if ( retval )
			return retval;
	}
	return NULL;
}

const Criteria *Rule::GetPointerForRuleCriterionByName( CResponseSystem *pSystem, const CUtlSymbol &pCritNameSym )
{
	for ( int i = 0; i < m_Criteria.Count(); ++i )
	{
		const Criteria *retval = RecursiveGetPointerForRuleCriterionByName( pSystem, &pSystem->m_Criteria[ m_Criteria[ i ] ], pCritNameSym );
		if ( retval )
			return retval;
	}
	return NULL;
}

const char *Rule::RecursiveGetValueForRuleCriterionByName( CResponseSystem *pSystem, const Criteria *pCrit, const CUtlSymbol &pCritNameSym )
{
	const Criteria *pFound = RecursiveGetPointerForRuleCriterionByName( pSystem, pCrit, pCritNameSym );
	return pFound ? pFound->value : NULL;
}

const Criteria *Rule::RecursiveGetPointerForRuleCriterionByName( CResponseSystem *pSystem, const Criteria *pCrit, const CUtlSymbol &pCritNameSym )
{
	Assert( pCrit );
	if ( !pCrit )
		return NULL;

	if ( pCrit->IsSubCriteriaType() )
	{
		for ( int i = 0; i < pCrit->subcriteria.Count(); ++i )
		{
			const Criteria *retval = RecursiveGetPointerForRuleCriterionByName( pSystem, &pSystem->m_Criteria[ pCrit->subcriteria[ i ] ], pCritNameSym );
			if ( retval )
				return retval;
		}
		return NULL;
	}

	return ( pCrit->nameSym == pCritNameSym ) ? pCrit : NULL;
}

//-----------------------------------------------------------------------------
// ResponseRulePartition
//
// Rules are bucketed by "concept" to speed up lookups.
// A rule is placed in its concept's bucket only if that
// criterion is required and tests a simple equality:
// it can then only match that concept. All the others go
// into bucket 0, which is always checked.
//-----------------------------------------------------------------------------
ResponseRulePartition::ResponseRulePartition( void )
{
}

ResponseRulePartition::~ResponseRulePartition()
{
	RemoveAll();
}

static const CUtlSymbol &ConceptSymbol()
{
	static CUtlSymbol s_sym = CriteriaSet::ComputeCriteriaSymbol( "concept" );
	return s_sym;
}

static unsigned int BucketForConcept( const char *pszConcept )
{
	if ( !pszConcept || !pszConcept[ 0 ] )
		return 0;
	// Bucket 0 is reserved for wildcard rules
	unsigned int b = HashStringCaseless( pszConcept ) & ( ResponseRulePartition::N_RESPONSE_PARTITIONS - 1 );
	return b ? b : 1;
}

ResponseRulePartition::tRuleDict &ResponseRulePartition::GetDictForRule( CResponseSystem *pSystem, Rule *pRule )
{
	const Criteria *pConcept = pRule->GetPointerForRuleCriterionByName( pSystem, ConceptSymbol() );

	const char *pszConcept = NULL;
	if ( pConcept && pConcept->required && pConcept->matcher.valid &&
		 !pConcept->matcher.notequal && !pConcept->matcher.usemin && !pConcept->matcher.usemax &&
		 !pConcept->matcher.isnumeric && pConcept->value && pConcept->value[ 0 ] != '[' )
	{
		// The criterion must be directly in the rule (not in an optional sub-criterion)
		bool bDirect = false;
		for ( int i = 0; i < pRule->m_Criteria.Count(); ++i )
		{
			if ( &pSystem->m_Criteria[ pRule->m_Criteria[ i ] ] == pConcept )
			{
				bDirect = true;
				break;
			}
		}
		if ( bDirect )
		{
			pszConcept = const_cast< Matcher & >( pConcept->matcher ).GetToken();
		}
	}

	return m_RuleParts[ GetBucketForSpeakerAndConcept( NULL, pszConcept, NULL ) ];
}

void ResponseRulePartition::GetDictsForCriteria( CUtlVectorFixed< ResponseRulePartition::tRuleDict *, 2 > *pResult, const CriteriaSet &criteria )
{
	pResult->RemoveAll();

	int conceptIdx = criteria.FindCriterionIndex( ConceptSymbol() );
	const char *pszConcept = conceptIdx != -1 ? criteria.GetValue( conceptIdx ) : NULL;

	unsigned int bucket = GetBucketForSpeakerAndConcept( NULL, pszConcept, NULL );
	pResult->AddToTail( &m_RuleParts[ 0 ] );
	if ( bucket != 0 )
	{
		pResult->AddToTail( &m_RuleParts[ bucket ] );
	}
}

unsigned int ResponseRulePartition::GetBucketForSpeakerAndConcept( const char *pszSpeaker, const char *pszConcept, const char *pszSubject )
{
	COMPILE_TIME_ASSERT( ( N_RESPONSE_PARTITIONS & ( N_RESPONSE_PARTITIONS - 1 ) ) == 0 );
	NOTE_UNUSED( pszSpeaker );
	NOTE_UNUSED( pszSubject );
	return BucketForConcept( pszConcept );
}

void ResponseRulePartition::RemoveAll()
{
	for ( int bucket = 0; bucket < N_RESPONSE_PARTITIONS; bucket++ )
	{
		tRuleDict &dict = m_RuleParts[ bucket ];
		for ( int i = dict.FirstInorder(); dict.IsValidIndex( i ); i = dict.NextInorder( i ) )
		{
			delete dict[ i ];
		}
		dict.RemoveAll();
	}
}

int ResponseRulePartition::Count( void )
{
	int count = 0;
	for ( int bucket = 0; bucket < N_RESPONSE_PARTITIONS; bucket++ )
	{
		count += m_RuleParts[ bucket ].Count();
	}
	return count;
}

char const *ResponseRulePartition::GetElementName( const tIndex &i ) const
{
	Assert( IsValid( i ) );
	return m_RuleParts[ BucketFromIdx( i ) ].GetElementName( (unsigned short)PartFromIdx( i ) );
}

ResponseRulePartition::tIndex ResponseRulePartition::IndexFromDictElem( tRuleDict *pDict, int elem )
{
	Assert( pDict );
	int bucket = pDict - m_RuleParts;
	Assert( bucket >= 0 && bucket < N_RESPONSE_PARTITIONS );
	AssertMsg( elem <= kIDX_ELEM_MASK, "Trop de regles dans un compartiment" );
	return ( bucket << 16 ) | ( elem & kIDX_ELEM_MASK );
}
