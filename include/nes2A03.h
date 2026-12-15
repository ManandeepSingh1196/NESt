#pragma once
#include <cstdint>

class nes2A03
{
public:
	nes2A03();
	~nes2A03();

public:
	void cpuWrite(uint16_t addr, uint8_t data);
	uint8_t cpuRead(uint16_t addr);
	void clock();
	void reset();
	float GetOutputSample();

	bool irq = false;

private:
	struct sEnvelope
	{
		bool start = false;
		bool loop = false;
		bool constant = false;
		uint8_t period = 0;
		uint8_t divider = 0;
		uint8_t decay = 0;

		void clock();
		uint8_t output();
	};

	struct sPulse
	{
		bool enabled = false;
		uint8_t duty = 0;
		uint8_t sequence_pos = 0;
		uint16_t timer_period = 0;
		uint16_t timer = 0;
		uint8_t length = 0;
		sEnvelope env;

		bool sweep_enabled = false;
		uint8_t sweep_period = 0;
		bool sweep_negate = false;
		uint8_t sweep_shift = 0;
		uint8_t sweep_divider = 0;
		bool sweep_reload = false;
		bool ones_complement = false;

		void clockTimer();
		void clockLength();
		void clockSweep();
		uint16_t sweepTarget();
		uint8_t output();
	};

	struct sTriangle
	{
		bool enabled = false;
		bool control = false;
		uint8_t linear_period = 0;
		uint8_t linear_counter = 0;
		bool linear_reload = false;
		uint16_t timer_period = 0;
		uint16_t timer = 0;
		uint8_t sequence_pos = 0;
		uint8_t length = 0;

		void clockTimer();
		void clockLinear();
		void clockLength();
		uint8_t output();
	};

	struct sNoise
	{
		bool enabled = false;
		bool mode = false;
		uint16_t shift = 1;
		uint16_t timer_period = 0;
		uint16_t timer = 0;
		uint8_t length = 0;
		sEnvelope env;

		void clockTimer();
		void clockLength();
		uint8_t output();
	};

	sPulse pulse1;
	sPulse pulse2;
	sTriangle triangle;
	sNoise noise;

	uint32_t frame_clock = 0;
	bool five_step = false;
	bool irq_inhibit = false;

	void quarterFrame();
	void halfFrame();
};
