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

namespace freelss
{

/**
 * Names of the form fields exchanged between the web interface and the server.
 * The HTML itself now lives in web/ and is embedded at build time (see WebAssets.h).
 */
class WebContent
{
public:
	/** A warning is displayed if we have less than this amount of disk space available */
	static const int LOW_DISK_SPACE_MB;

	static const std::string PROFILE_NAME;
	static const std::string SERIAL_NUMBER;
	static const std::string CAMERA_X;
	static const std::string CAMERA_Y;
	static const std::string CAMERA_Z;
	static const std::string CAMERA_MODE;
	static const std::string RIGHT_LASER_X;
	static const std::string RIGHT_LASER_Y;
	static const std::string RIGHT_LASER_Z;
	static const std::string RIGHT_LASER_PIN;
	static const std::string LEFT_LASER_X;
	static const std::string LEFT_LASER_Y;
	static const std::string LEFT_LASER_Z;
	static const std::string LEFT_LASER_PIN;
	static const std::string LASER_MAGNITUDE_THRESHOLD;
	static const std::string LASER_ON_VALUE;
	static const std::string LASER_SELECTION;
	static const std::string STABILITY_DELAY;
	static const std::string MAX_LASER_WIDTH;
	static const std::string MIN_LASER_WIDTH;
	static const std::string STEPS_PER_REVOLUTION;
	static const std::string ENABLE_PIN;
	static const std::string STEP_PIN;
	static const std::string DIRECTION_PIN;
	static const std::string DIRECTION_VALUE;
	static const std::string RESPONSE_DELAY;
	static const std::string STEP_DELAY;
	static const std::string FRAMES_PER_REVOLUTION;
	static const std::string GENERATE_XYZ;
	static const std::string GENERATE_STL;
	static const std::string GENERATE_PLY;
	static const std::string SEPARATE_LASERS_BY_COLOR;
	static const std::string UNIT_OF_LENGTH;
	static const std::string VERSION_NAME;
	static const std::string GROUND_PLANE_HEIGHT;
	static const std::string PLY_DATA_FORMAT;
	static const std::string FREE_DISK_SPACE;
	static const std::string ENABLE_BURST_MODE;
	static const std::string ENABLE_LIGHTING;
	static const std::string LIGHTING_PIN;
	static const std::string CREATE_BASE_FOR_OBJECT;
	static const std::string WIFI_ESSID;
	static const std::string WIFI_ESSID_HIDDEN;
	static const std::string WIFI_PASSWORD;
	static const std::string KERNEL_VERSION;
	static const std::string ENABLE_AUTHENTICATION;
	static const std::string AUTH_USERNAME;
	static const std::string AUTH_PASSWORD1;
	static const std::string AUTH_PASSWORD2;
	static const std::string NOISE_REMOVAL_SETTING;
	static const std::string IMAGE_THRESHOLD_MODE;
	static const std::string CAMERA_EXPOSURE_TIME;
	static const std::string ENABLE_USB_NETWORK_CONFIG;
	static const std::string MOUNT_SERVERPATH;
	static const std::string MOUNT_USERNAME;
	static const std::string MOUNT_PASSWORD;
	static const std::string MOUNT_WORKGROUP;
	static const std::string PHOTO_MOUNT;
	static const std::string PHOTO_WRITE_LASER_IMAGES;
	static const std::string MOUNT_INDEX;
	static const std::string GPU_MEMORY;
	static const std::string DISABLE_CAMERA_LED;
	static const std::string ENABLE_EXPERIMENTAL;
	static const std::string RESTORE_DEFAULTS;
	static const std::string WIDTH;
	static const std::string PIXEL_RADIUS;
	static const std::string ROTATION;
	static const std::string ENABLE_WEBGL;
	static const std::string CAMERA_SENSOR;
	static const std::string ENABLE_POINT_CLOUD_RENDERER;
	static const std::string OVERRIDE_FOCAL_LENGTH;
	static const std::string OVERRIDDEN_FOCAL_LENGTH;
	static const std::string FLIP_RED_BLUE;
	static const std::string CAMERA_ORIENTATION;
	static const std::string MAX_OBJECT_SIZE;
	static const std::string ID;
};

}
