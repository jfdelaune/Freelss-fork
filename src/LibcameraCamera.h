/*
 ****************************************************************************
 *  Copyright (c) 2014 Uriah Liggett <freelaserscanner@gmail.com>           *
 *	This file is part of FreeLSS.                                           *
 *                                                                          *
 *  FreeLSS is free software: you can redistribute it and/or modify         *
 *  it under the terms of the GNU General Public License as published by    *
 *  the Free Software Foundation, either version 3 of the License, or       *
 *  (at your option) any later version.                                     *
 *                                                                          *
 *  FreeLSS is distributed in the hope that it will be useful,              *
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of          *
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the           *
 *  GNU General Public License for more details.                            *
 *                                                                          *
 *   You should have received a copy of the GNU General Public License      *
 *   along with FreeLSS.  If not, see <http://www.gnu.org/licenses/>.       *
 ****************************************************************************
*/

#pragma once

#include "Camera.h"

#include <mutex>
#include <condition_variable>

// Forward declarations so that libcamera headers stay out of the precompiled header
namespace libcamera
{
class Camera;
class CameraConfiguration;
class FrameBuffer;
class FrameBufferAllocator;
class Request;
class Stream;
}

namespace freelss
{

/**
 * Camera implementation based on libcamera.
 *
 * libcamera is the only camera stack available on current Raspberry Pi OS
 * releases (the legacy MMAL / raspistill stack was removed). It supports every
 * official camera module: v1 (OV5647), v2 (IMX219), v3 (IMX708), HQ (IMX477),
 * Global Shutter (IMX296), AI Camera (IMX500) and many third-party sensors.
 *
 * The camera streams continuously. acquireImage() returns the first frame whose
 * exposure started after the call so that laser on/off changes are always
 * visible in the returned image.
 */
class LibcameraCamera : public Camera
{
public:
	LibcameraCamera();
	~LibcameraCamera();

	void initialize(CameraMode cameraMode);

	Image * acquireImage();
	void releaseImage(Image * image);

	int getImageHeight() const;
	int getImageWidth() const;
	int getImageComponents() const;

	void setFlipRedBlue(bool flip);

	/** 0 = normal, 1 = rotate 180, 2 = horizontal mirror, 3 = vertical mirror. Call before initialize(). */
	void setOrientation(int orientation);

	/** Returns true if at least one camera is detected */
	static bool isCameraPresent();

	/** Returns the supported resolutions for a sensor of the given size */
	static std::vector<CameraResolution> buildResolutions(int sensorWidth, int sensorHeight);

	/** Maps legacy camera modes to the generic ones */
	static CameraMode normalizeMode(CameraMode mode);

	/** Shut down the libcamera camera manager (call once at exit) */
	static void shutdownManager();

protected:
	void setShutterSpeed(unsigned shutterSpeedUs);

private:
	struct MappedBuffer
	{
		unsigned char * data;
		size_t length;
		size_t offset;
	};

	void requestComplete(libcamera::Request * request);
	void applyExposure(libcamera::Request * request);
	void copyFrame(libcamera::Request * request, Image * image);
	void cleanup();

	std::shared_ptr<libcamera::Camera> m_camera;
	std::unique_ptr<libcamera::CameraConfiguration> m_config;
	std::unique_ptr<libcamera::FrameBufferAllocator> m_allocator;
	std::vector<std::unique_ptr<libcamera::Request> > m_requests;
	std::map<const libcamera::FrameBuffer *, MappedBuffer> m_mapped;
	libcamera::Stream * m_stream;

	int m_imageWidth;
	int m_imageHeight;
	unsigned m_stride;
	bool m_swapRedBlue;
	bool m_userFlipRedBlue;
	bool m_formatIsBgr;
	bool m_started;
	int m_orientation;
	std::string m_model;
	int m_pixelArrayWidth;
	int m_pixelArrayHeight;
	real m_cellWidthNm;
	real m_cellHeightNm;

	// Capture state shared with the libcamera callback thread
	std::mutex m_mutex;
	std::condition_variable m_cond;
	bool m_capturing;
	int64_t m_captureAfterNs;
	int m_framesToSkip;
	Image * m_capturedImage;
	bool m_haveCrop;
	int m_cropWidth;
	int m_cropHeight;
	unsigned m_pendingShutterUs;
	bool m_exposureDirty;
};

}
