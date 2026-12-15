#include <iostream>

#include "../include/NES.h"

#define OLC_PGE_APPLICATION
#include "../include/olcPixelGameEngine.h"

int main(int argc, char* argv[])
{
	const char* rom = argc > 1 ? argv[1] : "nestest.nes";
	auto cart = std::make_shared<Cartridge>(rom);
	if (!cart->ImageValid())
	{
		std::cout << "Invalid ROM: " << rom << std::endl;
		return 2;
	}

	Bus nes;
	nes.insertCartridge(cart);
	nes.reset();
	nes.cpu.pc = 0xC000;

	int nInstructions = 0;
	while (nInstructions < 10000)
	{
		uint8_t next = nes.cpuRead(nes.cpu.pc, true);
		if (nes.cpu.lookup[next].operate == &nes6502::XXX)
			break;
		nInstructions++;
		do { nes.clock(); } while (!nes.cpu.complete());
		do { nes.clock(); } while (nes.cpu.complete());
	}

	uint8_t official = nes.cpuRead(0x0002, true);
	std::cout << nInstructions << " instructions, stopped at $" << std::hex << nes.cpu.pc << ", result $" << (int)official << std::endl;
	return (nInstructions > 5000 && nInstructions < 10000 && official == 0x00) ? 0 : 1;
}
