#pragma once
#include <string>
#include <map>

class ConfigLoader
{
public:
	bool loadConfig(const std::string& filename);
	std::string getValue(const std::string& key);

private:
	std::map<std::string, std::string> m_configMap;
};

