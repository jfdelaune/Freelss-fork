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

#include "Main.h"
#include "LibcameraCamera.h"
#include "Logger.h"
#include "Setup.h"

#include <libcamera/libcamera.h>
#include <libcamera/version.h>
#include <sys/mman.h>
#include <time.h>

#if LIBCAMERA_VERSION_MAJOR > 0 || LIBCAMERA_VERSION_MINOR >= 5
#define FREELSS_LIBCAMERA_EXPOSURE_MODE 1
#endif

using namespace libcamera;

namespace freelss
{

/** The camera manager can only be created once per process, so it is shared */
static std::unique_ptr<CameraManager> s_cameraManager;
static std::mutex s_managerMutex;

static CameraManager * GetCameraManager()
{
	std::lock_guard<std::mutex> lock(s_managerMutex);
	if (!s_cameraManager)
	{
		s_cameraManager.reset(new CameraManager());
		int ret = s_cameraManager->start();
		if (ret != 0)
		{
			s_cameraManager.reset();
			throw Exception("Error starting the libcamera camera manager");
		}
	}

	return s_cameraManager.get();
}

static int64_t BootTimeNs()
{
	struct timespec ts;
	clock_gettime(CLOCK_BOOTTIME, &ts);
	return (int64_t) ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static int EvenRound(double value)
{
	int v = (int)(value + 0.5);
	return v & ~1;
}

static std::string MegapixelName(int width, int height)
{
	std::stringstream sstr;
	sstr.setf(std::ios::fixed);
	sstr.precision(1);
	sstr << (width * (double)height / 1000000.0) << " Megapixel";
	return sstr.str();
}

/** Focal lengths in mm of the official camera modules (from the Raspberry Pi documentation) */
static bool LookupFocalLength(const std::string& model, real& focalLength)
{
	struct Entry { const char * model; real focalLength; };
	static const Entry entries[] = {
		{ "ov5647",      3.60f },  // Camera Module v1
		{ "imx219",      3.04f },  // Camera Module v2
		{ "imx708_wide", 2.75f },  // Camera Module 3 Wide
		{ "imx708",      4.74f },  // Camera Module 3
		{ "imx500",      4.74f },  // AI Camera
		{ NULL, 0 }
	};

	for (int i = 0; entries[i].model != NULL; i++)
	{
		if (model.find(entries[i].model) == 0)
		{
			focalLength = entries[i].focalLength;
			return true;
		}
	}

	return false;
}

void LibcameraCamera::shutdownManager()
{
	std::lock_guard<std::mutex> lock(s_managerMutex);
	if (s_cameraManager)
	{
		s_cameraManager->stop();
		s_cameraManager.reset();
	}
}

bool LibcameraCamera::isCameraPresent()
{
	try
	{
		return !GetCameraManager()->cameras().empty();
	}
	catch (...)
	{
		return false;
	}
}

CameraMode LibcameraCamera::normalizeMode(CameraMode mode)
{
	switch (mode)
	{
	case CM_STILL_5MP:
	case CM_STILL_8MP:
		return CM_STILL_FULL;

	case CM_VIDEO_5MP:
		return CM_VIDEO_FULL;

	case CM_STILL_HD:
		return CM_STILL_HALF;

	case CM_STILL_VGA:
		return CM_VIDEO_VGA;

	default:
		return mode;
	}
}

std::vector<CameraResolution> LibcameraCamera::buildResolutions(int sensorWidth, int sensorHeight)
{
	std::vector<CameraResolution> res;
	double aspect = sensorHeight / (double) sensorWidth;

	int halfW = EvenRound(sensorWidth / 2.0);
	int halfH = EvenRound(sensorHeight / 2.0);
	int w1280 = 1280, h1280 = EvenRound(1280 * aspect);
	int w640 = 640, h640 = EvenRound(640 * aspect);

	res.push_back(CreateResolution(sensorWidth, sensorHeight, 10, CT_STILL, CM_STILL_FULL, MegapixelName(sensorWidth, sensorHeight)));
	res.push_back(CreateResolution(sensorWidth, sensorHeight, 10, CT_VIDEO, CM_VIDEO_FULL, MegapixelName(sensorWidth, sensorHeight)));
	res.push_back(CreateResolution(halfW, halfH, 30, CT_STILL, CM_STILL_HALF, MegapixelName(halfW, halfH)));
	res.push_back(CreateResolution(halfW, halfH, 30, CT_VIDEO, CM_VIDEO_HD, MegapixelName(halfW, halfH)));

	if (sensorWidth > 1280)
	{
		res.push_back(CreateResolution(w1280, h1280, 30, CT_VIDEO, CM_VIDEO_1P2MP, MegapixelName(w1280, h1280)));
	}

	res.push_back(CreateResolution(w640, h640, 30, CT_VIDEO, CM_VIDEO_VGA, MegapixelName(w640, h640)));

	return res;
}

LibcameraCamera::LibcameraCamera() :
	m_stream(NULL),
	m_imageWidth(-1),
	m_imageHeight(-1),
	m_stride(0),
	m_swapRedBlue(false),
	m_userFlipRedBlue(false),
	m_formatIsBgr(true),
	m_started(false),
	m_orientation(0),
	m_pixelArrayWidth(0),
	m_pixelArrayHeight(0),
	m_cellWidthNm(0),
	m_cellHeightNm(0),
	m_capturing(false),
	m_captureAfterNs(0),
	m_framesToSkip(0),
	m_capturedImage(NULL),
	m_haveCrop(false),
	m_cropWidth(0),
	m_cropHeight(0),
	m_pendingShutterUs(0),
	m_exposureDirty(false)
{
	CameraManager * manager = GetCameraManager();
	std::vector<std::shared_ptr<libcamera::Camera> > cameras = manager->cameras();
	if (cameras.empty())
	{
		throw Exception("No camera detected by libcamera");
	}

	m_camera = cameras.front();

	const ControlList& props = m_camera->properties();

	auto model = props.get(properties::Model);
	m_model = model ? *model : std::string("unknown");
	m_name = m_model;
	std::transform(m_name.begin(), m_name.end(), m_name.begin(), ::toupper);

	// PixelArrayActiveAreas exists in every libcamera version (PixelArraySize was renamed in 0.8)
	auto activeAreas = props.get(properties::PixelArrayActiveAreas);
	if (activeAreas && activeAreas->size() > 0)
	{
		m_pixelArrayWidth = (*activeAreas)[0].width;
		m_pixelArrayHeight = (*activeAreas)[0].height;
	}

	auto cellSize = props.get(properties::UnitCellSize);
	if (cellSize)
	{
		m_cellWidthNm = cellSize->width;
		m_cellHeightNm = cellSize->height;
	}

	// The default still capture configuration uses the full sensor resolution
	int fullWidth = m_pixelArrayWidth & ~1;
	int fullHeight = m_pixelArrayHeight & ~1;
	{
		std::unique_ptr<CameraConfiguration> config = m_camera->generateConfiguration({ StreamRole::StillCapture });
		if (config && config->size() == 1 && config->at(0).size.width > 0)
		{
			fullWidth = config->at(0).size.width & ~1;
			fullHeight = config->at(0).size.height & ~1;
		}
	}

	if (fullWidth <= 0 || fullHeight <= 0)
	{
		throw Exception("Unable to read the camera sensor size");
	}

	if (m_pixelArrayWidth <= 0 || m_pixelArrayHeight <= 0)
	{
		m_pixelArrayWidth = fullWidth;
		m_pixelArrayHeight = fullHeight;
	}

	m_supportedResolutions = buildResolutions(fullWidth, fullHeight);

	InfoLog << "Detected camera " << m_model << " (" << m_camera->id() << "), "
			<< fullWidth << "x" << fullHeight << Logger::ENDL;
}

LibcameraCamera::~LibcameraCamera()
{
	cleanup();
}

void LibcameraCamera::cleanup()
{
	if (m_camera)
	{
		if (m_started)
		{
			m_camera->stop();
			m_started = false;
		}

		m_camera->requestCompleted.disconnect(this);
	}

	m_requests.clear();

	for (auto& it : m_mapped)
	{
		munmap(it.second.data, it.second.length);
	}
	m_mapped.clear();

	if (m_allocator && m_stream)
	{
		m_allocator->free(m_stream);
	}
	m_allocator.reset();
	m_config.reset();

	if (m_camera)
	{
		m_camera->release();
		m_camera.reset();
	}

	delete m_capturedImage;
	m_capturedImage = NULL;
}

void LibcameraCamera::setFlipRedBlue(bool flip)
{
	m_userFlipRedBlue = flip;
	m_swapRedBlue = (!m_formatIsBgr) != m_userFlipRedBlue;
}

void LibcameraCamera::setOrientation(int orientation)
{
	m_orientation = orientation;
}

void LibcameraCamera::initialize(CameraMode cameraMode)
{
	if (m_imageWidth != -1)
	{
		throw Exception("Camera is already initialized");
	}

	cameraMode = normalizeMode(cameraMode);

	// Find the requested resolution (fall back to the closest smaller one)
	m_resolution = m_supportedResolutions.back();
	for (size_t iRes = 0; iRes < m_supportedResolutions.size(); iRes++)
	{
		if (m_supportedResolutions[iRes].cameraMode == cameraMode)
		{
			m_resolution = m_supportedResolutions[iRes];
			break;
		}
	}

	if (m_camera->acquire() != 0)
	{
		throw Exception("Unable to acquire the camera. Is another program (rpicam-*, motion...) using it?");
	}

	StreamRole role = m_resolution.cameraType == CT_STILL ? StreamRole::StillCapture : StreamRole::VideoRecording;
	m_config = m_camera->generateConfiguration({ role });
	if (!m_config || m_config->size() != 1)
	{
		throw Exception("Unable to generate the camera configuration");
	}

	StreamConfiguration& streamConfig = m_config->at(0);

	// BGR888 is stored as R, G, B in memory which is what Image expects
	streamConfig.pixelFormat = formats::BGR888;
	streamConfig.size.width = m_resolution.width;
	streamConfig.size.height = m_resolution.height;
	streamConfig.bufferCount = m_resolution.cameraType == CT_STILL ? 2 : 4;

	// Flips are done by the sensor/ISP, at no cost
	switch (m_orientation)
	{
	case 1: m_config->orientation = Orientation::Rotate180; break;
	case 2: m_config->orientation = Orientation::Rotate0Mirror; break;
	case 3: m_config->orientation = Orientation::Rotate180Mirror; break;
	default: m_config->orientation = Orientation::Rotate0; break;
	}
	Orientation requestedOrientation = m_config->orientation;

	CameraConfiguration::Status status = m_config->validate();
	if (status == CameraConfiguration::Invalid)
	{
		throw Exception("Invalid camera configuration");
	}

	if (m_config->orientation != requestedOrientation)
	{
		ErrorLog << "This camera does not support the requested image orientation" << Logger::ENDL;
	}

	if (streamConfig.pixelFormat == formats::BGR888)
	{
		m_formatIsBgr = true;
	}
	else if (streamConfig.pixelFormat == formats::RGB888)
	{
		m_formatIsBgr = false;
	}
	else
	{
		throw Exception("The camera does not support 24 bit RGB output: " + streamConfig.pixelFormat.toString());
	}

	setFlipRedBlue(m_userFlipRedBlue);

	if (m_camera->configure(m_config.get()) != 0)
	{
		throw Exception("Error configuring the camera");
	}

	m_stream = streamConfig.stream();
	m_imageWidth = streamConfig.size.width;
	m_imageHeight = streamConfig.size.height;
	m_stride = streamConfig.stride;
	m_resolution.width = m_imageWidth;
	m_resolution.height = m_imageHeight;

	InfoLog << "Camera configured: " << streamConfig.toString() << " stride=" << m_stride << Logger::ENDL;

	// Allocate and map the buffers
	m_allocator.reset(new FrameBufferAllocator(m_camera));
	if (m_allocator->allocate(m_stream) < 0)
	{
		throw Exception("Error allocating the camera buffers");
	}

	for (const std::unique_ptr<FrameBuffer>& buffer : m_allocator->buffers(m_stream))
	{
		const FrameBuffer::Plane& plane = buffer->planes()[0];
		size_t mapLength = plane.offset + plane.length;
		void * mem = mmap(NULL, mapLength, PROT_READ, MAP_SHARED, plane.fd.get(), 0);
		if (mem == MAP_FAILED)
		{
			throw Exception("Error mapping a camera buffer");
		}

		MappedBuffer mapped;
		mapped.data = (unsigned char *) mem;
		mapped.length = mapLength;
		mapped.offset = plane.offset;
		m_mapped[buffer.get()] = mapped;

		std::unique_ptr<Request> request = m_camera->createRequest();
		if (!request || request->addBuffer(m_stream, buffer.get()) != 0)
		{
			throw Exception("Error creating a camera request");
		}

		m_requests.push_back(std::move(request));
	}

	m_camera->requestCompleted.connect(this, &LibcameraCamera::requestComplete);

	// Start streaming
	ControlList controls(controls::controls);
	int64_t frameUs = 1000000 / MAX(1, m_resolution.frameRate);
	controls.set(controls::FrameDurationLimits, { (int64_t)(frameUs / 2), (int64_t) 250000 });

	if (m_camera->start(&controls) != 0)
	{
		throw Exception("Error starting the camera");
	}
	m_started = true;

	for (std::unique_ptr<Request>& request : m_requests)
	{
		m_camera->queueRequest(request.get());
	}

	// Wait for the first frame to learn the effective field of view (scaler crop)
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		m_cond.wait_for(lock, std::chrono::seconds(5), [this] { return m_haveCrop; });
	}

	real sensorWidth, sensorHeight;
	int cropW = m_haveCrop ? m_cropWidth : m_pixelArrayWidth;
	int cropH = m_haveCrop ? m_cropHeight : m_pixelArrayHeight;

	if (m_cellWidthNm > 0 && m_cellHeightNm > 0)
	{
		sensorWidth = cropW * m_cellWidthNm / 1000000.0f;
		sensorHeight = cropH * m_cellHeightNm / 1000000.0f;
	}
	else
	{
		// Unknown pixel size, assume the camera module v1
		sensorWidth = 3.629f;
		sensorHeight = 2.722f;
	}

	real focalLength = 3.6f;
	if (!LookupFocalLength(m_model, focalLength))
	{
		ErrorLog << "Unknown focal length for sensor " << m_model
				 << ". Set it with \"Override Focal Length\" in the setup page." << Logger::ENDL;
	}

	setSensorProperties(sensorWidth, sensorHeight, focalLength);

	InfoLog << "Sensor area used: " << sensorWidth << "mm x " << sensorHeight << "mm, focal length: "
			<< getFocalLength() << "mm" << Logger::ENDL;
}

void LibcameraCamera::applyExposure(Request * request)
{
	ControlList& controls = request->controls();
	unsigned shutterUs = m_pendingShutterUs;

#ifdef FREELSS_LIBCAMERA_EXPOSURE_MODE
	if (shutterUs == 0)
	{
		controls.set(controls::ExposureTimeMode, controls::ExposureTimeModeAuto);
	}
	else
	{
		controls.set(controls::ExposureTimeMode, controls::ExposureTimeModeManual);
		controls.set(controls::ExposureTime, (int32_t) shutterUs);
	}
#else
	// On older libcamera versions an exposure time of 0 returns to automatic exposure
	controls.set(controls::ExposureTime, (int32_t) shutterUs);
#endif
}

void LibcameraCamera::requestComplete(Request * request)
{
	if (request->status() == Request::RequestCancelled)
	{
		return;
	}

	{
		std::lock_guard<std::mutex> lock(m_mutex);

		auto crop = request->metadata().get(controls::ScalerCrop);
		if (crop && !m_haveCrop)
		{
			m_cropWidth = crop->width;
			m_cropHeight = crop->height;
			m_haveCrop = true;
			m_cond.notify_all();
		}
		else if (!m_haveCrop)
		{
			m_haveCrop = true;
			m_cond.notify_all();
		}

		if (m_capturing)
		{
			bool accept = false;
			auto timestamp = request->metadata().get(controls::SensorTimestamp);

			if (timestamp)
			{
				accept = *timestamp >= m_captureAfterNs;
			}
			else
			{
				accept = (m_framesToSkip-- <= 0);
			}

			if (accept)
			{
				Image * image = new Image(m_imageWidth, m_imageHeight, 3);
				copyFrame(request, image);
				m_capturedImage = image;
				m_capturing = false;
				m_cond.notify_all();
			}
		}

		request->reuse(Request::ReuseBuffers);

		if (m_exposureDirty)
		{
			applyExposure(request);
			m_exposureDirty = false;
		}
	}

	if (m_started)
	{
		m_camera->queueRequest(request);
	}
}

void LibcameraCamera::copyFrame(Request * request, Image * image)
{
	const FrameBuffer * buffer = request->buffers().begin()->second;
	std::map<const FrameBuffer *, MappedBuffer>::iterator it = m_mapped.find(buffer);
	if (it == m_mapped.end())
	{
		ErrorLog << "Unknown camera buffer" << Logger::ENDL;
		return;
	}

	const unsigned char * src = it->second.data + it->second.offset;
	unsigned char * dst = image->getPixels();
	unsigned rowBytes = m_imageWidth * 3;

	for (int y = 0; y < m_imageHeight; y++)
	{
		const unsigned char * srcRow = src + y * m_stride;
		unsigned char * dstRow = dst + y * rowBytes;

		if (!m_swapRedBlue)
		{
			memcpy(dstRow, srcRow, rowBytes);
		}
		else
		{
			for (unsigned x = 0; x < rowBytes; x += 3)
			{
				dstRow[x] = srcRow[x + 2];
				dstRow[x + 1] = srcRow[x + 1];
				dstRow[x + 2] = srcRow[x];
			}
		}
	}
}

Image * LibcameraCamera::acquireImage()
{
	// Wait for the requested delay (laser changes, exposure changes, ...)
	handleAcquisitionDelay();

	std::unique_lock<std::mutex> lock(m_mutex);

	delete m_capturedImage;
	m_capturedImage = NULL;
	m_captureAfterNs = BootTimeNs();
	m_framesToSkip = 2;
	m_capturing = true;

	bool gotImage = m_cond.wait_for(lock, std::chrono::seconds(10), [this] { return m_capturedImage != NULL; });
	m_capturing = false;

	if (!gotImage)
	{
		throw Exception("Timeout waiting for a camera frame");
	}

	Image * image = m_capturedImage;
	m_capturedImage = NULL;
	return image;
}

void LibcameraCamera::releaseImage(Image * image)
{
	delete image;
}

void LibcameraCamera::setShutterSpeed(unsigned shutterSpeedUs)
{
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_pendingShutterUs = shutterSpeedUs;
		m_exposureDirty = true;
	}

	// Give the control a few frames to take effect
	setAcquisitionDelay(0.5);
}

int LibcameraCamera::getImageHeight() const
{
	return m_imageHeight;
}

int LibcameraCamera::getImageWidth() const
{
	return m_imageWidth;
}

int LibcameraCamera::getImageComponents() const
{
	return 3;
}

}
