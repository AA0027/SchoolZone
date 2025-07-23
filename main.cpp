#include <iostream>
#include <iomanip>  // std::hex, std::setw, std::setfill
#include <vector>

#include "Serial.h"

int main() {

	Serial serial;
	serial.sendXGTFrame(1); // Example usage with alertType 1 (Caution)

    return 0;
}