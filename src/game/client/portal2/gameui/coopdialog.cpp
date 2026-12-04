//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: classic GameUI "OpenCoopDialog": find a server (connect to an IP address)
//          or create a server
//
//=============================================================================//

#include "coopdialog.h"
#include "basepanel.h"
#include "engineinterface.h"
#include "gameui_interface.h"
#include "convar.h"
#include "vgui/isurface.h"
#include "vgui/iinput.h"
#include "vgui_controls/button.h"
#include "vgui_controls/label.h"
#include "vgui_controls/textentry.h"
#include "tier1/strtools.h"
#include "tier1/keyvalues.h"

using namespace vgui;

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// last address typed, offered again next time
static ConVar ui_coop_last_address( "ui_coop_last_address", "", FCVAR_ARCHIVE, "Last server address typed in the coop connect dialog" );

//=============================================================================
// CCoopDialog
//=============================================================================
CCoopDialog::CCoopDialog( vgui::Panel *parent ) : BaseClass( parent, "CoopDialog" )
{
	SetDeleteSelfOnClose( true );
	SetSizeable( false );
	SetMoveable( true );
	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );
	SetTitle( "#PORTAL2_MainMenu_CoOp", true );

	m_pFindServersButton = new Button( this, "FindServers", "#GameUI_GameMenu_FindServers", this, "FindServers" );
	m_pCreateServerButton = new Button( this, "CreateServer", "#GameUI_GameMenu_CreateServer", this, "CreateServer" );

	SetSize( 300, 140 );
	MoveToCenterOfScreen();
}

void CCoopDialog::PerformLayout()
{
	BaseClass::PerformLayout();

	int wide, tall;
	GetSize( wide, tall );

	int x = 20;
	int buttonWide = wide - 40;
	int buttonTall = 28;
	int y = 40;
	m_pFindServersButton->SetBounds( x, y, buttonWide, buttonTall );
	m_pCreateServerButton->SetBounds( x, y + buttonTall + 12, buttonWide, buttonTall );
}

void CCoopDialog::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "FindServers" ) )
	{
		CCoopConnectDialog *pConnect = new CCoopConnectDialog( GetParent() );
		pConnect->Activate();
		Close();
	}
	else if ( !V_stricmp( command, "CreateServer" ) )
	{
		// HL2 "Create server" dialog (map list, server name, max players...)
		if ( GetParent() )
		{
			PostMessage( GetParent(), new KeyValues( "Command", "command", "OpenCreateMultiplayerGameDialog" ) );
		}
		Close();
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

void CCoopDialog::OnKeyCodePressed( KeyCode code )
{
	if ( code == KEY_ESCAPE )
	{
		Close();
		return;
	}
	BaseClass::OnKeyCodePressed( code );
}

//=============================================================================
// CCoopConnectDialog
//=============================================================================
CCoopConnectDialog::CCoopConnectDialog( vgui::Panel *parent ) : BaseClass( parent, "CoopConnectDialog" )
{
	SetDeleteSelfOnClose( true );
	SetSizeable( false );
	SetMoveable( true );
	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );
	SetTitle( "#GameUI_GameMenu_FindServers", true );

	m_pAddressLabel = new Label( this, "AddressLabel", "IP address (IP:port):" );
	m_pAddressEntry = new TextEntry( this, "AddressEntry" );
	m_pAddressEntry->SetMaximumCharCount( 128 );
	m_pAddressEntry->SetText( ui_coop_last_address.GetString() );
	m_pAddressEntry->SendNewLine( true ); // Enter in the text entry connects
	m_pAddressEntry->AddActionSignalTarget( this );

	m_pConnectButton = new Button( this, "Connect", "Connect", this, "Connect" );
	m_pCancelButton = new Button( this, "Cancel", "#GameUI_Cancel", this, "Close" );

	SetSize( 360, 150 );
	MoveToCenterOfScreen();
}

void CCoopConnectDialog::Activate()
{
	BaseClass::Activate();
	m_pAddressEntry->RequestFocus();
	m_pAddressEntry->SelectAllText( true );
	m_pConnectButton->SetEnabled( m_pAddressEntry->GetTextLength() > 0 );
}

void CCoopConnectDialog::PerformLayout()
{
	BaseClass::PerformLayout();

	int wide, tall;
	GetSize( wide, tall );

	m_pAddressLabel->SetBounds( 20, 36, wide - 40, 20 );
	m_pAddressEntry->SetBounds( 20, 58, wide - 40, 24 );

	int buttonWide = 100, buttonTall = 26;
	int y = tall - buttonTall - 16;
	m_pCancelButton->SetBounds( wide - 20 - buttonWide, y, buttonWide, buttonTall );
	m_pConnectButton->SetBounds( wide - 20 - buttonWide * 2 - 10, y, buttonWide, buttonTall );
}

void CCoopConnectDialog::OnTextChanged( vgui::Panel *panel )
{
	if ( panel == m_pAddressEntry )
	{
		m_pConnectButton->SetEnabled( m_pAddressEntry->GetTextLength() > 0 );
	}
}

void CCoopConnectDialog::OnTextNewLine()
{
	Connect();
}

void CCoopConnectDialog::Connect()
{
	char szAddress[128];
	m_pAddressEntry->GetText( szAddress, sizeof( szAddress ) );
	// trim spaces
	char *pStart = szAddress;
	while ( *pStart == ' ' || *pStart == '\t' )
		++pStart;
	int len = V_strlen( pStart );
	while ( len > 0 && ( pStart[len - 1] == ' ' || pStart[len - 1] == '\t' ) )
		pStart[--len] = 0;
	if ( pStart != szAddress )
		memmove( szAddress, pStart, len + 1 );
	if ( !szAddress[0] )
		return;

	// keep only the characters of an address (no ';' or quotes sent to the console)
	for ( char *p = szAddress; *p; ++p )
	{
		if ( *p == ';' || *p == '"' || *p == '\n' || *p == '\r' )
		{
			*p = 0;
			break;
		}
	}

	ui_coop_last_address.SetValue( szAddress );

	char szCmd[160];
	V_snprintf( szCmd, sizeof( szCmd ), "connect %s\n", szAddress );
	engine->ClientCmd_Unrestricted( szCmd );
	Close();
}

void CCoopConnectDialog::OnCommand( const char *command )
{
	if ( !V_stricmp( command, "Connect" ) )
	{
		Connect();
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

void CCoopConnectDialog::OnKeyCodePressed( KeyCode code )
{
	if ( code == KEY_ESCAPE )
	{
		Close();
		return;
	}
	if ( code == KEY_ENTER || code == KEY_PAD_ENTER )
	{
		Connect();
		return;
	}
	BaseClass::OnKeyCodePressed( code );
}
