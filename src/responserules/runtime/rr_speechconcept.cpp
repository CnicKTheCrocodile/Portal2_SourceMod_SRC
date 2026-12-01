//========= portal2_src lite (VS2022) - responserules_runtime rewrite ==========
//
// CRR_Concept: a dialogue concept, stored as a symbol.
//
//=============================================================================
#include "rrbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace ResponseRules;

// Concept symbol table (initialized on first use, no init-order issues)
static CRR_ConceptSymbolTable &RRConceptTable()
{
	static CRR_ConceptSymbolTable s_Table( 64, 64, true );
	return s_Table;
}

CRR_Concept::CRR_Concept( const char *fromString )
{
	m_iConcept = RRConceptTable().AddString( fromString ? fromString : "" );
}

const char *CRR_Concept::GetStringConcept() const
{
	if ( !m_iConcept.IsValid() )
		return "";
	return RRConceptTable().String( m_iConcept );
}

const char *CRR_Concept::GetStringForGenericId( tGenericId genericId )
{
	if ( !genericId.IsValid() )
		return "";
	return RRConceptTable().String( genericId );
}

CRR_Concept &CRR_Concept::operator=( const char *fromString )
{
	m_iConcept = RRConceptTable().AddString( fromString ? fromString : "" );
	return *this;
}

bool CRR_Concept::operator==( const char *pszConcept )
{
	if ( !pszConcept )
		return false;
	CUtlSymbol other = RRConceptTable().Find( pszConcept );
	return other.IsValid() && other == m_iConcept;
}
