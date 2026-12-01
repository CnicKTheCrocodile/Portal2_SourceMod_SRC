//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 2D connection line preview overlay while connecting chamber items
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruiconnectionview.h"
#include "editoruimanager.h"
#include "editoritembase.h"
#include "viewport.h"
#include "utils.h"

static const QColor CONNECTION_INVALID_COLOR( 32, 106, 112, 230 );
static const QColor CONNECTION_VALID_COLOR( 0, 208, 214, 255 );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIConnectionView::CEditorUIConnectionView( void )
	: CEditorUIPanel()
	, m_nStartX( 0 )
	, m_nStartY( 0 )
	, m_pStartItem( NULL )
	, m_pEndItem( NULL )
{
}

//-----------------------------------------------------------------------------
// Purpose: Set connection origin item and project its screen start position
//-----------------------------------------------------------------------------
void CEditorUIConnectionView::SetStartItem( CEditorItemBase *pItem )
{
	m_pStartItem = pItem;
	ComputeStartPos();
}

//-----------------------------------------------------------------------------
// Purpose: Set candidate connection target item under the cursor
//-----------------------------------------------------------------------------
void CEditorUIConnectionView::SetEndItem( CEditorItemBase *pItem )
{
	m_pEndItem = pItem;
}

//-----------------------------------------------------------------------------
// Purpose: Render L-shaped 2D connection line and endpoint indicator boxes
//-----------------------------------------------------------------------------
void CEditorUIConnectionView::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		QColor color = CONNECTION_INVALID_COLOR;
		bool valid = ( m_pStartItem != NULL && m_pEndItem != NULL && UTIL_CanConnectItems( m_pStartItem, m_pEndItem, false ) );

		if ( m_pStartItem != NULL )
		{
			CQP2EditorViewport *pViewport = GetViewport();
			int width = 2;

			if ( valid )
			{
				color = CONNECTION_VALID_COLOR;
				pViewport->Draw2DQuadFilled( m_nStartX - 7, m_nStartY - 7, 14, 14, color );
				width = 4;
			}

			int nMouseX, nMouseY;
			g_pUIManager->GetMousePos( nMouseX, nMouseY );

			int offsetx = ( m_nStartX < nMouseX ) ? width : 0;
			int offsety = ( m_nStartY < nMouseY ) ? 6 : -8;

			pViewport->Draw2DLineThickAxisAligned( m_nStartX, m_nStartY, nMouseX + offsetx, m_nStartY, width, color );
			pViewport->Draw2DLineThickAxisAligned( nMouseX, m_nStartY + 1, nMouseX, nMouseY - offsety, width, color );

			if ( valid )
			{
				pViewport->Draw2DQuadFilled( nMouseX - 11, nMouseY - 11, 22, 22, color );
			}
			else
			{
				int nQuadX = nMouseX - 7;
				int nQuadY = nMouseY - 7;

				pViewport->Draw2DLineThickAxisAligned( nQuadX, nQuadY, nQuadX, nQuadY + 14, 2, color );
				pViewport->Draw2DLineThickAxisAligned( nQuadX, nQuadY + 14, nQuadX + 14, nQuadY + 14, 2, color );
				pViewport->Draw2DLineThickAxisAligned( nQuadX + 14, nQuadY + 14 + width, nQuadX + 14, nQuadY, 2, color );
				pViewport->Draw2DLineThickAxisAligned( nQuadX + 14, nQuadY, nQuadX, nQuadY, 2, color );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Keep projected start position synced with camera motion every frame
//-----------------------------------------------------------------------------
void CEditorUIConnectionView::FrameUpdate( void )
{
	ComputeStartPos();
}

//-----------------------------------------------------------------------------
// Purpose: Project the source item's base surface center into 2D screen space
//-----------------------------------------------------------------------------
void CEditorUIConnectionView::ComputeStartPos( void )
{
	if ( m_pStartItem != NULL )
	{
		QVector3D vecItemPos = m_pStartItem->GetPos();
		vecItemPos += QVector3D( 0.5f, 0.5f, 0.5f );
		vecItemPos -= m_pStartItem->GetUp().ToQVector3D() * QVector3D( 0.5f, 0.5f, 0.5f );

		QVector3D vecScreenPoint = GetViewport()->ProjectPointToScreen( vecItemPos, true );
		m_nStartX = (int)vecScreenPoint.x();
		m_nStartY = (int)vecScreenPoint.y();
	}
}
