//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: JPEG preview screenshot capture and encoding utilities
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "puzzlemaker_internal.h"
#include "../common/imageutils.h"
#include "jpeglib/jpeglib.h"

#define OUTPUT_BUF_SIZE	4096

static const unsigned int PREVIEW_WIDTH = 555;
static const unsigned int PREVIEW_HEIGHT = 312;

//-----------------------------------------------------------------------------
// Custom libjpeg destination manager writing into a CUtlBuffer
//-----------------------------------------------------------------------------
struct JPEGDestinationManager_t
{
	struct jpeg_destination_mgr pub;
	CUtlBuffer *pBuffer;
	JOCTET *buffer;
};

METHODDEF( void ) init_destination( j_compress_ptr cinfo )
{
	JPEGDestinationManager_t *dest = (JPEGDestinationManager_t *)cinfo->dest;
	dest->buffer = (JOCTET *)( *cinfo->mem->alloc_small )(
		(j_common_ptr)cinfo, JPOOL_IMAGE, OUTPUT_BUF_SIZE * sizeof( JOCTET ) );
	dest->pub.next_output_byte = dest->buffer;
	dest->pub.free_in_buffer = OUTPUT_BUF_SIZE;
}

METHODDEF( boolean ) empty_output_buffer( j_compress_ptr cinfo )
{
	JPEGDestinationManager_t *dest = (JPEGDestinationManager_t *)cinfo->dest;
	dest->pBuffer->Put( dest->buffer, OUTPUT_BUF_SIZE );
	dest->pub.next_output_byte = dest->buffer;
	dest->pub.free_in_buffer = OUTPUT_BUF_SIZE;
	return TRUE;
}

METHODDEF( void ) term_destination( j_compress_ptr cinfo )
{
	JPEGDestinationManager_t *dest = (JPEGDestinationManager_t *)cinfo->dest;
	size_t datacount = OUTPUT_BUF_SIZE - dest->pub.free_in_buffer;
	if ( datacount > 0 )
	{
		dest->pBuffer->Put( dest->buffer, datacount );
	}
}

void jpeg_UtlBuffer_dest( j_compress_ptr cinfo, CUtlBuffer *pBuffer )
{
	if ( cinfo->dest == NULL )
	{
		cinfo->dest = (struct jpeg_destination_mgr *)( *cinfo->mem->alloc_small )(
			(j_common_ptr)cinfo, JPOOL_PERMANENT, sizeof( JPEGDestinationManager_t ) );
	}

	JPEGDestinationManager_t *dest = (JPEGDestinationManager_t *)cinfo->dest;
	dest->pub.init_destination = init_destination;
	dest->pub.empty_output_buffer = empty_output_buffer;
	dest->pub.term_destination = term_destination;
	dest->pBuffer = pBuffer;
}

//-----------------------------------------------------------------------------
// Custom libjpeg error handler using setjmp/longjmp instead of exit()
//-----------------------------------------------------------------------------
struct ValveJpegErrorHandler_t
{
	struct jpeg_error_mgr m_Base;
	jmp_buf m_ErrorContext;
};

static void ValveJpegErrorHandler( j_common_ptr cinfo )
{
	ValveJpegErrorHandler_t *pError = reinterpret_cast< ValveJpegErrorHandler_t * >( cinfo->err );

	char buffer[JMSG_LENGTH_MAX];
	( *cinfo->err->format_message )( cinfo, buffer );
	Warning( "%s\n", buffer );

	longjmp( pError->m_ErrorContext, 1 );
}

//-----------------------------------------------------------------------------
// Encode an RGBA8888 buffer as a JPEG file on disk (returns true on error)
//-----------------------------------------------------------------------------
static bool ImgUtl_WriteRGBAToJPEG( unsigned char *pSrcBuf, unsigned int nSrcWidth, unsigned int nSrcHeight, const char *lpszFilename )
{
	CUtlBuffer dstBuf;

	unsigned char *pConvBuf = (unsigned char *)malloc( nSrcWidth * nSrcHeight * ImageLoader::SizeInBytes( IMAGE_FORMAT_RGB888 ) );
	if ( !pConvBuf )
	{
		return true;
	}

	ImageLoader::ConvertImageFormat( pSrcBuf, IMAGE_FORMAT_RGBA8888, pConvBuf, IMAGE_FORMAT_RGB888, nSrcWidth, nSrcHeight );

	int row_stride = nSrcWidth * 3;
	struct jpeg_compress_struct cinfo;
	ValveJpegErrorHandler_t jerr;

	cinfo.err = jpeg_std_error( &jerr.m_Base );
	cinfo.err->error_exit = &ValveJpegErrorHandler;
	jpeg_create_compress( &cinfo );
	jpeg_UtlBuffer_dest( &cinfo, &dstBuf );

	if ( setjmp( jerr.m_ErrorContext ) )
	{
		free( pConvBuf );
		return true;
	}

	cinfo.image_width = nSrcWidth;
	cinfo.image_height = nSrcHeight;
	cinfo.input_components = 3;
	cinfo.in_color_space = JCS_RGB;

	jpeg_set_defaults( &cinfo );
	jpeg_set_quality( &cinfo, 100, TRUE );
	jpeg_start_compress( &cinfo, TRUE );

	JSAMPROW row_pointer[1];
	while ( cinfo.next_scanline < cinfo.image_height )
	{
		row_pointer[0] = &pConvBuf[cinfo.next_scanline * row_stride];
		jpeg_write_scanlines( &cinfo, row_pointer, 1 );
	}

	jpeg_finish_compress( &cinfo );
	jpeg_destroy_compress( &cinfo );
	free( pConvBuf );

	FileHandle_t fh = g_pFullFileSystem->Open( lpszFilename, "wb", "LOCAL" );
	if ( fh != FILESYSTEM_INVALID_HANDLE )
	{
		g_pFullFileSystem->Write( dstBuf.Base(), dstBuf.TellPut(), fh );
		g_pFullFileSystem->Tell( fh );
		g_pFullFileSystem->Close( fh );
	}

	return false;
}

//-----------------------------------------------------------------------------
// Crop a sub-rectangle out of an RGBA8888 image
//-----------------------------------------------------------------------------
static void CropRGBA( int x0, int y0, int nSrcWidth, int nSrcHeight, int nDestWidth, int nDestHeight, const unsigned char *pIn, unsigned char *pOut )
{
	int nRowSize = nDestWidth * 4;
	const unsigned char *pSrcRow = pIn + ( y0 * nSrcWidth + x0 ) * 4;
	unsigned char *pDstRow = pOut;

	for ( int y = 0; y < nDestHeight; ++y )
	{
		memcpy( pDstRow, pSrcRow, nRowSize );
		pSrcRow += nSrcWidth * 4;
		pDstRow += nRowSize;
	}
}

//-----------------------------------------------------------------------------
// Scale, center-crop to 555x312, and write preview screenshot JPEG
//-----------------------------------------------------------------------------
static bool ConvertPreviewImage( unsigned char *pSrc, unsigned char *pDst, unsigned int nWidth, unsigned int nHeight, const char *pFilename )
{
	static const float flTargetRatio = (float)PREVIEW_WIDTH / (float)PREVIEW_HEIGHT;

	bool bResult = true;
	float flSourceRatio = (float)nWidth / (float)nHeight;

	unsigned int nScaleWidth = PREVIEW_WIDTH;
	unsigned int nScaleHeight = PREVIEW_HEIGHT;

	if ( flSourceRatio < flTargetRatio )
	{
		nScaleWidth = PREVIEW_WIDTH;
		nScaleHeight = (unsigned int)( (float)PREVIEW_WIDTH / flSourceRatio );
	}
	else if ( flSourceRatio > flTargetRatio )
	{
		nScaleWidth = (unsigned int)( flSourceRatio * (float)PREVIEW_HEIGHT );
		nScaleHeight = PREVIEW_HEIGHT;
	}

	unsigned char *pScaleBuf = (unsigned char *)malloc( nScaleWidth * nScaleHeight * 4 );
	if ( ImgUtl_StretchRGBAImage( pSrc, nWidth, nHeight, pScaleBuf, nScaleWidth, nScaleHeight ) == CE_SUCCESS )
	{
		unsigned int cropX = ( nScaleWidth - PREVIEW_WIDTH ) / 2;
		unsigned int cropY = ( nScaleHeight - PREVIEW_HEIGHT ) / 2;
		CropRGBA( cropX, cropY, nScaleWidth, nScaleHeight, PREVIEW_WIDTH, PREVIEW_HEIGHT, pScaleBuf, pDst );

		if ( ImgUtl_WriteRGBAToJPEG( pDst, PREVIEW_WIDTH, PREVIEW_HEIGHT, pFilename ) )
		{
			Warning( "Failed to write JPEG file %s to disk!\n", pFilename );
			bResult = false;
		}
	}

	free( pScaleBuf );
	return bResult;
}

//-----------------------------------------------------------------------------
// Capture the current backbuffer and save a preview JPEG screenshot
//-----------------------------------------------------------------------------
bool ScreenCapture_JPEG( const QString &strImageName )
{
	int nScreenWidth, nScreenHeight;
	g_pVGuiSurface->GetScreenSize( nScreenWidth, nScreenHeight );

	unsigned char *pSrc = (unsigned char *)malloc( nScreenWidth * nScreenHeight * 4 );
	materials->GetRenderContext()->ReadPixels( 0, 0, nScreenWidth, nScreenHeight, pSrc, IMAGE_FORMAT_RGBA8888 );

	unsigned char *pDst = (unsigned char *)malloc( PREVIEW_WIDTH * PREVIEW_HEIGHT * 4 );
	bool bResult = ConvertPreviewImage( pSrc, pDst, nScreenWidth, nScreenHeight, (const char *)strImageName );

	free( pDst );
	free( pSrc );

	return bResult;
}
