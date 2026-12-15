#include <iostream> 
#include <sstream>

#include <vector>

#include <pulse/simple.h>

#include "../include/NES.h"

#define OLC_PGE_APPLICATION
#include "../include/olcPixelGameEngine.h"



class Demo_olc2C02 : public olc::PixelGameEngine
{
public:
	Demo_olc2C02(const std::string& rom) : sRomPath(rom) { sAppName = "NESt"; }

private:
	// The NES
	std::string sRomPath;
	Bus nes;
	std::shared_ptr<Cartridge> cart;
	bool bEmulationRun = true;
	bool bDebugView = false;
	float fResidualTime = 0.0f;

	static constexpr uint32_t nSampleRate = 44100;
	pa_simple* pAudio = nullptr;
	std::vector<float> vSamples;

	uint8_t nSelectedPalette = 0x00;

private:
	// Support Utilities
	std::map<uint16_t, std::string> mapAsm;

	std::string hex(uint32_t n, uint8_t d)
	{
		std::string s(d, '0');
		for (int i = d - 1; i >= 0; i--, n >>= 4)
			s[i] = "0123456789ABCDEF"[n & 0xF];
		return s;
	};

	void DrawRam(int x, int y, uint16_t nAddr, int nRows, int nColumns)
	{
		int nRamX = x, nRamY = y;
		for (int row = 0; row < nRows; row++)
		{
			std::string sOffset = "$" + hex(nAddr, 4) + ":";
			for (int col = 0; col < nColumns; col++)
			{
				sOffset += " " + hex(nes.cpuRead(nAddr, true), 2);
				nAddr += 1;
			}
			DrawString(nRamX, nRamY, sOffset);
			nRamY += 10;
		}
	}

	void DrawCpu(int x, int y)
	{
		std::string status = "STATUS: ";
		DrawString(x, y, "STATUS:", olc::WHITE);
		DrawString(x + 64, y, "N", nes.cpu.status & nes6502::N ? olc::GREEN : olc::RED);
		DrawString(x + 80, y, "V", nes.cpu.status & nes6502::V ? olc::GREEN : olc::RED);
		DrawString(x + 96, y, "-", nes.cpu.status & nes6502::U ? olc::GREEN : olc::RED);
		DrawString(x + 112, y, "B", nes.cpu.status & nes6502::B ? olc::GREEN : olc::RED);
		DrawString(x + 128, y, "D", nes.cpu.status & nes6502::D ? olc::GREEN : olc::RED);
		DrawString(x + 144, y, "I", nes.cpu.status & nes6502::I ? olc::GREEN : olc::RED);
		DrawString(x + 160, y, "Z", nes.cpu.status & nes6502::Z ? olc::GREEN : olc::RED);
		DrawString(x + 178, y, "C", nes.cpu.status & nes6502::C ? olc::GREEN : olc::RED);
		DrawString(x, y + 10, "PC: $" + hex(nes.cpu.pc, 4));
		DrawString(x, y + 20, "A: $" + hex(nes.cpu.a, 2) + "  [" + std::to_string(nes.cpu.a) + "]");
		DrawString(x, y + 30, "X: $" + hex(nes.cpu.x, 2) + "  [" + std::to_string(nes.cpu.x) + "]");
		DrawString(x, y + 40, "Y: $" + hex(nes.cpu.y, 2) + "  [" + std::to_string(nes.cpu.y) + "]");
		DrawString(x, y + 50, "Stack P: $" + hex(nes.cpu.stkp, 4));
	}

	void DrawCode(int x, int y, int nLines)
	{
		auto it_a = mapAsm.find(nes.cpu.pc);
		int nLineY = (nLines >> 1) * 10 + y;
		if (it_a != mapAsm.end())
		{
			DrawString(x, nLineY, (*it_a).second, olc::CYAN);
			while (nLineY < (nLines * 10) + y)
			{
				nLineY += 10;
				if (++it_a != mapAsm.end())
				{
					DrawString(x, nLineY, (*it_a).second);
				}
			}
		}

		it_a = mapAsm.find(nes.cpu.pc);
		nLineY = (nLines >> 1) * 10 + y;
		if (it_a != mapAsm.end())
		{
			while (nLineY > y)
			{
				nLineY -= 10;
				if (--it_a != mapAsm.end())
				{
					DrawString(x, nLineY, (*it_a).second);
				}
			}
		}
	}

	bool OnUserCreate()
	{
		// Load the cartridge
		cart = std::make_shared<Cartridge>(sRomPath);
		if (!cart->ImageValid()) {
			std::cout << "Invalid ROM: " << sRomPath << std::endl;
			return false;  // exits cleanly
		}

		// Insert into NES
		nes.insertCartridge(cart);

		// Extract dissassembly
		mapAsm = nes.cpu.disassemble(0x0000, 0xFFFF);

		// Reset NES
		nes.reset();

		pa_sample_spec spec = { PA_SAMPLE_FLOAT32NE, nSampleRate, 1 };
		pa_buffer_attr attr = { (uint32_t)-1, nSampleRate / 20 * sizeof(float), (uint32_t)-1, (uint32_t)-1, (uint32_t)-1 };
		pAudio = pa_simple_new(nullptr, "NESt", PA_STREAM_PLAYBACK, nullptr, "NES", &spec, nullptr, &attr, nullptr);
		if (pAudio == nullptr)
			std::cout << "No audio output, running silent" << std::endl;
		nes.SetSampleFrequency(nSampleRate);
		return true;
	}

	bool OnUserDestroy()
	{
		if (pAudio != nullptr)
		{
			pa_simple_drain(pAudio, nullptr);
			pa_simple_free(pAudio);
		}
		return true;
	}

	void EmulateFrame()
	{
		vSamples.clear();
		do
		{
			if (nes.clock())
				vSamples.push_back(nes.dAudioSample);
		} while (!nes.ppu.frame_complete);
		nes.ppu.frame_complete = false;

		if (pAudio != nullptr)
			pa_simple_write(pAudio, vSamples.data(), vSamples.size() * sizeof(float), nullptr);
	}

	bool AudioNeedsFrame()
	{
		pa_usec_t latency = pa_simple_get_latency(pAudio, nullptr);
		return latency < 50000;
	}

	void ReadController()
	{
		nes.controller[0] = 0x00;
		nes.controller[0] |= GetKey(olc::Key::X).bHeld ? 0x80 : 0x00;
		nes.controller[0] |= GetKey(olc::Key::Z).bHeld ? 0x40 : 0x00;
		nes.controller[0] |= GetKey(olc::Key::A).bHeld ? 0x20 : 0x00;
		nes.controller[0] |= GetKey(olc::Key::S).bHeld ? 0x10 : 0x00;
		nes.controller[0] |= GetKey(olc::Key::UP).bHeld ? 0x08 : 0x00;
		nes.controller[0] |= GetKey(olc::Key::DOWN).bHeld ? 0x04 : 0x00;
		nes.controller[0] |= GetKey(olc::Key::LEFT).bHeld ? 0x02 : 0x00;
		nes.controller[0] |= GetKey(olc::Key::RIGHT).bHeld ? 0x01 : 0x00;
	}

	bool OnUserUpdate(float fElapsedTime)
	{
		Clear(olc::DARK_BLUE);
		ReadController();

		if (bEmulationRun)
		{
			if (pAudio != nullptr)
			{
				for (int i = 0; i < 4 && AudioNeedsFrame(); i++)
					EmulateFrame();
			}
			else if (fResidualTime > 0.0f)
				fResidualTime -= fElapsedTime;
			else
			{
				fResidualTime += (1.0f / 60.0f) - fElapsedTime;
				EmulateFrame();
			}
		}
		else
		{
			if (GetKey(olc::Key::C).bPressed)
			{

				do { nes.clock(); } while (!nes.cpu.complete());
				
				do { nes.clock(); } while (nes.cpu.complete());
			}


			if (GetKey(olc::Key::F).bPressed)
			{
				do { nes.clock(); } while (!nes.ppu.frame_complete);

				do { nes.clock(); } while (!nes.cpu.complete());

				nes.ppu.frame_complete = false;
			}
		}


		if (GetKey(olc::Key::SPACE).bPressed) bEmulationRun = !bEmulationRun;
		if (GetKey(olc::Key::R).bPressed) nes.reset();

		if (GetKey(olc::Key::P).bPressed) (++nSelectedPalette) &= 0x07;

		if (GetKey(olc::Key::D).bPressed) bDebugView = !bDebugView;

		if (bDebugView)
		{
			DrawCpu(516, 2);
			DrawCode(516, 72, 26);

			const int nSwatchSize = 6;
			for (int p = 0; p < 8; p++)
				for (int s = 0; s < 4; s++)
					FillRect(516 + p * (nSwatchSize * 5) + s * nSwatchSize, 340,
						nSwatchSize, nSwatchSize, nes.ppu.GetColourFromPaletteRam(p, s));

			DrawRect(516 + nSelectedPalette * (nSwatchSize * 5) - 1, 339, (nSwatchSize * 4), nSwatchSize, olc::WHITE);

			DrawSprite(516, 348, &nes.ppu.GetPatternTable(0, nSelectedPalette));
			DrawSprite(648, 348, &nes.ppu.GetPatternTable(1, nSelectedPalette));
		}
		else
		{
			DrawString(516, 2, "SPACE  run/pause");
			DrawString(516, 14, "R      reset");
			DrawString(516, 26, "D      debug view");
			DrawString(516, 38, "C / F  step instr/frame");
			DrawString(516, 58, "Arrows d-pad");
			DrawString(516, 70, "X / Z  A / B");
			DrawString(516, 82, "S / A  Start / Select");
		}

		DrawSprite(0, 0, &nes.ppu.GetScreen(), 2);
		return true;
	}
};





int main(int argc, char* argv[])
{
	Demo_olc2C02 demo(argc > 1 ? argv[1] : "nestest.nes");
	demo.Construct(780, 480, 2, 2);
	demo.Start();
	return 0;
}
