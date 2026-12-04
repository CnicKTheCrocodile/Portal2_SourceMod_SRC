//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: classic GameUI ("gameui base"): Portal 1 style bonus map challenge counter
//          (PORTALS / STEPS / TIME + the value), shown while a challenge is played.
//          The value is m_iBonusProgress, updated by CPortal_Player for the challenge
//          selected in the bonus maps dialog (sv_bonus_challenge).
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "c_baseplayer.h"
#include "portal_shareddefs.h"
#include <vgui_controls/Panel.h>
#include <vgui/ISurface.h>
#include <vgui/ILocalize.h>
#include <vgui/IScheme.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern bool UseLegacyGameUI();

class CHudBonusProgress : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudBonusProgress, vgui::Panel );

public:
	CHudBonusProgress( const char *pElementName );

	virtual bool ShouldDraw();
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void Paint();

private:
	const wchar_t *GetChallengeLabel( int nChallenge );

	vgui::HFont	m_hNumberFont;
	vgui::HFont	m_hTextFont;
	Color		m_TextColor;
};

DECLARE_HUDELEMENT( CHudBonusProgress );

CHudBonusProgress::CHudBonusProgress( const char *pElementName ) :
	CHudElement( pElementName ), BaseClass( NULL, "HudBonusProgress" )
{
	SetParent( GetClientMode()->GetViewport() );
	SetProportional( true );
	SetHiddenBits( HIDEHUD_BONUS_PROGRESS );
	m_hNumberFont = vgui::INVALID_FONT;
	m_hTextFont = vgui::INVALID_FONT;
}

void CHudBonusProgress::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	// HL2 / Portal 1 HUD look (ClientScheme of the mod)
	m_hNumberFont = pScheme->GetFont( "HudNumbers", true );
	m_hTextFont = pScheme->GetFont( "HudHintTextSmall", true );
	if ( m_hTextFont == vgui::INVALID_FONT )
		m_hTextFont = pScheme->GetFont( "Default", true );
	m_TextColor = pScheme->GetColor( "FgColor", Color( 255, 220, 0, 100 ) );

	SetPaintBackgroundEnabled( true );
	SetPaintBackgroundType( 2 );
	SetBgColor( pScheme->GetColor( "BgColor", Color( 0, 0, 0, 76 ) ) );

	// bottom right, like the Portal 1 counter (480 lines proportional units)
	int nScreenWide, nScreenTall;
	vgui::surface()->GetScreenSize( nScreenWide, nScreenTall );
	int nMargin = vgui::scheme()->GetProportionalScaledValueEx( GetScheme(), 93 );
	int w = vgui::scheme()->GetProportionalScaledValueEx( GetScheme(), 115 );
	int h = vgui::scheme()->GetProportionalScaledValueEx( GetScheme(), 36 );
	int y = vgui::scheme()->GetProportionalScaledValueEx( GetScheme(), 416 );
	SetBounds( nScreenWide - w - nMargin, y, w, h );
}

bool CHudBonusProgress::ShouldDraw()
{
	if ( !UseLegacyGameUI() )
		return false;

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer || pPlayer->GetBonusChallenge() <= PORTAL_CHALLENGE_NONE )
		return false;

	return CHudElement::ShouldDraw();
}

const wchar_t *CHudBonusProgress::GetChallengeLabel( int nChallenge )
{
	// localization tokens (resource/mod_portal2_<language>.txt)
	const char *pszToken = NULL;
	switch ( nChallenge )
	{
	case PORTAL_CHALLENGE_PORTALS:	pszToken = "#Valve_Hud_BONUS_PROGRESS01";	break;
	case PORTAL_CHALLENGE_STEPS:	pszToken = "#Valve_Hud_BONUS_PROGRESS02";	break;
	case PORTAL_CHALLENGE_TIME:		pszToken = "#Valve_Hud_BONUS_PROGRESS03";	break;
	default: return L"";
	}

	const wchar_t *pwszLocalized = g_pVGuiLocalize->Find( pszToken );
	if ( pwszLocalized )
		return pwszLocalized;

	// token missing: show the token itself
	static wchar_t s_wszToken[64];
	g_pVGuiLocalize->ConvertANSIToUnicode( pszToken, s_wszToken, sizeof( s_wszToken ) );
	return s_wszToken;
}

void CHudBonusProgress::Paint()
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	int wide, tall;
	GetSize( wide, tall );

	// label, left
	const wchar_t *pwszLabel = GetChallengeLabel( pPlayer->GetBonusChallenge() );
	int nLabelWide, nLabelTall;
	vgui::surface()->GetTextSize( m_hTextFont, pwszLabel, nLabelWide, nLabelTall );
	int nInset = vgui::scheme()->GetProportionalScaledValueEx( GetScheme(), 8 );
	vgui::surface()->DrawSetTextFont( m_hTextFont );
	vgui::surface()->DrawSetTextColor( m_TextColor );
	vgui::surface()->DrawSetTextPos( nInset, tall - nLabelTall - vgui::scheme()->GetProportionalScaledValueEx( GetScheme(), 7 ) );
	vgui::surface()->DrawPrintText( pwszLabel, V_wcslen( pwszLabel ) );

	// value, right
	wchar_t wszValue[32];
	int nProgress = pPlayer->GetBonusProgress();
	if ( pPlayer->GetBonusChallenge() == PORTAL_CHALLENGE_TIME )
	{
		// time is in seconds: show M:SS
		V_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d:%02d", nProgress / 60, nProgress % 60 );
	}
	else
	{
		V_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d", nProgress );
	}
	int nValueWide, nValueTall;
	vgui::surface()->GetTextSize( m_hNumberFont, wszValue, nValueWide, nValueTall );
	vgui::surface()->DrawSetTextFont( m_hNumberFont );
	vgui::surface()->DrawSetTextColor( m_TextColor );
	vgui::surface()->DrawSetTextPos( wide - nValueWide - nInset, ( tall - nValueTall ) / 2 );
	vgui::surface()->DrawPrintText( wszValue, V_wcslen( wszValue ) );
}
