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
#include "Lighting.h"
#include "Setup.h"
#include "Gpio.h"

namespace freelss
{
Lighting * Lighting::m_instance = NULL;

Lighting * Lighting::get()
{
	if (Lighting::m_instance == NULL)
	{
		Lighting::m_instance = new Lighting();
	}

	return Lighting::m_instance;
}

void Lighting::release()
{
	delete Lighting::m_instance;
	Lighting::m_instance = NULL;
}

Lighting::Lighting() :
	m_pin(-1),
	m_intensity(0),
	m_running(false)
{
	Setup * setup = Setup::get();
	m_pin = setup->lightingPin;

	if (setup->enableLighting && m_pin >= 0)
	{
		Gpio::get()->setupOutput(m_pin, Gpio::LOW);
		m_running = true;
		m_thread = std::thread(&Lighting::pwmLoop, this);
	}
}

Lighting::~Lighting()
{
	m_running = false;
	if (m_thread.joinable())
	{
		m_thread.join();
	}

	if (m_pin >= 0 && Setup::get()->enableLighting)
	{
		Gpio::get()->write(m_pin, Gpio::LOW);
	}
}

void Lighting::pwmLoop()
{
	// 100 Hz software PWM, same range as the former wiringPi softPwm (0-100)
	const unsigned PERIOD_US = 10000;
	Gpio * gpio = Gpio::get();
	int lastLevel = -1;

	while (m_running)
	{
		int intensity = m_intensity;

		if (intensity <= 0 || intensity >= 100)
		{
			int level = intensity >= 100 ? Gpio::HIGH : Gpio::LOW;
			if (level != lastLevel)
			{
				gpio->write(m_pin, level);
				lastLevel = level;
			}
			::usleep(PERIOD_US);
			continue;
		}

		unsigned onTime = (PERIOD_US * intensity) / 100;
		gpio->write(m_pin, Gpio::HIGH);
		::usleep(onTime);
		gpio->write(m_pin, Gpio::LOW);
		::usleep(PERIOD_US - onTime);
		lastLevel = Gpio::LOW;
	}
}

void Lighting::setIntensity(int intensity)
{
	if (intensity >= 0 && intensity <= 100)
	{
		m_intensity = intensity;
	}
}

int Lighting::getIntensity() const
{
	return m_intensity;
}

}
