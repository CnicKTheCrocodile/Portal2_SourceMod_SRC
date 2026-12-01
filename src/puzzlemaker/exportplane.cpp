//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VMF brush face export plane and texture axis alignment
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "exportplane.h"
#include "datamodel.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Standard Hammer face normals and default texture projection axes
//-----------------------------------------------------------------------------
IntVector3D FaceNormals[6] =
{
	IntVector3D(  0,  0,  1 ),		// floor
	IntVector3D(  0,  0, -1 ),		// ceiling
	IntVector3D(  0, -1,  0 ),		// north wall
	IntVector3D(  0,  1,  0 ),		// south wall
	IntVector3D( -1,  0,  0 ),		// east wall
	IntVector3D(  1,  0,  0 ),		// west wall
};

IntVector3D DownVectors[6] =
{
	IntVector3D(  0,  0, -1 ),		// ORIENTATION_X_POS
	IntVector3D(  0,  0, -1 ),		// ORIENTATION_Y_POS
	IntVector3D(  0, -1,  0 ),		// ORIENTATION_Z_POS
	IntVector3D(  0,  0, -1 ),		// ORIENTATION_X_NEG
	IntVector3D(  0,  0, -1 ),		// ORIENTATION_Y_NEG
	IntVector3D(  0, -1,  0 ),		// ORIENTATION_Z_NEG
};

IntVector3D RightVectors[6] =
{
	IntVector3D(  0,  1,  0 ),		// ORIENTATION_X_POS
	IntVector3D(  1,  0,  0 ),		// ORIENTATION_Y_POS
	IntVector3D(  1,  0,  0 ),		// ORIENTATION_Z_POS
	IntVector3D(  0,  1,  0 ),		// ORIENTATION_X_NEG
	IntVector3D(  1,  0,  0 ),		// ORIENTATION_Y_NEG
	IntVector3D(  1,  0,  0 ),		// ORIENTATION_Z_NEG
};

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CExportPlane::CExportPlane( void )
{
	m_Texture.rotate = 0.0f;
	m_Texture.width = 512.0f;
	m_Texture.height = 512.0f;
	m_eAlignmentType = ALIGN_TOP_LEFT;
	m_Texture.scale[0] = 0.25f;
	m_Texture.scale[1] = 0.25f;
	m_nSmoothingGroup = 0;
}

//-----------------------------------------------------------------------------
// Purpose: Compute normalized plane normal from the first three plane points
//-----------------------------------------------------------------------------
void CExportPlane::ComputeNormalFromPoints( void )
{
	QVector3D v1 = m_vecPlanePoints[0] - m_vecPlanePoints[1];
	QVector3D v2 = m_vecPlanePoints[2] - m_vecPlanePoints[1];
	m_vecNormal = QVector3D::crossProduct( v1, v2 );
	m_vecNormal.normalize();
}

//-----------------------------------------------------------------------------
// Purpose: Determine the closest cardinal orientation to the plane normal
//-----------------------------------------------------------------------------
Orientation_t CExportPlane::GetOrientation( void ) const
{
	float flMaxDot = 0.0f;
	Orientation_t orientation = INVALID_ORIENTATION;

	for ( int x = 0; x < 6; ++x )
	{
		float flDot = QVector3D::dotProduct( m_vecNormal, FaceNormals[x].ToQVector3D() );
		if ( flDot >= flMaxDot )
		{
			flMaxDot = flDot;
			orientation = (Orientation_t)x;
		}
	}

	Orientation_t transformedOrientation[6] =
	{
		ORIENTATION_Z_POS,
		ORIENTATION_Z_NEG,
		ORIENTATION_Y_NEG,
		ORIENTATION_Y_POS,
		ORIENTATION_X_NEG,
		ORIENTATION_X_POS,
	};

	if ( orientation != INVALID_ORIENTATION )
	{
		return transformedOrientation[orientation];
	}

	return orientation;
}

//-----------------------------------------------------------------------------
// Purpose: Collect the 6 extreme vertices (min/max X, Y, Z) of the face quad
//-----------------------------------------------------------------------------
void CExportPlane::GetFaceExtents( QVector3D *pExtents ) const
{
	bool bFirst = true;
	for ( int i = 0; i < 4; ++i )
	{
		if ( m_vecPlanePoints[i].x() < pExtents[0].x() || bFirst )
		{
			pExtents[0] = m_vecPlanePoints[i];
		}

		if ( m_vecPlanePoints[i].x() > pExtents[1].x() || bFirst )
		{
			pExtents[1] = m_vecPlanePoints[i];
		}

		if ( m_vecPlanePoints[i].y() < pExtents[2].y() || bFirst )
		{
			pExtents[2] = m_vecPlanePoints[i];
		}

		if ( m_vecPlanePoints[i].y() > pExtents[3].y() || bFirst )
		{
			pExtents[3] = m_vecPlanePoints[i];
		}

		if ( m_vecPlanePoints[i].z() < pExtents[4].z() || bFirst )
		{
			pExtents[4] = m_vecPlanePoints[i];
		}

		if ( m_vecPlanePoints[i].z() > pExtents[5].z() || bFirst )
		{
			pExtents[5] = m_vecPlanePoints[i];
		}

		bFirst = false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Project the 6 face extent points into texture space to get UV bounds
//-----------------------------------------------------------------------------
void CExportPlane::GetTextureExtents( QVector3D *pExtents, QVector2D &vMins, QVector2D &vMaxs ) const
{
	vMins.setX( QVector3D::dotProduct( pExtents[0], m_Texture.UAxis.toVector3D() ) / m_Texture.scale[0] );
	vMins.setY( QVector3D::dotProduct( pExtents[0], m_Texture.VAxis.toVector3D() ) / m_Texture.scale[1] );
	vMaxs = vMins;

	for ( int i = 1; i < 6; ++i )
	{
		QVector2D vec2DTest;
		vec2DTest.setX( QVector3D::dotProduct( pExtents[i], m_Texture.UAxis.toVector3D() ) / m_Texture.scale[0] );
		vec2DTest.setY( QVector3D::dotProduct( pExtents[i], m_Texture.VAxis.toVector3D() ) / m_Texture.scale[1] );

		if ( vec2DTest.x() < vMins.x() )
		{
			vMins.setX( vec2DTest.x() );
		}

		if ( vec2DTest.y() < vMins.y() )
		{
			vMins.setY( vec2DTest.y() );
		}

		if ( vec2DTest.x() > vMaxs.x() )
		{
			vMaxs.setX( vec2DTest.x() );
		}

		if ( vec2DTest.y() > vMaxs.y() )
		{
			vMaxs.setY( vec2DTest.y() );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Serialize this brush side into VMF format
//-----------------------------------------------------------------------------
QString CExportPlane::Export( void )
{
	QString strExport;
	strExport += "\t\tside\n";
	strExport += "\t\t{\n";
	strExport += "\t\t\t\"id\" \"" + QString::number( m_uiFaceID ) + "\"\n";

	QString p1 = QString::number( m_vecPlanePoints[0].x() ) + " " + QString::number( m_vecPlanePoints[0].y() ) + " " + QString::number( m_vecPlanePoints[0].z() );
	QString p2 = QString::number( m_vecPlanePoints[1].x() ) + " " + QString::number( m_vecPlanePoints[1].y() ) + " " + QString::number( m_vecPlanePoints[1].z() );
	QString p3 = QString::number( m_vecPlanePoints[2].x() ) + " " + QString::number( m_vecPlanePoints[2].y() ) + " " + QString::number( m_vecPlanePoints[2].z() );

	strExport += "\t\t\t\"plane\" \"(" + p1 + ") (" + p2 + ") (" + p3 + ")\"\n";
	strExport += "\t\t\t\"material\" \"" + m_Texture.strMaterial + "\"\n";

	QString uAxis = QString::number( m_Texture.UAxis.x() ) + " " + QString::number( m_Texture.UAxis.y() ) + " " + QString::number( m_Texture.UAxis.z() ) + " " + QString::number( m_Texture.UAxis.w() );
	strExport += "\t\t\t\"uaxis\" \"[" + uAxis + "] " + QString::number( m_Texture.scale[0] ) + "\"\n";

	QString vAxis = QString::number( m_Texture.VAxis.x() ) + " " + QString::number( m_Texture.VAxis.y() ) + " " + QString::number( m_Texture.VAxis.z() ) + " " + QString::number( m_Texture.VAxis.w() );
	strExport += "\t\t\t\"vaxis\" \"[" + vAxis + "] " + QString::number( m_Texture.scale[1] ) + "\"\n";

	strExport += "\t\t\t\"rotation\" \"" + QString::number( m_Texture.rotate ) + "\"\n";
	strExport += "\t\t\t\"lightmapscale\" \"16\"\n";
	strExport += "\t\t\t\"smoothing_groups\" \"" + QString::number( m_nSmoothingGroup ) + "\"\n";
	strExport += "\t\t}\n";

	return strExport;
}

//-----------------------------------------------------------------------------
// Purpose: Align texture scale and UV shift using face extents
//-----------------------------------------------------------------------------
void CExportPlane::JustifyTextureUsingExtents( TextureJustification_t eJustification, QVector3D *pExtents )
{
	if ( eJustification == TEXTURE_JUSTIFY_FIT )
	{
		m_Texture.scale[0] = 1.0f;
		m_Texture.scale[1] = 1.0f;
	}

	QVector2D vec2DTopLeft;
	QVector2D vec2DBottomRight;
	GetTextureExtents( pExtents, vec2DTopLeft, vec2DBottomRight );

	switch ( eJustification )
	{
	case TEXTURE_JUSTIFY_TOP:
		m_Texture.VAxis.setW( -vec2DTopLeft.y() );
		break;

	case TEXTURE_JUSTIFY_BOTTOM:
		m_Texture.VAxis.setW( m_Texture.height - vec2DBottomRight.y() );
		break;

	case TEXTURE_JUSTIFY_LEFT:
		m_Texture.UAxis.setW( -vec2DTopLeft.x() );
		break;

	case TEXTURE_JUSTIFY_RIGHT:
		m_Texture.UAxis.setW( m_Texture.width - vec2DBottomRight.x() );
		break;

	case TEXTURE_JUSTIFY_CENTER:
		{
			QVector2D vec2DCenter( ( vec2DTopLeft.x() + vec2DBottomRight.x() ) * 0.5f, ( vec2DTopLeft.y() + vec2DBottomRight.y() ) * 0.5f );
			m_Texture.UAxis.setW( ( m_Texture.width * 0.5f ) - vec2DCenter.x() );
			m_Texture.VAxis.setW( ( m_Texture.height * 0.5f ) - vec2DCenter.y() );
		}
		break;

	case TEXTURE_JUSTIFY_FIT:
		m_Texture.scale[0] = ( vec2DBottomRight.x() - vec2DTopLeft.x() ) / m_Texture.width;
		m_Texture.scale[1] = ( vec2DBottomRight.y() - vec2DTopLeft.y() ) / m_Texture.height;
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_TOP, pExtents );
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_LEFT, pExtents );
		break;

	default:
		break;
	}

	NormalizeTextureShifts();
}

//-----------------------------------------------------------------------------
// Purpose: Round float to nearest integer (Hammer helper)
//-----------------------------------------------------------------------------
int rint( float f )
{
	if ( f > 0.0f )
	{
		return (int)floor( f + 0.5f );
	}
	else if ( f < 0.0f )
	{
		return (int)ceil( f - 0.5f );
	}
	else
	{
		return 0;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Snap near-integer texture axis values and wrap shifts within texture dims
//-----------------------------------------------------------------------------
void CExportPlane::NormalizeTextureShifts( void )
{
	float uPts[4] = { m_Texture.UAxis.x(), m_Texture.UAxis.y(), m_Texture.UAxis.z(), m_Texture.UAxis.w() };
	float vPts[4] = { m_Texture.VAxis.x(), m_Texture.VAxis.y(), m_Texture.VAxis.z(), m_Texture.VAxis.w() };

	for ( int i = 0; i < 4; ++i )
	{
		int nValue = rint( uPts[i] );
		if ( fabs( uPts[i] - (float)nValue ) < 0.001f )
		{
			uPts[i] = (float)nValue;
		}

		nValue = rint( vPts[i] );
		if ( fabs( vPts[i] - (float)nValue ) < 0.001f )
		{
			vPts[i] = (float)nValue;
		}
	}

	m_Texture.UAxis = QVector4D( uPts[0], uPts[1], uPts[2], uPts[3] );
	m_Texture.VAxis = QVector4D( vPts[0], vPts[1], vPts[2], vPts[3] );

	if ( m_Texture.width != 0.0f )
	{
		m_Texture.UAxis.setW( fmod( m_Texture.UAxis.w(), m_Texture.width ) );
	}

	if ( m_Texture.height != 0.0f )
	{
		m_Texture.VAxis.setW( fmod( m_Texture.VAxis.w(), m_Texture.height ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Rotate texture U and V axes around the texture plane normal
//-----------------------------------------------------------------------------
void CExportPlane::RotateTextureAxes( float flDegrees )
{
	QMatrix4x4 matrix;
	matrix.setToIdentity();

	IntVector3D vecTextureNormal = IntVector3D::FromQVector3D( QVector3D::crossProduct( m_Texture.VAxis.toVector3D(), m_Texture.UAxis.toVector3D() ) );
	matrix.rotate( flDegrees, vecTextureNormal.ToQVector3D() );

	m_Texture.UAxis = matrix * m_Texture.UAxis.toVector3D();
	m_Texture.VAxis = matrix * m_Texture.VAxis.toVector3D();
}

//-----------------------------------------------------------------------------
// Purpose: Initialize plane geometry, face ID, and alignment-specific texture axes
//-----------------------------------------------------------------------------
void CExportPlane::Initialize( const QVector3D &p0, const QVector3D &p1, const QVector3D &p2, const QVector3D &p3 )
{
	m_vecPlanePoints[0] = p0;
	m_vecPlanePoints[1] = p1;
	m_vecPlanePoints[2] = p2;
	m_vecPlanePoints[3] = p3;

	m_uiFaceID = g_TestChamber.GetNextExportID();

	QVector3D extents[6];
	GetFaceExtents( extents );

	ComputeNormalFromPoints();

	Orientation_t planeOrientation = GetOrientation();
	m_Texture.UAxis = RightVectors[planeOrientation].ToQVector3D();
	m_Texture.VAxis = DownVectors[planeOrientation].ToQVector3D();

	switch ( m_eAlignmentType )
	{
	case ALIGN_TOP_LEFT:
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_TOP, extents );
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_LEFT, extents );
		break;

	case ALIGN_FIT:
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_FIT, extents );
		break;

	case ALIGN_BEVELED_EDGE:
		if ( QVector3D::dotProduct( m_Texture.VAxis.toVector3D(), m_vecNormal ) != 0.0f )
		{
			m_Texture.rotate = 90.0f;
			RotateTextureAxes( 90.0f );
		}
		m_Texture.scale[0] = 0.15f;
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_TOP, extents );
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_LEFT, extents );
		m_Texture.UAxis.setW( m_Texture.UAxis.w() + 17.0f );
		break;

	case ALIGN_GLASS:
		m_Texture.rotate = 45.0f;
		RotateTextureAxes( 45.0f );
		m_Texture.scale[0] = 0.15f;
		m_Texture.scale[1] = 0.15f;
		break;

	case ALIGN_GRATING:
		m_Texture.scale[0] = 0.25f;
		m_Texture.scale[1] = 0.25f;
		break;

	case ALIGN_FIZZLER:
		{
			QVector3D vecForward = ( m_vecPlanePoints[3] - m_vecPlanePoints[0] ).normalized();
			Orientation_t fizzlerAlong = NormalSurface( IntVector3D::FromQVector3D( QVector3D::crossProduct( vecForward, m_vecNormal ) ) );

			float flRotate = 0.0f;
			if ( fizzlerAlong == ORIENTATION_Z_POS || fizzlerAlong == ORIENTATION_Z_NEG )
			{
				flRotate = 270.0f;
			}
			else if ( fizzlerAlong == ORIENTATION_Y_POS || fizzlerAlong == ORIENTATION_Y_NEG )
			{
				Orientation_t fizzlerNormal = NormalSurface( IntVector3D::FromQVector3D( m_vecNormal ) );
				if ( fizzlerNormal == ORIENTATION_Z_POS || fizzlerNormal == ORIENTATION_Z_NEG )
				{
					flRotate = 90.0f;
				}
			}

			m_Texture.rotate = flRotate;
			RotateTextureAxes( flRotate );
			JustifyTextureUsingExtents( TEXTURE_JUSTIFY_FIT, extents );
		}
		break;

	case ALIGN_PEDESTAL:
		RotateTextureAxes( m_Texture.rotate );
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_TOP, extents );
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_LEFT, extents );
		break;

	case ALIGN_LASER_FIELD:
		{
			QVector3D vecForward = ( m_vecPlanePoints[3] - m_vecPlanePoints[0] ).normalized();
			Orientation_t laserFieldAlong = NormalSurface( IntVector3D::FromQVector3D( QVector3D::crossProduct( vecForward, m_vecNormal ) ) );

			float flRotate = 0.0f;
			if ( laserFieldAlong == ORIENTATION_Z_POS || laserFieldAlong == ORIENTATION_Z_NEG )
			{
				flRotate = 90.0f;
			}
			else if ( laserFieldAlong == ORIENTATION_Y_POS || laserFieldAlong == ORIENTATION_Y_NEG )
			{
				Orientation_t laserFieldNormal = NormalSurface( IntVector3D::FromQVector3D( m_vecNormal ) );
				if ( laserFieldNormal == ORIENTATION_Z_POS || laserFieldNormal == ORIENTATION_Z_NEG )
				{
					flRotate = 90.0f;
				}
			}

			m_Texture.rotate = flRotate;
			RotateTextureAxes( flRotate );
			JustifyTextureUsingExtents( TEXTURE_JUSTIFY_FIT, extents );
			m_Texture.VAxis.setW( m_Texture.VAxis.w() + 256.0f );
		}
		break;

	case ALIGN_GOO:
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_TOP, extents );
		JustifyTextureUsingExtents( TEXTURE_JUSTIFY_LEFT, extents );
		m_Texture.scale[0] = 1.0f;
		m_Texture.scale[1] = 1.0f;
		break;

	case ALIGN_DOOR_EDGE:
		{
			QVector3D vecForward = ( m_vecPlanePoints[3] - m_vecPlanePoints[0] ).normalized();
			if ( vecForward.z() != 0.0f || ( vecForward.x() == 0.0f && m_vecNormal.z() != 0.0f ) )
			{
				RotateTextureAxes( 90.0f );
				m_Texture.rotate = 90.0f;
			}
			m_Texture.scale[0] = 0.15f;
			JustifyTextureUsingExtents( TEXTURE_JUSTIFY_LEFT, extents );
		}
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Assign material path and texture alignment mode for this face
//-----------------------------------------------------------------------------
void CExportPlane::SetMaterial( const QString &strMaterial, PlaneTextureAlignment_t alignment )
{
	m_Texture.strMaterial = strMaterial;
	m_eAlignmentType = alignment;
}
