#include "../include/nes2A03.h"

static const uint8_t length_table[32] = {
	10, 254, 20, 2, 40, 4, 80, 6, 160, 8, 60, 10, 14, 12, 26, 14,
	12, 16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30
};

static const uint8_t duty_table[4][8] = {
	{ 0, 1, 0, 0, 0, 0, 0, 0 },
	{ 0, 1, 1, 0, 0, 0, 0, 0 },
	{ 0, 1, 1, 1, 1, 0, 0, 0 },
	{ 1, 0, 0, 1, 1, 1, 1, 1 },
};

static const uint8_t triangle_table[32] = {
	15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
};

static const uint16_t noise_table[16] = {
	4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068
};

nes2A03::nes2A03()
{
	pulse1.ones_complement = true;
}

nes2A03::~nes2A03()
{
}

void nes2A03::sEnvelope::clock()
{
	if (start)
	{
		start = false;
		decay = 15;
		divider = period;
	}
	else if (divider == 0)
	{
		divider = period;
		if (decay > 0) decay--;
		else if (loop) decay = 15;
	}
	else
	{
		divider--;
	}
}

uint8_t nes2A03::sEnvelope::output()
{
	return constant ? period : decay;
}

void nes2A03::sPulse::clockTimer()
{
	if (timer == 0)
	{
		timer = timer_period;
		sequence_pos = (sequence_pos + 1) & 0x07;
	}
	else
	{
		timer--;
	}
}

void nes2A03::sPulse::clockLength()
{
	if (length > 0 && !env.loop) length--;
}

uint16_t nes2A03::sPulse::sweepTarget()
{
	uint16_t change = timer_period >> sweep_shift;
	if (sweep_negate)
		return timer_period - change - (ones_complement ? 1 : 0);
	return timer_period + change;
}

void nes2A03::sPulse::clockSweep()
{
	if (sweep_divider == 0 && sweep_enabled && sweep_shift > 0 && timer_period >= 8 && sweepTarget() <= 0x7FF)
		timer_period = sweepTarget();

	if (sweep_divider == 0 || sweep_reload)
	{
		sweep_divider = sweep_period;
		sweep_reload = false;
	}
	else
	{
		sweep_divider--;
	}
}

uint8_t nes2A03::sPulse::output()
{
	if (length == 0 || timer_period < 8 || sweepTarget() > 0x7FF || !duty_table[duty][sequence_pos])
		return 0;
	return env.output();
}

void nes2A03::sTriangle::clockTimer()
{
	if (timer == 0)
	{
		timer = timer_period;
		if (length > 0 && linear_counter > 0)
			sequence_pos = (sequence_pos + 1) & 0x1F;
	}
	else
	{
		timer--;
	}
}

void nes2A03::sTriangle::clockLinear()
{
	if (linear_reload)
		linear_counter = linear_period;
	else if (linear_counter > 0)
		linear_counter--;

	if (!control)
		linear_reload = false;
}

void nes2A03::sTriangle::clockLength()
{
	if (length > 0 && !control) length--;
}

uint8_t nes2A03::sTriangle::output()
{
	if (timer_period < 2)
		return 7;
	return triangle_table[sequence_pos];
}

void nes2A03::sNoise::clockTimer()
{
	if (timer == 0)
	{
		timer = timer_period;
		uint16_t feedback = (shift & 0x01) ^ ((shift >> (mode ? 6 : 1)) & 0x01);
		shift = (shift >> 1) | (feedback << 14);
	}
	else
	{
		timer--;
	}
}

void nes2A03::sNoise::clockLength()
{
	if (length > 0 && !env.loop) length--;
}

uint8_t nes2A03::sNoise::output()
{
	if (length == 0 || (shift & 0x01))
		return 0;
	return env.output();
}

void nes2A03::quarterFrame()
{
	pulse1.env.clock();
	pulse2.env.clock();
	noise.env.clock();
	triangle.clockLinear();
}

void nes2A03::halfFrame()
{
	pulse1.clockLength();
	pulse2.clockLength();
	triangle.clockLength();
	noise.clockLength();
	pulse1.clockSweep();
	pulse2.clockSweep();
}

void nes2A03::cpuWrite(uint16_t addr, uint8_t data)
{
	sPulse& p = (addr < 0x4004) ? pulse1 : pulse2;

	switch (addr)
	{
	case 0x4000:
	case 0x4004:
		p.duty = data >> 6;
		p.env.loop = data & 0x20;
		p.env.constant = data & 0x10;
		p.env.period = data & 0x0F;
		break;
	case 0x4001:
	case 0x4005:
		p.sweep_enabled = data & 0x80;
		p.sweep_period = (data >> 4) & 0x07;
		p.sweep_negate = data & 0x08;
		p.sweep_shift = data & 0x07;
		p.sweep_reload = true;
		break;
	case 0x4002:
	case 0x4006:
		p.timer_period = (p.timer_period & 0x0700) | data;
		break;
	case 0x4003:
	case 0x4007:
		p.timer_period = (p.timer_period & 0x00FF) | ((data & 0x07) << 8);
		if (p.enabled) p.length = length_table[data >> 3];
		p.sequence_pos = 0;
		p.env.start = true;
		break;
	case 0x4008:
		triangle.control = data & 0x80;
		triangle.linear_period = data & 0x7F;
		break;
	case 0x400A:
		triangle.timer_period = (triangle.timer_period & 0x0700) | data;
		break;
	case 0x400B:
		triangle.timer_period = (triangle.timer_period & 0x00FF) | ((data & 0x07) << 8);
		if (triangle.enabled) triangle.length = length_table[data >> 3];
		triangle.linear_reload = true;
		break;
	case 0x400C:
		noise.env.loop = data & 0x20;
		noise.env.constant = data & 0x10;
		noise.env.period = data & 0x0F;
		break;
	case 0x400E:
		noise.mode = data & 0x80;
		noise.timer_period = noise_table[data & 0x0F];
		break;
	case 0x400F:
		if (noise.enabled) noise.length = length_table[data >> 3];
		noise.env.start = true;
		break;
	case 0x4015:
		pulse1.enabled = data & 0x01;
		pulse2.enabled = data & 0x02;
		triangle.enabled = data & 0x04;
		noise.enabled = data & 0x08;
		if (!pulse1.enabled) pulse1.length = 0;
		if (!pulse2.enabled) pulse2.length = 0;
		if (!triangle.enabled) triangle.length = 0;
		if (!noise.enabled) noise.length = 0;
		break;
	case 0x4017:
		five_step = data & 0x80;
		irq_inhibit = data & 0x40;
		if (irq_inhibit) irq = false;
		frame_clock = 0;
		if (five_step)
		{
			quarterFrame();
			halfFrame();
		}
		break;
	}
}

uint8_t nes2A03::cpuRead(uint16_t addr)
{
	uint8_t data = 0x00;
	if (addr == 0x4015)
	{
		data |= (pulse1.length > 0) ? 0x01 : 0x00;
		data |= (pulse2.length > 0) ? 0x02 : 0x00;
		data |= (triangle.length > 0) ? 0x04 : 0x00;
		data |= (noise.length > 0) ? 0x08 : 0x00;
		data |= irq ? 0x40 : 0x00;
		irq = false;
	}
	return data;
}

void nes2A03::clock()
{
	triangle.clockTimer();

	if (frame_clock % 2 == 0)
	{
		pulse1.clockTimer();
		pulse2.clockTimer();
		noise.clockTimer();
	}

	frame_clock++;

	switch (frame_clock)
	{
	case 7457:
		quarterFrame();
		break;
	case 14913:
		quarterFrame();
		halfFrame();
		break;
	case 22371:
		quarterFrame();
		break;
	case 29829:
		if (!five_step)
		{
			quarterFrame();
			halfFrame();
			if (!irq_inhibit) irq = true;
			frame_clock = 0;
		}
		break;
	case 37281:
		quarterFrame();
		halfFrame();
		frame_clock = 0;
		break;
	}
}

void nes2A03::reset()
{
	cpuWrite(0x4015, 0x00);
	cpuWrite(0x4017, 0x00);
	irq = false;
}

float nes2A03::GetOutputSample()
{
	float pulse_sum = pulse1.output() + pulse2.output();
	float pulse_out = pulse_sum == 0 ? 0.0f : 95.88f / (8128.0f / pulse_sum + 100.0f);

	float tnd = triangle.output() / 8227.0f + noise.output() / 12241.0f;
	float tnd_out = tnd == 0 ? 0.0f : 159.79f / (1.0f / tnd + 100.0f);

	return pulse_out + tnd_out;
}
