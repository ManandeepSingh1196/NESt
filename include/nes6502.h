#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>

class Bus; 

class nes6502
{

public:
	nes6502();
	~nes6502();

	//Creates a function to connect to the bus
	void ConnectBus(Bus *n) { bus = n; }	//Create a pointer to the bus and set the member variable bus to the pointer

public:

	//Addressing Modes of the input instructions 
	uint8_t IMP();	uint8_t IMM();
	uint8_t ZP0();	uint8_t ZPX();
	uint8_t ZPY();	uint8_t REL();
	uint8_t ABS();	uint8_t ABX();
	uint8_t ABY();	uint8_t IND();
	uint8_t IZX();	uint8_t IZY();

	//All legal opcodes implemented in the 6502
	uint8_t ADC();	uint8_t AND();	uint8_t ASL();	uint8_t BCC();
	uint8_t BCS();	uint8_t BEQ();	uint8_t BIT();	uint8_t BMI();
	uint8_t BNE();	uint8_t BPL();	uint8_t BRK();	uint8_t BVC();
	uint8_t BVS();	uint8_t CLC();	uint8_t CLD();	uint8_t CLI();
	uint8_t CLV();	uint8_t CMP();	uint8_t CPX();	uint8_t CPY();
	uint8_t DEC();	uint8_t DEX();	uint8_t DEY();	uint8_t EOR();
	uint8_t INC();	uint8_t INX();	uint8_t INY();	uint8_t JMP();
	uint8_t JSR();	uint8_t LDA();	uint8_t LDX();	uint8_t LDY();
	uint8_t LSR();	uint8_t NOP();	uint8_t ORA();	uint8_t PHA();
	uint8_t PHP();	uint8_t PLA();	uint8_t PLP();	uint8_t ROL();
	uint8_t ROR();	uint8_t RTI();	uint8_t RTS();	uint8_t SBC();
	uint8_t SEC();	uint8_t SED();	uint8_t SEI();	uint8_t STA();
	uint8_t STX();	uint8_t STY();	uint8_t TAX();	uint8_t TAY();
	uint8_t TSX();	uint8_t TXA();	uint8_t TXS();	uint8_t TYA();

	//Illegal opccodes have been represented by this function
		uint8_t XXX() { return 0; }
	

	//Event functions passed externally to the CPU
	void reset();										// Reset Interrupt - Forces CPU into known state
	void irq();											// Interrupt Request - Executes an instruction at a specific location
	void nmi();											// Non-Maskable Interrupt Request - As above, but cannot be disabled
	void clock();										// Perform one clock cycle's worth of updateS

	uint8_t fetch();
	uint8_t fetched = 0x00;

	uint16_t addr_abs = 0x0000;				//Represents the used memory address
	uint16_t addr_rel = 0x0000;				//Represents absolute address of the branch
	uint8_t opcode = 0x00;					//Current instruction byte
	uint8_t cycles = 0;						//Cycle counter to coubnt the remaining cycles
	uint32_t clock_count = 0;				// A global accumulation of the number of clocks

	uint16_t temp = 0x0000;
	
	std::map<uint16_t, std::string> disassemble(uint16_t nStart, uint16_t nStop);
	bool complete();

	//Creating a struct for the instruction sets that input to the 6502
	struct INSTRUCTION {
		std::string name;
		uint8_t(nes6502::*operate)(void) = nullptr;
		uint8_t(nes6502::*addrmode)(void) = nullptr;
		uint8_t cycles = 0;
	};

	//Instruction set stored in the lookup vector	
	std::vector<INSTRUCTION> lookup;


public:

	//Initializing the core registers of the CPU
	uint8_t  a = 0x00;		// Accumulator Register
	uint8_t  x = 0x00;		// X Register
	uint8_t  y = 0x00;		// Y Register
	uint8_t  stkp = 0x00;		// Stack Pointer (points to location on bus)
	uint16_t pc = 0x0000;	// Program Counter
	uint8_t  status = 0x00;		// Status Register


	//Creating an enumeration for all the bits of the status register of the 6502
	//This is publicly accessible from anywhere 
	enum FLAGS6502
	{
		C = (1 << 0),	// Carry Bit
		Z = (1 << 1),	// Zero
		I = (1 << 2),	// Disable Interrupts
		D = (1 << 3),	// Decimal Mode (unused in this implementation, since the NES used a version of the 6502 without the decimal pointer )
		B = (1 << 4),	// Break
		U = (1 << 5),	// Unused
		V = (1 << 6),	// Overflow
		N = (1 << 7),	// Negative
	};

	uint8_t GetFlag(FLAGS6502 f);
	void	SetFlag(FLAGS6502 f, bool v);


private:
	Bus		*bus = nullptr;											//private pointer to the bus
	uint8_t	read(uint16_t addr);									//creating both the read and
	void	write(uint16_t addr, uint8_t data);						//write functions again

	void	push(uint8_t data);
	uint8_t	pop();
	void	writeBack(uint8_t v);
	uint8_t	branch(bool cond);
	uint8_t	compare(uint8_t reg);
	uint8_t	setZN(uint8_t v);
	void	interrupt(uint16_t vector, uint8_t nCycles);

};

