//========= portal2_src lite (VS2022) - responserules_runtime rewrite ==========
//
// CriteriaSet: the key/value set describing a character's situation,
// matched against the response system rules.
//
//=============================================================================
#include "rrbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace ResponseRules;

// Criterion names: case-insensitive symbol table
CUtlSymbolTable CriteriaSet::sm_CriteriaSymbols( 1024, 1024, true );

//-----------------------------------------------------------------------------
// Splits a "key:value[:duration],key2:value2..." string (global function,
// also used by the server).
//-----------------------------------------------------------------------------
const char *SplitContext( const char *raw, char *key, int keylen, char *value, int valuelen, float *duration, const char *entireContext )
{
	const char *colon1 = V_strstr( raw, ":" );
	if ( !colon1 )
	{
		DevMsg( "SplitContext:  warning, ignoring context '%s', missing colon separator!  Entire context was '%s'.\n", raw, entireContext );
		*key = *value = 0;
		return NULL;
	}

	int len = colon1 - raw;
	V_strncpy( key, raw, MIN( len + 1, keylen ) );
	key[ MIN( len, keylen - 1 ) ] = 0;

	bool last = false;
	const char *end = V_strstr( colon1 + 1, "," );
	if ( !end )
	{
		int remaining = V_strlen( colon1 + 1 );
		end = colon1 + 1 + remaining;
		last = true;
	}

	const char *colon2 = V_strstr( colon1 + 1, ":" );
	if ( colon2 && ( colon2 < end ) )
	{
		if ( duration )
			*duration = (float)atof( colon2 + 1 );

		char durationStartChar = *( colon2 + 1 );
		if ( durationStartChar < '0' || durationStartChar > '9' )
		{
			DevMsg( "SplitContext:  warning, ignoring context '%s', missing comma separator!  Entire context was '%s'.\n", raw, entireContext );
			*key = *value = 0;
			return NULL;
		}

		len = MIN( colon2 - ( colon1 + 1 ), valuelen - 1 );
		V_strncpy( value, colon1 + 1, len + 1 );
		value[ len ] = 0;
	}
	else
	{
		if ( duration )
			*duration = 0.0f;

		len = MIN( end - ( colon1 + 1 ), valuelen - 1 );
		V_strncpy( value, colon1 + 1, len + 1 );
		value[ len ] = 0;
	}

	return last ? NULL : end + 1;
}

//-----------------------------------------------------------------------------
CriteriaSet::CriteriaSet() : m_Lookup( 0, 0, CritEntry_t::LessFunc ), m_nNumPrefixedContexts( 0 ), m_bOverrideOnAppend( true )
{
}

CriteriaSet::CriteriaSet( const CriteriaSet &src ) : m_Lookup( 0, 0, CritEntry_t::LessFunc ), m_nNumPrefixedContexts( 0 ), m_bOverrideOnAppend( true )
{
	m_Lookup.EnsureCapacity( src.m_Lookup.Count() );
	for ( short i = src.m_Lookup.FirstInorder(); i != src.m_Lookup.InvalidIndex(); i = src.m_Lookup.NextInorder( i ) )
	{
		m_Lookup.Insert( src.m_Lookup[ i ] );
	}
	m_nNumPrefixedContexts = src.m_nNumPrefixedContexts;
	m_bOverrideOnAppend = src.m_bOverrideOnAppend;
}

CriteriaSet::CriteriaSet( const char *criteria, const char *value ) : m_Lookup( 0, 0, CritEntry_t::LessFunc ), m_nNumPrefixedContexts( 0 ), m_bOverrideOnAppend( true )
{
	AppendCriteria( criteria, value );
}

CriteriaSet::CritSymbol_t CriteriaSet::ComputeCriteriaSymbol( const char *criteria )
{
	return sm_CriteriaSymbols.AddString( criteria ? criteria : "" );
}

void CriteriaSet::AppendCriteria( CritSymbol_t criteria, const char *value, float weight )
{
	int idx = FindCriterionIndex( criteria );
	if ( idx == -1 )
	{
		CritEntry_t entry;
		entry.criterianame = criteria;
		MEM_ALLOC_CREDIT();
		idx = m_Lookup.Insert( entry );
		const char *pszName = SymbolToStr( criteria );
		if ( pszName && pszName[ 0 ] == kAPPLYTOWORLDPREFIX )
		{
			m_nNumPrefixedContexts += 1;
		}
	}
	else if ( !m_bOverrideOnAppend )
	{
		return;
	}

	CritEntry_t *entry = &m_Lookup[ idx ];
	entry->SetValue( value );
	entry->weight = weight;
}

void CriteriaSet::AppendCriteria( const char *criteria, const char *value, float weight )
{
	AppendCriteria( ComputeCriteriaSymbol( criteria ), value, weight );
}

void CriteriaSet::AppendCriteria( const char *criteria, float value, float weight )
{
	char buf[ 32 ];
	V_snprintf( buf, sizeof( buf ), "%f", value );
	AppendCriteria( criteria, buf, weight );
}

void CriteriaSet::RemoveCriteria( const char *criteria )
{
	int idx = FindCriterionIndex( criteria );
	if ( idx == -1 )
		return;

	RemoveCriteria( idx, true );
}

void CriteriaSet::RemoveCriteria( int idx, bool bTestForPrefix )
{
	if ( idx < 0 || !m_Lookup.IsValidIndex( idx ) )
		return;

	if ( bTestForPrefix )
	{
		const char *pszName = SymbolToStr( m_Lookup[ idx ].criterianame );
		if ( pszName && pszName[ 0 ] == kAPPLYTOWORLDPREFIX && m_nNumPrefixedContexts > 0 )
		{
			m_nNumPrefixedContexts -= 1;
		}
	}

	m_Lookup.RemoveAt( idx );
}

int CriteriaSet::GetCount() const
{
	return m_Lookup.Count();
}

int CriteriaSet::FindCriterionIndex( CritSymbol_t criteria ) const
{
	if ( !criteria.IsValid() )
		return -1;

	CritEntry_t search;
	search.criterianame = criteria;
	int idx = m_Lookup.Find( search );
	return ( idx == m_Lookup.InvalidIndex() ) ? -1 : idx;
}

int CriteriaSet::FindCriterionIndex( const char *name ) const
{
	if ( !name )
		return -1;

	// Do not add a symbol just for a lookup
	CritSymbol_t sym = sm_CriteriaSymbols.Find( name );
	if ( !sym.IsValid() )
		return -1;

	return FindCriterionIndex( sym );
}

CriteriaSet::CritSymbol_t CriteriaSet::GetNameSymbol( int nIndex ) const
{
	if ( nIndex < 0 || !m_Lookup.IsValidIndex( nIndex ) )
		return CritSymbol_t();
	return m_Lookup[ nIndex ].criterianame;
}

const char *CriteriaSet::GetName( int index ) const
{
	if ( index < 0 || !m_Lookup.IsValidIndex( index ) )
		return "";
	return SymbolToStr( m_Lookup[ index ].criterianame );
}

const char *CriteriaSet::GetValue( int index ) const
{
	if ( index < 0 || !m_Lookup.IsValidIndex( index ) )
		return "";
	return m_Lookup[ index ].value;
}

float CriteriaSet::GetWeight( int index ) const
{
	if ( index < 0 || !m_Lookup.IsValidIndex( index ) )
		return 1.0f;
	return m_Lookup[ index ].weight;
}

void CriteriaSet::Merge( const CriteriaSet *otherCriteria )
{
	Assert( otherCriteria );
	if ( !otherCriteria || otherCriteria == this )
		return;

	EnsureCapacity( otherCriteria->GetCount() + GetCount() );
	for ( int i = otherCriteria->Head(); otherCriteria->m_Lookup.IsValidIndex( i ); i = otherCriteria->Next( i ) )
	{
		AppendCriteria( otherCriteria->GetNameSymbol( i ), otherCriteria->GetValue( i ), otherCriteria->GetWeight( i ) );
	}
}

void CriteriaSet::Merge( const char *modifiers )
{
	if ( !modifiers || !modifiers[ 0 ] )
		return;

	char copy_modifiers[ 255 ];
	char key[ 128 ] = { 0 };
	char value[ 128 ] = { 0 };

	V_strncpy( copy_modifiers, modifiers, sizeof( copy_modifiers ) );
	const char *pCopy = copy_modifiers;

	while ( pCopy )
	{
		pCopy = SplitContext( pCopy, key, sizeof( key ), value, sizeof( value ), NULL, modifiers );
		if ( *key && *value )
		{
			AppendCriteria( key, value, 1 );
		}
	}
}

void CriteriaSet::Describe() const
{
	for ( int i = Head(); m_Lookup.IsValidIndex( i ); i = Next( i ) )
	{
		const CritEntry_t *entry = &m_Lookup[ i ];
		if ( entry->weight != 1.0f )
		{
			DevMsg( "  %20s = '%s' (weight %f)\n", SymbolToStr( entry->criterianame ), entry->value, entry->weight );
		}
		else
		{
			DevMsg( "  %20s = '%s'\n", SymbolToStr( entry->criterianame ), entry->value );
		}
	}
}

void CriteriaSet::Reset()
{
	m_Lookup.Purge();
	m_nNumPrefixedContexts = 0;
}

//-----------------------------------------------------------------------------
// Contexts prefixed with '$' are meant for the world:
//  - they are copied (without the '$') into pSetOnWorld;
//  - in pFrom, they are renamed "world<name>".
//-----------------------------------------------------------------------------
int CriteriaSet::InterceptWorldSetContexts( CriteriaSet * RESTRICT pFrom, CriteriaSet * RESTRICT pSetOnWorld )
{
	Assert( pFrom && pSetOnWorld && pFrom != pSetOnWorld );
	if ( !pFrom || !pSetOnWorld || pFrom->m_nNumPrefixedContexts == 0 )
		return 0;

	struct Rewrite_t
	{
		int idx;
		char name[ 128 ];
		char value[ 64 ];
		float weight;
	};
	CUtlVector< Rewrite_t > rewrites;

	for ( int i = pFrom->Head(); pFrom->m_Lookup.IsValidIndex( i ); i = pFrom->Next( i ) )
	{
		const char *pszName = pFrom->GetName( i );
		if ( pszName[ 0 ] == kAPPLYTOWORLDPREFIX )
		{
			Rewrite_t &r = rewrites[ rewrites.AddToTail() ];
			r.idx = i;
			V_strncpy( r.name, pszName + 1, sizeof( r.name ) );
			V_strncpy( r.value, pFrom->GetValue( i ), sizeof( r.value ) );
			r.weight = pFrom->GetWeight( i );
		}
	}

	// Remove first (indices stay valid as long as nothing is inserted)
	for ( int i = 0; i < rewrites.Count(); i++ )
	{
		pFrom->RemoveCriteria( rewrites[ i ].idx, false );
	}
	pFrom->m_nNumPrefixedContexts = 0;

	for ( int i = 0; i < rewrites.Count(); i++ )
	{
		const Rewrite_t &r = rewrites[ i ];
		pSetOnWorld->AppendCriteria( r.name, r.value, r.weight );

		char worldName[ 160 ];
		V_snprintf( worldName, sizeof( worldName ), "world%s", r.name );
		pFrom->AppendCriteria( worldName, r.value, r.weight );
	}

	return rewrites.Count();
}

// Note: CriteriaSet::WriteToEntity( CBaseEntity * ) is implemented in
// game\server\ai_criteria.cpp, because it needs CBaseEntity.
