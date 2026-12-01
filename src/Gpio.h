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

#include "CriticalSection.h"

namespace freelss
{

/**
 * GPIO access through the Linux GPIO character device (uAPI v2).
 *
 * This replaces wiringPi, which is no longer shipped with Raspberry Pi OS.
 * It works on every Raspberry Pi model (including the Pi 5 and its RP1 chip)
 * without any external library.  Pin numbers are BCM / GPIO numbers
 * (the "GPIOxx" names printed on pinout diagrams), not wiringPi numbers.
 *
 * When no GPIO chip is available (desktop PC, container, ...) every call is
 * a no-op so the rest of the application can still run.
 */
class Gpio
{
public:
	static constexpr int LOW = 0;
	static constexpr int HIGH = 1;

	/** Highest BCM pin number exposed on the 40 pin header */
	static constexpr int MAX_HEADER_PIN = 27;

	static Gpio * get();
	static void release();

	~Gpio();

	/** Configures the pin as an output and drives it to the given value */
	void setupOutput(int pin, int initialValue);

	/** Writes the value to a pin previously configured with setupOutput */
	void write(int pin, int value);

	/** Releases a single pin */
	void releasePin(int pin);

	/** True if a GPIO chip was found */
	bool isAvailable() const;

	/** Returns a description of the GPIO chip in use */
	std::string getDescription() const;

	/** Converts a legacy wiringPi pin number to a BCM pin number. Returns -1 when unknown. */
	static int wiringPiToBcm(int wiringPiPin);

private:
	Gpio();
	void openChip();

	int m_chipFd;
	std::string m_chipPath;
	std::string m_chipLabel;
	std::map<int, int> m_lineFds;
	CriticalSection m_cs;

	static Gpio * m_instance;
};

}
