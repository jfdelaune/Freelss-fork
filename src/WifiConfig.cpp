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
#include "WifiConfig.h"
#include "Logger.h"

#include <ifaddrs.h>
#include <net/if.h>
#include <sys/wait.h>

namespace freelss
{

WifiConfig * WifiConfig::m_instance = NULL;

WifiConfig * WifiConfig::get()
{
	if (WifiConfig::m_instance == NULL)
	{
		WifiConfig::m_instance = new WifiConfig();
	}

	return WifiConfig::m_instance;
}

void WifiConfig::release()
{
	delete WifiConfig::m_instance;
	WifiConfig::m_instance = NULL;
}

WifiConfig::WifiConfig()
{
	// Do nothing
}

std::string WifiConfig::runCommand(const std::vector<std::string>& args, int * exitCode)
{
	std::string output;
	if (exitCode != NULL)
	{
		*exitCode = -1;
	}

	if (args.empty())
	{
		return output;
	}

	int pipeFds[2];
	if (pipe(pipeFds) != 0)
	{
		throw Exception("Error creating pipe");
	}

	pid_t pid = fork();
	if (pid < 0)
	{
		close(pipeFds[0]);
		close(pipeFds[1]);
		throw Exception("Error forking process");
	}

	if (pid == 0)
	{
		// Child
		dup2(pipeFds[1], STDOUT_FILENO);
		dup2(pipeFds[1], STDERR_FILENO);
		close(pipeFds[0]);
		close(pipeFds[1]);

		std::vector<char *> argv;
		for (size_t i = 0; i < args.size(); i++)
		{
			argv.push_back(const_cast<char *>(args[i].c_str()));
		}
		argv.push_back(NULL);

		execvp(argv[0], &argv[0]);
		_exit(127);
	}

	// Parent
	close(pipeFds[1]);
	char buffer[4096];
	ssize_t count;
	while ((count = read(pipeFds[0], buffer, sizeof(buffer))) > 0)
	{
		output.append(buffer, count);
	}
	close(pipeFds[0]);

	int status = 0;
	waitpid(pid, &status, 0);
	if (exitCode != NULL)
	{
		*exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
	}

	return output;
}

std::vector<std::string> WifiConfig::splitTerse(const std::string& line)
{
	// nmcli -t separates fields with ':' and escapes ':' and '\' with '\'
	std::vector<std::string> fields;
	std::string current;
	for (size_t i = 0; i < line.size(); i++)
	{
		char c = line[i];
		if (c == '\\' && i + 1 < line.size())
		{
			current += line[++i];
		}
		else if (c == ':')
		{
			fields.push_back(current);
			current.clear();
		}
		else
		{
			current += c;
		}
	}
	fields.push_back(current);
	return fields;
}

std::vector<WifiConfig::AccessPoint> WifiConfig::getAccessPoints()
{
	return m_accessPoints;
}

std::string WifiConfig::getStoredAccessPointName()
{
	std::vector<std::string> args;
	args.push_back("nmcli");
	args.push_back("-t");
	args.push_back("-f");
	args.push_back("ACTIVE,SSID");
	args.push_back("dev");
	args.push_back("wifi");

	std::stringstream output(runCommand(args));
	std::string line;
	while (std::getline(output, line))
	{
		std::vector<std::string> fields = splitTerse(line);
		if (fields.size() >= 2 && fields[0] == "yes")
		{
			return fields[1];
		}
	}

	return "";
}

void WifiConfig::scan()
{
	std::vector<std::string> args;
	args.push_back("nmcli");
	args.push_back("-t");
	args.push_back("-f");
	args.push_back("IN-USE,SSID,SECURITY,SIGNAL,DEVICE");
	args.push_back("dev");
	args.push_back("wifi");
	args.push_back("list");
	args.push_back("--rescan");
	args.push_back("yes");

	int exitCode = 0;
	std::string out = runCommand(args, &exitCode);
	if (exitCode != 0)
	{
		ErrorLog << "nmcli scan failed (" << exitCode << "): " << out << Logger::ENDL;
		throw Exception("Unable to scan for WiFi networks (is NetworkManager running?)");
	}

	std::vector<AccessPoint> accessPoints;
	std::set<std::string> seen;
	std::stringstream output(out);
	std::string line;
	while (std::getline(output, line))
	{
		std::vector<std::string> fields = splitTerse(line);
		if (fields.size() < 5 || fields[1].empty())
		{
			continue;
		}

		AccessPoint ap;
		ap.active = TrimString(fields[0]) == "*";
		ap.essid = fields[1];
		ap.encrypted = !fields[2].empty() && fields[2] != "--";
		ap.signal = ToInt(fields[3]);
		ap.interface = fields[4];

		// nmcli lists one line per BSSID, keep the first (strongest) one
		if (seen.insert(ap.essid).second)
		{
			accessPoints.push_back(ap);
		}
	}

	m_accessPoints = accessPoints;
}

std::vector<std::string>  WifiConfig::getAllInterfaces()
{
	std::vector<std::string> interfaces;
	struct if_nameindex * names = if_nameindex();
	if (names != NULL)
	{
		for (struct if_nameindex * it = names; it->if_index != 0 && it->if_name != NULL; it++)
		{
			std::string name = it->if_name;
			if (name != "lo")
			{
				interfaces.push_back(name);
			}
		}
		if_freenameindex(names);
	}

	return interfaces;
}

std::vector<std::string>  WifiConfig::getWifiInterfaces()
{
	std::vector<std::string> wifi;
	std::vector<std::string> all = getAllInterfaces();
	for (size_t i = 0; i < all.size(); i++)
	{
		std::string path = "/sys/class/net/" + all[i] + "/wireless";
		if (access(path.c_str(), F_OK) == 0)
		{
			wifi.push_back(all[i]);
		}
	}

	return wifi;
}

std::string WifiConfig::getIpAddress(const std::string& interface)
{
	std::string address;
	struct ifaddrs * addrs = NULL;
	if (getifaddrs(&addrs) != 0)
	{
		return address;
	}

	for (struct ifaddrs * it = addrs; it != NULL; it = it->ifa_next)
	{
		if (it->ifa_addr != NULL && it->ifa_addr->sa_family == AF_INET && interface == it->ifa_name)
		{
			char buffer[INET_ADDRSTRLEN];
			const struct sockaddr_in * sin = (const struct sockaddr_in *) it->ifa_addr;
			if (inet_ntop(AF_INET, &sin->sin_addr, buffer, sizeof(buffer)) != NULL)
			{
				address = buffer;
				break;
			}
		}
	}

	freeifaddrs(addrs);
	return address;
}

void WifiConfig::connect(const std::string& essid, const std::string& password)
{
	std::vector<std::string> args;
	args.push_back("nmcli");
	args.push_back("dev");
	args.push_back("wifi");
	args.push_back("connect");
	args.push_back(essid);

	if (!password.empty())
	{
		args.push_back("password");
		args.push_back(password);
	}

	InfoLog << "Connecting to WiFi network " << essid << Logger::ENDL;

	int exitCode = 0;
	std::string out = runCommand(args, &exitCode);
	if (exitCode != 0)
	{
		ErrorLog << "nmcli connect failed (" << exitCode << "): " << out << Logger::ENDL;
		throw Exception("Unable to connect to " + essid + ": " + TrimString(out));
	}
}

}
