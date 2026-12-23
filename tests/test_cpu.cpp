//#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>

#include <vannes/common/log.hpp>
#include <vannes/common/nes_assert.hpp>
#include <vannes/Controller.hpp>
#include <vannes/cartridge.hpp>
#include <vannes/RAM.hpp>
#include <vannes/CPU.hpp>
#include <vannes/APU.hpp>
#include <vannes/PPU.hpp>

#include <raylib.h> // for Controller

#include <iostream>
#include <utility>

typedef struct CPU_STATE{
        uint16_t program_counter;
        uint8_t stack_pointer;
        uint8_t accumulator;
        uint8_t index_X;
        uint8_t index_Y;

        // probably how status register/flags should be implemented in CPU.cpp
        union{
            uint8_t status              : 8;
            struct{
                uint8_t carry_f				: 1;
                uint8_t zero_f				: 1;
                uint8_t interrupt_disable_f : 1;
                uint8_t decimal_f	        : 1;
                uint8_t b_flag_f	        : 1;
                uint8_t _unused_f           : 1;
                uint8_t overflow_f	        : 1;
                uint8_t negative_f	        : 1;
            }flags;
        };

        bool operator==(const CPU_STATE& other) const {
			return 
                program_counter == other.program_counter
                && stack_pointer == other.stack_pointer
                && accumulator == other.accumulator
                && index_X == other.index_X
                && index_Y == other.index_Y
                && status == other.status;
        }

        void print() const{
            printf("PC:%4x A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, accumulator, index_X, index_Y, status, stack_pointer);
        }

        CPU_STATE(){};

        CPU_STATE(CPU& cpu){
            fill(cpu);
        }

        void fill(CPU& cpu){
            program_counter = cpu.program_counter;
            stack_pointer = cpu.stack_pointer;
            accumulator = cpu.accumulator;
            index_X = cpu.index_X;
            index_Y = cpu.index_Y;
            status = cpu.status_as_int();
        }
            
}CPU_STATE;

using program_t = std::vector<std::pair<uint16_t, uint8_t>>;

void load_program_and_power_up(CPU& cpu, program_t& program){
    for(auto& p: program){
        cpu.write_mem(p.first, p.second);
    }
    cpu.power_up(); // reseting doesn't initialize everything (ex. stack pointer)
}

void print_states(CPU_STATE const& exp_state, CPU_STATE const& state){
    std::cout << "expected:\t";
    exp_state.print();
    std::cout << std::endl << "actual:\t\t";
    state.print();
    std::cout << std::endl;
}

/*
 *
 *
// SAMPLE
TEST_CASE("CPU NOP"){
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8001;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::NOP_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

}
 *
 *
 */

TEST_CASE("CPU NOP"){
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8001;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::NOP_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

}

TEST_CASE("CPU LDA"){

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    auto set_expected_state = [](CPU_STATE& exp_state, uint16_t pc, uint8_t acc){
        exp_state.program_counter = pc;
        exp_state.accumulator = acc;
        exp_state.flags.zero_f = (acc == 0);
        exp_state.flags.negative_f = (acc & 0x80) ? 1 : 0;  // logical operation places result in bit[0]
    };

    // LDA_IMM
    uint8_t lda_value = 0x8D;
    uint16_t program_counter = 0x8002;
    CPU_STATE exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    // LDA_ABS
    lda_value = 0x18;
    program_counter = 0x8003;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_ABS},
        {0x8001, 0x00},
        {0x8002, 0x02},

        {0x0200, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);


    // LDA_ABSX
    uint8_t x_value = 0x38;
    lda_value = 0xDE;
    uint8_t imm_value_low = 0x15;
    uint8_t imm_value_high = 0xC8;
    uint16_t imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    program_counter = 0x8005;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    exp_state.index_X = x_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::LDA_ABSX},
        {0x8003, imm_value_low},
        {0x8004, imm_value_high},

        {imm_addr + x_value, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);
    

    // LDA_ABSY
    uint8_t y_value = 0x21;
    lda_value = 0xA1;
    imm_value_low = 0x05;
    imm_value_high = 0xE0;
    imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    program_counter = 0x8005;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    exp_state.index_Y = y_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::LDA_ABSY},
        {0x8003, imm_value_low},
        {0x8004, imm_value_high},

        {imm_addr + y_value, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);


    // LDA_ZPG
    lda_value = 0xCC;
    imm_value_low = 0x05;
    program_counter = 0x8002;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_ZPG},
        {0x8001, imm_value_low},

        {imm_value_low, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    // LDA_ZPGX
    lda_value = 0xAA;
    imm_value_low = 0x05;
    x_value = 0x29;
    program_counter = 0x8004;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    exp_state.index_X = x_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::LDA_ZPGX},
        {0x8003, imm_value_low},

        {imm_value_low + x_value, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);


    // LDA_INDX
    lda_value = 0x37;
    imm_value_low = 0x50;
    uint8_t zpg_value_low = 0x23;
    uint8_t zpg_value_high = 0x64;
    uint16_t zpg_addr = (static_cast<uint16_t>(zpg_value_high) << 8) | zpg_value_low;
    x_value = 0x10;
    program_counter = 0x8004;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    exp_state.index_X = x_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::LDA_INDX},
        {0x8003, imm_value_low},

        {imm_value_low + x_value, zpg_value_low},
        {imm_value_low + x_value + 1, zpg_value_high},

        {zpg_addr, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);



    // LDA_INDY
    lda_value = 0x37;
    imm_value_low = 0x50;
    zpg_value_low = 0x87;
    zpg_value_high = 0x6E;
    zpg_addr = (static_cast<uint16_t>(zpg_value_high) << 8) | zpg_value_low;
    y_value = 0x3E;
    program_counter = 0x8004;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    exp_state.index_Y = y_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::LDA_INDY},
        {0x8003, imm_value_low},

        {imm_value_low, zpg_value_low},
        {imm_value_low + 1, zpg_value_high},

        {zpg_addr + y_value, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);
}

TEST_CASE("CPU LDX"){

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    auto set_expected_state = [](CPU_STATE& exp_state, uint16_t pc, uint8_t x){
        exp_state.program_counter = pc;
        exp_state.index_X = x;
        exp_state.flags.zero_f = (x == 0);
        exp_state.flags.negative_f = (x & 0x80) ? 1 : 0;  // logical operation places result in bit[0]
    };

    // LDX_IMM
    uint8_t x_value = 0x8D;
    uint16_t program_counter = 0x8002;
    CPU_STATE exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, x_value);
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    // LDX_ABS
    x_value = 0x18;
    program_counter = 0x8003;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, x_value);
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_ABS},
        {0x8001, 0x00},
        {0x8002, 0x02},

        {0x0200, x_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);


    // LDX_ABSY
    uint8_t y_value = 0x21;
    x_value = 0xA1;
    uint8_t imm_value_low = 0x05;
    uint8_t imm_value_high = 0xE0;
    uint16_t imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    program_counter = 0x8005;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, x_value);
    exp_state.index_Y = y_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::LDX_ABSY},
        {0x8003, imm_value_low},
        {0x8004, imm_value_high},

        {imm_addr + y_value, x_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);


    // LDX_ZPG
    x_value = 0xCC;
    imm_value_low = 0x05;
    program_counter = 0x8002;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, x_value);
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_ZPG},
        {0x8001, imm_value_low},

        {imm_value_low, x_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    // LDX_ZPGY
    x_value = 0xAA;
    imm_value_low = 0x05;
    y_value = 0x29;
    program_counter = 0x8004;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, x_value);
    exp_state.index_Y = y_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::LDX_ZPGY},
        {0x8003, imm_value_low},

        {imm_value_low + y_value, x_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);
}


TEST_CASE("CPU LDY"){

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    auto set_expected_state = [](CPU_STATE& exp_state, uint16_t pc, uint8_t y){
        exp_state.program_counter = pc;
        exp_state.index_Y = y;
        exp_state.flags.zero_f = (y == 0);
        exp_state.flags.negative_f = (y & 0x80) ? 1 : 0;  // logical operation places result in bit[0]
    };

    // LDY_IMM
    uint8_t y_value = 0x8D;
    uint16_t program_counter = 0x8002;
    CPU_STATE exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, y_value);
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    // LDY_ABS
    y_value = 0x18;
    program_counter = 0x8003;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, y_value);
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_ABS},
        {0x8001, 0x00},
        {0x8002, 0x02},

        {0x0200, y_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);


    // LDY_ABSY
    uint8_t x_value = 0x21;
    y_value = 0xA1;
    uint8_t imm_value_low = 0x05;
    uint8_t imm_value_high = 0xE0;
    uint16_t imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    program_counter = 0x8005;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, y_value);
    exp_state.index_X = x_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::LDY_ABSX},
        {0x8003, imm_value_low},
        {0x8004, imm_value_high},

        {imm_addr + x_value, y_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);


    // LDX_ZPG
    y_value = 0xCC;
    imm_value_low = 0x05;
    program_counter = 0x8002;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, y_value);
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_ZPG},
        {0x8001, imm_value_low},

        {imm_value_low, y_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    // LDY_ZPGX
    y_value = 0xAA;
    imm_value_low = 0x05;
    x_value = 0x29;
    program_counter = 0x8004;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, y_value);
    exp_state.index_X = x_value;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::LDY_ZPGX},
        {0x8003, imm_value_low},

        {imm_value_low + x_value, y_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(exp_state, state);
}


TEST_CASE("CPU PHA"){
    // Push Accumulator to Stack
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    uint8_t lda_value = 0x85;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.stack_pointer = cpu.stack_pointer-1;
    exp_state.accumulator = lda_value;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},

        {0x8002, CPU::OPCODE::PHA_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    exp_state.status = cpu.status_as_int();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(state, exp_state);

    CHECK(cpu.read_mem(cpu.stack_pointer+1) == lda_value);
    //VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    //printf("sp: %2x\n", cpu.read_mem(cpu.stack_pointer));
    //std::cout << std::flush;
    //printf("sp+1: %2x\n", cpu.read_mem(cpu.stack_pointer+1));
    //std::cout << std::flush;
}

TEST_CASE("CPU PLA"){
    // Pull Accumulator from Stack

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    uint8_t lda_value = 0x85;

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8006;
    exp_state.stack_pointer = cpu.stack_pointer;
    exp_state.accumulator = lda_value;
    exp_state.flags.negative_f = 1;
    exp_state.flags.zero_f = 0;

    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},

        {0x8002, CPU::OPCODE::PHA_IMPL},

        {0x8003, CPU::OPCODE::LDA_IMM},
        {0x8004, 0x00},

        {0x8005, CPU::OPCODE::PLA_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    CHECK(cpu.accumulator == 0x00);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(state, exp_state);
}

TEST_CASE("CPU PHP"){
    // Push Process Status on Stack
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    uint8_t p_value = 0b1100'1001;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8001;
    exp_state.stack_pointer = cpu.stack_pointer-1;
    exp_state.status = p_value | 0b0010'0000; // b flag is not set in register itself, but unused should always be 1
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::PHP_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.set_status_reg(p_value); 
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(state, exp_state);

    CHECK(cpu.read_mem(cpu.stack_pointer+1) == (p_value | 0b0011'0000)); // b flag pushed as 1 for PHP (and BRK), unused bit always 1;
}

TEST_CASE("CPU PLP"){
    // Pull Process Status from Stack
    
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    uint8_t p_value = 0b1100'1001;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.status = p_value | 0b0010'0000; // b flag is not set in register itself, but unused should always be 1
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::PHP_IMPL},
        {0x8001, CPU::OPCODE::PLP_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.set_status_reg(p_value); 
    cpu.step();
    cpu.set_status_reg(0x00);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //print_states(state, exp_state);
}
