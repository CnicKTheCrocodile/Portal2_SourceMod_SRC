//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VMF brush face export plane and texture axis alignment
//
//==========================================================================//

#ifndef EXPORTPLANE_H
#define EXPORTPLANE_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "editoritemdeclarations.h"

enum PlaneTextureAlignment_t
{
	ALIGN_TOP_LEFT = 0,
	ALIGN_FIT = 1,
	ALIGN_BEVELED_EDGE = 2,
	ALIGN_GLASS = 3,
	ALIGN_GRATING = 4,
	ALIGN_FIZZLER = 5,
	ALIGN_PEDESTAL = 6,
	ALIGN_LASER_FIELD = 7,
	ALIGN_GOO = 8,
	ALIGN_DOOR_EDGE = 9,
};

enum TextureJustification_t
{
	TEXTURE_JUSTIFY_NONE = 0,
	TEXTURE_JUSTIFY_TOP = 1,
	TEXTURE_JUSTIFY_BOTTOM = 2,
	TEXTURE_JUSTIFY_LEFT = 3,
	TEXTURE_JUSTIFY_CENTER = 4,
	TEXTURE_JUSTIFY_RIGHT = 5,
	TEXTURE_JUSTIFY_FIT = 6,
	TEXTURE_JUSTIFY_MAX = 7,
};

struct ExportTexture
{
	QString		strMaterial;
	QVector4D	UAxis;
	QVector4D	VAxis;
	float		rotate;
	float		scale[2];
	float		width;
	float		height;
};

class CExportPlane
{
public:
	CExportPlane( void );

	void Initialize( const QVector3D &p0, const QVector3D &p1, const QVector3D &p2, const QVector3D &p3 );
	void GetFaceExtents( QVector3D *pExtents ) const;
	void RotateTextureAxes( float flDegrees );
	void JustifyTextureUsingExtents( TextureJustification_t justification, QVector3D *pExtents );
	Orientation_t GetOrientation( void ) const;
	void SetMaterial( const QString &strMaterial, PlaneTextureAlignment_t alignment = ALIGN_TOP_LEFT );
	QString Export( void );

	PlaneTextureAlignment_t	m_eAlignmentType;
	QVector3D				m_vecPlanePoints[4];
	ExportTexture			m_Texture;
	QVector3D				m_vecNormal;
	unsigned int			m_uiFaceID;
	int						m_nSmoothingGroup;

private:
	void ComputeNormalFromPoints( void );
	void NormalizeTextureShifts( void );
	void GetTextureExtents( QVector3D *pExtents, QVector2D &vMins, QVector2D &vMaxs ) const;
};

#endif // EXPORTPLANE_H
