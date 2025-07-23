#pragma once

#include <boost/asio.hpp>
#include <iostream>
#include <iomanip> 
#include <string>

using namespace std;

// 헤더
constexpr uint8_t ENQ = 0x05;

// 국번
constexpr const char* NUM = "20";

// 명령어
constexpr const char* CMD = "r";

//명령어 타입
constexpr const char* CMD_TYPE = "SS";

// 블록수
constexpr const char* BLOCK_NUM = "01";

// 변수길이
constexpr const char* VAR_LEN = "06";

// 변수이름
constexpr const char* VAR_NAME = "%MW100";

// 테일
constexpr uint8_t EOT = 0x04;

class Serial {
//private:
//	std::string portName;
//	boost::asio::io_context io;
//	boost::asio::serial_port port; 

public:
	Serial();
	~Serial();
	bool sendXGTFrame(unsigned char alertType);

	string createBCC(vector<uint8_t> frame);

	vector<uint8_t> changeASCII(const char* data);
};