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
#include "Gpio.h"
#include "Logger.h"

#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/gpio.h>

namespace freelss
{

Gpio * Gpio::m_instance = NULL;

Gpio * Gpio::get()
{
	if (m_instance == NULL)
	{
		m_instance = new Gpio();
	}

	return m_instance;
}

void Gpio::release()
{
	delete m_instance;
	m_instance = NULL;
}

Gpio::Gpio() :
	m_chipFd(-1)
{
	openChip();
}

Gpio::~Gpio()
{
	for (std::map<int, int>::iterator it = m_lineFds.begin(); it != m_lineFds.end(); ++it)
	{
		close(it->second);
	}
	m_lineFds.clear();

	if (m_chipFd >= 0)
	{
		close(m_chipFd);
	}
}

void Gpio::openChip()
{
	// Preference order of the chip that drives the 40 pin header.
	// Pi 5 = RP1, Pi 4 = BCM2711, Pi 0-3 = BCM2835
	const char * preferred[] = { "pinctrl-rp1", "pinctrl-bcm2711", "pinctrl-bcm2835", NULL };

	std::string bestPath;
	std::string bestLabel;
	int bestRank = 1000;

	for (int iChip = 0; iChip < 16; iChip++)
	{
		std::string path = "/dev/gpiochip" + ToString(iChip);
		int fd = open(path.c_str(), O_RDWR | O_CLOEXEC);
		if (fd < 0)
		{
			continue;
		}

		struct gpiochip_info info;
		memset(&info, 0, sizeof(info));
		if (ioctl(fd, GPIO_GET_CHIPINFO_IOCTL, &info) == 0)
		{
			std::string label = info.label;
			int rank = 100 + iChip;
			for (int iPref = 0; preferred[iPref] != NULL; iPref++)
			{
				if (label.find(preferred[iPref]) == 0)
				{
					rank = iPref;
					break;
				}
			}

			if (rank < bestRank)
			{
				bestRank = rank;
				bestPath = path;
				bestLabel = label;
			}
		}

		close(fd);
	}

	if (bestPath.empty())
	{
		ErrorLog << "No GPIO chip found, GPIO output is disabled." << Logger::ENDL;
		return;
	}

	m_chipFd = open(bestPath.c_str(), O_RDWR | O_CLOEXEC);
	if (m_chipFd < 0)
	{
		ErrorLog << "Error opening " << bestPath << ": " << strerror(errno) << Logger::ENDL;
		return;
	}

	m_chipPath = bestPath;
	m_chipLabel = bestLabel;
	InfoLog << "Using GPIO chip " << m_chipPath << " (" << m_chipLabel << ")" << Logger::ENDL;
}

void Gpio::setupOutput(int pin, int initialValue)
{
	if (pin < 0)
	{
		return;
	}

	m_cs.enter();
	try
	{
		if (m_chipFd >= 0)
		{
			// Release the line if it was already requested
			std::map<int, int>::iterator it = m_lineFds.find(pin);
			if (it != m_lineFds.end())
			{
				close(it->second);
				m_lineFds.erase(it);
			}

			struct gpio_v2_line_request req;
			memset(&req, 0, sizeof(req));
			req.offsets[0] = (__u32) pin;
			req.num_lines = 1;
			strncpy(req.consumer, "freelss", sizeof(req.consumer) - 1);
			req.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
			req.config.num_attrs = 1;
			req.config.attrs[0].mask = 1;
			req.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
			req.config.attrs[0].attr.values = initialValue ? 1 : 0;

			if (ioctl(m_chipFd, GPIO_V2_GET_LINE_IOCTL, &req) < 0)
			{
				ErrorLog << "Error requesting GPIO" << pin << " as output: " << strerror(errno) << Logger::ENDL;
			}
			else
			{
				m_lineFds[pin] = req.fd;
			}
		}
	}
	catch (...)
	{
		m_cs.leave();
		throw;
	}
	m_cs.leave();
}

void Gpio::write(int pin, int value)
{
	m_cs.enter();

	std::map<int, int>::iterator it = m_lineFds.find(pin);
	if (it != m_lineFds.end())
	{
		struct gpio_v2_line_values values;
		values.mask = 1;
		values.bits = value ? 1 : 0;

		if (ioctl(it->second, GPIO_V2_LINE_SET_VALUES_IOCTL, &values) < 0)
		{
			ErrorLog << "Error writing GPIO" << pin << ": " << strerror(errno) << Logger::ENDL;
		}
	}

	m_cs.leave();
}

void Gpio::releasePin(int pin)
{
	m_cs.enter();

	std::map<int, int>::iterator it = m_lineFds.find(pin);
	if (it != m_lineFds.end())
	{
		close(it->second);
		m_lineFds.erase(it);
	}

	m_cs.leave();
}

bool Gpio::isAvailable() const
{
	return m_chipFd >= 0;
}

std::string Gpio::getDescription() const
{
	if (m_chipFd < 0)
	{
		return "unavailable";
	}

	return m_chipPath + " (" + m_chipLabel + ")";
}

int Gpio::wiringPiToBcm(int wiringPiPin)
{
	// wiringPi numbering for the 40 pin header of all Raspberry Pi models from the B+ onward
	static const int table[] = {
		17, 18, 27, 22, 23, 24, 25, 4,   //  0 - 7
		 2,  3,  8,  7, 10,  9, 11, 14,  //  8 - 15
		15, -1, -1, -1, -1,  5,  6, 13,  // 16 - 23
		19, 26, 12, 16, 20, 21,  0,  1   // 24 - 31
	};

	if (wiringPiPin < 0 || wiringPiPin >= (int)(sizeof(table) / sizeof(table[0])))
	{
		return -1;
	}

	return table[wiringPiPin];
}

}
