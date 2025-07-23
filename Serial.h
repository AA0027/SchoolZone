#pragma once

#include <boost/asio.hpp>
#include <iostream>

using namespace std;

constexpr uint8_t ENQ = 0x05;
constexpr const char* NUM = "20";


constexpr uint8_t EOT = 0x04;

class Serial {
private:
	std::string portName;
	boost::asio::io_context io;
	boost::asio::serial_port port; 

public:
	Serial();
	~Serial();
	bool sendXGTFrame(unsigned char alertType);

	std::vector<uint8_t> createBCC(const std::string data);
};