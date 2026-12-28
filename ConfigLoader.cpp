#include "ConfigLoader.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <direct.h>
#include <algorithm> 
#include <cctype>
#include <locale>

static inline void ltrim(std::string &s) 
{
	s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
		return !std::isspace(ch);
	}));
}

static inline void rtrim(std::string &s) 
{
	s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
		return !std::isspace(ch);
	}).base(), s.end());
}

static inline void trim(std::string &s) 
{
	ltrim(s);
	rtrim(s);
}

bool ConfigLoader::loadConfig(const std::string& filename)
{
	std::ifstream file(filename);
	if (!file.is_open())
	{
		std::cerr << "파일 열기 실패: " << filename << std::endl;
		char cwd[1024];
		_getcwd(cwd, sizeof(cwd));  // 현재 경로 출력 (Windows용)
		std::cerr << "현재 실행 디렉토리: " << cwd << std::endl;
		return false;		
	}

	std::string line;
	while (std::getline(file, line))
	{
		std::istringstream is_line(line);
		std::string key;
		if (std::getline(is_line, key, '=')) 
		{
			std::string value;
			if (std::getline(is_line, value)) 
			{
				trim(key);
				trim(value);
				m_configMap[key] = value;
			}
		}		
	}
	return true;
}

std::string ConfigLoader::getValue(const std::string& key)
{
	auto it = m_configMap.find(key);
	if (it != m_configMap.end())
	{
		return it->second;
	}
	return "";
}

