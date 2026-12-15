#include <iostream>

#include "../include/NES.h"
#include "../include/Cartridge.h"

Cartridge::Cartridge(const std::string& sFileName)
{
	// iNES Format Header
	struct sHeader
	{
		char name[4];
		uint8_t prg_rom_chunks;
		uint8_t chr_rom_chunks;
		uint8_t mapper1;
		uint8_t mapper2;
		uint8_t prg_ram_size;
		uint8_t tv_system1;
		uint8_t tv_system2;
		char unused[5];
	} header;
	
	std::ifstream ifs;
	ifs.open(sFileName, std::ifstream::binary);
	if (!ifs.is_open())
		return;

	ifs.read((char*)&header, sizeof(sHeader));
	if (!ifs || std::string(header.name, 4) != "NES\x1A")
		return;

	if (header.mapper1 & 0x04)
		ifs.seekg(512, std::ios_base::cur);

	bool bNES20 = (header.mapper2 & 0x0C) == 0x08;

	uint8_t hiMapper = (!bNES20 && (header.unused[1] || header.unused[2] || header.unused[3] || header.unused[4])) ? 0 : (header.mapper2 >> 4);
	nMapperID = (hiMapper << 4) | (header.mapper1 >> 4);
	hw_mirror = (header.mapper1 & 0x01) ? VERTICAL : HORIZONTAL;

	nPRGBanks = header.prg_rom_chunks;
	vPRGMemory.resize(nPRGBanks * 16384);
	ifs.read((char*)vPRGMemory.data(), vPRGMemory.size());

	nCHRBanks = header.chr_rom_chunks;
	vCHRMemory.resize(nCHRBanks ? nCHRBanks * 8192 : 8192);
	if (nCHRBanks)
		ifs.read((char*)vCHRMemory.data(), vCHRMemory.size());

	if (!ifs || nPRGBanks == 0)
		return;

	// Load appropriate mapper
	switch (nMapperID)
	{
	case   0: pMapper = std::make_shared<Mapper_000>(nPRGBanks, nCHRBanks); break;
	case   1: pMapper = std::make_shared<Mapper_001>(nPRGBanks, nCHRBanks); break;
	case   2: pMapper = std::make_shared<Mapper_002>(nPRGBanks, nCHRBanks); break;
	case   3: pMapper = std::make_shared<Mapper_003>(nPRGBanks, nCHRBanks); break;
	case   4: pMapper = std::make_shared<Mapper_004>(nPRGBanks, nCHRBanks); break;
	case  66: pMapper = std::make_shared<Mapper_066>(nPRGBanks, nCHRBanks); break;
	default:
		std::cout << "Unsupported mapper: " << (int)nMapperID << std::endl;
		return;
	}

	bImageValid = true;
}

Cartridge::~Cartridge()
{
}

bool Cartridge::ImageValid()
{
	return bImageValid;
}

MIRROR Cartridge::Mirror()
{
	MIRROR m = pMapper->mirror();
	return m == HARDWARE ? hw_mirror : m;
}

std::shared_ptr<Mapper> Cartridge::GetMapper()
{
	return pMapper;
}

void Cartridge::reset()
{
	if (pMapper != nullptr)
		pMapper->reset();
}

bool Cartridge::cpuRead(uint16_t addr, uint8_t& data)
{
	uint32_t mapped_addr = 0;
	if (pMapper->cpuMapRead(addr, mapped_addr, data))
	{
		if (mapped_addr != MAPPER_HANDLED)
			data = vPRGMemory[mapped_addr % vPRGMemory.size()];
		return true;
	}
	return false;
}

bool Cartridge::cpuWrite(uint16_t addr, uint8_t data)
{
	uint32_t mapped_addr = 0;
	if (pMapper->cpuMapWrite(addr, mapped_addr, data))
	{
		if (mapped_addr != MAPPER_HANDLED)
			vPRGMemory[mapped_addr % vPRGMemory.size()] = data;
		return true;
	}
	return false;
}

bool Cartridge::ppuRead(uint16_t addr, uint8_t& data)
{
	uint32_t mapped_addr = 0;
	if (pMapper->ppuMapRead(addr, mapped_addr))
	{
		data = vCHRMemory[mapped_addr % vCHRMemory.size()];
		return true;
	}
	return false;
}

bool Cartridge::ppuWrite(uint16_t addr, uint8_t data)
{
	uint32_t mapped_addr = 0;
	if (pMapper->ppuMapWrite(addr, mapped_addr))
	{
		vCHRMemory[mapped_addr % vCHRMemory.size()] = data;
		return true;
	}
	return false;
}
