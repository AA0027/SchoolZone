#include "SerialPortHandler.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <codecvt>


SerialPortHandler::SerialPortHandler(const std::wstring& portName, DWORD baudRate)
	: m_handle(INVALID_HANDLE_VALUE), m_portName(portName), m_baudRate(baudRate)
{
}

SerialPortHandler::~SerialPortHandler()
{
	if (m_handle != INVALID_HANDLE_VALUE)
	{
		CloseHandle(m_handle);
	}
}

bool SerialPortHandler::init()
{
	std::cout << "시리얼 연결 시작" << std::endl;

	m_handle = CreateFile(
		m_portName.c_str(),
		GENERIC_WRITE,
		0,
		NULL,
		OPEN_EXISTING,
		0,
		NULL);

	if (m_handle == INVALID_HANDLE_VALUE)
	{
		DWORD error = GetLastError();
		showErrorMessage(error);
		return false;
	}

	std::string utf8_PortName = wstringToUtf8(m_portName);
	std::cout << "시리얼 포트 열기 성공: " << utf8_PortName << std::endl;

	DCB dcbSerialParams = {};
	dcbSerialParams.DCBlength = sizeof(dcbSerialParams);

	if (!GetCommState(m_handle, &dcbSerialParams))
	{
		std::cerr << "시리얼 포트 상태 읽기 실패" << std::endl;
		CloseHandle(m_handle);
		m_handle = INVALID_HANDLE_VALUE;
		return false;
	}

	dcbSerialParams.BaudRate = m_baudRate;
	dcbSerialParams.ByteSize = 8;
	dcbSerialParams.StopBits = ONESTOPBIT;
	dcbSerialParams.Parity = NOPARITY;

	if (!SetCommState(m_handle, &dcbSerialParams))
	{
		std::cerr << "시리얼 포트 설정 실패" << std::endl;
		CloseHandle(m_handle);
		m_handle = INVALID_HANDLE_VALUE;
		return false;
	}

	std::cout << "시리얼 포트 초기화 완료:" << utf8_PortName << std::endl;
	return true;
}

bool SerialPortHandler::sendXGTFrame(unsigned char alertType)
{
	// 핸들 유효성 체크
	if (m_handle == INVALID_HANDLE_VALUE) {
		std::cerr << "핸들이 유효하지 않음" << std::endl;
		if (!init()) {
			std::cerr << "핸들 재연결 실패" << std::endl;
			
			// 포트 닫기
			CloseHandle(m_handle);
			return false;
		}
	}

	unsigned char fullFrame[2];
	switch (alertType)
	{
	case 0:	// None
		fullFrame[0] = 0x00; fullFrame[1] = 0x00;
		break;
	case 1:	// Caution
		fullFrame[0] = 0x00; fullFrame[1] = 0x01;
		break;
	case 2:	// Warning
		fullFrame[0] = 0x00; fullFrame[1] = 0x02;
		break;
	default:
		std::cerr << "Invalid AlertType" << std::endl;

		// 포트 닫기
		CloseHandle(m_handle);
		return false;
	}

	// 송신
	DWORD bytesWritten = 0;
	if (!WriteFile(m_handle, fullFrame, sizeof(fullFrame), &bytesWritten, NULL))
	{
		DWORD error = GetLastError();
		showErrorMessage(error);

		// 자주 나타나는 에러 코드 예:
		// 2 : 파일(핸들) 없음
		// 5 : 접근 거부 (포트 다른 곳에서 점유)
		// 995 : 비동기 작업 종료
		if (error == ERROR_ACCESS_DENIED)
		{
			std::cerr << "핸들 접근 거부(에러5) 발생, 재연결 시도" << std::endl;

			CloseHandle(m_handle);
			m_handle = INVALID_HANDLE_VALUE;

			// 재연결 로직 호출
			if (!init()) {
				DWORD error = GetLastError();
				showErrorMessage(error);

				// 포트 닫기
				CloseHandle(m_handle);
				return false;
			}

			// 버퍼 재구성 후 다시 전송
			unsigned char retryFrame[2];
			switch (alertType) {
			case 0: retryFrame[0] = 0x00; retryFrame[1] = 0x00; break;
			case 1: retryFrame[0] = 0x00; retryFrame[1] = 0x01; break;
			case 2: retryFrame[0] = 0x00; retryFrame[1] = 0x02; break;
			}

			if (!WriteFile(m_handle, retryFrame, sizeof(retryFrame), &bytesWritten, NULL) || bytesWritten != sizeof(retryFrame))
			{
				DWORD error = GetLastError();
				showErrorMessage(error);

				// 포트 닫기
				CloseHandle(m_handle);
				return false;
			}

			FlushFileBuffers(m_handle);

			if (bytesWritten == sizeof(retryFrame))
			{
				std::cout << "XGT Frame 재전송 성공 (AlertType=" << (int)alertType << ")" << std::endl;

				// 포트 닫기
				CloseHandle(m_handle);
				return true;
			}
			else
			{
				std::cerr << "재전송 오류 (송신 길이 불일치)" << std::endl;

				// 포트 닫기
				CloseHandle(m_handle);
				return false;
			}
		}

		// 포트 닫기
		CloseHandle(m_handle);
		return false;
	}

	FlushFileBuffers(m_handle);

	if (bytesWritten == sizeof(fullFrame))
	{
		std::cout << "XGT Frame 전송 성공 (AlertType=" << (int)alertType << ")" << std::endl;

		// 포트 닫기
		CloseHandle(m_handle);
		return true;
	}
	else
	{
		std::cerr << "전송 오류 (송신 길이 불일치)" << std::endl;

		// 포트 닫기
		CloseHandle(m_handle);
		return false;
	}
}

void SerialPortHandler::showErrorMessage(DWORD error)
{
	switch (error) {
	case ERROR_FILE_NOT_FOUND:
		std::cerr << "해당 COM 포트를 찾을 수 없습니다 (장치 미연결 또는 포트 번호 오류, (에러 2))." << std::endl;
		break;
	case ERROR_ACCESS_DENIED:
		std::cerr << "다른 프로세스에서 포트를 사용 중이거나 권한이 없습니다.(에러 5)" << std::endl;
		break;
	case ERROR_GEN_FAILURE:
		std::cerr << "장치가 응답하지 않거나 작동하지 않습니다 (에러 31)." << std::endl;
		std::cerr << " - USB 시리얼 장치가 제대로 연결되었는지 확인하세요.\n"
			" - 드라이버가 설치되어 있는지, 포트 점유 중인 프로그램이 없는지 확인하세요." << std::endl;
		break;
	default:
		std::cerr << "알 수 없는 에러. 코드: " << error << std::endl;
		break;
	}
}

std::string SerialPortHandler::wstringToUtf8(const std::wstring& wstr)
{
	std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
	return conv.to_bytes(wstr);
}