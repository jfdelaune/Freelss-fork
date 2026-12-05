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
#include "HttpServer.h"
#include "WebContent.h"
#include "TurnTable.h"
#include "PresetManager.h"
#include "Setup.h"
#include "Laser.h"
#include "Scanner.h"
#include "Camera.h"
#include "Calibrator.h"
#include "Progress.h"
#include "MemWriter.h"
#include "Lighting.h"
#include "WifiConfig.h"
#include "Logger.h"
#include "MountManager.h"
#include "PointCloudRenderer.h"
#include "PlyReader.h"
#include "PlyWriter.h"
#include "A4988TurnTable.h"
#include "RelayLaser.h"
#include "Gpio.h"
#include "Json.h"
#include "WebAssets.h"

#include <openssl/evp.h>
#include <thread>
#include <atomic>
#include <functional>

#define POSTBUFFERSIZE 4096
#define MAX_PIN 27

// libmicrohttpd changed the return type of its callbacks in 0.9.71
#if MHD_VERSION >= 0x00097002
typedef enum MHD_Result MhdResult;
#else
typedef int MhdResult;
#endif

#ifndef MHD_USE_INTERNAL_POLLING_THREAD
#define MHD_USE_INTERNAL_POLLING_THREAD MHD_USE_SELECT_INTERNALLY
#endif

namespace freelss
{

struct RequestInfo
{
	enum HttpMethod { UNKNOWN, GET, POST };

	RequestInfo()
	{
		postProcessor = NULL;
		server = NULL;
		connection = NULL;
		uploadData = NULL;
		url = "";
		uploadDataSize = 0;
		method = UNKNOWN;
	}

	std::string url;
	MHD_PostProcessor * postProcessor;
	HttpServer * server;
	MHD_Connection * connection;
	size_t uploadDataSize;
	const char * uploadData;
	std::map<std::string, std::string> arguments;
	HttpMethod method;
};

/** Computes the password hash (same format as FreeLSS 1.x so existing passwords keep working) */
static std::string HashPassword(const std::string& password)
{
	unsigned char hash[EVP_MAX_MD_SIZE];
	unsigned int hashLength = 0;
	memset(hash, 0, sizeof(hash));

	if (EVP_Digest(password.c_str(), password.size(), hash, &hashLength, EVP_sha1(), NULL) != 1)
	{
		throw Exception("Error hashing password");
	}

	return ToHexString(hash, hashLength);
}

//
// Response helpers
//

static void AddNoCacheHeaders(MHD_Response * response)
{
	MHD_add_response_header (response, "Cache-Control", "no-cache, no-store, must-revalidate");
	MHD_add_response_header (response, "Pragma", "no-cache");
	MHD_add_response_header (response, "Expires", "0");
}

/** Sends a response. If freeData is true, data was allocated with malloc and ownership is transferred. */
static MhdResult SendBuffer(MHD_Connection * connection, unsigned int httpCode, const std::string& contentType,
                            void * data, size_t size, bool freeData, bool noCache = true,
                            const std::string& contentDisposition = "")
{
	MHD_Response * response = MHD_create_response_from_buffer (size, data,
			freeData ? MHD_RESPMEM_MUST_FREE : MHD_RESPMEM_MUST_COPY);

	if (response == NULL)
	{
		if (freeData)
		{
			free(data);
		}
		return MHD_NO;
	}

	MHD_add_response_header (response, "Content-Type", contentType.c_str());
	MHD_add_response_header (response, "X-Content-Type-Options", "nosniff");

	if (noCache)
	{
		AddNoCacheHeaders(response);
	}
	else
	{
		MHD_add_response_header (response, "Cache-Control", "public, max-age=86400");
	}

	if (!contentDisposition.empty())
	{
		MHD_add_response_header (response, "Content-Disposition", contentDisposition.c_str());
	}

	MhdResult ret = MHD_queue_response (connection, httpCode, response);
	MHD_destroy_response (response);
	return ret;
}

static MhdResult SendString(MHD_Connection * connection, unsigned int httpCode, const std::string& contentType, const std::string& body)
{
	return SendBuffer(connection, httpCode, contentType, (void *) body.data(), body.size(), false);
}

static MhdResult SendJson(MHD_Connection * connection, const Json& json, unsigned int httpCode = MHD_HTTP_OK)
{
	return SendString(connection, httpCode, "application/json; charset=utf-8", json.str());
}

/** Sends {"ok": true/false, "message": ...} */
static MhdResult SendResult(MHD_Connection * connection, bool ok, const std::string& message, unsigned int httpCode = MHD_HTTP_OK)
{
	Json json = Json::object();
	json.add("ok", ok);
	json.add("message", message);
	return SendJson(connection, json, httpCode);
}

static MhdResult BuildError(struct MHD_Connection *connection, const std::string& message, unsigned int httpCode = MHD_HTTP_INTERNAL_SERVER_ERROR)
{
	return SendResult(connection, false, message, httpCode);
}

//
// Request parsing
//

static MhdResult StorePostToMap (void *cls, enum MHD_ValueKind kind,
	      const char *key, const char *filename, const char *content_type,
          const char *transfer_encoding, const char *data,
	      uint64_t off, size_t size)
{
	if (cls != NULL && key != NULL && data != NULL)
	{
		RequestInfo * reqInfo = (RequestInfo *) cls;
		std::string& value = reqInfo->arguments[key];

		// Values can arrive in several chunks
		if (off == 0)
		{
			value.clear();
		}

		if (value.size() + size < 64 * 1024)
		{
			value.append(data, size);
		}
	}

	return MHD_YES;
}

static MhdResult StoreToMap (void *cls, enum MHD_ValueKind kind,
                         const char *key, const char *value)
{
	if (cls != NULL)
	{
		RequestInfo * reqInfo = (RequestInfo *) cls;
		if (key != NULL)
		{
			reqInfo->arguments[key] = value != NULL ? value : "";
		}
	}

	return MHD_YES;
}

static void RequestCompleted (void *cls, struct MHD_Connection *connection,
                                void **con_cls, enum MHD_RequestTerminationCode toe)
{
	RequestInfo * reqInfo = (RequestInfo *)* con_cls;

	if (reqInfo == NULL)
	{
		return;
	}

	if (reqInfo->postProcessor != NULL)
	{
		MHD_destroy_post_processor (reqInfo->postProcessor);
	}

	delete reqInfo;
	*con_cls = NULL;
}

static void RemoveActivePreset()
{
	PresetManager * profMgr = PresetManager::get();
	profMgr->removeActivePreset();

	SaveProperties();
}

static void ActivatePreset(int presetId)
{
	PresetManager * profMgr = PresetManager::get();
	profMgr->setActivePreset(presetId);
	SaveProperties();
}

static void SavePreset(RequestInfo * reqInfo)
{
	PresetManager * profMgr = PresetManager::get();
	Preset * preset = &profMgr->getActivePreset();
	Setup * setup = Setup::get();

	// Get the original units in case we need to convert
	UnitOfLength srcUnits = setup->unitOfLength;

	// If the name does not exist, create a new preset
	std::string presetName = TrimString(reqInfo->arguments[WebContent::PROFILE_NAME]);
	if (!presetName.empty())
	{
		HtmlEncode(presetName);

		// The name is different so the user actually created a new preset
		if (presetName != preset->name)
		{
			int profId = profMgr->addPreset(Preset());
			profMgr->setActivePreset(profId);
			preset = &profMgr->getActivePreset();
		}

		preset->name = presetName;
	}

	std::string laserSelection = reqInfo->arguments[WebContent::LASER_SELECTION];
	if (!laserSelection.empty())
	{
		preset->laserSide = (Laser::LaserSide) ToInt(laserSelection.c_str());
	}

	std::string cameraType = reqInfo->arguments[WebContent::CAMERA_MODE];
	if (!cameraType.empty())
	{
		preset->cameraMode = (CameraMode) ToInt(cameraType);
	}

	std::string cameraExposureTime = reqInfo->arguments[WebContent::CAMERA_EXPOSURE_TIME];
	if (!cameraExposureTime.empty())
	{
		preset->cameraExposureTime = (CameraExposureTime) ToInt(cameraExposureTime);
	}

	std::string noiseRemovalSetting = reqInfo->arguments[WebContent::NOISE_REMOVAL_SETTING];
	if (!noiseRemovalSetting.empty())
	{
		preset->noiseRemovalSetting = (NoiseRemover::Setting) ToInt(noiseRemovalSetting);
	}

	std::string imageThresholdMode = reqInfo->arguments[WebContent::IMAGE_THRESHOLD_MODE];
	if (!imageThresholdMode.empty())
	{
		preset->imageThresholdMode = (ImageProcessor::ThresholdMode) ToInt(imageThresholdMode);
	}

	std::string laserThreshold = reqInfo->arguments[WebContent::LASER_MAGNITUDE_THRESHOLD];
	if (!laserThreshold.empty())
	{
		preset->laserThreshold = ToReal(laserThreshold.c_str());
	}

	std::string stabilityDelay = reqInfo->arguments[WebContent::STABILITY_DELAY];
	if (!stabilityDelay.empty())
	{
		preset->stabilityDelay = ToInt(stabilityDelay.c_str());
	}

	std::string maxLaserWidth = reqInfo->arguments[WebContent::MAX_LASER_WIDTH];
	if (!maxLaserWidth.empty())
	{
		preset->maxLaserWidth = ToInt(maxLaserWidth.c_str());
	}

	std::string minLaserWidth = reqInfo->arguments[WebContent::MIN_LASER_WIDTH];
	if (!minLaserWidth.empty())
	{
		preset->minLaserWidth = ToInt(minLaserWidth.c_str());
	}

	std::string framesPerRevolution = reqInfo->arguments[WebContent::FRAMES_PER_REVOLUTION];
	if (!framesPerRevolution.empty())
	{
		preset->framesPerRevolution = ToInt(framesPerRevolution.c_str());
	}

	preset->generatePly = !reqInfo->arguments[WebContent::GENERATE_PLY].empty();

	std::string plyDataFormat = reqInfo->arguments[WebContent::PLY_DATA_FORMAT];
	if (! plyDataFormat.empty())
	{
		preset->plyDataFormat = (PlyDataFormat) ToInt(plyDataFormat);
	}

	preset->generateStl = !reqInfo->arguments[WebContent::GENERATE_STL].empty();
	preset->generateXyz = !reqInfo->arguments[WebContent::GENERATE_XYZ].empty();
	preset->enableBurstModeForStillImages = !reqInfo->arguments[WebContent::ENABLE_BURST_MODE].empty();
	preset->createBaseForObject = !reqInfo->arguments[WebContent::CREATE_BASE_FOR_OBJECT].empty();

	if (reqInfo->arguments[WebContent::SEPARATE_LASERS_BY_COLOR].empty())
	{
		preset->laserMergeAction = Preset::LMA_PREFER_RIGHT_LASER;
	}
	else
	{
		preset->laserMergeAction = Preset::LMA_SEPARATE_BY_COLOR;
		preset->generatePly = true;
	}

	std::string groundPlaneHeight = reqInfo->arguments[WebContent::GROUND_PLANE_HEIGHT];
	if (!groundPlaneHeight.empty())
	{
		preset->groundPlaneHeight = ConvertUnitOfLength(ToReal(groundPlaneHeight), srcUnits, UL_MILLIMETERS);
	}

	/** Save the properties */
	SaveProperties();
}

static std::string MountNetworkPath(RequestInfo * reqInfo)
{
	std::string msg;

	try
	{
		std::string path = MountManager::get()->mount(reqInfo->arguments[WebContent::MOUNT_SERVERPATH],
													  reqInfo->arguments[WebContent::MOUNT_USERNAME],
													  reqInfo->arguments[WebContent::MOUNT_PASSWORD],
													  reqInfo->arguments[WebContent::MOUNT_WORKGROUP]);

		msg = "Mounted network share to " + path;
	}
	catch (...)
	{
		msg = "Error mounting network share.";
	}

	return msg;
}

static std::string UnmountPath(RequestInfo * reqInfo)
{
	std::string msg;

	std::string indexStr = TrimString(reqInfo->arguments[WebContent::MOUNT_INDEX]);
	if (indexStr.empty())
	{
		return "Missing Mount Index";
	}

	int index = ToInt(indexStr);

	std::vector<std::string> paths = MountManager::get()->getValidMounts();
	if (index >= (int)paths.size())
	{
		return "Invalid Mount Index";
	}

	try
	{
		std::string path = paths[index];

		if (umount2(path.c_str(), MNT_DETACH) == 0)
		{
			msg = "Unmounted " + path;
		}
		else
		{
			msg = "Error unmounting " + path;
		}
	}
	catch (...)
	{
		msg = "Error unmounting path.";
	}

	return msg;
}

static std::string SaveAuthenticationSettings(RequestInfo * reqInfo)
{
	Setup * setup = Setup::get();

	std::string message;

	std::string password1 = reqInfo->arguments[WebContent::AUTH_PASSWORD1];
	std::string password2 = reqInfo->arguments[WebContent::AUTH_PASSWORD2];
	std::string enablePassword = reqInfo->arguments[WebContent::ENABLE_AUTHENTICATION];

	if (!enablePassword.empty())
	{
		if (password1 == password2)
		{
			if (!password1.empty())
			{
				// Generate hash for the password
				setup->passwordHash = HashPassword(password1);
				setup->enableAuthentication = true;
				message = "Enabled password requirement";
				SaveProperties();
			}
			else
			{
				message = "Password must be given";
			}
		}
		else
		{
			message = "Passwords do not match";
		}
	}
	else
	{
		if (password1.empty() && password2.empty())
		{
			message = "Disabled password requirement";
			setup->enableAuthentication = false;
			SaveProperties();
		}
		else
		{
			message = "\"Require Password\" must be enable before setting a password";
		}
	}

	return message;
}

static void RestoreSetupDefaults(RequestInfo * /*reqInfo*/)
{
	Setup::get()->reinit();
	SaveProperties();
}

static bool IsDuplicatePins(Setup * setup)
{
	const size_t NUM_PINS_USED = 6;
	std::set<int> pins;

	pins.insert(setup->leftLaserPin);
	pins.insert(setup->lightingPin);
	pins.insert(setup->motorDirPin);
	pins.insert(setup->motorEnablePin);
	pins.insert(setup->motorStepPin);
	pins.insert(setup->rightLaserPin);

	return pins.size() != NUM_PINS_USED;
}

static void SaveSetup(RequestInfo * reqInfo)
{
	Setup * setup = Setup::get();

	// Get the original units in case we need to convert
	UnitOfLength srcUnits = setup->unitOfLength;

	std::string unitOfLength = reqInfo->arguments[WebContent::UNIT_OF_LENGTH];
	if (!unitOfLength.empty())
	{
		setup->unitOfLength = (UnitOfLength) ToInt(unitOfLength);
	}

	std::string cameraY = reqInfo->arguments[WebContent::CAMERA_Y];
	if (!cameraY.empty())
	{
		setup->cameraLocation.y = ConvertUnitOfLength(ToReal(cameraY), srcUnits, UL_MILLIMETERS);
		setup->rightLaserLocation.y = ConvertUnitOfLength(ToReal(cameraY), srcUnits, UL_MILLIMETERS);
		setup->leftLaserLocation.y = ConvertUnitOfLength(ToReal(cameraY), srcUnits, UL_MILLIMETERS);
	}

	std::string cameraZ = reqInfo->arguments[WebContent::CAMERA_Z];
	if (!cameraZ.empty())
	{
		setup->cameraLocation.z = ConvertUnitOfLength(ToReal(cameraZ), srcUnits, UL_MILLIMETERS);
		setup->rightLaserLocation.z = ConvertUnitOfLength(ToReal(cameraZ), srcUnits, UL_MILLIMETERS);
		setup->leftLaserLocation.z = ConvertUnitOfLength(ToReal(cameraZ), srcUnits, UL_MILLIMETERS);
	}

	std::string rightLaserX = reqInfo->arguments[WebContent::RIGHT_LASER_X];
	if (!rightLaserX.empty())
	{
		setup->rightLaserLocation.x = ConvertUnitOfLength(ToReal(rightLaserX), srcUnits, UL_MILLIMETERS);
	}

	std::string leftLaserX = reqInfo->arguments[WebContent::LEFT_LASER_X];
	if (!leftLaserX.empty())
	{
		setup->leftLaserLocation.x = ConvertUnitOfLength(ToReal(leftLaserX), srcUnits, UL_MILLIMETERS);
	}

	std::string maxObjectSize = reqInfo->arguments[WebContent::MAX_OBJECT_SIZE];
	if (!maxObjectSize.empty())
	{
		setup->maxObjectSize = ConvertUnitOfLength(ToReal(maxObjectSize), srcUnits, UL_MILLIMETERS);
	}

	std::string rightLaserPin = reqInfo->arguments[WebContent::RIGHT_LASER_PIN];
	if (!rightLaserPin.empty())
	{
		int pin = ToInt(rightLaserPin);
		if (pin < 0 || pin > MAX_PIN)
		{
			throw Exception("Invalid Laser Pin Setting");
		}

		setup->rightLaserPin = pin;
	}

	std::string leftLaserPin = reqInfo->arguments[WebContent::LEFT_LASER_PIN];
	if (!leftLaserPin.empty())
	{
		int pin = ToInt(leftLaserPin);
		if (pin < 0 || pin > MAX_PIN)
		{
			throw Exception("Invalid Laser Pin Setting");
		}

		setup->leftLaserPin = pin;
	}

	std::string laserOnValue = reqInfo->arguments[WebContent::LASER_ON_VALUE];
	if (!laserOnValue.empty())
	{
		setup->laserOnValue = ToInt(laserOnValue);
	}

	std::string stepsPerRev = reqInfo->arguments[WebContent::STEPS_PER_REVOLUTION];
	if (!stepsPerRev.empty())
	{
		setup->stepsPerRevolution = ToInt(stepsPerRev);
	}

	std::string enablePin = reqInfo->arguments[WebContent::ENABLE_PIN];
	if (!enablePin.empty())
	{
		int pin = ToInt(enablePin);
		if (pin < 0 || pin > MAX_PIN)
		{
			throw Exception("Invalid Enable Pin Setting");
		}

		setup->motorEnablePin = pin;
	}

	std::string stepPin = reqInfo->arguments[WebContent::STEP_PIN];
	if (!stepPin.empty())
	{
		int pin = ToInt(stepPin);
		if (pin < 0 || pin > MAX_PIN)
		{
			throw Exception("Invalid Step Pin Setting");
		}

		setup->motorStepPin = pin;
	}

	std::string stepDelay = reqInfo->arguments[WebContent::STEP_DELAY];
	if (!stepDelay.empty())
	{
		setup->motorStepDelay = ToInt(stepDelay);
	}

	std::string dirPin = reqInfo->arguments[WebContent::DIRECTION_PIN];
	if (!dirPin.empty())
	{
		int pin = ToInt(dirPin);
		if (pin < 0 || pin > MAX_PIN)
		{
			throw Exception("Invalid Direction Pin Setting");
		}

		setup->motorDirPin = pin;
	}

	std::string dirPinValue = reqInfo->arguments[WebContent::DIRECTION_VALUE];
	if (!dirPinValue.empty())
	{
		setup->motorDirPinValue = ToInt(dirPinValue);
	}

	std::string responseDelay = reqInfo->arguments[WebContent::RESPONSE_DELAY];
	if (!responseDelay.empty())
	{
		setup->motorResponseDelay = ToInt(responseDelay);
	}

	std::string serialNumber = reqInfo->arguments[WebContent::SERIAL_NUMBER];
	setup->serialNumber = serialNumber;

	setup->enableLighting = !reqInfo->arguments[WebContent::ENABLE_LIGHTING].empty();

	std::string lightingPin = reqInfo->arguments[WebContent::LIGHTING_PIN];
	if (!lightingPin.empty())
	{
		int pin = ToInt(lightingPin);
		if (pin < 0 || pin > MAX_PIN)
		{
			throw Exception("Invalid Lighting Pin Setting");
		}

		setup->lightingPin = pin;
	}

	if (IsDuplicatePins(setup))
	{
		throw Exception("The same pin is referenced more than once.");
	}

	// Enable Point Cloud Renderer
	setup->enablePointCloudRenderer = !reqInfo->arguments[WebContent::ENABLE_POINT_CLOUD_RENDERER].empty();

	// Override focal length
	setup->overrideFocalLength = !reqInfo->arguments[WebContent::OVERRIDE_FOCAL_LENGTH].empty();

	// Overriden focal length value
	setup->overriddenFocalLength = reqInfo->arguments[WebContent::OVERRIDDEN_FOCAL_LENGTH];

	// Experimental
	setup->enableExperimental = !reqInfo->arguments[WebContent::ENABLE_EXPERIMENTAL].empty();

	// Flip Red/Blue
	setup->mmalFlipRedBlue = !reqInfo->arguments[WebContent::FLIP_RED_BLUE].empty();

	if (!reqInfo->arguments[WebContent::CAMERA_ORIENTATION].empty())
	{
		int orientation = ToInt(reqInfo->arguments[WebContent::CAMERA_ORIENTATION]);
		if (orientation < 0 || orientation > 3)
		{
			throw Exception("Invalid camera orientation");
		}
		setup->cameraOrientation = orientation;
	}

	//
	// Save the properties
	//

	SaveProperties();
}

static std::string ToggleLaser(RequestInfo * reqInfo, Laser::LaserSide laserSide)
{
	Laser * laser = Laser::getInstance();

	std::string message;

	if (laser->isOn(laserSide))
	{
		laser->turnOff(laserSide);
		message = "Turned off " + Laser::toString(laserSide);
	}
	else
	{
		laser->turnOn(laserSide);
		message = "Turned on "  + Laser::toString(laserSide);
	}

	InfoLog << message << Logger::ENDL;

	return message;
}

static bool LineIntersect(PixelLocation * out, const PixelLocation& p1, const PixelLocation& p2, const PixelLocation& p3, const PixelLocation& p4)
{
	real d = (p1.x - p2.x) * (p3.y - p4.y) - (p1.y - p2.y) * (p3.x - p4.x);

	if (ABS(d) < 0.0001)
	{
		return false;
	}

	out->x = ((p3.x - p4.x) * (p1.x * p2.y - p1.y * p2.x) - (p1.x - p2.x) * (p3.x * p4.y - p3.y * p4.x)) / d;
	out->y = ((p3.y - p4.y) * (p1.x * p2.y - p1.y * p2.x) - (p1.y - p2.y) * (p3.x * p4.y - p3.y * p4.x)) / d;

	return true;
}

static MhdResult RetrieveFile(RequestInfo * reqInfo, const std::string& url)
{
	std::string filename;

	if (url.find("/dl/") == 0)
	{
		filename = url.substr(4);
	}
	else
	{
		filename = url.substr(5);
	}

	size_t dotPos = filename.find(".");
	std::string id = "";
	std::string ext = "";

	MhdResult ret = MHD_YES;
	if (dotPos != std::string::npos)
	{
		id = filename.substr(0, dotPos);
		ext = filename.substr(dotPos + 1);
	}

	if (ext == "ply" || ext == "jpg" || ext == "stl" || ext == "db" || ext == "png" || ext == "csv" || ext == "xyz" || ext == "log")
	{
		std::string mimeType;

		// Get the mime type
		if (ext == "jpg")
		{
			mimeType = "image/jpeg";
		}
		else if (ext == "png")
		{
			mimeType = "image/png";
		}
		else if (ext == "csv")
		{
			mimeType = "text/csv";
		}
		else
		{
			mimeType = "application/octet-stream";
		}

		// Construct the filename
		std::string directory = (reqInfo->url.find("/dl/") == 0) ? GetScanOutputDir() : GetDebugOutputDir();
		std::stringstream filename;

		filename << directory << "/" << atol(id.c_str()) << "." << ext;

		std::string contentDisposition = "attachment; filename=\"" + id + "." + ext + "\"";

		// Read the file
		FILE * fp = fopen(filename.str().c_str(), "rb");
		if (fp != NULL)
		{
			unsigned long fileSize = 0;

			fseek(fp, 0, SEEK_END);
			fileSize = ftell(fp);
			fseek(fp, 0, SEEK_SET);

			byte * fileData = (byte *) malloc(fileSize);
			if (fileData != NULL)
			{
				if (fread((void *)fileData, 1, fileSize, fp) == 0)
				{
					ErrorLog << "Error reading from file: " << filename.str() << Logger::ENDL;
				}

				fclose(fp);

				MHD_Response *response = MHD_create_response_from_buffer (fileSize, (void *) fileData, MHD_RESPMEM_MUST_FREE);
				MHD_add_response_header (response, "Content-Type", mimeType.c_str());
				MHD_add_response_header (response, "Content-Disposition", contentDisposition.c_str());
				MHD_add_response_header (response, "Cache-Control", "no-cache, no-store, must-revalidate");
				MHD_add_response_header (response, "Pragma", "no-cache");
				MHD_add_response_header (response, "Expires", "0");
				MHD_add_response_header (response, "Pragma-directive", "no-cache");
				MHD_add_response_header (response, "Cache-directive", "no-cache");
				ret = MHD_queue_response (reqInfo->connection, MHD_HTTP_OK, response);
				MHD_destroy_response (response);
			}
			else
			{
				fclose(fp);
				std::string message = "Out of memory";
				ret = BuildError(reqInfo->connection, message, MHD_HTTP_INTERNAL_SERVER_ERROR);
			}
		}
		else
		{
			std::string message = "Error opening file to read for download: " + filename.str();
			ret = BuildError(reqInfo->connection, message, MHD_HTTP_BAD_REQUEST);
		}
	}
	else
	{
		std::string message = "Invalid File Extension Requested";
		ret = BuildError(reqInfo->connection, message, MHD_HTTP_BAD_REQUEST);
	}

	return ret;
}

static MhdResult LivePly(RequestInfo * reqInfo)
{
	HttpServer * server = reqInfo->server;
	Scanner * scanner = server->getScanner();
	MhdResult ret = MHD_YES;
	size_t fileSize = 0;
	byte * fileData = NULL;

	Scanner::LiveData liveData = scanner->getLiveDataLock();
	try
	{
		size_t numPoints = liveData.leftLaserResults->size() + liveData.rightLaserResults->size();

		PlyWriter plyWriter;
		plyWriter.setTotalNumPoints((int)numPoints);
		plyWriter.setDataFormat(PLY_BINARY);

		MemWriter memWriter;
		plyWriter.begin(&memWriter);

		for (size_t iRec = 0; iRec < liveData.leftLaserResults->size(); iRec++)
		{
			plyWriter.writePoints(&liveData.leftLaserResults->at(iRec).point, 1);
		}

		for (size_t iRec = 0; iRec < liveData.rightLaserResults->size(); iRec++)
		{
			plyWriter.writePoints(&liveData.rightLaserResults->at(iRec).point, 1);
		}

		plyWriter.end();

		fileSize = memWriter.getData().size();
		fileData = (byte *) malloc(fileSize);
		if (fileData != NULL)
		{
			memcpy(fileData, &memWriter.getData().front(), fileSize);
		}
	}
	catch (...)
	{
		scanner->releaseLiveDataLock();
		throw;
	}

	scanner->releaseLiveDataLock();

	if (fileData != NULL)
	{
		MHD_Response *response = MHD_create_response_from_buffer (fileSize, (void *) fileData, MHD_RESPMEM_MUST_FREE);
		MHD_add_response_header (response, "Content-Type", "application/octet-stream");
		MHD_add_response_header (response, "Content-Disposition", "attachment; filename=\"live.ply\"");
		MHD_add_response_header (response, "Cache-Control", "no-cache, no-store, must-revalidate");
		MHD_add_response_header (response, "Pragma", "no-cache");
		MHD_add_response_header (response, "Expires", "0");
		MHD_add_response_header (response, "Pragma-directive", "no-cache");
		MHD_add_response_header (response, "Cache-directive", "no-cache");
		ret = MHD_queue_response (reqInfo->connection, MHD_HTTP_OK, response);
		MHD_destroy_response (response);
	}
	else
	{
		std::string message = "Out of memory";
		ret = BuildError(reqInfo->connection, message, MHD_HTTP_INTERNAL_SERVER_ERROR);
	}

	return ret;
}

static MhdResult GetRenderImage(RequestInfo * reqInfo)
{
	int defaultWidth = 640;
	int minWidth = 320;
	int maxWidth = 1600;
	int defaultPixelRadius = 1;
	int maxPixelRadius = 10;

	// ID
	int id = -1;
	std::string idStr = reqInfo->arguments[WebContent::ID];
	if (!idStr.empty())
	{
		 id = ToInt(idStr);
	}

	// Width
	std::string widthStr = reqInfo->arguments[WebContent::WIDTH];
	int width = widthStr.empty() ? defaultWidth : ToInt(widthStr);
	width = MAX(minWidth, MIN(width, maxWidth));

	// Height
	int height = (width / 4) * 3;

	// Pixel Radius
	std::string pixelRadiusStr = reqInfo->arguments[WebContent::PIXEL_RADIUS];
	int pixelRadius = pixelRadiusStr.empty() ? defaultPixelRadius : ToInt(pixelRadiusStr);
	pixelRadius = MAX(0, MIN(maxPixelRadius, pixelRadius));

	// Rotation
	std::string rotationStr = reqInfo->arguments[WebContent::ROTATION];
	real rotation = rotationStr.empty() ? 0 : ToReal(rotationStr);
	rotation = MAX(0, MIN(360.0f, rotation));
	rotation = DEGREES_TO_RADIANS(rotation);

	// Render the image from the camera
	unsigned char * imageData = NULL;
	unsigned imageSize = 0;
	HttpServer * server = reqInfo->server;

	Scanner * scanner = server->getScanner();
	Scanner::LiveData liveData = scanner->getLiveDataLock();
	try
	{
		PointCloudRenderer renderer(width, height, pixelRadius, rotation);

		if (id == -1)
		{
			renderer.addPoints(* liveData.leftLaserResults);
			renderer.addPoints(* liveData.rightLaserResults);
		}
		else
		{
			// Construct the filename
			std::stringstream filename;
			filename << GetScanOutputDir() << "/" << id << ".ply";

			freelss::PlyReader reader;
			std::vector<freelss::ColoredPoint> points;
			reader.read(filename.str(), points);
			renderer.addPoints(points);
		}

		Image * image = renderer.getImage();

		imageSize = image->getPixelBufferSize();
		imageData = reinterpret_cast<unsigned char *>(malloc(imageSize));

		// Convert the image to a JPEG
		Image::convertToJpeg(* image, imageData, &imageSize);
	}
	catch (...)
	{
		scanner->releaseLiveDataLock();
		free(imageData);
		throw;
	}

	scanner->releaseLiveDataLock();

	MHD_Response *response = MHD_create_response_from_buffer (imageSize, (void *) imageData, MHD_RESPMEM_MUST_FREE);
	MHD_add_response_header (response, "Content-Type", "image/jpeg");
	MHD_add_response_header (response, "Cache-Control", "no-cache, no-store, must-revalidate");
	MHD_add_response_header (response, "Pragma", "no-cache");
	MHD_add_response_header (response, "Expires", "0");
	MHD_add_response_header (response, "Pragma-directive", "no-cache");
	MHD_add_response_header (response, "Cache-directive", "no-cache");

	MhdResult ret = MHD_queue_response (reqInfo->connection, MHD_HTTP_OK, response);
	MHD_destroy_response (response);

	return ret;
}

/** Reduces the image size by an integer factor (box filter). Used for the live preview. */
static Image * DownscaleImage(Image& src, unsigned maxWidth)
{
	unsigned factor = (src.getWidth() + maxWidth - 1) / maxWidth;
	if (factor <= 1)
	{
		return NULL;
	}

	unsigned comps = src.getNumComponents();
	unsigned dstW = src.getWidth() / factor;
	unsigned dstH = src.getHeight() / factor;
	Image * dst = new Image(dstW, dstH, comps);

	const unsigned char * in = src.getPixels();
	unsigned char * out = dst->getPixels();
	unsigned srcStride = src.getWidth() * comps;
	unsigned area = factor * factor;

	for (unsigned y = 0; y < dstH; y++)
	{
		for (unsigned x = 0; x < dstW; x++)
		{
			for (unsigned c = 0; c < comps; c++)
			{
				unsigned sum = 0;
				for (unsigned dy = 0; dy < factor; dy++)
				{
					const unsigned char * row = in + (y * factor + dy) * srcStride + (x * factor) * comps + c;
					for (unsigned dx = 0; dx < factor; dx++)
					{
						sum += row[dx * comps];
					}
				}
				out[(y * dstW + x) * comps + c] = (unsigned char)(sum / area);
			}
		}
	}

	return dst;
}

static MhdResult GetCameraImage(RequestInfo * reqInfo, bool addLines)
{
	// Get the image from the camera

	unsigned char * imageData = NULL;
	unsigned imageSize = 0;
	Camera * camera = Camera::getInstance();
	Image * image = NULL;

	try
	{
		image = camera->acquireImage();
		if (image == NULL)
		{
			throw Exception("NULL image in Camera::acquireJpeg");
		}

		// The live preview does not need the full resolution (8-12 MP images are slow to encode and transfer)
		bool fullSize = reqInfo->arguments["full"] == "1";
		Image * preview = fullSize ? NULL : DownscaleImage(* image, 1640);
		Image * output = preview != NULL ? preview : image;

		imageSize = output->getPixelBufferSize();
		imageData = reinterpret_cast<unsigned char *>(malloc(imageSize));

		// Add the calibration lines
		if (addLines)
		{
			Calibrator::addCalibrationLines(output);
		}

		// Convert the image to a JPEG
		Image::convertToJpeg(* output, imageData, &imageSize);

		delete preview;
		camera->releaseImage(image);
	}
	catch (...)
	{
		free(imageData);
		camera->releaseImage(image);
		throw;
	}

	MHD_Response *response = MHD_create_response_from_buffer (imageSize, (void *) imageData, MHD_RESPMEM_MUST_FREE);
	MHD_add_response_header (response, "Content-Type", "image/jpeg");
	MHD_add_response_header (response, "Cache-Control", "no-cache, no-store, must-revalidate");
	MHD_add_response_header (response, "Pragma", "no-cache");
	MHD_add_response_header (response, "Expires", "0");
	MHD_add_response_header (response, "Pragma-directive", "no-cache");
	MHD_add_response_header (response, "Cache-directive", "no-cache");

	MhdResult ret = MHD_queue_response (reqInfo->connection, MHD_HTTP_OK, response);
	MHD_destroy_response (response);

	return ret;
}

static std::string AutoCalibrate(RequestInfo * reqInfo)
{
	Laser * laser = Laser::getInstance();
	Camera * camera = Camera::getInstance();
	Setup * setup = Setup::get();
	real leftLaserX, rightLaserX;
	std::string message = "";

	PixelLocation leftTop, leftBottom;
	PixelLocation rightTop, rightBottom;

	//
	// Detect the camera's Z value
	//
	real junk;
	if (!Calibrator::detectLaserX(&junk, leftTop, leftBottom, laser, Laser::LEFT_LASER))
	{
		message += "Error detecting LEFT laser line!!! ";
		return message;
	}


	if (!Calibrator::detectLaserX(&junk, rightTop, rightBottom, laser, Laser::RIGHT_LASER))
	{
		message += "Error detecting RIGHT laser location!!! ";
		return message;
	}

	// Find the center of the turn table by computing where the laser crosses the center line
	PixelLocation leftTableCenter, rightTableCenter;
	PixelLocation centerTop;
	centerTop.x = camera->getImageWidth() / 2;
	centerTop.y = 0;

	PixelLocation centerBottom;
	centerBottom.x = centerTop.x;
	centerBottom.y = camera->getImageHeight();

	if (LineIntersect(&leftTableCenter, leftTop, leftBottom, centerTop, centerBottom) &&
		LineIntersect(&rightTableCenter, rightTop, rightBottom, centerTop, centerBottom))
	{
		real tableCenter = (leftTableCenter.y + rightTableCenter.y) / 2.0f;
		real cameraZ = Calibrator::computeCameraZ(tableCenter);


		InfoLog << "Detected center of turn table at row " << tableCenter << " from left row "
				  << leftTableCenter.y << " and right row " << rightTableCenter.y
				  << ". Computed camera Z as " << cameraZ / 25.4 << " in. " << Logger::ENDL;

		message += "Detected camera distance to table center. ";
		setup->cameraLocation.z = cameraZ;
		setup->leftLaserLocation.z = cameraZ;
		setup->rightLaserLocation.z = cameraZ;
	}
	else
	{
		message += "Error detecting the center of the turn table!!! ";
	}

	if (Calibrator::detectLaserX(&leftLaserX, leftTop, leftBottom, laser, Laser::LEFT_LASER))
	{
		setup->leftLaserLocation.x = leftLaserX;
		message += "Detected LEFT laser location. ";
	}
	else
	{
		message += "Error detecting LEFT laser location!!! ";
	}


	if (Calibrator::detectLaserX(&rightLaserX, rightTop, rightBottom, laser, Laser::RIGHT_LASER))
	{
		setup->rightLaserLocation.x = rightLaserX;
		message += "Detected RIGHT laser location. ";
	}
	else
	{
		message += "Error detecting RIGHT laser location!!! ";
	}

	// Write the properties to disk
	SaveProperties();

	return message;
}

static std::string AutocorrectLaserMisalignment(RequestInfo * reqInfo)
{
	std::string message;
	Setup * setup = Setup::get();
	try
	{
		// Ensure that a high resolution mode is used
		if (Camera::getInstance()->getImageWidth() < 2000)
		{
			throw Exception("Laser calibration can only be performed with a full resolution camera mode (2000 pixels wide or more).");
		}

		Plane leftPlane;
		PixelLocation leftTop, leftBottom;
		Calibrator::calculateLaserPlane(leftPlane, leftTop, leftBottom, Laser::getInstance(), Laser::LEFT_LASER, setup->leftLaserLocation);

		Plane rightPlane;
		PixelLocation rightTop, rightBottom;
		Calibrator::calculateLaserPlane(rightPlane, rightTop, rightBottom, Laser::getInstance(), Laser::RIGHT_LASER, setup->rightLaserLocation);

		Camera * camera = Camera::getInstance();

		// Update the setup
		setup->haveLaserPlaneNormals = true;
		setup->leftLaserPlaneNormal = leftPlane.normal;
		setup->rightLaserPlaneNormal = rightPlane.normal;
		setup->leftLaserCalibrationTop.x = leftTop.x / camera->getImageWidth();
		setup->leftLaserCalibrationTop.y = leftTop.y / camera->getImageHeight();
		setup->leftLaserCalibrationBottom.x = leftBottom.x / camera->getImageWidth();
		setup->leftLaserCalibrationBottom.y = leftBottom.y / camera->getImageHeight();
		setup->rightLaserCalibrationTop.x = rightTop.x / camera->getImageWidth();
		setup->rightLaserCalibrationTop.y = rightTop.y / camera->getImageHeight();
		setup->rightLaserCalibrationBottom.x = rightBottom.x / camera->getImageWidth();
		setup->rightLaserCalibrationBottom.y = rightBottom.y / camera->getImageHeight();

		SaveProperties();

		message = "Successfully auto-corrected laser alignment";
	}
	catch (Exception& ex)
	{
		message = ex;
	}
	catch (...)
	{
		message = "Unknown error occurred";
	}

	return message;
}

static std::string SetCameraExposureTime(RequestInfo * reqInfo)
{
	std::string message;

	std::string exposureValStr = reqInfo->arguments[WebContent::CAMERA_EXPOSURE_TIME];
	if (!exposureValStr.empty())
	{
		CameraExposureTime cameraExposureTime = (CameraExposureTime) ToInt(exposureValStr);

		// Apply the exposure time
		Camera::getInstance()->setExposureTime(cameraExposureTime);

		// Update the preset
		PresetManager::get()->getActivePreset().cameraExposureTime = cameraExposureTime;

		// We must reinitialize if setting to auto
		if (cameraExposureTime == CET_AUTO)
		{
			Camera::reinitialize();
		}

		SaveProperties();
	}
	else
	{
		message = "No exposure setting was given.";
	}

	return message;
}

static void WritePhotoSequence(RequestInfo * reqInfo)
{
	HttpServer * server = reqInfo->server;

	std::string mountIndexStr = reqInfo->arguments[WebContent::PHOTO_MOUNT];
	int mountIndex = -1;
	if (!mountIndexStr.empty())
	{
		mountIndex = ToInt(mountIndexStr);
	}

	std::vector<std::string> mountPaths = MountManager::get()->getValidMounts();
	if ((int)mountPaths.size() <= mountIndex || mountIndex < 0)
	{
		throw Exception("Invalid mount path index");
	}

	std::string mountPath = mountPaths[mountIndex];

	bool writeLaserImages = !reqInfo->arguments[WebContent::PHOTO_WRITE_LASER_IMAGES].empty();

	server->getScanner()->setPhotoSequencePath(mountPath);
	server->getScanner()->setSavePhotoSequenceLaserImages(writeLaserImages);
	server->getScanner()->setRange(360);
	server->getScanner()->setTask(Scanner::GENERATE_PHOTOS);
	server->getScanner()->execute();
	InfoLog << "Starting photo writing..." << Logger::ENDL;

	// Give the scanner time to start
	Thread::usleep(500000);

}


//
// Background jobs: long hardware operations (calibration, debug images) run in a
// thread so that the HTTP request returns immediately and the browser polls /api/status.
//

struct BackgroundJob
{
	std::thread thread;
	std::atomic<bool> running;
	std::mutex mutex;
	int id;
	std::string name;
	bool ok;
	std::string message;
	std::vector<std::string> images;

	BackgroundJob() : running(false), id(0), ok(true) { }
};

static BackgroundJob s_job;

typedef std::function<bool (std::string& message, std::vector<std::string>& images)> JobFunction;

static int StartJob(const std::string& name, JobFunction function)
{
	if (s_job.running)
	{
		throw Exception("Another operation is in progress.");
	}

	if (s_job.thread.joinable())
	{
		s_job.thread.join();
	}

	int id;
	{
		std::lock_guard<std::mutex> lock(s_job.mutex);
		id = ++s_job.id;
		s_job.name = name;
		s_job.ok = true;
		s_job.message.clear();
		s_job.images.clear();
	}

	s_job.running = true;
	s_job.thread = std::thread([function]() {
		bool ok = false;
		std::string message;
		std::vector<std::string> images;

		try
		{
			ok = function(message, images);
		}
		catch (Exception& ex)
		{
			message = ex;
		}
		catch (std::exception& ex)
		{
			message = ex.what();
		}
		catch (...)
		{
			message = "Unknown error";
		}

		if (!ok)
		{
			ErrorLog << "Operation failed: " << message << Logger::ENDL;
		}

		std::lock_guard<std::mutex> lock(s_job.mutex);
		s_job.ok = ok;
		s_job.message = message;
		s_job.images = images;
		s_job.running = false;
	});

	return id;
}

static void JoinJob()
{
	if (s_job.thread.joinable())
	{
		s_job.thread.join();
	}
}

static Json EncodeJob()
{
	std::lock_guard<std::mutex> lock(s_job.mutex);
	Json job = Json::object();
	job.add("id", s_job.id);
	job.add("name", s_job.name);
	job.add("running", (bool) s_job.running);
	job.add("ok", s_job.ok);
	job.add("message", s_job.message);
	Json images = Json::array();
	for (size_t i = 0; i < s_job.images.size(); i++)
	{
		images.push(s_job.images[i]);
	}
	job.add("images", images);
	return job;
}

static MhdResult SendJobStarted(MHD_Connection * conn, int id)
{
	Json json = Json::object();
	json.add("ok", true);
	json.add("job", id);
	return SendJson(conn, json);
}

//
// JSON encoders
//

static std::string TaskName(Scanner::Task task)
{
	switch (task)
	{
	case Scanner::GENERATE_SCAN: return "scan";
	case Scanner::GENERATE_DEBUG: return "debug";
	case Scanner::GENERATE_PHOTOS: return "photos";
	default: return "unknown";
	}
}

static std::string KernelVersion()
{
	struct utsname uts;
	if (uname(&uts) == 0)
	{
		return std::string(uts.sysname) + " " + uts.release + " " + uts.machine;
	}
	return "";
}

static std::string OsName()
{
	std::ifstream fin("/etc/os-release");
	std::string line;
	while (std::getline(fin, line))
	{
		if (line.find("PRETTY_NAME=") == 0)
		{
			std::string value = line.substr(12);
			if (value.size() >= 2 && value[0] == '"')
			{
				value = value.substr(1, value.size() - 2);
			}
			return value;
		}
	}
	return "";
}

static std::string BoardModel()
{
	std::ifstream fin("/proc/device-tree/model");
	std::string model;
	std::getline(fin, model, '\0');
	return TrimString(model);
}

static Json EncodeStatus(HttpServer * server)
{
	Scanner * scanner = server->getScanner();
	Setup * setup = Setup::get();
	Json json = Json::object();

	json.add("ok", true);
	json.add("version", FREELSS_VERSION_NAME);

	bool running = scanner->isRunning();
	bool jobRunning = s_job.running;
	Json scan = Json::object();
	scan.add("running", running);
	if (running)
	{
		Progress& progress = scanner->getProgress();
		scan.add("task", TaskName(scanner->getTask()));
		scan.add("percent", progress.getPercent());
		scan.add("label", progress.getLabel());
		scan.add("remainingSec", scanner->getRemainingTime());
	}
	json.add("scan", scan);

	int freeSpaceMb = GetFreeSpaceMb();
	json.add("freeSpaceMb", freeSpaceMb);
	json.add("lowDiskSpace", freeSpaceMb < WebContent::LOW_DISK_SPACE_MB);

	json.add("job", EncodeJob());

	Json hardware = Json::object();
	if (!running && !jobRunning)
	{
		Camera * camera = Camera::getInstance();
		hardware.add("camera", camera->getName());
		hardware.add("cameraResolution", camera->getCameraResolution().name);
		hardware.add("imageWidth", camera->getImageWidth());
		hardware.add("imageHeight", camera->getImageHeight());
		hardware.add("mockCamera", camera->getName() == "MockCamera");

		Laser * laser = Laser::getInstance();
		hardware.add("leftLaser", laser->isOn(Laser::LEFT_LASER));
		hardware.add("rightLaser", laser->isOn(Laser::RIGHT_LASER));
	}
	hardware.add("gpio", Gpio::get()->getDescription());
	hardware.add("lightingEnabled", setup->enableLighting);
	hardware.add("lightIntensity", Lighting::get()->getIntensity());
	json.add("hardware", hardware);

	json.add("units", ToString(setup->unitOfLength));
	json.add("experimental", setup->enableExperimental);
	json.add("pointCloudRenderer", setup->enablePointCloudRenderer);
	json.add("activePreset", PresetManager::get()->getActivePreset().name);

	return json;
}

static Json EncodeScans(HttpServer * server)
{
	std::vector<ScanResult> results = server->getScanner()->getPastScanResults();
	Json scans = Json::array();

	for (size_t iRes = 0; iRes < results.size(); iRes++)
	{
		const ScanResult& result = results[iRes];
		Json scan = Json::object();
		scan.add("id", (long long) result.getScanDate());

		Json files = Json::array();
		bool hasPly = false;
		for (size_t iFile = 0; iFile < result.files.size(); iFile++)
		{
			const ScanResultFile& file = result.files[iFile];
			if (file.extension == "png")
			{
				continue;
			}

			hasPly = hasPly || file.extension == "ply";

			Json jf = Json::object();
			jf.add("ext", file.extension);
			jf.add("size", (long long) file.fileSize);
			jf.add("url", "/dl/" + std::to_string((long long) result.getScanDate()) + "." + file.extension);
			files.push(jf);
		}

		scan.add("files", files);
		scan.add("hasPly", hasPly);
		scans.push(scan);
	}

	Json json = Json::object();
	json.add("ok", true);
	json.add("scans", scans);
	return json;
}

static Json Option(int value, const std::string& label)
{
	Json json = Json::object();
	json.add("value", value);
	json.add("label", label);
	return json;
}

static Json EncodePresets()
{
	PresetManager * presetMgr = PresetManager::get();
	Preset& preset = presetMgr->getActivePreset();
	Setup * setup = Setup::get();
	UnitOfLength dstUnit = setup->unitOfLength;

	Json presets = Json::array();
	const std::vector<Preset>& all = presetMgr->getPresets();
	for (size_t iPre = 0; iPre < all.size(); iPre++)
	{
		Json p = Json::object();
		p.add("id", all[iPre].id);
		p.add("name", all[iPre].name);
		presets.push(p);
	}

	Json values = Json::object();
	values.add(WebContent::PROFILE_NAME, preset.name);
	values.add(WebContent::LASER_SELECTION, (int) preset.laserSide);
	values.add(WebContent::CAMERA_EXPOSURE_TIME, (int) preset.cameraExposureTime);
	values.add(WebContent::FRAMES_PER_REVOLUTION, preset.framesPerRevolution);
	values.add(WebContent::NOISE_REMOVAL_SETTING, (int) preset.noiseRemovalSetting);
	values.add(WebContent::IMAGE_THRESHOLD_MODE, (int) preset.imageThresholdMode);
	values.add(WebContent::LASER_MAGNITUDE_THRESHOLD, preset.laserThreshold);
	values.add(WebContent::GROUND_PLANE_HEIGHT, ConvertUnitOfLength(preset.groundPlaneHeight, UL_MILLIMETERS, dstUnit));
	values.add(WebContent::STABILITY_DELAY, preset.stabilityDelay);
	values.add(WebContent::MAX_LASER_WIDTH, preset.maxLaserWidth);
	values.add(WebContent::MIN_LASER_WIDTH, preset.minLaserWidth);
	values.add(WebContent::GENERATE_PLY, preset.generatePly);
	values.add(WebContent::PLY_DATA_FORMAT, (int) preset.plyDataFormat);
	values.add(WebContent::GENERATE_STL, preset.generateStl);
	values.add(WebContent::GENERATE_XYZ, preset.generateXyz);
	values.add(WebContent::SEPARATE_LASERS_BY_COLOR, preset.laserMergeAction == Preset::LMA_SEPARATE_BY_COLOR);
	values.add(WebContent::CREATE_BASE_FOR_OBJECT, preset.createBaseForObject);

	// Camera modes supported by the detected camera
	Json cameraModes = Json::array();
	std::vector<CameraResolution> resolutions = Camera::getInstance()->getSupportedResolutions();
	bool activeModeListed = false;
	for (size_t iRes = 0; iRes < resolutions.size(); iRes++)
	{
		cameraModes.push(Option((int) resolutions[iRes].cameraMode, resolutions[iRes].name));
		activeModeListed = activeModeListed || resolutions[iRes].cameraMode == Camera::getInstance()->getCameraResolution().cameraMode;
	}

	// The active mode may be a legacy one that was mapped to a generic mode
	int cameraMode = activeModeListed ? (int) Camera::getInstance()->getCameraResolution().cameraMode : (int) preset.cameraMode;
	values.add(WebContent::CAMERA_MODE, cameraMode);

	Json options = Json::object();
	options.add("cameraModes", cameraModes);

	Json json = Json::object();
	json.add("ok", true);
	json.add("activeId", preset.id);
	json.add("presets", presets);
	json.add("values", values);
	json.add("options", options);
	json.add("units", ToString(dstUnit));
	return json;
}

static Json EncodeSetup()
{
	Setup * setup = Setup::get();
	UnitOfLength dstUnit = setup->unitOfLength;
	UnitOfLength srcUnit = UL_MILLIMETERS;

	Json values = Json::object();
	values.add(WebContent::SERIAL_NUMBER, setup->serialNumber);
	values.add(WebContent::UNIT_OF_LENGTH, (int) setup->unitOfLength);
	values.add(WebContent::CAMERA_X, ConvertUnitOfLength(setup->cameraLocation.x, srcUnit, dstUnit));
	values.add(WebContent::CAMERA_Y, ConvertUnitOfLength(setup->cameraLocation.y, srcUnit, dstUnit));
	values.add(WebContent::CAMERA_Z, ConvertUnitOfLength(setup->cameraLocation.z, srcUnit, dstUnit));
	values.add(WebContent::RIGHT_LASER_X, ConvertUnitOfLength(setup->rightLaserLocation.x, srcUnit, dstUnit));
	values.add(WebContent::RIGHT_LASER_Y, ConvertUnitOfLength(setup->rightLaserLocation.y, srcUnit, dstUnit));
	values.add(WebContent::RIGHT_LASER_Z, ConvertUnitOfLength(setup->rightLaserLocation.z, srcUnit, dstUnit));
	values.add(WebContent::LEFT_LASER_X, ConvertUnitOfLength(setup->leftLaserLocation.x, srcUnit, dstUnit));
	values.add(WebContent::LEFT_LASER_Y, ConvertUnitOfLength(setup->leftLaserLocation.y, srcUnit, dstUnit));
	values.add(WebContent::LEFT_LASER_Z, ConvertUnitOfLength(setup->leftLaserLocation.z, srcUnit, dstUnit));
	values.add(WebContent::MAX_OBJECT_SIZE, ConvertUnitOfLength(setup->maxObjectSize, srcUnit, dstUnit));
	values.add(WebContent::RIGHT_LASER_PIN, setup->rightLaserPin);
	values.add(WebContent::LEFT_LASER_PIN, setup->leftLaserPin);
	values.add(WebContent::LASER_ON_VALUE, setup->laserOnValue);
	values.add(WebContent::STEPS_PER_REVOLUTION, setup->stepsPerRevolution);
	values.add(WebContent::ENABLE_PIN, setup->motorEnablePin);
	values.add(WebContent::STEP_PIN, setup->motorStepPin);
	values.add(WebContent::STEP_DELAY, setup->motorStepDelay);
	values.add(WebContent::DIRECTION_PIN, setup->motorDirPin);
	values.add(WebContent::DIRECTION_VALUE, setup->motorDirPinValue);
	values.add(WebContent::RESPONSE_DELAY, setup->motorResponseDelay);
	values.add(WebContent::ENABLE_LIGHTING, setup->enableLighting);
	values.add(WebContent::LIGHTING_PIN, setup->lightingPin);
	values.add(WebContent::ENABLE_POINT_CLOUD_RENDERER, setup->enablePointCloudRenderer);
	values.add(WebContent::OVERRIDE_FOCAL_LENGTH, setup->overrideFocalLength);
	values.add(WebContent::OVERRIDDEN_FOCAL_LENGTH, setup->overriddenFocalLength);
	values.add(WebContent::ENABLE_EXPERIMENTAL, setup->enableExperimental);
	values.add(WebContent::FLIP_RED_BLUE, setup->mmalFlipRedBlue);
	values.add(WebContent::CAMERA_ORIENTATION, setup->cameraOrientation);

	Json system = Json::object();
	Camera * camera = Camera::getInstance();
	system.add("version", FREELSS_VERSION_NAME);
	system.add("kernel", KernelVersion());
	system.add("os", OsName());
	system.add("board", BoardModel());
	system.add("freeSpaceMb", GetFreeSpaceMb());
	system.add("gpio", Gpio::get()->getDescription());
	system.add("camera", camera->getName());
	system.add("sensorWidthMm", camera->getSensorWidth());
	system.add("sensorHeightMm", camera->getSensorHeight());
	system.add("focalLengthMm", camera->getFocalLength());
	system.add("haveLaserPlaneNormals", setup->haveLaserPlaneNormals);
	system.add("authEnabled", setup->enableAuthentication);

	Json json = Json::object();
	json.add("ok", true);
	json.add("values", values);
	json.add("system", system);
	json.add("units", ToString(dstUnit));
	return json;
}

static Json EncodeNetwork(bool scan, std::string& message)
{
	WifiConfig * wifi = WifiConfig::get();

	Json interfaces = Json::array();
	std::vector<std::string> names = wifi->getAllInterfaces();
	for (size_t i = 0; i < names.size(); i++)
	{
		Json itf = Json::object();
		itf.add("name", names[i]);
		itf.add("ip", wifi->getIpAddress(names[i]));
		interfaces.push(itf);
	}

	if (scan)
	{
		try
		{
			wifi->scan();
		}
		catch (Exception& ex)
		{
			message = ex;
		}
	}

	Json networks = Json::array();
	std::vector<WifiConfig::AccessPoint> aps = wifi->getAccessPoints();
	for (size_t i = 0; i < aps.size(); i++)
	{
		Json ap = Json::object();
		ap.add("essid", aps[i].essid);
		ap.add("interface", aps[i].interface);
		ap.add("encrypted", aps[i].encrypted);
		ap.add("signal", aps[i].signal);
		ap.add("active", aps[i].active);
		networks.push(ap);
	}

	Json json = Json::object();
	json.add("ok", message.empty());
	json.add("message", message);
	json.add("interfaces", interfaces);
	json.add("networks", networks);
	json.add("current", wifi->getStoredAccessPointName());
	return json;
}

static Json EncodeMounts()
{
	Json mounts = Json::array();
	std::vector<std::string> paths = MountManager::get()->getValidMounts();
	for (size_t i = 0; i < paths.size(); i++)
	{
		mounts.push(paths[i]);
	}

	Json json = Json::object();
	json.add("ok", true);
	json.add("mounts", mounts);
	return json;
}

static Json EncodeLogs()
{
	std::vector<Logger::Entry> entries = Logger::getRecentEntries();
	Json lines = Json::array();
	for (size_t i = 0; i < entries.size(); i++)
	{
		Json line = Json::object();
		line.add("time", entries[i].time);
		line.add("level", entries[i].level);
		line.add("message", entries[i].message);
		lines.push(line);
	}

	Json json = Json::object();
	json.add("ok", true);
	json.add("lines", lines);
	return json;
}

//
// Static files (web interface)
//

static MhdResult ServeAsset(RequestInfo * reqInfo, bool& found)
{
	std::string path = reqInfo->url;
	if (path == "/" || path == "/index.html")
	{
		path = "/index.html";
	}

	// Development override: serve the files from a directory
	const char * wwwDir = getenv("FREELSS_WWW");
	if (wwwDir != NULL && path.find("..") == std::string::npos)
	{
		const WebAsset * asset = FindWebAsset(path);
		std::string filename = std::string(wwwDir) + path;
		std::ifstream fin(filename.c_str(), std::ios::binary);
		if (asset != NULL && fin.is_open())
		{
			std::stringstream sstr;
			sstr << fin.rdbuf();
			std::string data = sstr.str();
			found = true;
			return SendBuffer(reqInfo->connection, MHD_HTTP_OK, asset->mimeType, (void *) data.data(), data.size(), false);
		}
	}

	const WebAsset * asset = FindWebAsset(path);
	if (asset == NULL)
	{
		found = false;
		return MHD_YES;
	}

	found = true;
	bool cacheable = path.find("/vendor/") == 0;
	return SendBuffer(reqInfo->connection, MHD_HTTP_OK, asset->mimeType, (void *) asset->data, asset->size, false, !cacheable);
}

//
// API
//

static bool IsPost(RequestInfo * reqInfo)
{
	return reqInfo->method == RequestInfo::POST;
}

static void ScheduleSystemCommand(const char * command)
{
	// Let the HTTP response go out first
	std::string cmd = std::string("sleep 1; ") + command;
	if (fork() == 0)
	{
		setsid();
		execl("/bin/sh", "sh", "-c", cmd.c_str(), (char *) NULL);
		_exit(127);
	}
}

/** API calls that are allowed while a scan is running */
static MhdResult ProcessApiWhileRunning(RequestInfo * reqInfo, const std::string& path, bool& handled)
{
	HttpServer * server = reqInfo->server;
	handled = true;

	if (path == "/api/status")
	{
		return SendJson(reqInfo->connection, EncodeStatus(server));
	}
	else if (path == "/api/scans")
	{
		return SendJson(reqInfo->connection, EncodeScans(server));
	}
	else if (path == "/api/logs")
	{
		return SendJson(reqInfo->connection, EncodeLogs());
	}
	else if (path == "/api/scan/stop" && IsPost(reqInfo))
	{
		if (server->getScanner()->isRunning())
		{
			InfoLog << "Stopping scan..." << Logger::ENDL;
			server->getScanner()->stop();
			server->getScanner()->join();
			InfoLog << "Scan stopped" << Logger::ENDL;
		}
		return SendResult(reqInfo->connection, true, "Stopped.");
	}

	handled = false;
	return MHD_YES;
}

static MhdResult ProcessApi(RequestInfo * reqInfo, const std::string& path)
{
	HttpServer * server = reqInfo->server;
	MHD_Connection * conn = reqInfo->connection;
	std::map<std::string, std::string>& args = reqInfo->arguments;

	//
	// Scanning
	//
	if (path == "/api/scan/start" && IsPost(reqInfo))
	{
		std::string degrees = args["degrees"];
		real range = degrees.empty() ? 360 : ToReal(degrees);
		if (range <= 0 || range > 360)
		{
			return BuildError(conn, "The range must be between 0 and 360 degrees.", MHD_HTTP_BAD_REQUEST);
		}

		server->getScanner()->setRange(range);
		server->getScanner()->setTask(Scanner::GENERATE_SCAN);
		server->getScanner()->execute();
		InfoLog << "Starting scan..." << Logger::ENDL;

		// Give the scanner time to start
		Thread::usleep(500000);
		return SendResult(conn, true, "Scan started.");
	}
	else if (path == "/api/scans/delete" && IsPost(reqInfo))
	{
		long id = atol(args["id"].c_str());
		if (id <= 0)
		{
			return BuildError(conn, "Invalid scan id", MHD_HTTP_BAD_REQUEST);
		}

		const char * extensions[] = { "ply", "stl", "xyz", "png", "jpg", "csv", "db", "log", NULL };
		int removed = 0;
		for (int iExt = 0; extensions[iExt] != NULL; iExt++)
		{
			std::stringstream filename;
			filename << GetScanOutputDir() << "/" << id << "." << extensions[iExt];
			if (unlink(filename.str().c_str()) == 0)
			{
				removed++;
			}
		}

		return SendResult(conn, removed > 0, removed > 0 ? "Scan deleted." : "Scan not found.");
	}
	else if (path == "/api/photos" && IsPost(reqInfo))
	{
		WritePhotoSequence(reqInfo);
		return SendResult(conn, true, "Capturing photos...");
	}

	//
	// Presets
	//
	else if (path == "/api/presets")
	{
		return SendJson(conn, EncodePresets());
	}
	else if (path == "/api/presets/save" && IsPost(reqInfo))
	{
		SavePreset(reqInfo);
		server->reinitialize();
		return SendResult(conn, true, "Preset saved.");
	}
	else if (path == "/api/presets/activate" && IsPost(reqInfo))
	{
		ActivatePreset(ToInt(args["id"]));
		server->reinitialize();
		return SendResult(conn, true, "Preset activated.");
	}
	else if (path == "/api/presets/delete" && IsPost(reqInfo))
	{
		if (PresetManager::get()->getPresets().size() <= 1)
		{
			return BuildError(conn, "The last preset cannot be deleted.", MHD_HTTP_BAD_REQUEST);
		}

		RemoveActivePreset();
		server->reinitialize();
		return SendResult(conn, true, "Preset deleted.");
	}

	//
	// Hardware setup
	//
	else if (path == "/api/setup")
	{
		return SendJson(conn, EncodeSetup());
	}
	else if (path == "/api/setup/save" && IsPost(reqInfo))
	{
		// Restore the previous values if validation fails half way
		std::vector<Property> backup;
		Setup::get()->encodeProperties(backup);
		try
		{
			SaveSetup(reqInfo);
		}
		catch (Exception& ex)
		{
			Setup::get()->decodeProperties(backup);
			return BuildError(conn, ex, MHD_HTTP_BAD_REQUEST);
		}
		server->reinitialize();
		return SendResult(conn, true, "Hardware setup saved.");
	}
	else if (path == "/api/setup/restore" && IsPost(reqInfo))
	{
		RestoreSetupDefaults(reqInfo);
		server->reinitialize();
		return SendResult(conn, true, "Defaults have been restored.");
	}

	//
	// Camera & calibration
	//
	else if (path == "/api/laser" && IsPost(reqInfo))
	{
		std::string side = args["side"];
		Laser::LaserSide laserSide = side == "left" ? Laser::LEFT_LASER : Laser::RIGHT_LASER;
		std::string message = ToggleLaser(reqInfo, laserSide);
		return SendResult(conn, true, message);
	}
	else if (path == "/api/lasers/off" && IsPost(reqInfo))
	{
		Laser::getInstance()->turnOff(Laser::ALL_LASERS);
		return SendResult(conn, true, "Lasers turned off.");
	}
	else if (path == "/api/table/rotate" && IsPost(reqInfo))
	{
		real degrees = ToReal(args["degrees"]);
		if (degrees <= 0 || degrees > 3600)
		{
			return BuildError(conn, "Invalid rotation", MHD_HTTP_BAD_REQUEST);
		}

		TurnTable * table = TurnTable::getInstance();
		table->setMotorEnabled(true);
		int numSteps = table->rotate(DEGREES_TO_RADIANS(degrees));
		InfoLog << "Took " << numSteps << " steps." << Logger::ENDL;
		return SendResult(conn, true, "Rotated " + args["degrees"] + " degrees (" + ToString(numSteps) + " steps).");
	}
	else if (path == "/api/table/disable" && IsPost(reqInfo))
	{
		TurnTable::getInstance()->setMotorEnabled(false);
		return SendResult(conn, true, "Motor disabled.");
	}
	else if (path == "/api/calibrate/auto" && IsPost(reqInfo))
	{
		return SendJobStarted(conn, StartJob("calibrate", [](std::string& message, std::vector<std::string>&) {
			message = AutoCalibrate(NULL);
			return message.find("!!!") == std::string::npos;
		}));
	}
	else if (path == "/api/calibrate/lasers" && IsPost(reqInfo))
	{
		return SendJobStarted(conn, StartJob("lasers", [](std::string& message, std::vector<std::string>&) {
			message = AutocorrectLaserMisalignment(NULL);
			return message.find("Successfully") == 0;
		}));
	}
	else if (path == "/api/light" && IsPost(reqInfo))
	{
		int intensity = ToInt(args["intensity"]);
		if (intensity < 0 || intensity > 100)
		{
			return BuildError(conn, "The intensity must be between 0 and 100.", MHD_HTTP_BAD_REQUEST);
		}
		Lighting::get()->setIntensity(intensity);
		return SendResult(conn, true, "Light intensity set to " + ToString(intensity) + "%.");
	}
	else if (path == "/api/exposure" && IsPost(reqInfo))
	{
		std::string message = SetCameraExposureTime(reqInfo);
		return SendResult(conn, message.empty(), message.empty() ? "Exposure updated." : message);
	}
	else if (path == "/api/debug" && IsPost(reqInfo))
	{
		Scanner * scanner = server->getScanner();
		return SendJobStarted(conn, StartJob("debug", [scanner](std::string& message, std::vector<std::string>& images) {
			scanner->setTask(Scanner::GENERATE_DEBUG);
			Preset& preset = PresetManager::get()->getActivePreset();
			scanner->generateDebugInfo(preset.laserSide);

			message = "Debug images generated.";
			for (int i = 1; i <= 5; i++)
			{
				images.push_back("/dbg/" + ToString(i) + ".png");
			}
			return true;
		}));
	}

	//
	// Network
	//
	else if (path == "/api/network")
	{
		std::string message;
		return SendJson(conn, EncodeNetwork(false, message));
	}
	else if (path == "/api/network/scan" && IsPost(reqInfo))
	{
		std::string message;
		return SendJson(conn, EncodeNetwork(true, message));
	}
	else if (path == "/api/network/connect" && IsPost(reqInfo))
	{
		std::string essid = args[WebContent::WIFI_ESSID];
		if (essid.empty())
		{
			return BuildError(conn, "Missing network name", MHD_HTTP_BAD_REQUEST);
		}

		try
		{
			WifiConfig::get()->connect(essid, args[WebContent::WIFI_PASSWORD]);
			return SendResult(conn, true, "Connected to " + essid + ".");
		}
		catch (Exception& ex)
		{
			return SendResult(conn, false, ex);
		}
	}

	//
	// Network shares
	//
	else if (path == "/api/mounts")
	{
		return SendJson(conn, EncodeMounts());
	}
	else if (path == "/api/mounts/mount" && IsPost(reqInfo))
	{
		std::string message = MountNetworkPath(reqInfo);
		return SendResult(conn, message.find("Error") != 0, message);
	}
	else if (path == "/api/mounts/unmount" && IsPost(reqInfo))
	{
		std::string message = UnmountPath(reqInfo);
		return SendResult(conn, message.find("Unmounted") == 0, message);
	}

	//
	// Security
	//
	else if (path == "/api/security/save" && IsPost(reqInfo))
	{
		std::string message = SaveAuthenticationSettings(reqInfo);
		bool ok = message.find("Enabled") == 0 || message.find("Disabled") == 0;
		return SendResult(conn, ok, message);
	}

	//
	// System
	//
	else if (path == "/api/system/reboot" && IsPost(reqInfo))
	{
		Laser::getInstance()->turnOff(Laser::ALL_LASERS);
		InfoLog << "Rebooting..." << Logger::ENDL;
		ScheduleSystemCommand("systemctl reboot");
		return SendResult(conn, true, "Rebooting...");
	}
	else if (path == "/api/system/shutdown" && IsPost(reqInfo))
	{
		Laser::getInstance()->turnOff(Laser::ALL_LASERS);
		InfoLog << "Shutting down..." << Logger::ENDL;
		ScheduleSystemCommand("systemctl poweroff");
		return SendResult(conn, true, "Shutting down... Wait for the green LED to stop blinking before removing power.");
	}

	return BuildError(conn, "Unknown API call: " + path, MHD_HTTP_NOT_FOUND);
}

static MhdResult ProcessPageRequest(RequestInfo * reqInfo)
{
	HttpServer * server = reqInfo->server;
	MhdResult ret = MHD_YES;

	MHD_get_connection_values (reqInfo->connection, MHD_GET_ARGUMENT_KIND, &StoreToMap, (void *) reqInfo);

	const std::string& url = reqInfo->url;
	bool running = server->getScanner()->isRunning();

	// Static assets are always available
	bool found = false;
	ret = ServeAsset(reqInfo, found);
	if (found)
	{
		return ret;
	}

	if (url.find("/api/") == 0)
	{
		bool handled = false;
		ret = ProcessApiWhileRunning(reqInfo, url, handled);
		if (handled)
		{
			return ret;
		}

		if (running)
		{
			return BuildError(reqInfo->connection, "The scanner is busy. Stop the scan first.", MHD_HTTP_CONFLICT);
		}

		if (s_job.running)
		{
			return BuildError(reqInfo->connection, "Please wait, an operation is in progress.", MHD_HTTP_CONFLICT);
		}

		return ProcessApi(reqInfo, url);
	}

	// Live data during a scan
	if (url == "/livePly")
	{
		return LivePly(reqInfo);
	}
	else if (url.find("/renderImage") == 0)
	{
		return GetRenderImage(reqInfo);
	}
	else if (url.find("/dl/") == 0 || url.find("/dbg/") == 0)
	{
		return RetrieveFile(reqInfo, url);
	}

	if (running || s_job.running)
	{
		return BuildError(reqInfo->connection, "The scanner is busy.", MHD_HTTP_CONFLICT);
	}

	if (url.find("/camImage") == 0)
	{
		bool addLines = url.find("/camImageL") == 0;
		return GetCameraImage(reqInfo, addLines);
	}

	return BuildError(reqInfo->connection, "Not Found: " + url, MHD_HTTP_NOT_FOUND);
}

static bool IsAuthenticated(RequestInfo * reqInfo)
{
	Setup * setup = Setup::get();
	if (!setup->enableAuthentication)
	{
		return true;
	}

	bool authenticated = false;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
	char * pass = NULL;
	char * user = MHD_basic_auth_get_username_password (reqInfo->connection, &pass);
#pragma GCC diagnostic pop

	if (pass != NULL)
	{
		try
		{
			authenticated = HashPassword(pass) == setup->passwordHash;
		}
		catch (...)
		{
			authenticated = false;
		}
	}

	free(pass);
	free(user);

	return authenticated;
}

static MhdResult ContinueRequest(RequestInfo * reqInfo)
{
	MhdResult ret = MHD_YES;

	if (!IsAuthenticated(reqInfo))
	{
		std::string page = "<html><body>UNAUTHORIZED</body></html>";
		struct MHD_Response * response = MHD_create_response_from_buffer (page.size(), (void *) page.c_str(), MHD_RESPMEM_MUST_COPY);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
		ret = MHD_queue_basic_auth_fail_response (reqInfo->connection, "FreeLSS", response);
#pragma GCC diagnostic pop
		MHD_destroy_response (response);
		return ret;
	}

	if (reqInfo->method == RequestInfo::POST && reqInfo->uploadDataSize != 0)
	{
		if (reqInfo->postProcessor != NULL)
		{
			MHD_post_process (reqInfo->postProcessor, reqInfo->uploadData, reqInfo->uploadDataSize);
		}
		reqInfo->uploadDataSize = 0;
	}
	else if (reqInfo->method == RequestInfo::GET || reqInfo->method == RequestInfo::POST)
	{
		// Process the request
		ret = ProcessPageRequest(reqInfo);
	}
	else
	{
		ret = BuildError(reqInfo->connection, "Method not allowed", MHD_HTTP_METHOD_NOT_ALLOWED);
	}

	return ret;
}

static MhdResult ConnectionHandler (void *cls, struct MHD_Connection *connection,
                                const char *url,
                                const char *method, const char *version,
                                const char *upload_data,
                                size_t *upload_data_size, void **con_cls)
{
	MhdResult ret = MHD_YES;

	try
	{
		// A new request
		if (*con_cls == NULL)
		{
			RequestInfo * reqInfo = new RequestInfo();
			reqInfo->server = (HttpServer *) cls;
			reqInfo->connection = connection;
			reqInfo->url = url;

			if (strcmp(method, "GET") == 0 || strcmp(method, "HEAD") == 0)
			{
				reqInfo->method = RequestInfo::GET;
			}
			else if (strcmp(method, "POST") == 0)
			{
				reqInfo->method = RequestInfo::POST;

				// NULL for content types other than form data, in which case the body is ignored
				reqInfo->postProcessor = MHD_create_post_processor (connection, POSTBUFFERSIZE, &StorePostToMap, (void *) reqInfo);
			}

			*con_cls = reqInfo;
		}
		// A continued request
		else
		{
			RequestInfo * reqInfo = (RequestInfo *) *con_cls;
			reqInfo->uploadData = upload_data;
			reqInfo->uploadDataSize = * upload_data_size;
			ret = ContinueRequest(reqInfo);
			* upload_data_size = reqInfo->uploadDataSize;
		}
	}
	catch (Exception & ex)
	{
		ErrorLog << "!! " << ex << Logger::ENDL;
		ret = BuildError(connection, ex);
	}
	catch (std::exception & ex)
	{
		ErrorLog << "!! " << ex.what() << Logger::ENDL;
		ret = BuildError(connection, ex.what());
	}
	catch (...)
	{
		ErrorLog << "!! Unknown Error" << Logger::ENDL;
		ret = BuildError(connection, "Unknown Error");
	}

	return ret;
}

HttpServer * HttpServer::m_instance = NULL;

HttpServer * HttpServer::get()
{
	if (m_instance == NULL)
	{
		m_instance = new HttpServer();
	}

	return m_instance;
}

void HttpServer::release()
{
	delete m_instance;
	m_instance = NULL;
}

HttpServer::HttpServer() :
	m_daemon(NULL),
	m_scanner(NULL)
{
	reinitialize();
}

HttpServer::~HttpServer()
{
	stop();
	JoinJob();

	if (m_scanner != NULL && m_scanner->isRunning())
	{
		m_scanner->stop();
		m_scanner->join();
	}

	delete m_scanner;
}

void HttpServer::start(int port)
{
	if (m_daemon != NULL)
	{
		stop();
	}

	// Try IPv4 + IPv6 first, then IPv4 only
	unsigned int flags[] = { MHD_USE_INTERNAL_POLLING_THREAD | MHD_USE_DUAL_STACK, MHD_USE_INTERNAL_POLLING_THREAD };

	for (size_t iFlag = 0; iFlag < 2 && m_daemon == NULL; iFlag++)
	{
		m_daemon = MHD_start_daemon (flags[iFlag], port, NULL, NULL,
		                             &ConnectionHandler, this, MHD_OPTION_NOTIFY_COMPLETED, RequestCompleted, NULL,
		                             MHD_OPTION_CONNECTION_TIMEOUT, (unsigned int) 120,
		                             MHD_OPTION_END);
	}

	if (m_daemon == NULL)
	{
		std::stringstream sstr;
		sstr << "Error starting server on port " << port;
		throw Exception(sstr.str());
	}
}

void HttpServer::stop()
{
	if (m_daemon != NULL)
	{
		MHD_stop_daemon (m_daemon);
		m_daemon = NULL;
	}
}

void HttpServer::reinitialize()
{
	TurnTable::release();
	Laser::release();

	// Configure the (possibly new) pins
	A4988TurnTable::initialize();
	RelayLaser::initialize();

	TurnTable::getInstance();
	Laser::getInstance();

	Camera::reinitialize();

	delete m_scanner;
	m_scanner = new Scanner();

	InfoLog << "Reinitialized." << Logger::ENDL;
}

Scanner * HttpServer::getScanner()
{
	return  m_scanner;
}

}
