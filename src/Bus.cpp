#include "../include/NES.h"
#include "../include/Bus.h"


Bus::Bus()
{
	//clearing the RAM
	for (auto& i : cpuRam) i = 0x00;
	controller[0] = controller[1] = 0x00;
	controller_state[0] = controller_state[1] = 0x00;

	//connecting CPU to the Bus
	cpu.ConnectBus(this);
}

Bus::~Bus()
{
}

void Bus::SetSampleFrequency(uint32_t sample_rate)
{
	dAudioTimePerSystemSample = 1.0 / (double)sample_rate;
	dAudioTimePerNESClock = 1.0 / 5369318.0;
}

void Bus::cpuWrite(uint16_t address, uint8_t data)
{
	if (cart->cpuWrite(address, data))
	{

	}
	else if (address >= 0x0000 && address <= 0x1FFF)										//setting up the range of the bus/ram
	{
		cpuRam[address & 0x07FF] = data;
	}
	else if (address >= 0x2000 && address <= 0x3FFF)
	{
		ppu.cpuWrite(address & 0x0007, data);
	}
	else if ((address >= 0x4000 && address <= 0x4013) || address == 0x4015 || address == 0x4017)
	{
		apu.cpuWrite(address, data);
	}
	else if (address == 0x4014)
	{
		dma_page = data;
		dma_addr = 0x00;
		dma_transfer = true;
	}
	else if (address == 0x4016)
	{
		controller_strobe = data & 0x01;
		if (controller_strobe)
		{
			controller_state[0] = controller[0];
			controller_state[1] = controller[1];
		}
	}
}

uint8_t Bus::cpuRead(uint16_t address, bool readOnly)
{	
	uint8_t data = 0x00;

	if (cart->cpuRead(address, data))
	{

	}
	else if (address >= 0x0000 && address <= 0x1FFF)										//setting up the range of the bus/ram
	{
		data = cpuRam[address & 0x07FF];
	}
	else if (address >= 0x2000 && address <= 0x3FFF)
	{
		data = ppu.cpuRead(address & 0x0007, readOnly);
	}
	else if (address == 0x4015)
	{
		data = readOnly ? 0x00 : apu.cpuRead(address);
	}
	else if (address == 0x4016 || address == 0x4017)
	{
		uint8_t i = address & 0x0001;
		if (controller_strobe)
			controller_state[i] = controller[i];
		data = ((controller_state[i] & 0x80) > 0) | 0x40;
		if (!readOnly && !controller_strobe)
			controller_state[i] = (controller_state[i] << 1) | 0x01;
	}

	return data;
}

void Bus::reset()
{
	cart->reset();
	cpu.reset();
	ppu.reset();
	apu.reset();
	nSystemClockCounter = 0;
	dma_page = 0x00;
	dma_addr = 0x00;
	dma_data = 0x00;
	dma_dummy = true;
	dma_transfer = false;
}

bool Bus::clock()
{
	ppu.clock();

	if (nSystemClockCounter % 3 == 0)
	{
		if (dma_transfer)
		{
			if (dma_dummy)
			{
				if (nSystemClockCounter % 2 == 1)
					dma_dummy = false;
			}
			else
			{
				if (nSystemClockCounter % 2 == 0)
				{
					dma_data = cpuRead(dma_page << 8 | dma_addr);
				}
				else
				{
					ppu.pOAM[dma_addr] = dma_data;
					dma_addr++;
					if (dma_addr == 0x00)
					{
						dma_transfer = false;
						dma_dummy = true;
					}
				}
			}
		}
		else
		{
			cpu.clock();
		}

		apu.clock();
	}

	bool bAudioSampleReady = false;
	dAudioTime += dAudioTimePerNESClock;
	if (dAudioTimePerSystemSample > 0.0 && dAudioTime >= dAudioTimePerSystemSample)
	{
		dAudioTime -= dAudioTimePerSystemSample;
		dAudioSample = apu.GetOutputSample();
		bAudioSampleReady = true;
	}

	if (cpu.complete() && !dma_transfer)
	{
		if (ppu.nmi)
		{
			ppu.nmi = false;
			cpu.nmi();
		}
		else if (cart->GetMapper()->irqState() || apu.irq)
		{
			cpu.irq();
		}
	}

	nSystemClockCounter++;
	return bAudioSampleReady;
}

void Bus::insertCartridge(const std::shared_ptr<Cartridge>& cartridge)
{
	// Connects cartridge to both Main Bus and CPU Bus
	this->cart = cartridge;
	ppu.ConnectCartridge(cartridge);
}
