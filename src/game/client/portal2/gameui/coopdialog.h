//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: classic GameUI "OpenCoopDialog": find a server (connect to an IP address)
//          or create a server
//
//=============================================================================//

#ifndef COOPDIALOG_H
#define COOPDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/frame.h"
#include <vgui/keycode.h>

namespace vgui
{
	class Button;
	class Label;
	class TextEntry;
};

//-----------------------------------------------------------------------------
// Coop dialog: two buttons, "Find servers" and "Create server"
//-----------------------------------------------------------------------------
class CCoopDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CCoopDialog, vgui::Frame );

public:
	CCoopDialog( vgui::Panel *parent );

	virtual void PerformLayout();
	virtual void OnCommand( const char *command );
	virtual void OnKeyCodePressed( vgui::KeyCode code );

private:
	vgui::Button *m_pFindServersButton;
	vgui::Button *m_pCreateServerButton;
};

//-----------------------------------------------------------------------------
// Connect dialog: IP address text entry + Connect button ("connect <address>")
//-----------------------------------------------------------------------------
class CCoopConnectDialog : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CCoopConnectDialog, vgui::Frame );

public:
	CCoopConnectDialog( vgui::Panel *parent );

	virtual void Activate();
	virtual void PerformLayout();
	virtual void OnCommand( const char *command );
	virtual void OnKeyCodePressed( vgui::KeyCode code );

private:
	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel );
	MESSAGE_FUNC( OnTextNewLine, "TextNewLine" );

	void Connect();

	vgui::Label		*m_pAddressLabel;
	vgui::TextEntry	*m_pAddressEntry;
	vgui::Button	*m_pConnectButton;
	vgui::Button	*m_pCancelButton;
};

#endif // COOPDIALOG_H
