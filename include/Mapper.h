#pragma once
#include<cstdint>

enum MIRROR
{
	HARDWARE,
	HORIZONTAL,
	VERTICAL,
	ONESCREEN_LO,
	ONESCREEN_HI,
};

constexpr uint32_t MAPPER_HANDLED = 0xFFFFFFFF;

class Mapper
{
public: 

	Mapper(uint8_t prgBanks, uint8_t chrBanks);
	virtual ~Mapper();

public :

	// Transform CPU bus address into PRG ROM offset
	virtual bool cpuMapRead(uint16_t addr, uint32_t& mapped_addr, uint8_t& data) = 0;
	virtual bool cpuMapWrite(uint16_t addr, uint32_t& mapped_addr, uint8_t data) = 0;
	// Transform PPU bus address into CHR ROM offset
	virtual bool ppuMapRead(uint16_t addr, uint32_t& mapped_addr) = 0;
	virtual bool ppuMapWrite(uint16_t addr, uint32_t& mapped_addr) = 0;

	virtual void reset() {}
	virtual MIRROR mirror() { return HARDWARE; }

	virtual bool irqState() { return false; }
	virtual void scanline() {}

protected:

	uint8_t nPRGBanks = 0;
	uint8_t nCHRBanks = 0;

};
