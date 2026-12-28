// SchoolZoneAlarm.cpp : 이 파일에는 'main' 함수가 포함됩니다. 거기서 프로그램 실행이 시작되고 종료됩니다.
//

#include <iostream>
#include <queue>
#include <map>
#include <algorithm>
#include "ConfigLoader.h"
#include "UdpPacketHandler.h"
#include "SerialPortHandler.h"

unsigned char previousAlertType = 0xFF;

int main(int argc, char* argv[])
{
	ConfigLoader config;
	if (!config.loadConfig("config.txt"))
	{
		std::cerr << "설정파일 읽기 실패: config.txt" << std::endl;
		return -1;
	}

	int udpPort = std::stoi(config.getValue("udp_port"));
	std::string serialPortStr = config.getValue("serial_port");
	if (serialPortStr.empty())
	{
		std::cerr << "serial_port 설정 값이 비어 있음!" << std::endl;
		return -1;
	}

	std::wstring serialPortName(serialPortStr.begin(), serialPortStr.end());
	DWORD baudRate = std::stoi(config.getValue("baudrate"));

	const size_t MAX_QUEUE_SIZE = std::stoi(config.getValue("max_queue_size"));

	std::cout << "UDP Port: " << udpPort << std::endl;
	std::wcout << L"Serial Port: " << serialPortName << std::endl;
	std::cout << "Baudrate: " << baudRate << std::endl;
	std::cout << "MAX_QUEUE_SIZE: " << MAX_QUEUE_SIZE << std::endl;

	/// 테스트 모드
	if (argc > 1)
	{
		int alertVal = -1;

		try {
			alertVal = std::stoi(argv[1]);
		}
		catch (...) {
			std::cerr << "잘못된 파라미터입니다. 0, 1, 2 중 하나를 입력하세요.\n";
			return -1;
		}

		if (alertVal < 0 || alertVal > 2) {
			std::cerr << "잘못된 알림 코드입니다. 0(None), 1(Caution), 2(Warning) 중 입력.\n";
			return -1;
		}

		SerialPortHandler serial(serialPortName, baudRate);
		if (!serial.init())
		{
			std::cerr << "시리얼 초기화 실패" << std::endl;
			return -1;
		}

		std::cout << "테스트 모드 실행: AlertType = " << alertVal << std::endl;

		if (!serial.sendXGTFrame(static_cast<unsigned char>(alertVal))) {
			std::cerr << "XGT 전송 실패\n";
			return -1;
		}

		std::cout << "XGT 전송 성공\n";
		return 0;
	}

	std::queue<unsigned char> alertQueue;

	unsigned char previousDecidedAlertType = 0xFF; // 초기값 (없음)

	UdpPacketHandler udpHandler(udpPort);

	if (!udpHandler.init()) {
		return -1;
	}	

	unsigned char recvbuf[1024];

	while (true)
	{
		int len = sizeof(recvbuf);
		if (udpHandler.receivePacket(recvbuf, len))
		{
			if (len >= (PKTLEN_HEADER + PKTLEN_UNEXPECTED_SITUATION_STATUS))
			{
				PktHeader* header = udpHandler.ParseHeader(recvbuf, len - PKTLEN_UNEXPECTED_SITUATION_STATUS);
				
				if (header->PacketType == Type_PacketType::IF_16_Unexpected_Situation_Status_Noti)
				{
					Payload_Unexpected_Situation_Status_Noti* payload = udpHandler.Parse_Unexpected_Situation_Status_Payload(recvbuf + PKTLEN_HEADER, len - PKTLEN_HEADER);

					std::cout << "[수신] PacketType=" << (int)header->PacketType
						<< ", PacketID=" << header->PacketID
						<< ", Alert=" << (int)payload->alert
						<< ", PredictionTime=" << (int)payload->prediction_time
						<< std::endl;

					// TODO: 판단 후 처리
					// Step 1: 큐에 저장
					unsigned char currentAlertType = (unsigned char)payload->alert;

					if ((previousDecidedAlertType == 0xFF || previousDecidedAlertType == (int)Type_Alert::None) && currentAlertType == (int)Type_Alert::Caution)
					{
						std::cout << "AlertType 변화 감지(None->Caution) → PLC로 전송: 이전="
							<< (int)previousDecidedAlertType << ", 현재="
							<< (int)currentAlertType << std::endl;

						SerialPortHandler serialHandler(serialPortName, baudRate);
						if (!serialHandler.init())
						{
							std::cout << "시리얼 연결 실패 - 재연결 시도" << std::endl;

							// 다시 한번 초기화
							serialHandler.init();
						}

						bool result = serialHandler.sendXGTFrame(currentAlertType);
						if (result)
						{
							previousDecidedAlertType = currentAlertType;
						}

						alertQueue = std::queue<unsigned char>();
					}
					else
					{
						alertQueue.push(currentAlertType);

						if (alertQueue.size() >= MAX_QUEUE_SIZE)
						{
							// Step 2: 가장 많은 AlertType 계산
							std::map<unsigned char, int> alertCount;

							std::queue<unsigned char> tempQueue = alertQueue; // 큐 복사 후 순회
							while (!tempQueue.empty())
							{
								unsigned char alertVal = tempQueue.front();
								tempQueue.pop();

								alertCount[alertVal]++;
							}

							// Step 3: 가장 많은 count 찾기
							unsigned char decidedAlertType = 0xFF;
							int maxCount = -1;

							for (auto& pair : alertCount)
							{
								if (pair.second > maxCount)
								{
									maxCount = pair.second;
									decidedAlertType = pair.first;
								}
							}

							std::cout << "현재 결정된 AlertType = " << (int)decidedAlertType
								<< " (count=" << maxCount << ")" << std::endl;

							// Step 4: 변화 감지 후 송신
							if (decidedAlertType != previousDecidedAlertType)
							{
								std::cout << "AlertType 변화 감지 → PLC로 전송: 이전="
									<< (int)previousDecidedAlertType << ", 현재="
									<< (int)decidedAlertType << std::endl;

								SerialPortHandler serialHandler(serialPortName, baudRate);
								if (!serialHandler.init())
								{
									std::cout << "시리얼 연결 실패 - 재연결 시도" << std::endl;

									// 다시 한번 초기화
									serialHandler.init();
								}

								bool result = serialHandler.sendXGTFrame(decidedAlertType);
								if (result)
								{
									previousDecidedAlertType = decidedAlertType;																		
								}								
							}
							else
							{
								std::cout << "AlertType 변화 없음 → 송신 생략" << std::endl;
							}

							alertQueue = std::queue<unsigned char>();
						}
					}
				}				
			}
			else
			{
				std::cout << "패킷 크기 부족 (수신된 길이: " << len << ")" << std::endl;
			}
		}
	}
	return 0;
}