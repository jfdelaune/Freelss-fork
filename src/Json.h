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

/** Escapes a string for inclusion in a JSON document (including the quotes) */
inline std::string JsonString(const std::string& in)
{
	std::string out;
	out.reserve(in.size() + 2);
	out += '"';
	for (size_t i = 0; i < in.size(); i++)
	{
		unsigned char c = (unsigned char) in[i];
		switch (c)
		{
		case '"':  out += "\\\""; break;
		case '\\': out += "\\\\"; break;
		case '\n': out += "\\n"; break;
		case '\r': out += "\\r"; break;
		case '\t': out += "\\t"; break;
		default:
			if (c < 0x20)
			{
				char buffer[8];
				snprintf(buffer, sizeof(buffer), "\\u%04x", c);
				out += buffer;
			}
			else
			{
				out += (char) c;
			}
		}
	}
	out += '"';
	return out;
}

/** Minimal JSON object/array builder */
class Json
{
public:
	static Json object() { return Json('{', '}'); }
	static Json array() { return Json('[', ']'); }

	Json& add(const std::string& key, const std::string& value) { return raw(key, JsonString(value)); }
	Json& add(const std::string& key, const char * value) { return raw(key, JsonString(value)); }
	Json& add(const std::string& key, bool value) { return raw(key, value ? "true" : "false"); }
	Json& add(const std::string& key, int value) { return raw(key, std::to_string(value)); }
	Json& add(const std::string& key, long value) { return raw(key, std::to_string(value)); }
	Json& add(const std::string& key, long long value) { return raw(key, std::to_string(value)); }
	Json& add(const std::string& key, unsigned value) { return raw(key, std::to_string(value)); }
	Json& add(const std::string& key, double value) { return raw(key, number(value)); }
	Json& add(const std::string& key, float value) { return raw(key, number(value)); }
	Json& add(const std::string& key, const Json& value) { return raw(key, value.str()); }

	/** Adds a pre-encoded JSON value */
	Json& raw(const std::string& key, const std::string& json)
	{
		separator();
		m_body += JsonString(key);
		m_body += ':';
		m_body += json;
		return *this;
	}

	/** Array element helpers */
	Json& push(const Json& value) { separator(); m_body += value.str(); return *this; }
	Json& push(const std::string& value) { separator(); m_body += JsonString(value); return *this; }
	Json& push(int value) { separator(); m_body += std::to_string(value); return *this; }

	std::string str() const { return m_open + m_body + m_close; }

	static std::string number(double value)
	{
		if (value != value || value > 1e300 || value < -1e300)
		{
			return "null";
		}

		char buffer[64];
		snprintf(buffer, sizeof(buffer), "%.6g", value);
		return buffer;
	}

private:
	Json(char open, char close) : m_open(1, open), m_close(1, close), m_first(true) { }

	void separator()
	{
		if (!m_first)
		{
			m_body += ',';
		}
		m_first = false;
	}

	std::string m_open;
	std::string m_close;
	std::string m_body;
	bool m_first;
};

}
