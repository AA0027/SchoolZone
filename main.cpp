#include <iostream>
#include <cstdint>

void main()
{
	uint8_t k = 0x01;
	uint8_t t = 1;

	std::cout << +static_cast<uint8_t>(k) << std::endl;
	std::cout << +static_cast<uint8_t>(t) << std::endl;
}