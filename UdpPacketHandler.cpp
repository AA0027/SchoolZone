#include "UdpPacketHandler.h"
#include <iostream>
#include <cstring>

UdpPacketHandler::UdpPacketHandler(int port) : m_socket(INVALID_SOCKET), m_port(port)
{
}

UdpPacketHandler::~UdpPacketHandler() 
{
	if (m_socket >= INVALID_SOCKET) 
	{
#ifdef _WIN32
		closesocket(m_socket);
#else
		close(m_socket);
#endif		
	}
	WSACleanup();
}

bool UdpPacketHandler::init() 
{
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
	{
		std::cerr << "WSAStartup failed" << std::endl;
		return false;
	}

	m_socket = socket(AF_INET, SOCK_DGRAM, 0);
	if (m_socket == INVALID_SOCKET)
	{
		std::cerr << "socket creation failed" << std::endl;
		return false;
	}

	sockaddr_in servaddr = {};
	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = INADDR_ANY;
	servaddr.sin_port = htons(m_port);

	if (bind(m_socket, (sockaddr*)&servaddr, sizeof(servaddr)) == SOCKET_ERROR)
	{
		std::cerr << "bind failed" << std::endl;
#ifdef _WIN32
		closesocket(m_socket);
#else
		close(m_socket);
#endif	
		m_socket = INVALID_SOCKET;
		return false;
	}

	std::cout << "UDP 서버 초기화 완료. 포트: " << m_port << std::endl;
	return true;
}

bool UdpPacketHandler::receivePacket(unsigned char* buffer, int& length)
{
	sockaddr_in cliaddr = {};
	int cliaddr_len = sizeof(cliaddr);

	int n = recvfrom(m_socket, (char*)buffer, length, 0, (sockaddr*)&cliaddr, &cliaddr_len);
	if (n == SOCKET_ERROR)
	{
		return false;
	}

	length = n;
	return true;
}

PktHeader* UdpPacketHandler::ParseHeader(unsigned char *data, int length)
{
	if (length < PKTLEN_HEADER)
		return nullptr;

	PktHeader* header = new PktHeader();
	memset(header, 0x00, sizeof(PktHeader));
	int offset = 0;

	// packet type
	header->PacketType = (Type_PacketType)data[offset];
	offset += 1;

	// packet id
	memcpy(data + offset, &header->PacketID, sizeof(WORD));
	offset += sizeof(WORD);

	// crc-16
	memcpy(data + offset, &header->CRC16, sizeof(WORD));
	offset += sizeof(WORD);

	// packet len
	memcpy(data + offset, &header->PacketLen, sizeof(WORD));
	offset += sizeof(WORD);

	// fragmentation
	header->FragmentationFlag = data[offset];
	offset += 1;

	// num of fragmentation
	header->NumOfFragmentation = data[offset];
	offset += 1;

	// fragmentation ID
	header->FragmentaionID = data[offset];
	offset += 1;
	
	return header;
}

Payload_Unexpected_Situation_Status_Noti* UdpPacketHandler::Parse_Unexpected_Situation_Status_Payload(unsigned char *data, int length)
{
	if (length < PKTLEN_UNEXPECTED_SITUATION_STATUS)
		return nullptr;

	// ## Payload_Unexpected_Situation_Status_Noti
	Payload_Unexpected_Situation_Status_Noti *regional = new Payload_Unexpected_Situation_Status_Noti();
	memset(regional, 0x00, sizeof(Payload_Unexpected_Situation_Status_Noti));
	int offset = 0;

	// Type_Alert
	regional->alert = (Type_Alert)data[offset];
	offset += 1;

	// Type_PredictionTime
	regional->prediction_time = (Type_PredictionTime)data[offset];
	offset += 1;
	
	return regional;
}