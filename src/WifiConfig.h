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
 * Handles Wi-Fi Configuration management.
 *
 * Raspberry Pi OS uses NetworkManager since Bookworm, so this class relies on
 * the "nmcli" command line tool instead of wpa_supplicant.conf / ifup / ifdown.
 */
class WifiConfig
{
public:

	/** Represents a Wifi access point */
	struct AccessPoint
	{
		/** Name of the AP */
		std::string essid;

		/** Name of the interface */
		std::string interface;

		/** Encryption status */
		bool encrypted;

		/** Signal strength 0-100 */
		int signal;

		/** True if currently connected */
		bool active;
	};

	/** Returns the singleton instance */
	static WifiConfig * get();

	/** Releases the singleton instance */
	static void release();

	/** Constructor */
	WifiConfig();

	/** Returns the detected access points (call scan() first) */
	std::vector<WifiConfig::AccessPoint> getAccessPoints();

	/** Returns the name of the network the scanner is connected to */
	std::string getStoredAccessPointName();

	/** Returns a list of all the network interfaces */
	std::vector<std::string> getAllInterfaces();

	/** Returns a list of all the WiFi interfaces */
	std::vector<std::string> getWifiInterfaces();

	/** Returns the IP address of the interface or empty string if it has none */
	std::string getIpAddress(const std::string& interface);

	/** Finds all of the access points in range */
	void scan();

	/** Connects to the given access point and stores the credentials. */
	void connect(const std::string& accessPointName, const std::string& password);

	/** Runs a program without a shell and returns its output. Returns the exit code in exitCode. */
	static std::string runCommand(const std::vector<std::string>& args, int * exitCode = NULL);

private:

	/** Splits a line of "nmcli -t" output */
	static std::vector<std::string> splitTerse(const std::string& line);

	/** The scanned access points */
	std::vector<AccessPoint> m_accessPoints;

	/** The singleton instance */
	static WifiConfig * m_instance;
};

}
