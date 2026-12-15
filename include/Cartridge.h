#pragma once
#include<string>
#include<fstream>
#include<vector>
#include<memory>

#include "Mapper.h"

class Cartridge
{
public:

	Cartridge(const std::string& sFileName);
	~Cartridge();


public:

	bool ImageValid();
	MIRROR Mirror();
	std::shared_ptr<Mapper> GetMapper();
	void reset();

private:

	bool bImageValid = false;
	MIRROR hw_mirror = HORIZONTAL;

	uint8_t nMapperID = 0;
	uint8_t nPRGBanks = 0;
	uint8_t nCHRBanks = 0;

	std::vector<uint8_t> vPRGMemory;
	std::vector<uint8_t> vCHRMemory;

	std::shared_ptr<Mapper> pMapper;

public:
	// Communication with Main Bus
	bool cpuRead(uint16_t addr, uint8_t& data);
	bool cpuWrite(uint16_t addr, uint8_t data);

	// Communication with PPU Bus
	bool ppuRead(uint16_t addr, uint8_t& data);
	bool ppuWrite(uint16_t addr, uint8_t data);
};
