#pragma once

#include <string>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#endif
#include "PacketHeader.h"

class UdpPacketHandler
{
public:
	UdpPacketHandler(int port);
	~UdpPacketHandler();

	bool init();
	bool receivePacket(unsigned char* buffer, int& length);

	PktHeader* ParseHeader(unsigned char *data, int length);
	Payload_Unexpected_Situation_Status_Noti* Parse_Unexpected_Situation_Status_Payload(unsigned char *data, int length);

private:
	int m_socket;
	int m_port;
	struct sockaddr_in m_serverAddr;
};

