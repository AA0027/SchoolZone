#pragma once
#include <windows.h>
#include <string>


class SerialPortHandler
{
public:
	SerialPortHandler(const std::wstring& portName, DWORD baudRate);
	~SerialPortHandler();

	// 시리얼포트 초기화
	bool init();

	// XGT Frame 송신
	bool sendXGTFrame(unsigned char alertType);

private:
	HANDLE m_handle;
	std::wstring m_portName;
	DWORD m_baudRate;

	void showErrorMessage(DWORD error);
	std::string wstringToUtf8(const std::wstring& wstr);
};

