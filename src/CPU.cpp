#include <iostream>
#include <sstream>
#include <algorithm>
#include <vannes/CPU.hpp>
#include <vannes/common/nes_assert.hpp>
#include <vannes/common/log.hpp>

CPU::CPU(RAM& _ram, PPU& _ppu): ram {_ram}, ppu {_ppu}{
    VNES_LOG::LOG(VNES_LOG::INFO, "Constructing CPU...");
    power_up();
    //printf("after powerup, PC is (decimal) %u\n", program_counter);
}

void CPU::step(){
    using namespace VNES_LOG;

    //printf("cpu step\n");

    //auto program_counter_before = program_counter;
    //if(program_counter_before == 0x90E6 || program_counter_before == 0x802b){
    //    set_log_level(DEBUG);
    //}

    uint8_t opcode = fetch_instruction();
    LOG(DEBUG, "Fetched opcode 0x%02x from address 0x%04x", opcode, program_counter);
    uint64_t cycles_before = frame_cycles;
    execute_instruction(opcode);
    int cycles_done = frame_cycles - cycles_before; 
    cycles_since_reset += cycles_done;
    LOG(DEBUG, "Opcode consumed %d cycles (%lld this frame)", cycles_done, frame_cycles);
    program_counter++;

    ppu.do_cycles(cycles_done*3);

    //if(ppu.check_nmi()){ // start of vblank
    if(ppu.poll_nmi()){ // start of vblank
        raise_interrupt(false, false);
    }

    if(ppu.frame_done){
        LOG(DEBUG, "Finished frame");
        frame_cycles = 0;
    }
    std::stringstream ss {};
    ss << (OPCODE)opcode;
    //VNES_LOG::LOG(VNES_LOG::DEBUG, "Executing instruction %s", ss.str().c_str());
    //LOG(INFO, "%x  %s  A:%x X:%x Y:%x P:%x SP:%x\n", program_counter, ss.str().c_str(), accumulator, index_X, index_Y, status_as_int(), stack_pointer);
    //printf("%04x  %-8s  A:%02x X:%02x Y:%02x P:%02x SP:%02x\n", program_counter_before, ss.str().c_str(), accumulator, index_X, index_Y, status_as_int(), stack_pointer);

    //uint32_t addr = 0x0180;
    //while(addr <= 0x2000){
    //    uint8_t data = ram.read(addr);
    //    if(true || data == 0x33){ printf("Address 0x%x has value 0x%x\n", addr, data); }
    //    addr += 0x0800;
    //}
    
    //if(program_counter == 0xc6be && program_counter_before == 0xc6bd){
    ////if(program_counter == 0xCED1){
    //    std::cout  << "found" << std::endl;
    //    int d;
    //    std::cin >> d;
    //}

    //set_log_level(WARN);
    //if(program_counter_before == 0x90E6){
    //}
}

inline uint8_t CPU::fetch_instruction(){
    return read_mem(program_counter);
}

inline uint8_t CPU::read_mem(uint16_t addr){
    //if(addr == 0x0180){
    //    printf("Read from 0x0180 (PC is %x)\n", program_counter);
    //    //do 
    //    //{
    //    //} while (std::cin.get() != '\n');
    //}

    switch(addr){
        case 0x2000 ... 0x3FFF: // PPU 
            return ppu.register_read(addr);
            break;
        case 0x4014: // 0x4014 is PPU OAM register
            return ppu.register_read(addr); 
        default:
            return ram.read(addr);
            break;
    }

}

inline void CPU::write_mem(uint16_t addr, uint8_t data){
    //if(addr == 0x0180){
    //    printf("Write to 0x0180 with data %2x (PC is %x)\n", data, program_counter);
    //    do 
    //    {
    //    } while (std::cin.get() != '\n');
    //}

    switch(addr){
        case 0x2000 ... 0x3FFF: // PPU 
            ppu.register_write(addr, data);
            break;
        case 0x4014: // 0x4014 is PPU OAM register
            ppu.register_write(addr, data); 
            break;
        default:
            ram.write(addr, data);
            break;
    }
}

inline void CPU::push_stack(uint8_t data){
    //write_mem(stack_pointer--, data);
    write_mem(0x0100 | static_cast<uint16_t>(stack_pointer--), data);
}

inline uint8_t CPU::pop_stack(){
    //return read_mem(++stack_pointer);
    return read_mem(0x0100 | static_cast<uint16_t>(++stack_pointer));
}

void CPU::write_nmi_vec(uint16_t data){
	VNES_LOG::LOG(VNES_LOG::WARN, "write_nmi_vec(): Check that I'm implemented correctly!");
    write_mem(RAM::VEC_ADDR::NMI_VEC, (uint8_t)data); // LB
    write_mem(RAM::VEC_ADDR::NMI_VEC + 1, (uint8_t)(data >> 8)); // HB
}

uint16_t CPU::read_nmi_vec(){
	VNES_LOG::LOG(VNES_LOG::DEBUG, "read_nmi_vec(): Check that I'm implemented correctly!");
    uint16_t data = 0;
    data |= read_mem(RAM::VEC_ADDR::NMI_VEC + 1); // HB
    data <<= 8;
    data |= read_mem(RAM::VEC_ADDR::NMI_VEC); // LB
    return data;
}

void CPU::write_reset_vec(uint16_t data){
	//VNES_LOG::LOG(VNES_LOG::WARN, "write_reset_vec(): Check that I'm implemented correctly!");
    write_mem(RAM::VEC_ADDR::RESET_VEC, (uint8_t)data); // LB
    write_mem(RAM::VEC_ADDR::RESET_VEC + 1, (uint8_t)(data >> 8)); // HB
}

uint16_t CPU::read_reset_vec(){
    uint16_t data = 0;
    data |= read_mem(RAM::VEC_ADDR::RESET_VEC + 1); // HB
    data <<= 8;
    data |= read_mem(RAM::VEC_ADDR::RESET_VEC); // LB
    return data;
}

void CPU::write_brk_vec(uint16_t data){
	VNES_LOG::LOG(VNES_LOG::WARN, "write_brk_vec(): Check that I'm implemented correctly!");
    write_mem(RAM::VEC_ADDR::BRK_VEC, (uint8_t)data); // LB
    write_mem(RAM::VEC_ADDR::BRK_VEC + 1, (uint8_t)(data >> 8)); // HB
}

uint16_t CPU::read_brk_vec(){
	VNES_LOG::LOG(VNES_LOG::WARN, "read_brk_vec(): Check that I'm implemented correctly!");
    uint16_t data = 0;
    data |= read_mem(RAM::VEC_ADDR::BRK_VEC + 1); // HB
    data <<= 8;
    data |= read_mem(RAM::VEC_ADDR::BRK_VEC); // LB
    return data;
}

void CPU::power_up(){
    // The power-up sequence consumes 8 cycles in actual hardware: 0 to 
    // assert the interrupt disable flag and 2 to load the reset vector 
    // into the program counter. The first program instruction occurs on
    // the 8th cycles when the start-up sequence releases control. The other
    // 5 cyles consist of 2 NOPs and 3 stack operations, although these
    // have no effect as the processor is in a disabled state during start-up.
	VNES_LOG::LOG(VNES_LOG::INFO, "Entered power-up sequence");
    VNES_LOG::LOG(VNES_LOG::DEBUG, "power_up(): Check that I'm implemented right!");
    interrupt_disable_f = 1;
    stack_pointer = 0x00; // reset() will decrement to 0xFD
    set_status_reg(0x24);
    //program_counter = read_reset_vec();
    reset();
    VNES_LOG::LOG(VNES_LOG::DEBUG, "After reset, SP is 0x%x and status reg is 0x%x", stack_pointer, status_as_int());
    VNES_LOG::LOG(VNES_LOG::INFO, "Power-up sequence done");
}

void CPU::reset(){
    VNES_LOG::LOG(VNES_LOG::INFO, "Received reset signal");
    program_counter = read_reset_vec();
    VNES_LOG::LOG(VNES_LOG::INFO, "Loaded RESET Vec to PC. PC is now 0x%x.", program_counter);
    stack_pointer -= 3;
    interrupt_disable_f = 1;
    ppu.reset();
}

//void CPU::engage_reset(){
//	VNES_LOG::LOG(VNES_LOG::INFO, "Engaged reset signal");
//	VNES_LOG::LOG(VNES_LOG::ERROR, "Reset signal is not implemented!");
//}
//
//void CPU::release_reset(){
//	VNES_LOG::LOG(VNES_LOG::INFO, "Releasing reset signal");
//	VNES_LOG::LOG(VNES_LOG::ERROR, "Reset signal is not implemented!");
//}

// Interrupt routines differ for maskable (BRK/IRQ) and non-maskable
// interrupts. However, the return-from-interrupt sequence 
// is the same (see: RTI())
void CPU::raise_interrupt(bool maskable, bool from_instruction = false){
    auto push_program_counter = [this](){
        push_stack(program_counter >> 8);
        push_stack(program_counter);
    };

    if(maskable && CPU::MASKABLE_IRQ && interrupt_disable_f){
        return;
    }

    // since I must have been low for the interrupt
    // and P is stored before I is asserted, 
    // I will always be deasserted by RTI
    push_program_counter();
    uint8_t status = status_as_int();
    if(from_instruction){
        status |= 0x10; // set b flag
    }
    push_stack(status);
    if(maskable){
        program_counter = read_brk_vec();
        program_counter--; // step() will increment when this returns
    }else{
        program_counter = read_nmi_vec();
        // do not need to decrement program_counter since NMIs occur AFTER
        // PC has already been incremented in step(), so the next step() call
        // will execute the first instruction of the the NMI before incrementing
    }
    frame_cycles++;
    interrupt_disable_f = 1;
}

uint8_t CPU::status_as_int(){ 
    //VNES_LOG::LOG(VNES_LOG::WARN, "status_as_int: Check that I'm implemented right!");
    uint8_t status = 0b00100000; // bit 5 is always 1
    if(negative_f)            status |= 0b10000000;
    if(overflow_f)            status |= 0b01000000;
    if(b_flag_f)              status |= 0b00010000;
    if(decimal_f)             status |= 0b00001000;
    if(interrupt_disable_f)   status |= 0b00000100;
    if(zero_f)                status |= 0b00000010;
    if(carry_f)               status |= 0b00000001;
    return status;
}

void CPU::set_status_reg(uint8_t status){
    negative_f          = (status & 0b10000000);
    overflow_f          = (status & 0b01000000);
    b_flag_f            = (status & 0b00010000);
    decimal_f           = (status & 0b00001000);
    interrupt_disable_f = (status & 0b00000100);
    zero_f              = (status & 0b00000010);
    carry_f             = (status & 0b00000001);
}

void CPU::add_cycle_if_page_crossed(uint16_t base_addr, 
                                    uint16_t offset, 
                                    CPU::ADDRESSING_MODE mode,
                                    const AddrModeVec& modes){
    bool check_in_this_mode = (std::find(modes.begin(), modes.end(), mode) != modes.end());
    if(check_in_this_mode){
        uint16_t result_addr = base_addr + offset;
        base_addr &= 0xF0;
        result_addr &= 0xF0;
        if(base_addr != result_addr){
            // page crossed
            frame_cycles++;
        }
    }
}

// TODO: verify that page wrapping / page crossing is implemented correctly
uint16_t CPU::fetch_address(enum ADDRESSING_MODE mode, const AddrModeVec& page_crossing_modes = AddrModeVec{}){
    using namespace VNES_LOG;
    uint16_t addr = 0;
    //uint8_t zpg_ptr = 0; // a pointer into the zero page is sometimes needed
    uint16_t zpg_ptr = 0; // a pointer into the zero page is sometimes needed
    uint16_t ptr = 0; // pointer for INDIRECT
    (void)ptr;
    switch(mode){
        case ACC:
            addr = 0; // The accumulator is not in RAM.
                      // Instructions which work on the accumulator should not attempt to
                      // access RAM
            LOG(ERROR, "Tried to fetch address while in Accumulator mode. This attempt shouldn't happen!\n");
			break;
		case ABS:
            // ABS has low, then high byte of programmer's desired address at PC+1 and PC+2
            addr |= read_mem(++program_counter);
            addr |= ((uint16_t)read_mem(++program_counter) << 8);
			break;
		case ABSX:
            addr |= read_mem(++program_counter);
            addr |= ((uint16_t)read_mem(++program_counter) << 8);
            add_cycle_if_page_crossed(addr, index_X, mode, page_crossing_modes);
            addr += index_X;
			break;
		case ABSY:
            addr |= read_mem(++program_counter);
            addr |= ((uint16_t)read_mem(++program_counter) << 8);
            add_cycle_if_page_crossed(addr, index_Y, mode, page_crossing_modes);
            addr += index_Y;
			break;
		case IMM:
            addr = ++program_counter;
			break;
		case IMPL:
            addr = 0; // Implicit addressing never needs to fetch an address
            LOG(ERROR, "Tried to fetch address while in Implied mode. This attempt shouldn't happen!\n");
			break;
		case IND:
            //zpg_ptr = read_mem(++program_counter);
            //addr |= read_mem(zpg_ptr);
            //addr |= (read_mem(++zpg_ptr) << 8);

            {
            ptr = read_mem(++program_counter);
            ptr |= static_cast<uint16_t>(read_mem(++program_counter)) << 8;
            uint16_t high_addr = (ptr & 0xFF00) | static_cast<uint8_t>(ptr + 1);
            uint16_t low = read_mem(ptr);
            uint16_t high = read_mem(high_addr);
            addr = (high << 8) | low;
            }
			break;
		case INDX:
            zpg_ptr = read_mem(++program_counter);
            zpg_ptr += index_X;
            addr = read_mem(zpg_ptr);
            addr |= (read_mem((zpg_ptr+1) & 0x00FF) << 8);
			break;
		case INDY:
            {
            zpg_ptr = read_mem(++program_counter);
            uint8_t low = read_mem(zpg_ptr);
            uint8_t high = read_mem((zpg_ptr+1) & 0x00FF);
            addr = (static_cast<uint16_t>(high) << 8) | low;
            addr += index_Y;
            }
			break;
		case REL:
            addr = read_mem(++program_counter);
			break;
		case ZPG:
            addr |= read_mem(++program_counter);
			break;
		case ZPGX:
            addr |= read_mem(++program_counter);
            addr += index_X;
            // mod 256 needed?
            addr &= 0x00FF;
			break;
		case ZPGY:
            addr |= read_mem(++program_counter);
            addr += index_Y;
            // mod 256 needed?
            addr &= 0x00FF;
			break;
        default:
            LOG(FATAL, "Tried to fetch address with bad addressing mode! Bad mode was %c", mode);
            VNES_ASSERT(0 && "Unreachable");
            break;
    }
    //if(addr % 0x0800 == 0x0180) { printf("Addr 0x%x mirrors or is 0x0180\n", addr); }
    return addr;
}

// returns cycles passed
int CPU::execute_instruction(uint8_t instruction){
    //using namespace VNES_LOG;
    std::stringstream ss {};
    ss << (OPCODE)instruction;
    VNES_LOG::LOG(VNES_LOG::DEBUG, "Executing instruction %s", ss.str().c_str());
    bool crash_on_illegal_opcode = true;
    switch(instruction){
        /* Load/Store */
        case LDA_INDX:    // Load Accumulator 	N,Z
            LDA(INDX);
            frame_cycles += 6;
            break;
        case LDA_ZPG:    
            LDA(ZPG);
            frame_cycles += 3;
            break;
        case LDA_IMM:    
            LDA(IMM);
            frame_cycles += 2;
            break;
        case LDA_ABS:    
            LDA(ABS);
            frame_cycles += 4;
            break;
        case LDA_INDY:    
            frame_cycles += 5;
            LDA(INDY);
            break;
        case LDA_ZPGX:    
            LDA(ZPGX);
            frame_cycles += 4;
            break;
        case LDA_ABSY:    
            LDA(ABSY);
            frame_cycles += 4;
            break;
        case LDA_ABSX:    
            LDA(ABSX);
            frame_cycles += 4;
            break;
        case LDX_IMM: 	// Load X Register 	    N,Z
            LDX(IMM);
            frame_cycles += 2;
            break;
        case LDX_ZPG: 	
            LDX(ZPG);
            frame_cycles += 3;
            break;
        case LDX_ABS: 	
            LDX(ABS);
            frame_cycles += 4;
            break;
        case LDX_ZPGY: 	
            LDX(ZPGY);
            frame_cycles += 4;
            break;
        case LDX_ABSY: 	
            LDX(ABSY);
            frame_cycles += 4;
            break;
        case LDY_IMM: 	// Load Y Register 	    N,Z
            LDY(IMM);
            frame_cycles += 2;
            break;
        case LDY_ZPG: 	
            LDY(ZPG);
            frame_cycles += 3;
            break;
        case LDY_ABS: 	
            LDY(ABS);
            frame_cycles += 4;
            break;
        case LDY_ZPGX: 	
            LDY(ZPGX);
            frame_cycles += 4;
            break;
        case LDY_ABSX: 	
            LDY(ABSX);
            frame_cycles += 4;
            break;
        case STA_INDX: 	// Store Accumulator 	 
            STA(INDX);
            frame_cycles += 6;
            break;
        case STA_ZPG: 	 	 
            STA(ZPG);
            frame_cycles += 3;
            break;
        case STA_ABS: 	 	 
            STA(ABS);
            frame_cycles += 4;
            break;
        case STA_INDY: 	 	 
            STA(INDY);
            frame_cycles += 6;
            break;
        case STA_ZPGX: 	 	 
            STA(ZPGX);
            frame_cycles += 4;
            break;
        case STA_ABSY: 	 	 
            STA(ABSY);
            frame_cycles += 5;
            break;
        case STA_ABSX: 	 	 
            STA(ABSX);
            frame_cycles += 5;
            break;
        case STX_ZPG: 	// Store X Register 	 
            STX(ZPG);
            frame_cycles += 3;
            break;
        case STX_ABS: 	 	 
            STX(ABS);
            frame_cycles += 4;
            break;
        case STX_ZPGY: 	 	 
            STX(ZPGY);
            frame_cycles += 4;
            break;
        case STY_ZPG: 	// Store Y Register 	 
            STY(ZPG);
            frame_cycles += 3;
            break;
        case STY_ABS: 	 	 
            STY(ABS);
            frame_cycles += 4;
            break;
        case STY_ZPGX: 	 	 
            STY(ZPGX);
            frame_cycles += 4;
            break;

        /* Register Transfers */
        case TAX_IMPL: 	    // Transfer accumulator to X 	N,Z
            TAX();
            frame_cycles += 2;
			break;
        case TAY_IMPL: 	    // Transfer accumulator to Y 	N,Z
            TAY();
            frame_cycles += 2;
			break;
        case TXA_IMPL: 	    // Transfer X to accumulator 	N,Z
            TXA();
            frame_cycles += 2;
			break;
        case TYA_IMPL: 	    // Transfer Y to accumulator 	N,Z
            TYA();
            frame_cycles += 2;
            break;

        /* Stack Operations */
        case TSX_IMPL: 	    // Transfer stack pointer to X 	    N,Z
            TSX();
            frame_cycles += 2;
			break;
        case TXS_IMPL: 	    // Transfer X to stack pointer 	 
            TXS();
            frame_cycles += 2;
			break;
        case PHA_IMPL: 	    // Push accumulator on stack 	 
            PHA();
            frame_cycles += 3;
			break;
        case PHP_IMPL: 	    // Push processor status on stack 	 
            PHP();
            frame_cycles += 3;
			break;
        case PLA_IMPL: 	    // Pull accumulator from stack 	    N,Z
            PLA();
            frame_cycles += 4;
			break;
        case PLP_IMPL: 	    // Pull processor status from stack All
            PLP();
            frame_cycles += 4;
            break;

        /* Logical */
        case AND_INDX: 	    // Logical AND 	            N,Z
            AND(INDX);
            frame_cycles += 6;
            break;
        case AND_ZPG: 	    
            AND(ZPG);
            frame_cycles += 3;
            break;
        case AND_IMM: 	    
            AND(IMM);
            frame_cycles += 2;
            break;
        case AND_ABS: 	    
            AND(ABS);
            frame_cycles += 4;
            break;
        case AND_INDY: 	    
            AND(INDY);
            frame_cycles += 5;
            break;
        case AND_ZPGX: 	    
            AND(ZPGX);
            frame_cycles += 4;
            break;
        case AND_ABSY: 	    
            AND(ABSY);
            frame_cycles += 4;
            break;
        case AND_ABSX: 	    
            AND(ABSX);
            frame_cycles += 4;
            break;
        case EOR_INDX: 	    // Exclusive OR     N,Z
            EOR(INDX);
            frame_cycles += 6;
            break;
        case EOR_ZPG: 	    
            EOR(ZPG);
            frame_cycles += 3;
            break;
        case EOR_IMM: 	    
            EOR(IMM);
            frame_cycles += 2;
            break;
        case EOR_ABS: 	    
            EOR(ABS);
            frame_cycles += 4;
            break;
        case EOR_INDY: 	    
            EOR(INDY);
            frame_cycles += 5;
            break;
        case EOR_ZPGX: 	    
            EOR(ZPGX);
            frame_cycles += 4;
            break;
        case EOR_ABSY: 	    
            frame_cycles += 4;
            EOR(ABSY);
            break;
        case EOR_ABSX: 	    
            EOR(ABSX);
            frame_cycles += 4;
            break;
        case ORA_INDX: 	    // Logical Inclusive OR 	N,Z
            ORA(INDX);
            frame_cycles += 6;
            break;
        case ORA_ZPG: 	    
            ORA(ZPG);
            frame_cycles += 3;
            break;
        case ORA_IMM: 	    
            ORA(IMM);
            frame_cycles += 2;
            break;
        case ORA_ABS: 	    
            ORA(ABS);
            frame_cycles += 4;
            break;
        case ORA_INDY: 	    
            ORA(INDY);
            frame_cycles += 5;
            break;
        case ORA_ZPGX: 	    
            ORA(ZPGX);
            frame_cycles += 4;
            break;
        case ORA_ABSY: 	    
            ORA(ABSY);
            frame_cycles += 4;
            break;
        case ORA_ABSX: 	    
            ORA(ABSX);
            frame_cycles += 4;
            break;
        case BIT_ZPG: 	    // Bit Test 	            N,V,Z
            BIT(ZPG);
            frame_cycles += 3;
            break;
        case BIT_ABS: 	    
            BIT(ABS);
            frame_cycles += 4;
            break;

        /* Arithmetic */
        case ADC_INDX: 	    // Add with Carry 	    N,V,Z,C 
            ADC(INDX);
            frame_cycles += 6;
            break;
        case ADC_ZPG: 	    
            ADC(ZPG);
            frame_cycles += 3;
            break;
        case ADC_IMM: 	    
            ADC(IMM);
            frame_cycles += 2;
            break;
        case ADC_ABS: 	    
            ADC(ABS);
            frame_cycles += 4;
            break;
        case ADC_INDY: 	    
            ADC(INDY);
            frame_cycles += 5;
            break;
        case ADC_ZPGX: 	    
            ADC(ZPGX);
            frame_cycles += 4;
            break;
        case ADC_ABSY: 	    
            ADC(ABSY);
            frame_cycles += 4;
            break;
        case ADC_ABSX: 	    
            ADC(ABSX);
            frame_cycles += 4;
            break;
        case SBC_INDX: 	    // Subtract with Carry 	N,V,Z,C
            SBC(INDX);
            frame_cycles += 6;
            break;
        case SBC_ZPG: 	    
            SBC(ZPG);
            frame_cycles += 3;
            break;
        case SBC_IMM: 	    
            SBC(IMM);
            frame_cycles += 2;
            break;
        case SBC_ABS: 	    
            SBC(ABS);
            frame_cycles += 4;
            break;
        case SBC_INDY: 	    
            SBC(INDY);
            frame_cycles += 5;
            break;
        case SBC_ZPGX: 	    
            SBC(ZPGX);
            frame_cycles += 4;
            break;
        case SBC_ABSY: 	    
            SBC(ABSY);
            frame_cycles += 4;
            break;
        case SBC_ABSX: 	    
            SBC(ABSX);
            frame_cycles += 4;
            break;
        case CMP_INDX: 	    // Compare accumulator 	N,Z,C
            CMP(INDX);
            frame_cycles += 6;
            break;
        case CMP_ZPG: 	    
            CMP(ZPG);
            frame_cycles += 3;
            break;
        case CMP_IMM: 	    
            CMP(IMM);
            frame_cycles += 2;
            break;
        case CMP_ABS: 	    
            CMP(ABS);
            frame_cycles += 4;
            break;
        case CMP_INDY: 	    
            CMP(INDY);
            frame_cycles += 5;
            break;
        case CMP_ZPGX: 	    
            CMP(ZPGX);
            frame_cycles += 4;
            break;
        case CMP_ABSY: 	    
            CMP(ABSY);
            frame_cycles += 4;
            break;
        case CMP_ABSX: 	    
            CMP(ABSX);
            frame_cycles += 4;
            break;
        case CPX_IMM: 	    // Compare X register 	N,Z,C
            CPX(IMM);
            frame_cycles += 2;
            break;
        case CPX_ZPG: 	    
            CPX(ZPG);
            frame_cycles += 3;
            break;
        case CPX_ABS: 	    
            CPX(ABS);
            frame_cycles += 4;
            break;
        case CPY_IMM: 	    // Compare Y register 	N,Z,C
            CPY(IMM);
            frame_cycles += 2;
            break;
        case CPY_ZPG: 	    
            CPY(ZPG);
            frame_cycles += 3;
            break;
        case CPY_ABS: 	    
            CPY(ABS);
            frame_cycles += 4;
            break;

        /* Increments & Decrements */
        case INC_ZPG: 	    // Increment a memory location 	N,Z
            INC(ZPG);
            frame_cycles += 5;
            break;
        case INC_ABS: 	    
            INC(ABS);
            frame_cycles += 6;
            break;
        case INC_ZPGX: 	    
            INC(ZPGX);
            frame_cycles += 6;
            break;
        case INC_ABSX: 	    
            INC(ABSX);
            frame_cycles += 7;
            break;
        case INX_IMPL: 	    // Increment the X register 	N,Z
            INX();
            frame_cycles += 2;
            break;
        case INY_IMPL: 	    // Increment the Y register 	N,Z
            INY();
            frame_cycles += 2;
            break;
        case DEC_ZPG: 	    // Decrement a memory location 	N,Z
            DEC(ZPG);
            frame_cycles += 5;
            break;
        case DEC_ABS: 	    
            DEC(ABS);
            frame_cycles += 6;
            break;
        case DEC_ZPGX: 	    
            DEC(ZPGX);
            frame_cycles += 6;
            break;
        case DEC_ABSX: 	    
            DEC(ABSX);
            frame_cycles += 7;
            break;
        case DEX_IMPL: 	    // Decrement the X register 	N,Z
            DEX();
            frame_cycles += 2;
            break;
        case DEY_IMPL: 	    // Decrement the Y register 	N,Z
            DEY();
            frame_cycles += 2;
            break;

        /* Shifts */
        case ASL_ZPG: 	    // Arithmetic Shift Left 	N,Z,C
            ASL(ZPG);
            frame_cycles += 5;
            break;
        case ASL_ACC: 	    
            ASL_eACC();
            frame_cycles += 2;
            break;
        case ASL_ABS: 	    
            ASL(ABS);
            frame_cycles += 6;
            break;
        case ASL_ZPGX: 	    
            ASL(ZPGX);
            frame_cycles += 6;
            break;
        case ASL_ABSX: 	    
            ASL(ABSX);
            frame_cycles += 7;
            break;
        case LSR_ZPG: 	    // Logical Shift Right 	    N,Z,C
            LSR(ZPG);
            frame_cycles += 5;
            break;
        case LSR_ACC: 	    
            LSR_eACC();
            frame_cycles += 2;
            break;
        case LSR_ABS: 	    
            LSR(ABS);
            frame_cycles += 6;
            break;
        case LSR_ZPGX: 	    
            LSR(ZPGX);
            frame_cycles += 6;
            break;
        case LSR_ABSX: 	    
            LSR(ABSX);
            frame_cycles += 7;
            break;
        case ROL_ZPG: 	    // Rotate Left 	            N,Z,C
            ROL(ZPG);
            frame_cycles += 5;
            break;
        case ROL_ACC: 	    
            ROL_eACC();
            frame_cycles += 2;
            break;
        case ROL_ABS: 	    
            ROL(ABS);
            frame_cycles += 6;
            break;
        case ROL_ZPGX: 	    
            ROL(ZPGX);
            frame_cycles += 6;
            break;
        case ROL_ABSX: 	    
            ROL(ABSX);
            frame_cycles += 7;
            break;
        case ROR_ZPG: 	    // Rotate Right 	        N,Z,C
            ROR(ZPG);
            frame_cycles += 5;
            break;
        case ROR_ACC: 	    
            ROR_eACC();
            frame_cycles += 2;
            break;
        case ROR_ABS: 	    
            frame_cycles += 6;
            ROR(ABS);
            break;
        case ROR_ZPGX: 	    
            ROR(ZPGX);
            frame_cycles += 6;
            break;
        case ROR_ABSX: 	    
            ROR(ABSX);
            frame_cycles += 7;
            break;

        /* Jumps & Calls */
        case JMP_ABS: 	    // Jump to another location 	 
            JMP(ABS);
            frame_cycles += 3;
            break;
        case JMP_IND: 	     	 
            JMP(IND);
            frame_cycles += 5;
            break;
        case JSR_ABS: 	    // Jump to a subroutine 	 
            JSR();
            frame_cycles += 6;
            break;
        case RTS_IMPL: 	    // Return from subroutine 	 
            RTS();
            frame_cycles += 6;
            break;

        /* Branches */
        case BCC_REL: 	    // Branch if carry flag clear 	 
            BCC();
            frame_cycles += 2;
			break;
        case BCS_REL: 	    // Branch if carry flag set 	 
            BCS();
            frame_cycles += 2;
			break;
        case BEQ_REL: 	    // Branch if zero flag set 	 
            BEQ();
            frame_cycles += 2;
			break;
        case BMI_REL: 	    // Branch if negative flag set 	 
            BMI();
            frame_cycles += 2;
			break;
        case BNE_REL: 	    // Branch if zero flag clear 	 
            BNE();
            frame_cycles += 2;
			break;
        case BPL_REL: 	    // Branch if negative flag clear 	 
            BPL();
            frame_cycles += 2;
			break;
        case BVC_REL: 	    // Branch if overflow flag clear 	 
            BVC();
            frame_cycles += 2;
			break;
        case BVS_REL: 	    // Branch if overflow flag set 	 
            BVS();
            frame_cycles += 2;
			break;

        /* Status Flag Changes */
        case CLC_IMPL: 	    // Clear carry flag 	            C
            CLC();
            frame_cycles += 2;
			break;
        case CLD_IMPL: 	    // Clear decimal mode flag 	        D
            CLD();
            frame_cycles += 2;
			break;
        case CLI_IMPL: 	    // Clear interrupt disable flag 	I
            CLI();
            frame_cycles += 2;
			break;
        case CLV_IMPL: 	    // Clear overflow flag 	            V
            CLV();
            frame_cycles += 2;
			break;
        case SEC_IMPL: 	    // Set carry flag 	                C
            SEC();
            frame_cycles += 2;
			break;
        case SED_IMPL: 	    // Set decimal mode flag 	        D
            SED();
            frame_cycles += 2;
			break;
        case SEI_IMPL: 	    // Set interrupt disable flag 	    I
            SEI();
            frame_cycles += 2;
			break;

        /* System Functions */
        case BRK_IMPL: 	    // Force an interrupt 	    B
            BRK();
            frame_cycles += 7;
            break;
        case NOP_IMPL: 	    // No Operation
            NOP();
            frame_cycles += 1;
            break;
        case RTI_IMPL:	    // Return from Interrupt 	All
            RTI();
            frame_cycles += 6;
            break;

        /* Unofficial/Illegal opcodes */
        /* Illegal NOP's */
        case NOP_IMM_ILL0:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMM_ILL1:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMM_ILL2:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMM_ILL3:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMM_ILL4:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPG_ILL0:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPG_ILL1:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPG_ILL2:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPGX_ILL0:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPGX_ILL1:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPGX_ILL2:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPGX_ILL3:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPGX_ILL4:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ZPGX_ILL5:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMPL_ILL0:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMPL_ILL1:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMPL_ILL2:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMPL_ILL3:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMPL_ILL4:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_IMPL_ILL5:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ABS_ILL :
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ABSX_ILL0:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ABSX_ILL1:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ABSX_ILL2:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ABSX_ILL3:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ABSX_ILL4:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case NOP_ABSX_ILL5:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        /* JAM instructions cause the CPU to loop/halt indefinitely */
        case JAM_IMPL_ILL0:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL1:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL2:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL3:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL4:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL5:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL6:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL7:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL8:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL9:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL10:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case JAM_IMPL_ILL11:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        // TODO: compile remaining illegal opcodes 
        /* SLO = ASL combined with ORA */
        case SLO_INDX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SLO_INDY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SLO_ZPG_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SLO_ZPGX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SLO_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SLO_ABS_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SLO_ABSX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        /* RLA = AND combined with ROL */
		case RLA_INDX_ILL:
        	VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
		case RLA_INDY_ILL:
        	VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
		case RLA_ZPG_ILL:
        	VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
		case RLA_ZPGX_ILL:
        	VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
		case RLA_ABSY_ILL:
        	VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
		case RLA_ABS_ILL:
        	VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
		case RLA_ABSX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        /* SRE = LSR combined with EOR */
        case SRE_INDX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SRE_INDY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SRE_ZPG_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SRE_ZPGX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SRE_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SRE_ABS_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SRE_ABSX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        /* RRA = ROR combined with ADC */
        case RRA_INDX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case RRA_INDY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case RRA_ZPG_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case RRA_ZPGX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case RRA_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case RRA_ABS_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case RRA_ABSX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        /* SAX */
        case SAX_INDX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SAX_ZPG_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SAX_ZPGY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SAX_ABS_ILL:

            /* LAX = LDA combined with LDX */
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case LAX_INDX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case LAX_INDY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case LAX_ZPG_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case LAX_ZPGY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case LAX_ABS_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case LAX_ABSY_ILL:

            /* DCP = LDA combined with TSX */
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case DCP_INDX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case DCP_INDY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case DCP_ZPG_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case DCP_ZPGX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case DCP_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case DCP_ABS_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case DCP_ABSX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        /* ISC = INC combined with SBC */
        case ISC_INDX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case ISC_INDY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case ISC_ZPG_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case ISC_ZPGX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case ISC_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case ISC_ABS_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case ISC_ABSX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        /* ANC = AND combined with set C */
        case ANC_IMM_ILL0:
            //VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
            VNES_LOG::LOG(VNES_LOG::WARN, "Executing illegal opcode that happens to have implementation.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
            ANC_ILL();
            frame_cycles += 2;
			break;
        case ANC_IMM_ILL1:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;

        // misc
        case ALR_IMM_ILL:    // ALR = AND combined with LSR
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case ARR_IMM_ILL:    // ARR = AND combined with ROR
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case ANE_IMM_ILL:    // ANE = ANDX combined with AND
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SHA_INDY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SHA_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SHY_ABSX_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SHX_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case TAS_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case LXA_IMM_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case LAS_ABSY_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case SBX_IMM_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
			break;
        case USBC_IMM_ILL:
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to execute unimplemented illegal opcode. Continuing with no effect.");
			VNES_LOG::LOG(VNES_LOG::DEBUG, "Illegal opcode: %4x  %2x  A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, instruction, accumulator, index_X, index_Y, status_as_int(), stack_pointer);
			if(crash_on_illegal_opcode){ 
				VNES_ASSERT(0 && "Illegal opcode");
			}
            break;
        default:
            VNES_LOG::LOG(VNES_LOG::FATAL, "Got unreachable instruction! How is this possible??? Bad instruction was %s\n", instruction);
            break;
    }
    //VNES_LOG::LOG(VNES_LOG::ERROR, "Cycle counting not implemented yet! Returning 1 cycle passed");
    return 0;
} // execute_instruction


void CPU::LDA(enum ADDRESSING_MODE mode){
    accumulator = read_mem(fetch_address(mode, AddrModeVec{ABSX, ABSY, INDY}));
    zero_f      = (accumulator == 0);
    negative_f  = (accumulator & 0b10000000);
}

void CPU::LDX(enum ADDRESSING_MODE mode){
    index_X = read_mem(fetch_address(mode, AddrModeVec{ABSY}));
    zero_f      = (index_X == 0);
    negative_f  = (index_X & 0b10000000);
}

void CPU::LDY(enum ADDRESSING_MODE mode){
    index_Y = read_mem(fetch_address(mode, AddrModeVec{ABSX}));
    zero_f      = (index_Y == 0);
    negative_f  = (index_Y & 0b10000000);
}

void CPU::STA(enum ADDRESSING_MODE mode){
    write_mem(fetch_address(mode), accumulator);
}

void CPU::STX(enum ADDRESSING_MODE mode){
    write_mem(fetch_address(mode), index_X);
}

void CPU::STY(enum ADDRESSING_MODE mode){
    write_mem(fetch_address(mode), index_Y);
}


/* Register Transfers */
void CPU::TAX(){
    index_X = accumulator;
    zero_f      = (index_X == 0);
    negative_f  = (index_X & 0b10000000);
}

void CPU::TAY(){
    index_Y = accumulator;
    zero_f      = (index_Y == 0);
    negative_f  = (index_Y & 0b10000000);
}

void CPU::TXA(){
    accumulator = index_X;
    zero_f      = (accumulator == 0);
    negative_f  = (accumulator & 0b10000000);
}

void CPU::TYA(){
    accumulator = index_Y;
    zero_f      = (accumulator == 0);
    negative_f  = (accumulator & 0b10000000);
}


/* Stack Operations */
void CPU::TSX(){
    index_X = stack_pointer;
    zero_f      = (index_X == 0);
    negative_f  = (index_X & 0b10000000);
}

void CPU::TXS(){
    stack_pointer = index_X;
}

void CPU::PHA(){
    push_stack(accumulator);
}

void CPU::PHP(){
    push_stack(status_as_int() | 0b0011'0000); // set unused bit and b_flag as push occurs, but don't modify the actual register
}

void CPU::PLA(){
    VNES_LOG::LOG(VNES_LOG::Severity::DEBUG, "Am I implemented correctly? What does 'pull accumulator from stack' mean?");
    accumulator = pop_stack();
    zero_f = (accumulator == 0);
    negative_f = (accumulator & 0b10000000);
}

void CPU::PLP(){
    VNES_LOG::LOG(VNES_LOG::Severity::DEBUG, "Am I implemented correctly? What does 'pull processor status from stack' mean?");
    set_status_reg(pop_stack() & 0b11101111); // ignore B flag
}


/* Logical */
void CPU::AND(enum ADDRESSING_MODE mode){
    accumulator = accumulator & read_mem(fetch_address(mode, AddrModeVec{ABSX, ABSY, INDY}));
    zero_f      = (accumulator == 0);
    negative_f  = (accumulator & 0b10000000);
}

void CPU::EOR(enum ADDRESSING_MODE mode){
    accumulator = accumulator ^ read_mem(fetch_address(mode, AddrModeVec{ABSX, ABSY, INDY}));
    zero_f      = (accumulator == 0);
    negative_f  = (accumulator & 0b10000000);
}

void CPU::ORA(enum ADDRESSING_MODE mode){
    accumulator = accumulator | read_mem(fetch_address(mode, AddrModeVec{ABSX, ABSY, INDY}));
    zero_f      = (accumulator == 0);
    negative_f  = (accumulator & 0b10000000);
}

void CPU::BIT(enum ADDRESSING_MODE mode){
    uint8_t val = read_mem(fetch_address(mode));
    uint8_t result = accumulator & val;
    zero_f      = (result == 0);
    negative_f  = (val & 0b10000000);
    overflow_f  = (val & 0b01000000);
}


/* Arithmetic */
void CPU::ADC(enum ADDRESSING_MODE mode){
    uint8_t data = read_mem(fetch_address(mode, AddrModeVec{ABSX, ABSY, INDY}));
    uint16_t result = (uint16_t)data + accumulator + carry_f;
    //printf("data = 0x%2x, accumulator = 0x%2x, carry_f = %d, result = 0x%4x\n", data, accumulator, carry_f, result);
    carry_f     = (result > 0b11111111); 
    overflow_f  = (accumulator ^ result) & (data ^ result) & 0b10000000; // if bit 7 changed from both accumulator and data
    negative_f  = (result & 0b10000000);
    zero_f      = ((uint8_t)result == 0);
    accumulator = (uint8_t)result;
}

void CPU::SBC(enum ADDRESSING_MODE mode){
    uint8_t data = read_mem(fetch_address(mode, AddrModeVec{ABSX, ABSY, INDY}));

    // since we are in sign 2's complement, we can do exactly ADC
    // with the complement of data
    data ^= 0xFF;

    uint16_t result = static_cast<uint16_t>(data) + accumulator + (carry_f ? 1 : 0);
    //printf("in:  data = 0x%02x, accumulator = 0x%02x, carry_f = %d, result = 0x%04x\n", data, accumulator, carry_f, result);
    carry_f     = (result & 0xFF00) ? 1 : 0; // Here, the "carry" bit is the Borrow and should be
                                          // inverted before being stored in carry_f
    overflow_f  = (accumulator ^ result) & (data ^ result) & 0b10000000; // if bit 7 changed from both accumulator and data
    negative_f  = (result & 0b10000000) ? 1 : 0;
    zero_f      = (static_cast<uint8_t>(result) == 0);
    accumulator = static_cast<uint8_t>(result);
    //printf("out: accumulator = 0x%02x, carry_f = %d, overflow_f = %d, negative_f = %d, zero_f = %d\n", accumulator, carry_f, overflow_f, negative_f, zero_f);
}

void CPU::CMP(enum ADDRESSING_MODE mode){
    uint8_t data = read_mem(fetch_address(mode, AddrModeVec{ABSX, ABSY, INDY}));
    zero_f      = (accumulator == data);
    negative_f  = ((accumulator - data) & 0b10000000);
    carry_f     = (accumulator >= data);
}

void CPU::CPX(enum ADDRESSING_MODE mode){
    uint8_t data = read_mem(fetch_address(mode));
    zero_f      = (index_X == data);
    carry_f     = (index_X >= data);
    negative_f  = ((index_X - data) & 0b10000000);
}

void CPU::CPY(enum ADDRESSING_MODE mode){
    uint8_t data = read_mem(fetch_address(mode));
    zero_f      = (index_Y == data);
    negative_f  = ((index_Y - data) & 0b10000000);
    carry_f     = (index_Y >= data);
}


/* Increments & Decrements */
void CPU::INC(enum ADDRESSING_MODE mode){
    uint16_t addr = fetch_address(mode);
    uint8_t data = read_mem(addr);
    data++;
    negative_f  = (data & 0b10000000);
    zero_f      = (data == 0);
    write_mem(addr, data);
}

void CPU::INX(){
    index_X++;
    negative_f  = (index_X & 0b10000000);
    zero_f      = (index_X == 0);
}

void CPU::INY(){
    index_Y++;
    negative_f  = (index_Y & 0b10000000);
    zero_f      = (index_Y == 0);
}

void CPU::DEC(enum ADDRESSING_MODE mode){
    uint16_t addr = fetch_address(mode);
    int8_t data = read_mem(addr); // cast to signed
    data--;
    negative_f  = (data & 0b10000000);
    zero_f      = (data == 0);
    write_mem(addr, data);
}

void CPU::DEX(){
    index_X--;
    negative_f  = (index_X & 0b10000000);
    zero_f      = (index_X == 0);
}

void CPU::DEY(){
    index_Y--;
    negative_f  = (index_Y & 0b10000000);
    zero_f      = (index_Y == 0);
}


/* Shifts */
void CPU::ASL(enum ADDRESSING_MODE mode){
    uint16_t addr = fetch_address(mode);
    uint8_t data = read_mem(addr);;
    carry_f     = (data & 0b10000000); // the top bit is shifted into carry_f
    data = data << 1;
    negative_f  = (data & 0b10000000);
    zero_f      = (data == 0);
    write_mem(addr, data);
}

void CPU::ASL_eACC(){
    carry_f     = (accumulator & 0b10000000); // the top bit is shifted into carry_f
    accumulator = accumulator << 1;
    negative_f  = (accumulator & 0b10000000);
    zero_f      = (accumulator == 0);
}

void CPU::LSR(enum ADDRESSING_MODE mode){
    uint16_t addr = fetch_address(mode);
    uint8_t data = read_mem(addr);;
    carry_f     = (data & 0b00000001); // lowest bit shifts into carry_f
    negative_f  = 0; // result is always positive (bit 7 always 0)
    data = data >> 1; 
    zero_f      = (data == 0);
    write_mem(addr, data);
}

void CPU::LSR_eACC(){
    carry_f     = (accumulator & 0b00000001); // lowest bit shifts into carry_f
    negative_f  = 0; // result is always positive (bit 7 always 0)
    accumulator = accumulator >> 1; 
    zero_f      = (accumulator == 0);
}

void CPU::ROL(enum ADDRESSING_MODE mode){
    uint16_t addr = fetch_address(mode);
    uint8_t data = read_mem(addr);

    bit new_bit0    = carry_f;
    carry_f         = (data & 0b10000000);
    data            = data << 1;
    data            |= new_bit0;

    negative_f  = (data & 0b10000000);
    zero_f      = (data == 0);
    write_mem(addr, data);
}

void CPU::ROL_eACC(){
    bit new_bit0    = carry_f;
    carry_f         = (accumulator & 0b10000000);
    accumulator     = accumulator << 1;
    accumulator     |= new_bit0;

    negative_f  = (accumulator & 0b10000000);
    zero_f      = (accumulator == 0);
}

void CPU::ROR(enum ADDRESSING_MODE mode){
    uint16_t addr = fetch_address(mode);
    uint8_t data = read_mem(addr);

    bit new_carry_f = (data & 0b00000001);
    data = data >> 1;

    if(carry_f) data |= 0b10000000;
    negative_f  = carry_f;
    zero_f      = (data == 0);
    carry_f     = new_carry_f;

    write_mem(addr, data);
}

void CPU::ROR_eACC(){
    bit new_carry_f = (accumulator & 0b00000001);
    accumulator = accumulator >> 1;

    if(carry_f) accumulator |= 0b10000000;
    negative_f  = carry_f;
    zero_f      = (accumulator == 0);
    carry_f     = new_carry_f;
}


/* Jumps & Calls */
void CPU::JMP(enum ADDRESSING_MODE mode){
    program_counter = fetch_address(mode);
    program_counter--; // must bring PC back 1 byte to move from 1 to 0-indexing
                       // step() will increment again after returning
}

void CPU::JSR(){
    push_stack((program_counter + 2) >> 8);
    push_stack(program_counter + 2);

    uint8_t PCL = read_mem(++program_counter);
    uint8_t PCH = read_mem(++program_counter);
    program_counter = ((uint16_t)PCH << 8 | PCL);
    program_counter--; // must bring PC back 1 byte to move from 1 to 0-indexing
}

void CPU::RTS(){
    uint8_t PCL = pop_stack();
    uint8_t PCH = pop_stack();
    program_counter = ((uint16_t)PCH << 8 | PCL);
    // program_counter now points to the last byte of the operand of JSR. 
    // step() will increment program_counter to point at the opcode of the next 
    // instruction after JSR in the caller
}


/* Branches */
void CPU::branch(bit condition){
    if(condition){
        VNES_LOG::LOG(VNES_LOG::DEBUG, "branch(): took branch");
        int8_t rel_addr = static_cast<int8_t>(fetch_address(REL));
        VNES_LOG::LOG(VNES_LOG::DEBUG, "branch(): pc is 0x%4x, relative offset is %d", program_counter, rel_addr);
        frame_cycles++; // add cycle if branch taken
        add_cycle_if_page_crossed(program_counter - 1, rel_addr, REL, AddrModeVec{REL}); // add cycle if branch crosses page
        
        // rel_addr is a signed (2's complement) 8-bit integer denoting the offset
        // from the instruction after the Branch operand
        // ie:          operand (-3) v v next instruction
        //      8000: 00 00 00 00 BCC FD 00
        //                      ^ target
        int32_t pc_signed = static_cast<int32_t>(program_counter);
        pc_signed += static_cast<int32_t>(rel_addr);
        program_counter = static_cast<uint16_t>(pc_signed);
        VNES_LOG::LOG(VNES_LOG::DEBUG, "branch(): program_counter is 0x%4x after branch() (step() will increment 1 byte forward after branch() returns)", program_counter);

    }else{
        VNES_LOG::LOG(VNES_LOG::DEBUG, "branch(): did NOT take branch");
        program_counter++;
    }
}

void CPU::BCC(){
    branch(!carry_f);
}

void CPU::BCS(){
    branch(carry_f);
}

void CPU::BEQ(){
    branch(zero_f);
}

void CPU::BMI(){
    branch(negative_f);
}

void CPU::BNE(){
    branch(!zero_f);
}

void CPU::BPL(){
    branch(!negative_f);
}

void CPU::BVC(){
    branch(!overflow_f);
}

void CPU::BVS(){
    branch(overflow_f);
}


/* Status Flag Changes */
void CPU::CLC(){
    carry_f = 0;
}

void CPU::CLD(){
    decimal_f = 0;
}

void CPU::CLI(){
    interrupt_disable_f = 0;
}

void CPU::CLV(){
    overflow_f = 0;
}

void CPU::SEC(){
    carry_f = 1;
}

void CPU::SED(){
    decimal_f = 1;
}

void CPU::SEI(){
    interrupt_disable_f = 1;
}


/* System Functions */
void CPU::BRK(){
    //VNES_LOG::LOG(VNES_LOG::WARN, "Should BRK() handled the byte after the BRK opcode (byte is 'reason for interrupt/brk')? Investigate this!");
    program_counter += 2;
    raise_interrupt(true, true); // raise as maskable, set B flag
}

void CPU::NOP(){
    // what, you looking for something here?
}

void CPU::RTI(){
    set_status_reg(pop_stack() & (~0x10)); // ignore (clear) B flag when status popped from stack
    uint8_t PCL = (pop_stack());
    uint8_t PCH = pop_stack();
    program_counter = ((uint16_t)PCH << 8) | PCL;
    program_counter--;
}


/* Unofficial/Illegal opcodes */
void CPU::NOP_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::JAM_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::SLO_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::RLA_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::SRE_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::RRA_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::SAX_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::LAX_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::DCP_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::ISC_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::ANC_ILL(){
    accumulator = accumulator & read_mem(fetch_address(IMM, AddrModeVec{ABSX, ABSY, INDY}));
    zero_f      = (accumulator == 0);
    negative_f  = (accumulator & 0b10000000);
    carry_f     = (accumulator & 0b10000000);
}

void CPU::ALR_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::ARR_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::ANE_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::SHA_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::SHY_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::SHX_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::TAS_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::LXA_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::LAS_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::SBX_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

void CPU::USBC_ILL(){
	VNES_ASSERT(0 && "UNIMPLEMENTED ILLEGAL INSTRUCTION");
}

// make ADDRESSING_MODE enums printable
std::ostream& operator<<(std::ostream& out, const CPU::OPCODE value){
    // wow this sucks, but whatever it works and its not very important
    std::string str {};
    switch(value){
        case CPU::LDA_INDX: str = std::string("LDA_INDX"); return out << str;
        case CPU::LDA_ZPG: str = std::string("LDA_ZPG"); return out << str;
        case CPU::LDA_IMM: str = std::string("LDA_IMM"); return out << str;
        case CPU::LDA_ABS: str = std::string("LDA_ABS"); return out << str;
        case CPU::LDA_INDY: str = std::string("LDA_INDY"); return out << str;
        case CPU::LDA_ZPGX: str = std::string("LDA_ZPGX"); return out << str;
        case CPU::LDA_ABSY: str = std::string("LDA_ABSY"); return out << str;
        case CPU::LDA_ABSX: str = std::string("LDA_ABSX"); return out << str;
        case CPU::LDX_IMM: str = std::string("LDX_IMM"); return out << str;
        case CPU::LDX_ZPG: str = std::string("LDX_ZPG"); return out << str;
        case CPU::LDX_ABS: str = std::string("LDX_ABS"); return out << str;
        case CPU::LDX_ZPGY: str = std::string("LDX_ZPGY"); return out << str;
        case CPU::LDX_ABSY: str = std::string("LDX_ABSY"); return out << str;
        case CPU::LDY_IMM: str = std::string("LDY_IMM"); return out << str;
        case CPU::LDY_ZPG: str = std::string("LDY_ZPG"); return out << str;
        case CPU::LDY_ABS: str = std::string("LDY_ABS"); return out << str;
        case CPU::LDY_ZPGX: str = std::string("LDY_ZPGX"); return out << str;
        case CPU::LDY_ABSX: str = std::string("LDY_ABSX"); return out << str;
        case CPU::STA_INDX: str = std::string("STA_INDX"); return out << str;
        case CPU::STA_ZPG: str = std::string("STA_ZPG"); return out << str;
        case CPU::STA_ABS: str = std::string("STA_ABS"); return out << str;
        case CPU::STA_INDY: str = std::string("STA_INDY"); return out << str;
        case CPU::STA_ZPGX: str = std::string("STA_ZPGX"); return out << str;
        case CPU::STA_ABSY: str = std::string("STA_ABSY"); return out << str;
        case CPU::STA_ABSX: str = std::string("STA_ABSX"); return out << str;
        case CPU::STX_ZPG: str = std::string("STX_ZPG"); return out << str;
        case CPU::STX_ABS: str = std::string("STX_ABS"); return out << str;
        case CPU::STX_ZPGY: str = std::string("STX_ZPGY"); return out << str;
        case CPU::STY_ZPG: str = std::string("STY_ZPG"); return out << str;
        case CPU::STY_ABS: str = std::string("STY_ABS"); return out << str;
        case CPU::STY_ZPGX: str = std::string("STY_ZPGX"); return out << str;
        case CPU::TAX_IMPL: str = std::string("TAX_IMPL"); return out << str;
        case CPU::TAY_IMPL: str = std::string("TAY_IMPL"); return out << str;
        case CPU::TXA_IMPL: str = std::string("TXA_IMPL"); return out << str;
        case CPU::TYA_IMPL: str = std::string("TYA_IMPL"); return out << str;
        case CPU::TSX_IMPL: str = std::string("TSX_IMPL"); return out << str;
        case CPU::TXS_IMPL: str = std::string("TXS_IMPL"); return out << str;
        case CPU::PHA_IMPL: str = std::string("PHA_IMPL"); return out << str;
        case CPU::PHP_IMPL: str = std::string("PHP_IMPL"); return out << str;
        case CPU::PLA_IMPL: str = std::string("PLA_IMPL"); return out << str;
        case CPU::PLP_IMPL: str = std::string("PLP_IMPL"); return out << str;
        case CPU::AND_INDX: str = std::string("AND_INDX"); return out << str;
        case CPU::AND_ZPG: str = std::string("AND_ZPG"); return out << str;
        case CPU::AND_IMM: str = std::string("AND_IMM"); return out << str;
        case CPU::AND_ABS: str = std::string("AND_ABS"); return out << str;
        case CPU::AND_INDY: str = std::string("AND_INDY"); return out << str;
        case CPU::AND_ZPGX: str = std::string("AND_ZPGX"); return out << str;
        case CPU::AND_ABSY: str = std::string("AND_ABSY"); return out << str;
        case CPU::AND_ABSX: str = std::string("AND_ABSX"); return out << str;
        case CPU::EOR_INDX: str = std::string("EOR_INDX"); return out << str;
        case CPU::EOR_ZPG: str = std::string("EOR_ZPG"); return out << str;
        case CPU::EOR_IMM: str = std::string("EOR_IMM"); return out << str;
        case CPU::EOR_ABS: str = std::string("EOR_ABS"); return out << str;
        case CPU::EOR_INDY: str = std::string("EOR_INDY"); return out << str;
        case CPU::EOR_ZPGX: str = std::string("EOR_ZPGX"); return out << str;
        case CPU::EOR_ABSY: str = std::string("EOR_ABSY"); return out << str;
        case CPU::EOR_ABSX: str = std::string("EOR_ABSX"); return out << str;
        case CPU::ORA_INDX: str = std::string("ORA_INDX"); return out << str;
        case CPU::ORA_ZPG: str = std::string("ORA_ZPG"); return out << str;
        case CPU::ORA_IMM: str = std::string("ORA_IMM"); return out << str;
        case CPU::ORA_ABS: str = std::string("ORA_ABS"); return out << str;
        case CPU::ORA_INDY: str = std::string("ORA_INDY"); return out << str;
        case CPU::ORA_ZPGX: str = std::string("ORA_ZPGX"); return out << str;
        case CPU::ORA_ABSY: str = std::string("ORA_ABSY"); return out << str;
        case CPU::ORA_ABSX: str = std::string("ORA_ABSX"); return out << str;
        case CPU::BIT_ZPG: str = std::string("BIT_ZPG"); return out << str;
        case CPU::BIT_ABS: str = std::string("BIT_ABS"); return out << str;
        case CPU::ADC_INDX: str = std::string("ADC_INDX"); return out << str;
        case CPU::ADC_ZPG: str = std::string("ADC_ZPG"); return out << str;
        case CPU::ADC_IMM: str = std::string("ADC_IMM"); return out << str;
        case CPU::ADC_ABS: str = std::string("ADC_ABS"); return out << str;
        case CPU::ADC_INDY: str = std::string("ADC_INDY"); return out << str;
        case CPU::ADC_ZPGX: str = std::string("ADC_ZPGX"); return out << str;
        case CPU::ADC_ABSY: str = std::string("ADC_ABSY"); return out << str;
        case CPU::ADC_ABSX: str = std::string("ADC_ABSX"); return out << str;
        case CPU::SBC_INDX: str = std::string("SBC_INDX"); return out << str;
        case CPU::SBC_ZPG: str = std::string("SBC_ZPG"); return out << str;
        case CPU::SBC_IMM: str = std::string("SBC_IMM"); return out << str;
        case CPU::SBC_ABS: str = std::string("SBC_ABS"); return out << str;
        case CPU::SBC_INDY: str = std::string("SBC_INDY"); return out << str;
        case CPU::SBC_ZPGX: str = std::string("SBC_ZPGX"); return out << str;
        case CPU::SBC_ABSY: str = std::string("SBC_ABSY"); return out << str;
        case CPU::SBC_ABSX: str = std::string("SBC_ABSX"); return out << str;
        case CPU::CMP_INDX: str = std::string("CMP_INDX"); return out << str;
        case CPU::CMP_ZPG: str = std::string("CMP_ZPG"); return out << str;
        case CPU::CMP_IMM: str = std::string("CMP_IMM"); return out << str;
        case CPU::CMP_ABS: str = std::string("CMP_ABS"); return out << str;
        case CPU::CMP_INDY: str = std::string("CMP_INDY"); return out << str;
        case CPU::CMP_ZPGX: str = std::string("CMP_ZPGX"); return out << str;
        case CPU::CMP_ABSY: str = std::string("CMP_ABSY"); return out << str;
        case CPU::CMP_ABSX: str = std::string("CMP_ABSX"); return out << str;
        case CPU::CPX_IMM: str = std::string("CPX_IMM"); return out << str;
        case CPU::CPX_ZPG: str = std::string("CPX_ZPG"); return out << str;
        case CPU::CPX_ABS: str = std::string("CPX_ABS"); return out << str;
        case CPU::CPY_IMM: str = std::string("CPY_IMM"); return out << str;
        case CPU::CPY_ZPG: str = std::string("CPY_ZPG"); return out << str;
        case CPU::CPY_ABS: str = std::string("CPY_ABS"); return out << str;
        case CPU::INC_ZPG: str = std::string("INC_ZPG"); return out << str;
        case CPU::INC_ABS: str = std::string("INC_ABS"); return out << str;
        case CPU::INC_ZPGX: str = std::string("INC_ZPGX"); return out << str;
        case CPU::INC_ABSX: str = std::string("INC_ABSX"); return out << str;
        case CPU::INX_IMPL: str = std::string("INX_IMPL"); return out << str;
        case CPU::INY_IMPL: str = std::string("INY_IMPL"); return out << str;
        case CPU::DEC_ZPG: str = std::string("DEC_ZPG"); return out << str;
        case CPU::DEC_ABS: str = std::string("DEC_ABS"); return out << str;
        case CPU::DEC_ZPGX: str = std::string("DEC_ZPGX"); return out << str;
        case CPU::DEC_ABSX: str = std::string("DEC_ABSX"); return out << str;
        case CPU::DEX_IMPL: str = std::string("DEX_IMPL"); return out << str;
        case CPU::DEY_IMPL: str = std::string("DEY_IMPL"); return out << str;
        case CPU::ASL_ZPG: str = std::string("ASL_ZPG"); return out << str;
        case CPU::ASL_ACC: str = std::string("ASL_ACC"); return out << str;
        case CPU::ASL_ABS: str = std::string("ASL_ABS"); return out << str;
        case CPU::ASL_ZPGX: str = std::string("ASL_ZPGX"); return out << str;
        case CPU::ASL_ABSX: str = std::string("ASL_ABSX"); return out << str;
        case CPU::LSR_ZPG: str = std::string("LSR_ZPG"); return out << str;
        case CPU::LSR_ACC: str = std::string("LSR_ACC"); return out << str;
        case CPU::LSR_ABS: str = std::string("LSR_ABS"); return out << str;
        case CPU::LSR_ZPGX: str = std::string("LSR_ZPGX"); return out << str;
        case CPU::LSR_ABSX: str = std::string("LSR_ABSX"); return out << str;
        case CPU::ROL_ZPG: str = std::string("ROL_ZPG"); return out << str;
        case CPU::ROL_ACC: str = std::string("ROL_ACC"); return out << str;
        case CPU::ROL_ABS: str = std::string("ROL_ABS"); return out << str;
        case CPU::ROL_ZPGX: str = std::string("ROL_ZPGX"); return out << str;
        case CPU::ROL_ABSX: str = std::string("ROL_ABSX"); return out << str;
        case CPU::ROR_ZPG: str = std::string("ROR_ZPG"); return out << str;
        case CPU::ROR_ACC: str = std::string("ROR_ACC"); return out << str;
        case CPU::ROR_ABS: str = std::string("ROR_ABS"); return out << str;
        case CPU::ROR_ZPGX: str = std::string("ROR_ZPGX"); return out << str;
        case CPU::ROR_ABSX: str = std::string("ROR_ABSX"); return out << str;
        case CPU::JMP_ABS: str = std::string("JMP_ABS"); return out << str;
        case CPU::JMP_IND: str = std::string("JMP_IND"); return out << str;
        case CPU::JSR_ABS: str = std::string("JSR_ABS"); return out << str;
        case CPU::RTS_IMPL: str = std::string("RTS_IMPL"); return out << str;
        case CPU::BCC_REL: str = std::string("BCC_REL"); return out << str;
        case CPU::BCS_REL: str = std::string("BCS_REL"); return out << str;
        case CPU::BEQ_REL: str = std::string("BEQ_REL"); return out << str;
        case CPU::BMI_REL: str = std::string("BMI_REL"); return out << str;
        case CPU::BNE_REL: str = std::string("BNE_REL"); return out << str;
        case CPU::BPL_REL: str = std::string("BPL_REL"); return out << str;
        case CPU::BVC_REL: str = std::string("BVC_REL"); return out << str;
        case CPU::BVS_REL: str = std::string("BVS_REL"); return out << str;
        case CPU::CLC_IMPL: str = std::string("CLC_IMPL"); return out << str;
        case CPU::CLD_IMPL: str = std::string("CLD_IMPL"); return out << str;
        case CPU::CLI_IMPL: str = std::string("CLI_IMPL"); return out << str;
        case CPU::CLV_IMPL: str = std::string("CLV_IMPL"); return out << str;
        case CPU::SEC_IMPL: str = std::string("SEC_IMPL"); return out << str;
        case CPU::SED_IMPL: str = std::string("SED_IMPL"); return out << str;
        case CPU::SEI_IMPL: str = std::string("SEI_IMPL"); return out << str;
        case CPU::BRK_IMPL: str = std::string("BRK_IMPL"); return out << str;
        case CPU::NOP_IMPL: str = std::string("NOP_IMPL"); return out << str;
        case CPU::RTI_IMPL: str = std::string("RTI_IMPL"); return out << str;
        case CPU::NOP_IMM_ILL0: str = std::string("NOP_IMM_ILL0"); return out << str;
        case CPU::NOP_IMM_ILL1: str = std::string("NOP_IMM_ILL1"); return out << str;
        case CPU::NOP_IMM_ILL2: str = std::string("NOP_IMM_ILL2"); return out << str;
        case CPU::NOP_IMM_ILL3: str = std::string("NOP_IMM_ILL3"); return out << str;
        case CPU::NOP_IMM_ILL4: str = std::string("NOP_IMM_ILL4"); return out << str;
        case CPU::NOP_ZPG_ILL0: str = std::string("NOP_ZPG_ILL0"); return out << str;
        case CPU::NOP_ZPG_ILL1: str = std::string("NOP_ZPG_ILL1"); return out << str;
        case CPU::NOP_ZPG_ILL2: str = std::string("NOP_ZPG_ILL2"); return out << str;
        case CPU::NOP_ZPGX_ILL0: str = std::string("NOP_ZPGX_ILL0"); return out << str;
        case CPU::NOP_ZPGX_ILL1: str = std::string("NOP_ZPGX_ILL1"); return out << str;
        case CPU::NOP_ZPGX_ILL2: str = std::string("NOP_ZPGX_ILL2"); return out << str;
        case CPU::NOP_ZPGX_ILL3: str = std::string("NOP_ZPGX_ILL3"); return out << str;
        case CPU::NOP_ZPGX_ILL4: str = std::string("NOP_ZPGX_ILL4"); return out << str;
        case CPU::NOP_ZPGX_ILL5: str = std::string("NOP_ZPGX_ILL5"); return out << str;
        case CPU::NOP_IMPL_ILL0: str = std::string("NOP_IMPL_ILL0"); return out << str;
        case CPU::NOP_IMPL_ILL1: str = std::string("NOP_IMPL_ILL1"); return out << str;
        case CPU::NOP_IMPL_ILL2: str = std::string("NOP_IMPL_ILL2"); return out << str;
        case CPU::NOP_IMPL_ILL3: str = std::string("NOP_IMPL_ILL3"); return out << str;
        case CPU::NOP_IMPL_ILL4: str = std::string("NOP_IMPL_ILL4"); return out << str;
        case CPU::NOP_IMPL_ILL5: str = std::string("NOP_IMPL_ILL5"); return out << str;
        case CPU::NOP_ABS_ILL : str = std::string("NOP_ABS_ILL "); return out << str;
        case CPU::NOP_ABSX_ILL0: str = std::string("NOP_ABSX_ILL0"); return out << str;
        case CPU::NOP_ABSX_ILL1: str = std::string("NOP_ABSX_ILL1"); return out << str;
        case CPU::NOP_ABSX_ILL2: str = std::string("NOP_ABSX_ILL2"); return out << str;
        case CPU::NOP_ABSX_ILL3: str = std::string("NOP_ABSX_ILL3"); return out << str;
        case CPU::NOP_ABSX_ILL4: str = std::string("NOP_ABSX_ILL4"); return out << str;
        case CPU::NOP_ABSX_ILL5: str = std::string("NOP_ABSX_ILL5"); return out << str;
        case CPU::JAM_IMPL_ILL0: str = std::string("JAM_IMPL_ILL0"); return out << str;
        case CPU::JAM_IMPL_ILL1: str = std::string("JAM_IMPL_ILL1"); return out << str;
        case CPU::JAM_IMPL_ILL2: str = std::string("JAM_IMPL_ILL2"); return out << str;
        case CPU::JAM_IMPL_ILL3: str = std::string("JAM_IMPL_ILL3"); return out << str;
        case CPU::JAM_IMPL_ILL4: str = std::string("JAM_IMPL_ILL4"); return out << str;
        case CPU::JAM_IMPL_ILL5: str = std::string("JAM_IMPL_ILL5"); return out << str;
        case CPU::JAM_IMPL_ILL6: str = std::string("JAM_IMPL_ILL6"); return out << str;
        case CPU::JAM_IMPL_ILL7: str = std::string("JAM_IMPL_ILL7"); return out << str;
        case CPU::JAM_IMPL_ILL8: str = std::string("JAM_IMPL_ILL8"); return out << str;
        case CPU::JAM_IMPL_ILL9: str = std::string("JAM_IMPL_ILL9"); return out << str;
        case CPU::JAM_IMPL_ILL10: str = std::string("JAM_IMPL_ILL10"); return out << str;
        case CPU::JAM_IMPL_ILL11: str = std::string("JAM_IMPL_ILL11"); return out << str;
        case CPU::SLO_INDX_ILL: str = std::string("SLO_INDX_ILL"); return out << str;
        case CPU::SLO_INDY_ILL: str = std::string("SLO_INDY_ILL"); return out << str;
        case CPU::SLO_ZPG_ILL: str = std::string("SLO_ZPG_ILL"); return out << str;
        case CPU::SLO_ZPGX_ILL: str = std::string("SLO_ZPGX_ILL"); return out << str;
        case CPU::SLO_ABSY_ILL: str = std::string("SLO_ABSY_ILL"); return out << str;
        case CPU::SLO_ABS_ILL: str = std::string("SLO_ABS_ILL"); return out << str;
        case CPU::SLO_ABSX_ILL: str = std::string("SLO_ABSX_ILL"); return out << str;
        case CPU::RLA_INDX_ILL: str = std::string("RLA_INDX_ILL"); return out << str;
        case CPU::RLA_INDY_ILL: str = std::string("RLA_INDY_ILL"); return out << str;
        case CPU::RLA_ZPG_ILL: str = std::string("RLA_ZPG_ILL"); return out << str;
        case CPU::RLA_ZPGX_ILL: str = std::string("RLA_ZPGX_ILL"); return out << str;
        case CPU::RLA_ABSY_ILL: str = std::string("RLA_ABSY_ILL"); return out << str;
        case CPU::RLA_ABS_ILL: str = std::string("RLA_ABS_ILL"); return out << str;
        case CPU::RLA_ABSX_ILL: str = std::string("RLA_ABSX_ILL"); return out << str;
        case CPU::SRE_INDX_ILL: str = std::string("SRE_INDX_ILL"); return out << str;
        case CPU::SRE_INDY_ILL: str = std::string("SRE_INDY_ILL"); return out << str;
        case CPU::SRE_ZPG_ILL: str = std::string("SRE_ZPG_ILL"); return out << str;
        case CPU::SRE_ZPGX_ILL: str = std::string("SRE_ZPGX_ILL"); return out << str;
        case CPU::SRE_ABSY_ILL: str = std::string("SRE_ABSY_ILL"); return out << str;
        case CPU::SRE_ABS_ILL: str = std::string("SRE_ABS_ILL"); return out << str;
        case CPU::SRE_ABSX_ILL: str = std::string("SRE_ABSX_ILL"); return out << str;
        case CPU::RRA_INDX_ILL: str = std::string("RRA_INDX_ILL"); return out << str;
        case CPU::RRA_INDY_ILL: str = std::string("RRA_INDY_ILL"); return out << str;
        case CPU::RRA_ZPG_ILL: str = std::string("RRA_ZPG_ILL"); return out << str;
        case CPU::RRA_ZPGX_ILL: str = std::string("RRA_ZPGX_ILL"); return out << str;
        case CPU::RRA_ABSY_ILL: str = std::string("RRA_ABSY_ILL"); return out << str;
        case CPU::RRA_ABS_ILL: str = std::string("RRA_ABS_ILL"); return out << str;
        case CPU::RRA_ABSX_ILL: str = std::string("RRA_ABSX_ILL"); return out << str;
        case CPU::SAX_INDX_ILL: str = std::string("SAX_INDX_ILL"); return out << str;
        case CPU::SAX_ZPG_ILL: str = std::string("SAX_ZPG_ILL"); return out << str;
        case CPU::SAX_ZPGY_ILL: str = std::string("SAX_ZPGY_ILL"); return out << str;
        case CPU::SAX_ABS_ILL: str = std::string("SAX_ABS_ILL"); return out << str;
        case CPU::LAX_INDX_ILL: str = std::string("LAX_INDX_ILL"); return out << str;
        case CPU::LAX_INDY_ILL: str = std::string("LAX_INDY_ILL"); return out << str;
        case CPU::LAX_ZPG_ILL: str = std::string("LAX_ZPG_ILL"); return out << str;
        case CPU::LAX_ZPGY_ILL: str = std::string("LAX_ZPGY_ILL"); return out << str;
        case CPU::LAX_ABS_ILL: str = std::string("LAX_ABS_ILL"); return out << str;
        case CPU::LAX_ABSY_ILL: str = std::string("LAX_ABSY_ILL"); return out << str;
        case CPU::DCP_INDX_ILL: str = std::string("DCP_INDX_ILL"); return out << str;
        case CPU::DCP_INDY_ILL: str = std::string("DCP_INDY_ILL"); return out << str;
        case CPU::DCP_ZPG_ILL: str = std::string("DCP_ZPG_ILL"); return out << str;
        case CPU::DCP_ZPGX_ILL: str = std::string("DCP_ZPGX_ILL"); return out << str;
        case CPU::DCP_ABSY_ILL: str = std::string("DCP_ABSY_ILL"); return out << str;
        case CPU::DCP_ABS_ILL: str = std::string("DCP_ABS_ILL"); return out << str;
        case CPU::DCP_ABSX_ILL: str = std::string("DCP_ABSX_ILL"); return out << str;
        case CPU::ISC_INDX_ILL: str = std::string("ISC_INDX_ILL"); return out << str;
        case CPU::ISC_INDY_ILL: str = std::string("ISC_INDY_ILL"); return out << str;
        case CPU::ISC_ZPG_ILL: str = std::string("ISC_ZPG_ILL"); return out << str;
        case CPU::ISC_ZPGX_ILL: str = std::string("ISC_ZPGX_ILL"); return out << str;
        case CPU::ISC_ABSY_ILL: str = std::string("ISC_ABSY_ILL"); return out << str;
        case CPU::ISC_ABS_ILL: str = std::string("ISC_ABS_ILL"); return out << str;
        case CPU::ISC_ABSX_ILL: str = std::string("ISC_ABSX_ILL"); return out << str;
        case CPU::ANC_IMM_ILL0: str = std::string("ANC_IMM_ILL0"); return out << str;
        case CPU::ANC_IMM_ILL1: str = std::string("ANC_IMM_ILL1"); return out << str;
        case CPU::ALR_IMM_ILL: str = std::string("ALR_IMM_ILL"); return out << str;
        case CPU::ARR_IMM_ILL: str = std::string("ARR_IMM_ILL"); return out << str;
        case CPU::ANE_IMM_ILL: str = std::string("ANE_IMM_ILL"); return out << str;
        case CPU::SHA_INDY_ILL: str = std::string("SHA_INDY_ILL"); return out << str;
        case CPU::SHA_ABSY_ILL: str = std::string("SHA_ABSY_ILL"); return out << str;
        case CPU::SHY_ABSX_ILL: str = std::string("SHY_ABSX_ILL"); return out << str;
        case CPU::SHX_ABSY_ILL: str = std::string("SHX_ABSY_ILL"); return out << str;
        case CPU::TAS_ABSY_ILL: str = std::string("TAS_ABSY_ILL"); return out << str;
        case CPU::LXA_IMM_ILL: str = std::string("LXA_IMM_ILL"); return out << str;
        case CPU::LAS_ABSY_ILL: str = std::string("LAS_ABSY_ILL"); return out << str;
        case CPU::SBX_IMM_ILL: str = std::string("SBX_IMM_ILL"); return out << str;
        case CPU::USBC_IMM_ILL: str = std::string("USBC_IMM_ILL"); return out << str;
        default: str = std::string("UNKNOWN"); return out << str; // unreachable 
    }
};
