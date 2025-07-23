#include "Serial.h"

Serial::Serial()
	: portName("COM1"), io(), port(io) {
	
	port.open(portName);

	if (port.is_open())
		std::cout << "Serial port : " << portName << " opened successfully: " << portName << std::endl;
	else
		std::cerr << "Failed to open serial port: " << portName << std::endl;

	port.set_option(boost::asio::serial_port_base::baud_rate(9600));
	port.set_option(boost::asio::serial_port_base::stop_bits(boost::asio::serial_port_base::stop_bits::one));
	port.set_option(boost::asio::serial_port_base::parity(boost::asio::serial_port_base::parity::none));
	port.set_option(boost::asio::serial_port_base::flow_control(boost::asio::serial_port_base::flow_control::none));

}

Serial::~Serial()
{
	if (port.is_open())
	{
		port.close();
	}
}

bool Serial::sendXGTFrame(unsigned char alertType)
{
	try
	{

		if (!port.is_open())
		{
			port.open(portName);

			if (port.is_open())
				std::cout << "Serial port : " << portName << " opened successfully: " << portName << std::endl;
			else
				std::cerr << "Failed to open serial port: " << portName << std::endl;

			port.set_option(boost::asio::serial_port_base::baud_rate(9600));
			port.set_option(boost::asio::serial_port_base::stop_bits(boost::asio::serial_port_base::stop_bits::one));
			port.set_option(boost::asio::serial_port_base::parity(boost::asio::serial_port_base::parity::none));
			port.set_option(boost::asio::serial_port_base::flow_control(boost::asio::serial_port_base::flow_control::none));
		}
		std::vector<uint8_t> frame;
		uint8_t data;

		switch (alertType)
		{
		case 0: // None
			data = 0x03;
			break;
		case 1: // Caution
			data = 0x01;
			break;
		case 2: // Warning
			data = 0x02;
			break;

		default:
			std::cerr << "Invalid alert type: " << (int)alertType << std::endl;
			return false;
		}

		std::string ol = "007753";
		frame.emplace_back(ENQ); // Start of Text

		// 국번
		frame.emplace_back(0x30);
		frame.emplace_back(0x30);

		// 명령어
		frame.emplace_back(0x77);
		// 명령어 타입
		frame.emplace_back(0x53);
		frame.emplace_back(0x53);
		// 블록수
		frame.emplace_back(0x30);
		frame.emplace_back(0x31);
		// 변수길이
		frame.emplace_back(0x30);
		frame.emplace_back(0x36);
		// 변수이름
		frame.emplace_back(0x25);
		frame.emplace_back(0x44);
		frame.emplace_back(0x57);
		frame.emplace_back(0x30);
		frame.emplace_back(0x30);
		frame.emplace_back(0x31);

		// 데이터
		frame.emplace_back(0x30);
		frame.emplace_back(0x30);
		frame.emplace_back(0x30);
		frame.emplace_back(data);

		for (auto itr = frame.begin(); itr != frame.end(); ++itr)
		{
			std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(*itr) << " ";
		}
		frame.emplace_back(EOT);

		boost::asio::write(port, boost::asio::buffer(frame.data(), frame.size()));

		return true;
	}
	catch (const boost::system::system_error& e)
	{
		std::cerr << "Serial write error: " << e.what() << std::endl;

		return false;
	}

}

std::vector<uint8_t> Serial::createBCC(const std::string data)
{
	vector<uint8_t> bcc;

	for (const char& c : data) {
		bcc.push_back(static_cast<uint8_t>(c));
	}

	return bcc;
} 