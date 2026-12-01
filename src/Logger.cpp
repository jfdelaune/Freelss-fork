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
#include "Logger.h"

namespace freelss
{
Logger InfoLog(stdout, "info");
Logger ErrorLog(stderr, "error");
const char * Logger::ENDL = "\n";
std::mutex Logger::s_mutex;
std::deque<Logger::Entry> Logger::s_recent;

static const size_t MAX_RECENT_ENTRIES = 300;

Logger::Logger(FILE * fp, const char * level) :
	m_fp(fp),
	m_level(level)
{
	// Do nothing
}

void Logger::write(const char * str)
{
	std::lock_guard<std::mutex> lock(s_mutex);

	fputs(str, m_fp);

	for (const char * p = str; *p != '\0'; p++)
	{
		if (*p == '\n')
		{
			// Flush every line so that the output shows up immediately in journalctl
			fflush(m_fp);

			Entry entry;
			entry.time = GetTimeInSeconds();
			entry.level = m_level;
			entry.message = m_line;
			s_recent.push_back(entry);
			while (s_recent.size() > MAX_RECENT_ENTRIES)
			{
				s_recent.pop_front();
			}

			m_line.clear();
		}
		else
		{
			m_line += *p;
		}
	}
}

std::vector<Logger::Entry> Logger::getRecentEntries()
{
	std::lock_guard<std::mutex> lock(s_mutex);
	return std::vector<Entry>(s_recent.begin(), s_recent.end());
}

Logger& Logger::operator << (const std::string& str)
{
	write(str.c_str());
	return *this;
}

Logger& Logger::operator << (const char * str)
{
	write(str);
	return *this;
}

#define FREELSS_LOG_NUMBER(type, fmt) \
Logger& Logger::operator << (type number) \
{ \
	char buffer[64]; \
	snprintf(buffer, sizeof(buffer), fmt, number); \
	write(buffer); \
	return *this; \
}

FREELSS_LOG_NUMBER(unsigned long, "%lu")
FREELSS_LOG_NUMBER(long, "%ld")
FREELSS_LOG_NUMBER(unsigned int, "%u")
FREELSS_LOG_NUMBER(int, "%d")
FREELSS_LOG_NUMBER(unsigned short, "%hu")
FREELSS_LOG_NUMBER(short, "%hd")
FREELSS_LOG_NUMBER(unsigned char, "%hhu")
FREELSS_LOG_NUMBER(char, "%hhd")
FREELSS_LOG_NUMBER(float, "%g")
FREELSS_LOG_NUMBER(double, "%g")

}
