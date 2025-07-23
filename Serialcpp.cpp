#include "Serial.h"

Serial::Serial()
	//: portName("COM1"), io(), port(io) 
{
	
	/*port.open(portName);

	if (port.is_open())
		std::cout << "Serial port : " << portName << " opened successfully: " << portName << std::endl;
	else
		std::cerr << "Failed to open serial port: " << portName << std::endl;

	port.set_option(boost::asio::serial_port_base::baud_rate(9600));
	port.set_option(boost::asio::serial_port_base::stop_bits(boost::asio::serial_port_base::stop_bits::one));
	port.set_option(boost::asio::serial_port_base::parity(boost::asio::serial_port_base::parity::none));
	port.set_option(boost::asio::serial_port_base::flow_control(boost::asio::serial_port_base::flow_control::none));*/

}

Serial::~Serial()
{
	/*if (port.is_open())
	{
		port.close();
	}*/
}

bool Serial::sendXGTFrame(unsigned char alertType)
{
	try
	{

		/*if (!port.is_open())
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
		}*/
		std::vector<uint8_t> frame;
		
		string data;

		switch (alertType)
		{
		case 0: // None
			data = "0003";
			
			break;
		case 1: // Caution
			data = "0001";
			break;
		case 2: // Warning
			data = "0002";
			break;

		default:
			std::cerr << "Invalid alert type: " << (int)alertType << std::endl;
			return false;
		}

		// 헤더
		frame.emplace_back(ENQ);

		// 국번
		vector<uint8_t> num_a = changeASCII(NUM);
		for (auto itr = num_a.begin(); itr != num_a.end(); ++itr)
		{
			frame.emplace_back(*itr);
		}
		// 명령어
		vector<uint8_t> cmd_a = changeASCII(CMD);
		for (auto itr = cmd_a.begin(); itr != cmd_a.end(); ++itr)
		{
			frame.emplace_back(*itr);
		}
		//명령어 타입
		vector<uint8_t> cmd_type_a = changeASCII(CMD_TYPE);
		for (auto itr = cmd_type_a.begin(); itr != cmd_type_a.end(); ++itr)
		{
			frame.emplace_back(*itr);
		}
		// 블록수
		vector<uint8_t> block_num_a = changeASCII(BLOCK_NUM);
		for (auto itr = block_num_a.begin(); itr != block_num_a.end(); ++itr)
		{
			frame.emplace_back(*itr);
		}
		// 변수길이
		vector<uint8_t> var_len_a = changeASCII(VAR_LEN);
		for (auto itr = var_len_a.begin(); itr != var_len_a.end(); ++itr)
		{
			frame.emplace_back(*itr);
		}
		// 변수이름
		vector<uint8_t> var_name_a = changeASCII(VAR_NAME);
		for (auto itr = var_name_a.begin(); itr != var_name_a.end(); ++itr)
		{
			frame.emplace_back(*itr);
		}

		// 데이터
		/*vector<uint8_t> data_a = changeASCII(data.c_str());
		for (auto itr = data_a.begin(); itr != data_a.end(); ++itr)
		{
			frame.emplace_back(*itr);
		}*/

		// 테일
		frame.emplace_back(EOT);


		// BCC 
		string bcc = createBCC(frame);
		vector<uint8_t> bcc_a = changeASCII(bcc.c_str());
		for (auto itr = bcc_a.begin(); itr != bcc_a.end(); ++itr)
		{
			std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(*itr) << " ";
			frame.emplace_back(*itr);
		}

		cout << "";
		
		/*for (auto itr = frame.begin(); itr != frame.end(); ++itr)
		{
			std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(*itr) << " ";
		}*/
		

		//boost::asio::write(port, boost::asio::buffer(frame.data(), frame.size()));

		return true;
	}
	catch (const boost::system::system_error& e)
	{
		std::cerr << "Serial write error: " << e.what() << std::endl;

		return false;
	}

}

vector<uint8_t> Serial::changeASCII(const char* data)
{
	vector<uint8_t> result;
	int len = strlen(data);
	for (int i = 0; i < len; i++)
	{
		result.emplace_back(static_cast<int>(static_cast<uint8_t>(data[i])));
	}
	return result;
}

string Serial::createBCC(vector<uint8_t> frame)
{

	unsigned int sum = 0;

	// ENQ부터 EOT까지 모든 바이트를 더함
	for (uint8_t byte : frame) {
		sum += byte;
	}

	std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(sum & 0xFF) << endl;
	
	
	std::stringstream ss;
	ss << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
		<< static_cast<int>(sum & 0xFF);  // uint8_t는 int로 캐스팅해야 제대로 출력됨

	std::string hexStr = ss.str();  

	cout << "result : " << hexStr << endl;
	return hexStr;
} 