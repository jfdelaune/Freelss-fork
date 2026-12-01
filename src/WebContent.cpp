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
#include "WebContent.h"

namespace freelss
{

const int WebContent::LOW_DISK_SPACE_MB = 1000;

const std::string WebContent::PROFILE_NAME = "PROFILE_NAME";
const std::string WebContent::SERIAL_NUMBER = "SERIAL_NUMBER";
const std::string WebContent::CAMERA_X = "CAMERA_X";
const std::string WebContent::CAMERA_Y = "CAMERA_Y";
const std::string WebContent::CAMERA_Z = "CAMERA_Z";
const std::string WebContent::CAMERA_MODE = "CAMERA_MODE";
const std::string WebContent::RIGHT_LASER_X = "RIGHT_LASER_X";
const std::string WebContent::RIGHT_LASER_Y = "RIGHT_LASER_Y";
const std::string WebContent::RIGHT_LASER_Z = "RIGHT_LASER_Z";
const std::string WebContent::RIGHT_LASER_PIN = "RIGHT_LASER_PIN";
const std::string WebContent::LEFT_LASER_X = "LEFT_LASER_X";
const std::string WebContent::LEFT_LASER_Y = "LEFT_LASER_Y";
const std::string WebContent::LEFT_LASER_Z = "LEFT_LASER_Z";
const std::string WebContent::LEFT_LASER_PIN = "LEFT_LASER_PIN";
const std::string WebContent::LASER_MAGNITUDE_THRESHOLD = "LASER_MAGNITUDE_THRESHOLD";
const std::string WebContent::LASER_ON_VALUE = "LASER_ON_VALUE";
const std::string WebContent::LASER_SELECTION = "LASER_SELECTION";
const std::string WebContent::STABILITY_DELAY = "STABILITY_DELAY";
const std::string WebContent::MAX_LASER_WIDTH = "MAX_LASER_WIDTH";
const std::string WebContent::MIN_LASER_WIDTH = "MIN_LASER_WIDTH";
const std::string WebContent::STEPS_PER_REVOLUTION = "STEPS_PER_REVOLUTION";
const std::string WebContent::ENABLE_PIN = "ENABLE_PIN";
const std::string WebContent::STEP_PIN = "STEP_PIN";
const std::string WebContent::DIRECTION_PIN = "DIRECTION_PIN";
const std::string WebContent::DIRECTION_VALUE = "DIRECTION_VALUE";
const std::string WebContent::RESPONSE_DELAY = "RESPONSE_DELAY";
const std::string WebContent::STEP_DELAY = "STEP_DELAY";
const std::string WebContent::FRAMES_PER_REVOLUTION = "FRAMES_PER_REVOLUTION";
const std::string WebContent::GENERATE_XYZ = "GENERATE_XYZ";
const std::string WebContent::GENERATE_STL = "GENERATE_STL";
const std::string WebContent::GENERATE_PLY = "GENERATE_PLY";
const std::string WebContent::SEPARATE_LASERS_BY_COLOR = "SEPARATE_LASERS_BY_COLOR";
const std::string WebContent::UNIT_OF_LENGTH = "UNIT_OF_LENGTH";
const std::string WebContent::VERSION_NAME = "VERSION_NAME";
const std::string WebContent::GROUND_PLANE_HEIGHT = "GROUND_PLANE_HEIGHT";
const std::string WebContent::PLY_DATA_FORMAT = "PLY_DATA_FORMAT";
const std::string WebContent::FREE_DISK_SPACE = "FREE_DISK_SPACE";
const std::string WebContent::ENABLE_BURST_MODE = "ENABLE_BURST_MODE";
const std::string WebContent::ENABLE_LIGHTING = "ENABLE_LIGHTING";
const std::string WebContent::LIGHTING_PIN = "LIGHTING_PIN";
const std::string WebContent::CREATE_BASE_FOR_OBJECT = "CREATE_BASE_FOR_OBJECT";
const std::string WebContent::WIFI_ESSID = "WIFI_ESSID";
const std::string WebContent::WIFI_ESSID_HIDDEN = "WIFI_ESSID_HIDDEN";
const std::string WebContent::WIFI_PASSWORD = "WIFI_PASSWORD";
const std::string WebContent::KERNEL_VERSION = "KERNEL_VERSION";
const std::string WebContent::ENABLE_AUTHENTICATION = "ENABLE_AUTHENTICATION";
const std::string WebContent::AUTH_USERNAME = "AUTH_USERNAME";
const std::string WebContent::AUTH_PASSWORD1 = "AUTH_PASSWORD1";
const std::string WebContent::AUTH_PASSWORD2 = "AUTH_PASSWORD2";
const std::string WebContent::NOISE_REMOVAL_SETTING = "NOISE_REMOVAL_SETTING";
const std::string WebContent::IMAGE_THRESHOLD_MODE = "IMAGE_THRESHOLD_MODE";
const std::string WebContent::CAMERA_EXPOSURE_TIME = "CAMERA_EXPOSURE_TIME";
const std::string WebContent::ENABLE_USB_NETWORK_CONFIG = "ENABLE_USB_NETWORK_CONFIG";
const std::string WebContent::MOUNT_SERVERPATH = "MOUNT_SERVERPATH";
const std::string WebContent::MOUNT_USERNAME = "MOUNT_USERNAME";
const std::string WebContent::MOUNT_PASSWORD = "MOUNT_PASSWORD";
const std::string WebContent::MOUNT_WORKGROUP = "MOUNT_WORKGROUP";
const std::string WebContent::PHOTO_MOUNT = "PHOTO_MOUNT";
const std::string WebContent::PHOTO_WRITE_LASER_IMAGES = "PHOTO_WRITE_LASER_IMAGES";
const std::string WebContent::MOUNT_INDEX = "MOUNT_INDEX";
const std::string WebContent::GPU_MEMORY = "GPU_MEMORY";
const std::string WebContent::DISABLE_CAMERA_LED = "DISABLE_CAMERA_LED";
const std::string WebContent::ENABLE_EXPERIMENTAL = "ENABLE_EXPERIMENTAL";
const std::string WebContent::RESTORE_DEFAULTS = "RESTORE_DEFAULTS";
const std::string WebContent::WIDTH = "WIDTH";
const std::string WebContent::PIXEL_RADIUS = "PIXEL_RADIUS";
const std::string WebContent::ROTATION = "ROTATION";
const std::string WebContent::ENABLE_WEBGL = "ENABLE_WEBGL";
const std::string WebContent::CAMERA_SENSOR = "CAMERA_SENSOR";
const std::string WebContent::ENABLE_POINT_CLOUD_RENDERER = "ENABLE_POINT_CLOUD_RENDERER";
const std::string WebContent::OVERRIDE_FOCAL_LENGTH = "OVERRIDE_FOCAL_LENGTH";
const std::string WebContent::OVERRIDDEN_FOCAL_LENGTH = "OVERRIDDEN_FOCAL_LENGTH";
const std::string WebContent::FLIP_RED_BLUE = "FLIP_RED_BLUE";
const std::string WebContent::CAMERA_ORIENTATION = "CAMERA_ORIENTATION";
const std::string WebContent::MAX_OBJECT_SIZE = "MAX_OBJECT_SIZE";
const std::string WebContent::ID = "id";

}
