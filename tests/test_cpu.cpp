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
#include <format>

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
            //status = cpu.status_as_int();
            status = cpu.status;
        }
            
}CPU_STATE;

/*
std::ostream& operator<<(std::ostream& os, const CPU_STATE& s) {
    return os << std::format("PC:%4x A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", s.program_counter, s.accumulator, s.index_X, s.index_Y, s.status, s.stack_pointer);
        //<< std::format("PC:%4x ", s.program_counter)\
        //<< std::format("A:%2x ", s.accumulator)\
        //<< std::format("X:%2x ", s.index_X)\
        //<< std::format("Y:%2x ", s.index_Y)\
        //<< std::format("P:%2x ", s.status)\
        //<< std::format("SP:%2x ", s.stack_pointer);
            
            //printf("PC:%4x A:%2x X:%2x Y:%2x P:%2x SP:%2x\n", program_counter, accumulator, index_X, index_Y, status, stack_pointer);
}
        */

using program_t = std::vector<std::pair<uint16_t, uint8_t>>;

void load_program_and_power_up(CPU& cpu, program_t& program){
    for(auto& p: program){
        cpu.write_mem(p.first, p.second);
    }
    cpu.power_up(); // reseting doesn't initialize everything (ex. stack pointer)
}

#define PRINT_STATES() print_states(exp_state, state)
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
    VNES_TEST_CPU_CREATE_CONSOLE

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

#define VNES_TEST_CPU_CREATE_CONSOLE \
    Controller controller = Controller(KEYBOARD);\
    Cartridge cart = Cartridge(); \
    RAM ram = RAM(cart, controller);\
    PPU ppu = PPU(cart, ram); \
    CPU cpu = CPU(ram, ppu);

TEST_CASE("CPU NOP"){
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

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
    VNES_TEST_CPU_CREATE_CONSOLE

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

    lda_value = 0x00;
    program_counter = 0x8002;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, lda_value);
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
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
    //PRINT_STATES();
    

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
    //PRINT_STATES();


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
    //PRINT_STATES();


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
    //PRINT_STATES();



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
    //PRINT_STATES();
}

TEST_CASE("CPU LDX"){

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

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

    x_value = 0x00;
    program_counter = 0x8002;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, x_value);
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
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
    //PRINT_STATES();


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
    //PRINT_STATES();
}


TEST_CASE("CPU LDY"){

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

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

    // LDY_IMM
    y_value = 0x00;
    program_counter = 0x8002;
    exp_state = CPU_STATE(cpu);
    set_expected_state(exp_state, program_counter, y_value);
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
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
    //PRINT_STATES();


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
    //PRINT_STATES();
}


TEST_CASE("CPU PHA"){
    // Push Accumulator to Stack
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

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
    //exp_state.status = cpu.status_as_int();
    exp_state.status = cpu.status;
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+1) == lda_value);
    //VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    //printf("sp: %2x\n", cpu.read_mem(cpu.stack_pointer));
    //std::cout << std::flush;
    //printf("sp+1: %2x\n", cpu.read_mem(cpu.stack_pointer+1));
    //std::cout << std::flush;
}

TEST_CASE("CPU PLA"){
    // Pull Accumulator from Stack

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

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
    //PRINT_STATES();
}

TEST_CASE("CPU PHP"){
    // Push Process Status on Stack
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    uint8_t p_value = 0b1110'1001;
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
    //cpu.set_status_reg(p_value); 
    cpu.status = p_value; 
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+1) == (p_value | 0b0011'0000)); // b flag pushed as 1 for PHP (and BRK), unused bit always 1;
}

TEST_CASE("CPU PLP"){
    // Pull Process Status from Stack
    
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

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
    //cpu.set_status_reg(p_value); 
    cpu.status = p_value; 
    cpu.step();
    //cpu.set_status_reg(0x00);
    cpu.status = 0x20;
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU SEC"){
    // Set Carry
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8001;
    exp_state.flags.carry_f = 1; 
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::SEC_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);

    //REQUIRE(cpu.carry_f == 0);
    REQUIRE(cpu.status_flags.carry == 0);

    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU SEI"){
    // Set Interupt Disable
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.interrupt_disable_f = 1; 
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::CLI_IMPL},
        {0x8001, CPU::OPCODE::SEI_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    //REQUIRE(cpu.interrupt_disable_f == 0);
    REQUIRE(cpu.status_flags.interrupt_disable == 0);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU SED"){
    // Set Decimal
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8001;
    exp_state.flags.decimal_f = 1; 
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::SED_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);

    REQUIRE(cpu.status_flags.decimal == 0);

    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU CLI"){
    // Clear Interrupt Disable
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.interrupt_disable_f = 0; 
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::SEI_IMPL},
        {0x8001, CPU::OPCODE::CLI_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    REQUIRE(cpu.status_flags.interrupt_disable == 1);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU CLC"){
    // Clear Carry
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.carry_f = 0; 
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::SEC_IMPL},
        {0x8001, CPU::OPCODE::CLC_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    REQUIRE(cpu.status_flags.carry == 1);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU CLD"){
    // Clear Decimal
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.carry_f = 0; 
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::SED_IMPL},
        {0x8001, CPU::OPCODE::CLD_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    REQUIRE(cpu.status_flags.decimal == 1);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU CLV"){
    // Clear Decimal
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8001;
    exp_state.flags.overflow_f = 0; 
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::CLV_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.overflow = 1; // no direct Set Overflow instruction, so just force it
    REQUIRE(cpu.status_flags.overflow == 1);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU TAX"){
    // Transfer Accumulator to X
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // negative
    uint8_t acc_value = 0xE5;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.accumulator = acc_value;
    exp_state.index_X = acc_value;
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::TAX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // zero
    acc_value = 0x00;
    exp_state = CPU_STATE(cpu);
    exp_state.accumulator = acc_value;
    exp_state.index_X = acc_value;
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 0;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::TAX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
}

TEST_CASE("CPU TAY"){
    // Transfer Accumulator to Y
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // negative
    uint8_t acc_value = 0xE5;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.accumulator = acc_value;
    exp_state.index_Y = acc_value;
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::TAY_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // zero
    acc_value = 0x00;
    exp_state = CPU_STATE(cpu);
    exp_state.accumulator = acc_value;
    exp_state.index_Y = acc_value;
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 0;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::TAY_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
}

TEST_CASE("CPU TSX"){
    // Transfer Stack Pointer to Y
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::PHP_IMPL},
        {0x8001, CPU::OPCODE::PHP_IMPL},
        {0x8002, CPU::OPCODE::TSX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    exp_state.stack_pointer = cpu.stack_pointer;
    exp_state.index_X = cpu.stack_pointer;
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // zero
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8001;
    exp_state.stack_pointer = 0x00;
    exp_state.index_X = 0x00;
    exp_state.flags.zero_f = 1;
    exp_state.flags.negative_f = 0;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::TSX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.stack_pointer = 0;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU TXA"){
    // Transfer X to Accumulator
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // negative
    uint8_t x_value = 0xE5;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.accumulator = x_value;
    exp_state.index_X = x_value;
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::TXA_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // zero
    x_value = 0x00;
    exp_state = CPU_STATE(cpu);
    exp_state.accumulator = x_value;
    exp_state.index_X = x_value;
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 0;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::TXA_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
}

TEST_CASE("CPU TXS"){
    // Transfer X to Stack Pointer
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // negative
    uint8_t x_value = 0xE5;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.stack_pointer = x_value;
    exp_state.index_X = x_value;
    exp_state.program_counter = 0x8003;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::TXS_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    // clear flags set by LDX
    cpu.status_flags.negative = 0;
    cpu.status_flags.zero = 0;
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // zero
    x_value = 0x00;
    exp_state = CPU_STATE(cpu);
    exp_state.stack_pointer = x_value;
    exp_state.index_X = x_value;
    exp_state.program_counter = 0x8003;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::TXS_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    // clear flags set by LDX
    cpu.status_flags.negative = 0;
    cpu.status_flags.zero = 0;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU TYA"){
    // Transfer Y to Accumulator
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // negative
    uint8_t y_value = 0xE5;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.accumulator = y_value;
    exp_state.index_Y = y_value;
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::TYA_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // zero
    y_value = 0x00;
    exp_state = CPU_STATE(cpu);
    exp_state.accumulator = y_value;
    exp_state.index_Y = y_value;
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 0;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::TYA_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
}

TEST_CASE("CPU INC"){
    // Increment memory by 1
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // INC_ABS
    uint8_t mem_value = 0x7F; // adding 1 rolls to negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::INC_ABS},
        {0x8001, 0x00},
        {0x8002, 0x02},

        {0x0200, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(0x0200) == mem_value+1);

    mem_value = 0xFF; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = 0;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::INC_ABS},
        {0x8001, 0x00},
        {0x8002, 0x02},

        {0x0200, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(0x0200) == 0);

    // LDA_ABSX
    uint8_t x_value = 0x38;
    mem_value = 0xDE;
    uint8_t imm_value_low = 0x15;
    uint8_t imm_value_high = 0xC8;
    uint16_t imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    //program_counter = 0x8005;
    exp_state = CPU_STATE(cpu);
    //set_expected_state(exp_state, program_counter, lda_value);
    exp_state.index_X = x_value;
    exp_state.program_counter = 0x8005;
    exp_state.flags.negative_f = (mem_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = 0;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::INC_ABSX},
        {0x8003, imm_value_low},
        {0x8004, imm_value_high},

        {imm_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_addr+x_value) == mem_value+1);
    //PRINT_STATES();

    // INC_ZPG
    mem_value = 0xCC;
    imm_value_low = 0x05;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.negative_f = (mem_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = 0;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::INC_ZPG},
        {0x8001, imm_value_low},

        {imm_value_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low) == mem_value+1);
    //PRINT_STATES();


    // INC_ZPGX
    mem_value = 0xAA;
    imm_value_low = 0x05;
    x_value = 0x29;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8004;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (mem_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = 0;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::INC_ZPGX},
        {0x8003, imm_value_low},

        {imm_value_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low+x_value) == mem_value+1);
    //PRINT_STATES();
}

TEST_CASE("CPU INX"){
    // Increment Index X
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    uint8_t x_value = 0x7F; // adding 1 rolls to negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (x_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value+1) ? 0 : 1;
    exp_state.index_X = x_value+1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::INX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    x_value = 0xFF; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (x_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value+1) ? 0 : 1;
    exp_state.index_X = x_value+1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::INX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    x_value = 0x47; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (x_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value+1) ? 0 : 1;
    exp_state.index_X = x_value+1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::INX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
}

TEST_CASE("CPU INY"){
    // Increment Index Y
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    uint8_t y_value = 0x7F; // adding 1 rolls to negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (y_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value+1) ? 0 : 1;
    exp_state.index_Y = y_value+1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::INY_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    y_value = 0xFF; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (y_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value+1) ? 0 : 1;
    exp_state.index_Y = y_value+1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::INY_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    y_value = 0x47; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (y_value+1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value+1) ? 0 : 1;
    exp_state.index_Y = y_value+1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::INY_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
}

TEST_CASE("CPU DEC"){
    // Decrement memory by 1
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // DEC_ABS
    uint8_t mem_value = 0x00; // subtracting 1 rolls to negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (mem_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(mem_value-1) ? 0 : 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::DEC_ABS},
        {0x8001, 0x00},
        {0x8002, 0x02},

        {0x0200, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(0x0200) == static_cast<uint8_t>(mem_value-1));

    mem_value = 0x01; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (mem_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(mem_value-1) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::DEC_ABS},
        {0x8001, 0x00},
        {0x8002, 0x02},

        {0x0200, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(0x0200) == 0);

    // DEC_ABSX
    uint8_t x_value = 0x38;
    mem_value = 0xDE;
    uint8_t imm_value_low = 0x15;
    uint8_t imm_value_high = 0xC8;
    uint16_t imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    exp_state = CPU_STATE(cpu);
    exp_state.index_X = x_value;
    exp_state.program_counter = 0x8005;
    exp_state.flags.negative_f = (mem_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(mem_value-1) ? 0 : 1;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::DEC_ABSX},
        {0x8003, imm_value_low},
        {0x8004, imm_value_high},

        {imm_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_addr+x_value) == mem_value-1);
    //PRINT_STATES();

    // DEC_ZPG
    mem_value = 0xCC;
    imm_value_low = 0x05;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.negative_f = (mem_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(mem_value-1) ? 0 : 1;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::DEC_ZPG},
        {0x8001, imm_value_low},

        {imm_value_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low) == mem_value-1);
    //PRINT_STATES();

    // DEC_ZPGX
    mem_value = 0xAA;
    imm_value_low = 0x05;
    x_value = 0x29;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8004;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (mem_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(mem_value-1) ? 0 : 1;
    program  = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::DEC_ZPGX},
        {0x8003, imm_value_low},

        {imm_value_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low+x_value) == mem_value-1);
    //PRINT_STATES();
}

TEST_CASE("CPU DEX"){
    // Increment Index X
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    uint8_t x_value = 0x00; 
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (x_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value-1) ? 0 : 1;
    exp_state.index_X = x_value-1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::DEX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    x_value = 0x01; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (x_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value-1) ? 0 : 1;
    exp_state.index_X = x_value-1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::DEX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    x_value = 0x47; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (x_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value-1) ? 0 : 1;
    exp_state.index_X = x_value-1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::DEX_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
}

TEST_CASE("CPU DEY"){
    // Increment Index Y
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    uint8_t y_value = 0x7F; // adding 1 rolls to negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (y_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value-1) ? 0 : 1;
    exp_state.index_Y = y_value-1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::DEY_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);

    y_value = 0xFF; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (y_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value-1) ? 0 : 1;
    exp_state.index_Y = y_value-1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::DEY_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    y_value = 0x47; 
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.negative_f = (y_value-1) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value-1) ? 0 : 1;
    exp_state.index_Y = y_value-1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::DEY_IMPL},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
}

TEST_CASE("CPU STA"){
    // Store Accumulator in Memory
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // STA_ABS
    uint8_t lda_value = 0x8D;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8005;
    exp_state.accumulator = lda_value;
    exp_state.flags.negative_f = (lda_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(lda_value) ? 0 : 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
        {0x8002, CPU::OPCODE::STA_ABS},
        {0x8003, 0x5A},
        {0x8004, 0x04},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(0x045A) == lda_value);

    // STA_ABSX
    lda_value = 0x8D;
    uint8_t x_value = 0x55;
    uint8_t imm_value_low = 0x5A;
    uint8_t imm_value_high = 0x04;
    uint16_t imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8007;
    exp_state.accumulator = lda_value;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (x_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},
        {0x8004, CPU::OPCODE::STA_ABSX},
        {0x8005, imm_value_low},
        {0x8006, imm_value_high},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_addr + x_value) == lda_value);
    //PRINT_STATES();

    // STA_ABSX
    lda_value = 0x8D;
    uint8_t y_value = 0x6D;
    imm_value_low = 0x72;
    imm_value_high = 0x06;
    imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8007;
    exp_state.accumulator = lda_value;
    exp_state.index_Y = y_value;
    exp_state.flags.negative_f = (y_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
        {0x8002, CPU::OPCODE::LDY_IMM},
        {0x8003, y_value},
        {0x8004, CPU::OPCODE::STA_ABSY},
        {0x8005, imm_value_low},
        {0x8006, imm_value_high},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_addr + y_value) == lda_value);
    //PRINT_STATES();
    
    // STA_ZPG
    lda_value = 0x50;
    imm_value_low = 0xE4;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8004;
    exp_state.accumulator = lda_value;
    exp_state.flags.negative_f = (lda_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(lda_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
        {0x8002, CPU::OPCODE::STA_ZPG},
        {0x8003, imm_value_low},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low) == lda_value);
    //PRINT_STATES();
    
    // STA_ZPGX
    lda_value = 0x4E;
    imm_value_low = 0xA0;
    x_value = 0x22;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8006;
    exp_state.accumulator = lda_value;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (x_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},
        {0x8004, CPU::OPCODE::STA_ZPGX},
        {0x8005, imm_value_low},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low + x_value) == lda_value);
    //PRINT_STATES();
    
    // STA_INDX
    lda_value = 0x32;
    imm_value_low = 0x83;
    x_value = 0x95;
    uint8_t dest_addr_low = 0xF0;
    uint8_t dest_addr_high = 0x05;
    uint16_t dest_addr = static_cast<uint16_t>(dest_addr_high) << 8 | dest_addr_low;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8006;
    exp_state.accumulator = lda_value;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (x_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},
        
        {0x8004, CPU::OPCODE::STA_INDX},
        {0x8005, imm_value_low},

        {imm_value_low + x_value, dest_addr_low},
        //{imm_value_low + x_value + 1, dest_addr_high},
        {(imm_value_low + x_value + 1) & 0x00FF, dest_addr_high}, // indexed addr crosses page, meaning low byte only will wrap (ie. will always stay on zero page)
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(dest_addr) == lda_value);
    //PRINT_STATES();
    
    // STA_INDY
    lda_value = 0x7F;
    imm_value_low = 0x4F;
    y_value = 0xCA;
    dest_addr_low = 0x33;
    dest_addr_high = 0x06;
    dest_addr = static_cast<uint16_t>(dest_addr_high) << 8 | dest_addr_low;

    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8006;
    exp_state.accumulator = lda_value;
    exp_state.index_Y = y_value;
    exp_state.flags.negative_f = (y_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, lda_value},
        {0x8002, CPU::OPCODE::LDY_IMM},
        {0x8003, y_value},
        
        {0x8004, CPU::OPCODE::STA_INDY},
        {0x8005, imm_value_low},

        {imm_value_low, dest_addr_low},
        {imm_value_low + 1, dest_addr_high},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(dest_addr + y_value) == lda_value);
    //PRINT_STATES();
    
}

TEST_CASE("CPU STX"){
    // Store X in Memory
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // STX_ABS
    uint8_t x_value = 0x8D;
    uint8_t imm_value_low = 0xA5;
    uint8_t imm_value_high = 0x02;
    uint16_t imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8005;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (x_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value) ? 0 : 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::STX_ABS},
        {0x8003, imm_value_low},
        {0x8004, imm_value_high},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_addr) == x_value);

    // STX_ZPG
    x_value = 0xFF;
    imm_value_low = 0xC1;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8004;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (x_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::STX_ZPG},
        {0x8003, imm_value_low},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low) == x_value);

    // STX_ZPGY
    x_value = 0x77;
    uint8_t y_value = 0x22;
    imm_value_low = 0xAA;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8006;
    exp_state.index_X = x_value;
    exp_state.index_Y = y_value;
    exp_state.flags.negative_f = (y_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM},
        {0x8001, x_value},
        {0x8002, CPU::OPCODE::LDY_IMM},
        {0x8003, y_value},
        {0x8004, CPU::OPCODE::STX_ZPGY},
        {0x8005, imm_value_low},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low + y_value) == x_value);
}

TEST_CASE("CPU STY"){
    // Store Y in Memory
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // STY_ABS
    uint8_t y_value = 0x8D;
    uint8_t imm_value_low = 0xA5;
    uint8_t imm_value_high = 0x02;
    uint16_t imm_addr = (static_cast<uint16_t>(imm_value_high) << 8) | imm_value_low;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8005;
    exp_state.index_Y = y_value;
    exp_state.flags.negative_f = (y_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value) ? 0 : 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::STY_ABS},
        {0x8003, imm_value_low},
        {0x8004, imm_value_high},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_addr) == y_value);

    // STY_ZPG
    y_value = 0xFF;
    imm_value_low = 0xC1;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8004;
    exp_state.index_Y = y_value;
    exp_state.flags.negative_f = (y_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(y_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::STY_ZPG},
        {0x8003, imm_value_low},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low) == y_value);

    // STY_ZPGX
    y_value = 0x77;
    uint8_t x_value = 0x22;
    imm_value_low = 0xAA;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8006;
    exp_state.index_Y = y_value;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (x_value) & 0x80 ? 1 : 0;
    exp_state.flags.zero_f = static_cast<uint8_t>(x_value) ? 0 : 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM},
        {0x8001, y_value},
        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},
        {0x8004, CPU::OPCODE::STY_ZPGX},
        {0x8005, imm_value_low},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem(imm_value_low + x_value) == y_value);
}

TEST_CASE("CPU BCC"){
    // Branch on Carry clear
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE


    // branch taken, positive relative addr
    /*
     * Verified expected behaviour with visual6502.org
     * 0000: 18 90 03 00 00 00 a9 02
     */
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t lda_value = 0x02;
    uint8_t branch_offset = static_cast<uint8_t>(static_cast<int8_t>(3));
    exp_state.program_counter = 0x8003 + branch_offset + 2; // +2 for LDA
    exp_state.flags.carry_f = 0;
    exp_state.accumulator = lda_value;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::CLC_IMPL}, // CLC
        {0x8001, CPU::OPCODE::BCC_REL}, // BCC
        {0x8002, static_cast<uint8_t>(branch_offset)}, // offset = 3
        //{0x8003, 0x00},
        //{0x8004, 0x00},
        //{0x8005, 0x00},
        {0x8006, CPU::OPCODE::LDA_IMM}, // LDA_IMM
        {0x8007, lda_value}, // lda value = 2

    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    REQUIRE(cpu.status_flags.carry == 0);
    cpu.step();
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // branch taken, negative relative address
    /*
     * Verified expected behaviour with visual6502.org
     * 0000: 18 90 07 00 00 00 00 00 00 00 90 f7
     */
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::CLC_IMPL},

        {0x8001, CPU::OPCODE::BCC_REL},
        {0x8002, 0x07},

        {0x800A, CPU::OPCODE::BCC_REL},
        {0x800B, 0xf7},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    cpu.step();
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // branch not taken
    /*
     * Verified expected behaviour with visual6502.org
     *  0000: a9 01 69 ff 90 05
     */
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8006;
    exp_state.accumulator = 0x00; // 0xFF + 0x01 = 0x00 (carry = 1)
    exp_state.flags.carry_f = 1;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, 0x01},

        {0x8002, CPU::OPCODE::ADC_IMM},
        {0x8003, 0xFF},

        {0x8004, CPU::OPCODE::BCC_REL},
        {0x8005, 0x05},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    cpu.step();
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU BCS"){
    // Branch on Carry set
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE


    // branch not taken
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.flags.carry_f = 0;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::CLC_IMPL}, // CLC
        {0x8001, CPU::OPCODE::BCS_REL}, // BCC
        {0x8002, 0x05},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    REQUIRE(cpu.status_flags.carry == 0);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // branch taken, positive relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x800B;
    exp_state.accumulator = 0x00; // 0xFF + 0x01 = 0x00 (carry = 1)
    exp_state.flags.carry_f = 1;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, 0x01},

        {0x8002, CPU::OPCODE::ADC_IMM},
        {0x8003, 0xFF},

        {0x8004, CPU::OPCODE::BCS_REL},
        {0x8005, 0x05},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    cpu.step();
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // branch taken, negative relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8000;
    exp_state.accumulator = 0x00; // 0xFF + 0x01 = 0x00 (carry = 1)
    exp_state.flags.carry_f = 1;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, 0x01},

        {0x8002, CPU::OPCODE::ADC_IMM},
        {0x8003, 0xFF},

        {0x8004, CPU::OPCODE::BCS_REL},
        {0x8005, 0xFA},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    cpu.step();
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU BEQ"){
    // Branch on Equal (zero_f set)
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // branch not taken
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.accumulator = 0x05;
    exp_state.program_counter = 0x8004;
    exp_state.flags.zero_f = 0;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, 0x05},
        {0x8002, CPU::OPCODE::BEQ_REL}, 
        {0x8003, 0x05},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    REQUIRE(cpu.status_flags.zero == 0);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // branch taken, positive relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8004 + 0x7F;
    exp_state.accumulator = 0x00;
    exp_state.flags.zero_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, 0x00},
        {0x8002, CPU::OPCODE::BEQ_REL}, 
        {0x8003, 0x7F},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    REQUIRE(cpu.status_flags.zero == 1);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // branch taken, negative relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = static_cast<uint16_t>(static_cast<int32_t>(0x8004) - 128);
    exp_state.flags.zero_f = 1;
    exp_state.accumulator = 0x00;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM},
        {0x8001, 0x00},
        {0x8002, CPU::OPCODE::BEQ_REL}, 
        {0x8003, 0x80},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.step();
    REQUIRE(cpu.status_flags.zero == 1);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU BNE"){
    // Branch on Not Equal (zero_f set)
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // branch not taken
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.zero_f = 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BNE_REL}, 
        {0x8001, 0x05},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.zero = 1; // force
    REQUIRE(cpu.status_flags.zero == 1);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // branch taken, positive relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002 + 0x7F;
    exp_state.flags.zero_f = 0;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BNE_REL}, 
        {0x8001, 0x7F},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.zero = 0; // force
    REQUIRE(cpu.status_flags.zero == 0);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // branch taken, negative relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.flags.zero_f = 0;
    exp_state.program_counter = static_cast<uint16_t>(static_cast<int32_t>(0x8002) - 128);
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BNE_REL}, 
        {0x8001, 0x80},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.zero = 0; // force
    REQUIRE(cpu.status_flags.zero == 0);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU BMI"){
    // Branch on Minus (negative_f set)
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // branch not taken
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.negative_f = 0;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BMI_REL}, 
        {0x8001, 0x05},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.negative = 0; // force
    REQUIRE(cpu.status_flags.negative == 0);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // branch taken, positive relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002 + 0x7F;
    exp_state.flags.negative_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BMI_REL}, 
        {0x8001, 0x7F},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.negative = 1; // force
    REQUIRE(cpu.status_flags.negative == 1);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    
    // branch taken, negative relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = static_cast<uint16_t>(static_cast<int32_t>(0x8002) - 128);
    exp_state.flags.negative_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BMI_REL}, 
        {0x8001, 0x80},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.negative = 1; // force
    REQUIRE(cpu.status_flags.negative == 1);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU BPL"){
    // Branch on Plus (negative_f clear)
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // branch not taken
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.negative_f = 1;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BPL_REL}, 
        {0x8001, 0x05},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.negative = 1; // force
    REQUIRE(cpu.status_flags.negative == 1);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // branch taken, positive relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002 + 0x7F;
    exp_state.flags.negative_f = 0;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BPL_REL}, 
        {0x8001, 0x7F},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.negative = 0; // force
    REQUIRE(cpu.status_flags.negative == 0);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    
    // branch taken, negative relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = static_cast<uint16_t>(static_cast<int32_t>(0x8002) - 128);
    exp_state.flags.negative_f = 0;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BPL_REL}, 
        {0x8001, 0x80},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.negative = 0; // force
    REQUIRE(cpu.status_flags.negative == 0);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU BVS"){
    // Branch on Overflow set
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // branch not taken
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.flags.overflow_f = 0;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BVS_REL}, 
        {0x8001, 0x05},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.overflow = 0; // force
    REQUIRE(cpu.status_flags.overflow == 0);
    cpu.step();

    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // branch taken, positive relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002 + 0x7F;
    //printf("expecting pc = 0x%4x\n", exp_state.program_counter);
    exp_state.flags.overflow_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BVS_REL}, 
        {0x8001, 0x7F},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.overflow = 1; // force
    REQUIRE(cpu.status_flags.overflow == 1);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // branch taken, negative relative offset
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = static_cast<uint16_t>(static_cast<int32_t>(0x8002) - 128);
    exp_state.flags.overflow_f = 1;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::BVS_REL}, 
        {0x8001, 0x80},
    }
    };
    load_program_and_power_up(cpu, program);

    cpu.status_flags.overflow = 1; // force
    REQUIRE(cpu.status_flags.overflow == 1);
    cpu.step();

    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU AND"){
    // AND with accumulator
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // AND_IMM
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0xA7;
    uint8_t mem_value = 0x89;
    exp_state.flags.negative_f = (acc_value & mem_value & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.accumulator = acc_value & mem_value;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::AND_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // AND_ZPG
    exp_state = CPU_STATE(cpu);
    acc_value = 0xAA;
    mem_value = 0x55;
    uint8_t zpg_addr_low = 0xE0;
    exp_state.flags.negative_f = (acc_value & mem_value & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.accumulator = acc_value & mem_value;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::AND_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // AND_ZPGX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x08;
    mem_value = 0x7E;
    zpg_addr_low = 0x57;
    uint8_t x_value = 0x20;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (acc_value & mem_value & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.accumulator = acc_value & mem_value;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::AND_ZPGX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // AND_ABS
    exp_state = CPU_STATE(cpu);
    acc_value = 0x74;
    mem_value = 0x82;
    uint8_t mem_addr_low = 0xA7;
    uint8_t mem_addr_high = 0x05;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.flags.negative_f = (acc_value & mem_value & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.accumulator = acc_value & mem_value;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::AND_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // AND_ABSX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x74;
    x_value = 0x5D;
    mem_value = 0x71;
    mem_addr_low = 0xD9;
    mem_addr_high = 0x02;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (acc_value & mem_value & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.accumulator = acc_value & mem_value;
    exp_state.program_counter = 0x8007;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::AND_ABSX}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // AND_ABSY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x11;
    uint8_t y_value = 0x08;
    mem_value = 0x11;
    mem_addr_low = 0x00;
    mem_addr_high = 0x02;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_Y = y_value;
    exp_state.flags.negative_f = (acc_value & mem_value & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.accumulator = acc_value & mem_value;
    exp_state.program_counter = 0x8007;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::AND_ABSY}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // AND_INDX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x8A;
    mem_value = 0xFF;
    x_value = 0x35;
    zpg_addr_low = 0xF0;
    mem_addr_low = 0x7F;
    mem_addr_high = 0x03;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_X = x_value;
    exp_state.flags.negative_f = (acc_value & mem_value & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.accumulator = acc_value & mem_value;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::AND_INDX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_addr_low},
        {(zpg_addr_low + x_value + 1) & 0x00FF, mem_addr_high}, // indexed addr crosses page, meaning low byte only will wrap (ie. will always stay on zero page)

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // AND_INDY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x92;
    mem_value = 0x75;
    y_value = 0x78;
    zpg_addr_low = 0xA5;
    mem_addr_low = 0x99;
    mem_addr_high = 0x07;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_Y = y_value;
    exp_state.flags.negative_f = (acc_value & mem_value & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.accumulator = acc_value & mem_value;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::AND_INDY}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low, mem_addr_low},
        {zpg_addr_low + 1, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU ADC"){
    // Add with carry
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // ADC_IMM
    // no overflow, no carry
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x0F;
    uint8_t mem_value = 0x05;
    uint8_t carry = 0x01;
    uint16_t result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ADC_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // ADC_IMM
    // overflow, no carry
    exp_state = CPU_STATE(cpu);
    acc_value = 0x7F;
    mem_value = 0x02;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ADC_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ADC_IMM
    // no overflow, carry
    exp_state = CPU_STATE(cpu);
    acc_value = 0xEF;
    mem_value = 0x12;
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ADC_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ADC_IMM
    // zero, no overflow, no carry
    exp_state = CPU_STATE(cpu);
    acc_value = 0xFB; // -5
    mem_value = 0x05; // 5
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ADC_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ADC_ZPG
    exp_state = CPU_STATE(cpu);
    acc_value = 0x55;
    mem_value = 0x38;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8004;

    uint8_t zpg_addr_low = 0xE0;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ADC_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();


    // AND_ZPGX
    exp_state = CPU_STATE(cpu);
    acc_value = 0xA4;
    mem_value = 0x50;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8006;

    zpg_addr_low = 0x33;
    uint8_t x_value = 0xA8;
    exp_state.index_X = x_value;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::ADC_ZPGX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // AND_ABS
    exp_state = CPU_STATE(cpu);
    acc_value = 0xF7;
    mem_value = 0x08;
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8005;

    uint8_t mem_addr_low = 0xA7;
    uint8_t mem_addr_high = 0x05;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ADC_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.status_flags.carry = carry;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // AND_ABSX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x80;
    mem_value = 0x7E;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8007;

    x_value = 0xFF;
    mem_addr_low = 0x98;
    mem_addr_high = 0x05;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_X = x_value;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::ADC_ABSX}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // AND_ABSY
    exp_state = CPU_STATE(cpu);
    acc_value = 0xBE;
    mem_value = 0x0B;
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8007;
    uint8_t y_value = 0xA1;

    mem_addr_low = 0x97;
    mem_addr_high = 0x03;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_Y = y_value;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::ADC_ABSY}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // AND_INDX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x7F;
    mem_value = 0x02;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8006;
    
    x_value = 0x35;
    zpg_addr_low = 0xF5;
    mem_addr_low = 0x55;
    mem_addr_high = 0x07;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_X = x_value;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::ADC_INDX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_addr_low},
        //{zpg_addr_low + x_value + 1, mem_addr_high},
        {(zpg_addr_low + x_value + 1) & 0x00FF, mem_addr_high}, // indexed addr crosses page, meaning low byte only will wrap (ie. will always stay on zero page)

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // AND_INDY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x99;
    mem_value = 0x11;
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) + mem_value + carry;
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = (~(acc_value ^ mem_value) & (acc_value ^ exp_state.accumulator)) & 0x80 ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 1 : 0;
    exp_state.program_counter = 0x8006;

    y_value = 0x8F;
    zpg_addr_low = 0xBB;
    mem_addr_low = 0xCA;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_Y = y_value;

    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::ADC_INDY}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low, mem_addr_low},
        {zpg_addr_low + 1, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU SBC"){
    // Subtract With Borrow
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // SBC_IMM
    // no overflow, no carry
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x05;
    uint8_t mem_value = 0x03;
    uint8_t carry = 0x01;
    uint16_t result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::SBC_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_IMM
    // overflow, no carry
    exp_state = CPU_STATE(cpu);
    acc_value = 0x80; 
    mem_value = 0x0F; 
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::SBC_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_IMM
    // no overflow, carry
    exp_state = CPU_STATE(cpu);
    acc_value = 0x00;
    mem_value = 0x20; 
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::SBC_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_IMM
    // zero, no overflow, no carry
    exp_state = CPU_STATE(cpu);
    acc_value = 0x05; 
    mem_value = 0x05; 
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::SBC_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_ZPG
    exp_state = CPU_STATE(cpu);
    acc_value = 0x55;
    mem_value = 0x38;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8004;

    uint8_t zpg_addr_low = 0xE0;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::SBC_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_ZPGX
    exp_state = CPU_STATE(cpu);
    acc_value = 0xA4; 
    mem_value = 0x50;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8006;

    zpg_addr_low = 0x33;
    uint8_t x_value = 0xA8;
    exp_state.index_X = x_value;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::SBC_ZPGX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // SBC_ABS
    exp_state = CPU_STATE(cpu);
    acc_value = 0xF7;
    mem_value = 0x08;
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8005;

    uint8_t mem_addr_low = 0xA7;
    uint8_t mem_addr_high = 0x05;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::SBC_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.status_flags.carry = carry;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_ABSX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x80;
    mem_value = 0x7E;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8007;

    x_value = 0xFF;
    mem_addr_low = 0x98;
    mem_addr_high = 0x05;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_X = x_value;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::SBC_ABSX}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_ABSY
    exp_state = CPU_STATE(cpu);
    acc_value = 0xBE;
    mem_value = 0x0B;
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8007;
    uint8_t y_value = 0xA1;

    mem_addr_low = 0x97;
    mem_addr_high = 0x03;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_Y = y_value;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::SBC_ABSY}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_INDX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x7F;
    mem_value = 0x02;
    carry = 0x01;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8006;
    
    x_value = 0x35;
    zpg_addr_low = 0xF5;
    mem_addr_low = 0x55;
    mem_addr_high = 0x07;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_X = x_value;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::SBC_INDX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_addr_low},
        //{zpg_addr_low + x_value + 1, mem_addr_high},
        {(zpg_addr_low + x_value + 1) & 0x00FF, mem_addr_high}, // indexed addr crosses page, meaning low byte only will wrap (ie. will always stay on zero page)

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // SBC_INDY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x99;
    mem_value = 0x11;
    carry = 0x00;
    result = static_cast<uint16_t>(acc_value) - mem_value - (!carry);
    exp_state.accumulator = static_cast<uint8_t>(result);
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = (exp_state.accumulator) ? 0 : 1;
    exp_state.flags.overflow_f = ((acc_value ^ mem_value) & (acc_value ^ result) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (result > 0xFF) ? 0 : 1;
    exp_state.program_counter = 0x8006;

    y_value = 0x8F;
    zpg_addr_low = 0xBB;
    mem_addr_low = 0xCA;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_Y = y_value;

    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::SBC_INDY}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low, mem_addr_low},
        {zpg_addr_low + 1, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU ORA"){
    // OR with accumulator
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // ORA_IMM
    // negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x75;
    uint8_t mem_value = 0xF4;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ORA_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // ORA_IMM
    // zero
    exp_state = CPU_STATE(cpu);
    acc_value = 0x00;
    mem_value = 0x00;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ORA_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // ORA_ZPG
    exp_state = CPU_STATE(cpu);
    acc_value = 0x76;
    mem_value = 0x67;
    uint8_t zpg_addr_low = 0x5E;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ORA_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ORA_ZPGX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x76;
    mem_value = 0x67;
    zpg_addr_low = 0x5E;
    uint8_t x_value = 0x89;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::ORA_ZPGX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low+x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ORA_ABS
    exp_state = CPU_STATE(cpu);
    acc_value = 0x91;
    mem_value = 0x1E;
    uint8_t mem_addr_low = 0x10;
    uint8_t mem_addr_high = 0x02;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ORA_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ORA_ABSX
    exp_state = CPU_STATE(cpu);
    acc_value = 0xAA;
    mem_value = 0x02;
    mem_addr_low = 0xEE;
    mem_addr_high = 0x05;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x50;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8007;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::ORA_ABSX}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ORA_ABSY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x32;
    mem_value = 0x70;
    mem_addr_low = 0x0D;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    uint8_t y_value = 0x1E;
    exp_state.index_Y = y_value;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8007;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::ORA_ABSY}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ORA_INDX
    exp_state = CPU_STATE(cpu);
    acc_value = 0xB8;
    zpg_addr_low = 0x8F;
    mem_value = 0x8F;
    mem_addr_low = 0x5C;
    mem_addr_high = 0x02;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x21;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::ORA_INDX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_addr_low},
        {zpg_addr_low + x_value + 1, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ORA_INDY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x32;
    zpg_addr_low = 0xD0;
    mem_value = 0x70;
    mem_addr_low = 0x0D;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    y_value = 0x22;
    exp_state.index_Y = y_value;
    exp_state.accumulator = acc_value | mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::ORA_INDY}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low, mem_addr_low},
        {zpg_addr_low + 1, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU EOR"){
    // XOR with accumulator
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // EOR_IMM
    // negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x75;
    uint8_t mem_value = 0xF4;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::EOR_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // EOR_IMM
    // zero
    exp_state = CPU_STATE(cpu);
    acc_value = 0xF4;
    mem_value = 0xF4;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::EOR_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // EOR_ZPG
    exp_state = CPU_STATE(cpu);
    acc_value = 0x76;
    mem_value = 0x67;
    uint8_t zpg_addr_low = 0x5E;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::EOR_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // EOR_ZPGX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x76;
    mem_value = 0x67;
    zpg_addr_low = 0x5E;
    uint8_t x_value = 0x89;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::EOR_ZPGX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low+x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // EOR_ABS
    exp_state = CPU_STATE(cpu);
    acc_value = 0x91;
    mem_value = 0x1E;
    uint8_t mem_addr_low = 0x10;
    uint8_t mem_addr_high = 0x02;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::EOR_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // EOR_ABSX
    exp_state = CPU_STATE(cpu);
    acc_value = 0xAA;
    mem_value = 0x02;
    mem_addr_low = 0xEE;
    mem_addr_high = 0x05;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x50;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8007;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::EOR_ABSX}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // EOR_ABSY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x32;
    mem_value = 0x70;
    mem_addr_low = 0x0D;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    uint8_t y_value = 0x1E;
    exp_state.index_Y = y_value;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8007;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::EOR_ABSY}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // EOR_INDX
    exp_state = CPU_STATE(cpu);
    acc_value = 0xB8;
    zpg_addr_low = 0x8F;
    mem_value = 0x8F;
    mem_addr_low = 0x5C;
    mem_addr_high = 0x02;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x21;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::EOR_INDX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_addr_low},
        {zpg_addr_low + x_value + 1, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // EOR_INDY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x32;
    zpg_addr_low = 0xD0;
    mem_value = 0x70;
    mem_addr_low = 0x0D;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    y_value = 0x22;
    exp_state.index_Y = y_value;
    exp_state.accumulator = acc_value ^ mem_value;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::EOR_INDY}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low, mem_addr_low},
        {zpg_addr_low + 1, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU CMP"){
    // Compare Accumulator with operand (only sets flags, memory and acc unchanged)
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // CMP_IMM
    // negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x75;
    uint8_t mem_value = 0xF4;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::CMP_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CMP_IMM
    // zero
    exp_state = CPU_STATE(cpu);
    acc_value = 0xF4;
    mem_value = 0xF4;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::CMP_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CMP_IMM
    // negative, acc > mem
    exp_state = CPU_STATE(cpu);
    acc_value = 0x84;
    mem_value = 0xFD;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::CMP_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CMP_ZPG
    exp_state = CPU_STATE(cpu);
    acc_value = 0x76;
    mem_value = 0x67;
    uint8_t zpg_addr_low = 0x5E;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::CMP_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CMP_ZPGX
    exp_state = CPU_STATE(cpu);
    acc_value = 0x76;
    mem_value = 0x67;
    zpg_addr_low = 0x5E;
    uint8_t x_value = 0x89;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM},
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::CMP_ZPGX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low+x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CMP_ABS
    exp_state = CPU_STATE(cpu);
    acc_value = 0x91;
    mem_value = 0x1E;
    uint8_t mem_addr_low = 0x10;
    uint8_t mem_addr_high = 0x02;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::CMP_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CMP_ABSX
    exp_state = CPU_STATE(cpu);
    acc_value = 0xAA;
    mem_value = 0x02;
    mem_addr_low = 0xEE;
    mem_addr_high = 0x05;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x50;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8007;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::CMP_ABSX}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CMP_ABSY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x32;
    mem_value = 0x70;
    mem_addr_low = 0x0D;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    uint8_t y_value = 0x1E;
    exp_state.index_Y = y_value;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8007;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::CMP_ABSY}, 
        {0x8005, mem_addr_low},
        {0x8006, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CMP_INDX
    exp_state = CPU_STATE(cpu);
    acc_value = 0xB8;
    zpg_addr_low = 0x8F;
    mem_value = 0x8F;
    mem_addr_low = 0x5C;
    mem_addr_high = 0x02;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x21;
    exp_state.index_X = x_value;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDX_IMM}, 
        {0x8003, x_value},

        {0x8004, CPU::OPCODE::CMP_INDX}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low + x_value, mem_addr_low},
        {zpg_addr_low + x_value + 1, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CMP_INDY
    exp_state = CPU_STATE(cpu);
    acc_value = 0x32;
    zpg_addr_low = 0xD0;
    mem_value = 0x70;
    mem_addr_low = 0x0D;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    y_value = 0x22;
    exp_state.index_Y = y_value;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((acc_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8006;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LDY_IMM}, 
        {0x8003, y_value},

        {0x8004, CPU::OPCODE::CMP_INDY}, 
        {0x8005, zpg_addr_low},

        {zpg_addr_low, mem_addr_low},
        {zpg_addr_low + 1, mem_addr_high},

        {mem_addr + y_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU CPX"){
    // Compare X index with operand (only sets flags, memory and X unchanged)
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // CPX_IMM
    // negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t x_value = 0x05;
    uint8_t mem_value = 0x92;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPX_IMM
    // zero
    exp_state = CPU_STATE(cpu);
    x_value = 0x87;
    mem_value = 0x87;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPX_IMM
    // negative, acc > mem
    exp_state = CPU_STATE(cpu);
    x_value = 0x84;
    mem_value = 0xFD;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPX_ZPG
    exp_state = CPU_STATE(cpu);
    x_value = 0x8E;
    mem_value = 0x99;
    uint8_t zpg_addr_low = 0x5E;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CPX_ABS
    exp_state = CPU_STATE(cpu);
    x_value = 0x8A;
    mem_value = 0x08;
    uint8_t mem_addr_low = 0x10;
    uint8_t mem_addr_high = 0x02;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU CPX"){
    // Compare X index with operand (only sets flags, memory and X unchanged)
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // CPX_IMM
    // negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t x_value = 0xB7;
    uint8_t mem_value = 0x09;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPX_IMM
    // zero
    exp_state = CPU_STATE(cpu);
    x_value = 0x9D;
    mem_value = 0x9D;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPX_IMM
    // negative, acc > mem
    exp_state = CPU_STATE(cpu);
    x_value = 0x84;
    mem_value = 0xFD;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPX_ZPG
    exp_state = CPU_STATE(cpu);
    x_value = 0x88;
    mem_value = 0x99;
    uint8_t zpg_addr_low = 0x5E;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CPX_ABS
    exp_state = CPU_STATE(cpu);
    x_value = 0xEC;
    mem_value = 0xAF;
    uint8_t mem_addr_low = 0x10;
    uint8_t mem_addr_high = 0x02;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = (x_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((x_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (x_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::CPX_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU CPY"){
    // Compare Y index with operand (only sets flags, memory and Y unchanged)
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // CPY_IMM
    // negative
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t y_value = 0x8F;
    uint8_t mem_value = 0x07;
    exp_state.index_Y = y_value;
    exp_state.flags.zero_f = (y_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((y_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (y_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM}, 
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::CPY_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPY_IMM
    // zero
    exp_state = CPU_STATE(cpu);
    y_value = 0x6C;
    mem_value = 0x6C;
    exp_state.index_Y = y_value;
    exp_state.flags.zero_f = (y_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((y_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (y_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM}, 
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::CPY_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPY_IMM
    // negative, acc > mem
    exp_state = CPU_STATE(cpu);
    y_value = 0x84;
    mem_value = 0xFD;
    exp_state.index_Y = y_value;
    exp_state.flags.zero_f = (y_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((y_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (y_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM}, 
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::CPY_IMM}, 
        {0x8003, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // CPY_ZPG
    exp_state = CPU_STATE(cpu);
    y_value = 0x62;
    mem_value = 0x9E;
    uint8_t zpg_addr_low = 0x5E;
    exp_state.index_Y = y_value;
    exp_state.flags.zero_f = (y_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((y_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (y_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM}, 
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::CPY_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // CPY_ABS
    exp_state = CPU_STATE(cpu);
    y_value = 0x09;
    mem_value = 0xE8;
    uint8_t mem_addr_low = 0x10;
    uint8_t mem_addr_high = 0x02;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.index_Y = y_value;
    exp_state.flags.zero_f = (y_value == mem_value) ? 1 : 0;
    exp_state.flags.negative_f = ((y_value - mem_value) & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (y_value >= mem_value) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDY_IMM}, 
        {0x8001, y_value},

        {0x8002, CPU::OPCODE::CPY_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU ASL"){
    // Shift Left One Bit
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // ASL_IMM
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x8F;
    exp_state.accumulator = acc_value << 1;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8003;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ASL_ACC}, 
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ASL_ZPG
    exp_state = CPU_STATE(cpu);
    uint8_t mem_value = 0x79;
    uint8_t zpg_addr_low = 0xA8;
    uint8_t exp_value = mem_value << 1;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8002;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::ASL_ZPG}, 
        {0x8001, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ASL_ZPGX
    exp_state = CPU_STATE(cpu);
    mem_value = 0x23;
    zpg_addr_low = 0x80;
    uint8_t x_value = 0x20;
    exp_value = mem_value << 1;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::ASL_ZPGX}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ASL_ABS
    exp_state = CPU_STATE(cpu);
    mem_value = 0x80;
    uint8_t mem_addr_low = 0x75;
    uint8_t mem_addr_high = 0x06;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_value = mem_value << 1;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8003;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::ASL_ABS}, 
        {0x8001, mem_addr_low},
        {0x8002, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ASL_ABSX
    exp_state = CPU_STATE(cpu);
    mem_value = 0xE9;
    mem_addr_low = 0x1A;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x27;
    exp_value = mem_value << 1;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::ASL_ABSX}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU LSR"){
    // Shift Right One Bit 
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // LSR_IMM
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x8F;
    exp_state.accumulator = acc_value >> 1;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.flags.negative_f = 0;
    exp_state.flags.carry_f = (acc_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8003;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::LSR_ACC}, 
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // LSR_ZPG
    exp_state = CPU_STATE(cpu);
    uint8_t mem_value = 0x01;
    uint8_t zpg_addr_low = 0xA8;
    uint8_t exp_value = mem_value >> 1;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = 0;
    exp_state.flags.carry_f = (mem_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8002;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LSR_ZPG}, 
        {0x8001, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // LSR_ZPGX
    exp_state = CPU_STATE(cpu);
    mem_value = 0x76;
    zpg_addr_low = 0x80;
    uint8_t x_value = 0x20;
    exp_value = mem_value >> 1;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = 0;
    exp_state.flags.carry_f = (mem_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::LSR_ZPGX}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // LSR_ABS
    exp_state = CPU_STATE(cpu);
    mem_value = 0x80;
    uint8_t mem_addr_low = 0x75;
    uint8_t mem_addr_high = 0x06;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_value = mem_value >> 1;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = 0;
    exp_state.flags.carry_f = (mem_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8003;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LSR_ABS}, 
        {0x8001, mem_addr_low},
        {0x8002, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // LSR_ABSX
    exp_state = CPU_STATE(cpu);
    mem_value = 0xE9;
    mem_addr_low = 0x1A;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x27;
    exp_value = mem_value >> 1;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = 0;
    exp_state.flags.carry_f = (mem_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::LSR_ABSX}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU ROL"){
    // Rotate Left One Bit
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // ROL_IMM
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x8F;
    uint8_t carry = 1;
    exp_state.accumulator = (acc_value << 1) | carry;
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8003;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ROL_ACC}, 
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ROL_ZPG
    exp_state = CPU_STATE(cpu);
    uint8_t mem_value = 0x79;
    uint8_t zpg_addr_low = 0xA8;
    carry = 0;
    uint8_t exp_value = (mem_value << 1) | carry;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8002;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::ROL_ZPG}, 
        {0x8001, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ROL_ZPGX
    exp_state = CPU_STATE(cpu);
    mem_value = 0x00;
    zpg_addr_low = 0x80;
    uint8_t x_value = 0x20;
    carry = 1;
    exp_value = (mem_value << 1) | carry;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::ROL_ZPGX}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ROL_ABS
    exp_state = CPU_STATE(cpu);
    mem_value = 0x01;
    uint8_t mem_addr_low = 0x75;
    uint8_t mem_addr_high = 0x06;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    carry = 0;
    exp_value = (mem_value << 1) | carry;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8003;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::ROL_ABS}, 
        {0x8001, mem_addr_low},
        {0x8002, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ROL_ABSX
    exp_state = CPU_STATE(cpu);
    mem_value = 0xE9;
    mem_addr_low = 0x1A;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x27;
    carry = 1;
    exp_value = (mem_value << 1) | carry;
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::ROL_ABSX}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU ROR"){
    // Rotate Right One Bit
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // ROR_IMM
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x8F;
    uint8_t carry = 1;
    exp_state.accumulator = (acc_value >> 1) | (carry ? 0x80 : 0x00);
    exp_state.flags.zero_f = exp_state.accumulator ? 0 : 1;
    exp_state.flags.negative_f = (exp_state.accumulator & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (acc_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8003;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::ROR_ACC}, 
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ROR_ZPG
    exp_state = CPU_STATE(cpu);
    uint8_t mem_value = 0x79;
    uint8_t zpg_addr_low = 0xA8;
    carry = 0;
    uint8_t exp_value = (mem_value >> 1) | (carry ? 0x80 : 0x00);
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8002;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::ROR_ZPG}, 
        {0x8001, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ROR_ZPGX
    exp_state = CPU_STATE(cpu);
    mem_value = 0x01;
    zpg_addr_low = 0x80;
    uint8_t x_value = 0x20;
    carry = 1;
    exp_value = (mem_value >> 1) | (carry ? 0x80 : 0x00);
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::ROR_ZPGX}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ROR_ABS
    exp_state = CPU_STATE(cpu);
    mem_value = 0x01;
    uint8_t mem_addr_low = 0x75;
    uint8_t mem_addr_high = 0x06;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    carry = 0;
    exp_value = (mem_value >> 1) | (carry ? 0x80 : 0x00);
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8003;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::ROR_ABS}, 
        {0x8001, mem_addr_low},
        {0x8002, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // ROR_ABSX
    exp_state = CPU_STATE(cpu);
    mem_value = 0xE9;
    mem_addr_low = 0x1A;
    mem_addr_high = 0x04;
    mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    x_value = 0x27;
    carry = 1;
    exp_value = (mem_value >> 1) | (carry ? 0x80 : 0x00);
    exp_state.index_X = x_value;
    exp_state.flags.zero_f = exp_value ? 0 : 1;
    exp_state.flags.negative_f = (exp_value & 0x80) ? 1 : 0;
    exp_state.flags.carry_f = (mem_value & 0x01) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDX_IMM}, 
        {0x8001, x_value},

        {0x8002, CPU::OPCODE::ROR_ABSX}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr + x_value, mem_value},
    }
    };
    load_program_and_power_up(cpu, program);
    cpu.status_flags.carry = carry;
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU BIT"){
    // Rotate Right One Bit
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // BIT_ZPG
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t acc_value = 0x8F;
    uint8_t mem_value = 0x4C;
    uint8_t zpg_addr_low = 0x2C;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.flags.negative_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.flags.overflow_f = (mem_value & 0x40) ? 1 : 0;
    exp_state.program_counter = 0x8004;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::BIT_ZPG}, 
        {0x8003, zpg_addr_low},

        {zpg_addr_low, mem_value},
    }
    };
    load_program_and_power_up(cpu, program); 
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // BIT_ABS
    exp_state = CPU_STATE(cpu);
    acc_value = 0x43;
    mem_value = 0x84;
    uint8_t mem_addr_low = 0xA7;
    uint8_t mem_addr_high = 0x05;
    uint16_t mem_addr = (static_cast<uint16_t>(mem_addr_high) << 8) | mem_addr_low;
    exp_state.accumulator = acc_value;
    exp_state.flags.zero_f = (acc_value & mem_value) ? 0 : 1;
    exp_state.flags.negative_f = (mem_value & 0x80) ? 1 : 0;
    exp_state.flags.overflow_f = (mem_value & 0x40) ? 1 : 0;
    exp_state.program_counter = 0x8005;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::LDA_IMM}, 
        {0x8001, acc_value},

        {0x8002, CPU::OPCODE::BIT_ABS}, 
        {0x8003, mem_addr_low},
        {0x8004, mem_addr_high},

        {mem_addr, mem_value},
    }
    };
    load_program_and_power_up(cpu, program); 
    cpu.step();
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU BRK"){
    // Break
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // BRK_IMPL
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t brk_addr_low = 0x56;
    uint8_t brk_addr_high = 0xA0;
    uint16_t brk_addr = (static_cast<uint16_t>(brk_addr_high) << 8) | brk_addr_low;

    uint8_t init_status = 0b1010'1001;
    uint8_t exp_status = init_status | 0x04; // I flag
    uint8_t exp_stack_status = init_status | 0x10; // B flag
    
    exp_state.program_counter = brk_addr;
    exp_state.status = exp_status;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {RAM::VEC_ADDR::BRK_VEC, brk_addr_low},
        {RAM::VEC_ADDR::BRK_VEC+1, brk_addr_high},

        {0x8000, CPU::OPCODE::BRK_IMPL}, 

    }
    };
    load_program_and_power_up(cpu, program); 
    exp_state.stack_pointer = cpu.stack_pointer - 3;
    cpu.status = init_status;
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+1) == exp_stack_status);
    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+2) == 0x02);
    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+3) == 0x80);
    //PRINT_STATES();
}

TEST_CASE("CPU NMI"){
    // Non-Maskable Interrupt
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // BRK_IMPL
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t nmi_addr_low = 0x56;
    uint8_t nmi_addr_high = 0xA0;
    uint16_t nmi_addr = (static_cast<uint16_t>(nmi_addr_high) << 8) | nmi_addr_low;

    uint8_t init_status = 0b1010'1001;
    uint8_t exp_status = init_status | 0x04; // I flag
    uint8_t exp_stack_status = init_status & (~0x10); // B flag
    
    exp_state.program_counter = nmi_addr;
    exp_state.status = exp_status;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {RAM::VEC_ADDR::NMI_VEC, nmi_addr_low},
        {RAM::VEC_ADDR::NMI_VEC+1, nmi_addr_high},

    }
    };
    load_program_and_power_up(cpu, program); 
    exp_state.stack_pointer = cpu.stack_pointer - 3;
    cpu.status = init_status;
    //cpu.step();
    cpu.raise_interrupt(false, false);
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+1) == exp_stack_status);

    // check that original address is still on stack:
    //  the NMI hijacked execution, so the opcode at PC was not executed
    //  Once RTI runs, the PC should point back at that opcode so it can finally
    //  run
    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+2) == 0x00);
    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+3) == 0x80);
    //PRINT_STATES();
}


TEST_CASE("CPU JMP"){
    // Jump
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // JMP_IND
    CPU_STATE exp_state = CPU_STATE(cpu);

    uint8_t jmp_addr_low = 0x56;
    uint8_t jmp_addr_high = 0xA0;
    uint16_t jmp_addr = (static_cast<uint16_t>(jmp_addr_high) << 8) | jmp_addr_low;

    uint8_t dest_addr_low = 0xE8;
    uint8_t dest_addr_high = 0xC2;
    uint16_t dest_addr = (static_cast<uint16_t>(dest_addr_high) << 8) | dest_addr_low;

    uint8_t init_status = 0b1010'1001;
    uint8_t exp_status = init_status;
    
    exp_state.program_counter = dest_addr;
    exp_state.status = exp_status;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::JMP_IND},
        {0x8001, jmp_addr_low},
        {0x8002, jmp_addr_high},

        {jmp_addr, dest_addr_low},
        {jmp_addr+1, dest_addr_high},
    }
    };
    load_program_and_power_up(cpu, program); 
    cpu.status = init_status;
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();

    // JMP_IND
    // on NMOS 6502, IND mode doesn't increment the high-byte of the pointer
    // address when crossing a page. That is, JMP ($B9FF) will read the destination
    // address low-byte from 0xB9FF and the high-byte from 0xB900 (on the same page)
    exp_state = CPU_STATE(cpu);

    jmp_addr_low = 0xFF;
    jmp_addr_high = 0xB9;
    jmp_addr = (static_cast<uint16_t>(jmp_addr_high) << 8) | jmp_addr_low;

    dest_addr_low = 0xAA;
    dest_addr_high = 0x8F;
    dest_addr = (static_cast<uint16_t>(dest_addr_high) << 8) | dest_addr_low;

    init_status = 0b1010'1001;
    exp_status = init_status;
    
    exp_state.program_counter = dest_addr;
    exp_state.status = exp_status;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::JMP_IND},
        {0x8001, jmp_addr_low},
        {0x8002, jmp_addr_high},

        {jmp_addr, dest_addr_low},
        {(jmp_addr & 0xFF00) | (jmp_addr_low+1), dest_addr_high}, // high bytes not increment when page crossed
    }
    };
    load_program_and_power_up(cpu, program); 
    cpu.status = init_status;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
    
    // JMP_ABS
    jmp_addr_low = 0x56;
    jmp_addr_high = 0xA0;
    jmp_addr = (static_cast<uint16_t>(jmp_addr_high) << 8) | jmp_addr_low;

    init_status = 0b1010'1001;
    exp_status = init_status;
    
    exp_state.program_counter = jmp_addr;
    exp_state.status = exp_status;
    program = {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::JMP_ABS},
        {0x8001, jmp_addr_low},
        {0x8002, jmp_addr_high},
    }
    };
    load_program_and_power_up(cpu, program); 
    cpu.status = init_status;
    cpu.step();
    state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}

TEST_CASE("CPU JSR"){
    // Jump to Subroutine
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // JSR_ABS
    CPU_STATE exp_state = CPU_STATE(cpu);

    uint8_t jmp_addr_low = 0x56;
    uint8_t jmp_addr_high = 0xA0;
    uint16_t jmp_addr = (static_cast<uint16_t>(jmp_addr_high) << 8) | jmp_addr_low;

    uint8_t init_status = 0b1010'1001;
    uint8_t exp_status = init_status;
    
    exp_state.program_counter = jmp_addr;
    exp_state.status = exp_status;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::JSR_ABS},
        {0x8001, jmp_addr_low},
        {0x8002, jmp_addr_high},


        // PC high pushed
        // then PC low pushed
    }
    };
    load_program_and_power_up(cpu, program); 
    exp_state.stack_pointer = cpu.stack_pointer-2;
    cpu.status = init_status;
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+1) ==  0x02);
    CHECK(cpu.read_mem((0x0100 | cpu.stack_pointer)+2) ==  0x80);
    //PRINT_STATES();
}

TEST_CASE("CPU RTS"){
    // Return Subroutine
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // JSR_ABS
    CPU_STATE exp_state = CPU_STATE(cpu);

    uint8_t jmp_addr_low = 0x56;
    uint8_t jmp_addr_high = 0xA0;
    uint16_t jmp_addr = (static_cast<uint16_t>(jmp_addr_high) << 8) | jmp_addr_low;

    uint8_t init_status = 0b1010'1001;
    uint8_t exp_status = init_status;
    
    exp_state.program_counter = 0x8003;
    exp_state.status = exp_status;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {0x8000, CPU::OPCODE::JSR_ABS},
        {0x8001, jmp_addr_low},
        {0x8002, jmp_addr_high},
        // PC high pushed
        // then PC low pushed

        {jmp_addr, CPU::OPCODE::RTS_IMPL},
    }
    }; load_program_and_power_up(cpu, program); 
    cpu.status = init_status;
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}


TEST_CASE("CPU RTI"){
    // Return from Interrupt
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    VNES_TEST_CPU_CREATE_CONSOLE

    // RTI_IMPL
    CPU_STATE exp_state = CPU_STATE(cpu);
    uint8_t brk_addr_low = 0x8E;
    uint8_t brk_addr_high = 0xBB;
    uint16_t brk_addr = (static_cast<uint16_t>(brk_addr_high) << 8) | brk_addr_low;

    uint8_t init_status = 0b1010'1001;
    uint8_t exp_status = init_status & (~0x10); // B flag should never be set after RTI
    
    exp_state.program_counter = 0x8002;
    exp_state.status = exp_status;
    program_t program {{
        {RAM::VEC_ADDR::RESET_VEC, 0x00},
        {RAM::VEC_ADDR::RESET_VEC+1, 0x80},

        {RAM::VEC_ADDR::BRK_VEC, brk_addr_low},
        {RAM::VEC_ADDR::BRK_VEC+1, brk_addr_high},

        {0x8000, CPU::OPCODE::BRK_IMPL}, 
        {0x8001, 0x00}, // "reason for break" 

        {brk_addr, CPU::OPCODE::RTI_IMPL},

    }
    };
    load_program_and_power_up(cpu, program); 
    cpu.status = init_status;
    cpu.step();
    cpu.step();
    CPU_STATE state = CPU_STATE(cpu);
    CHECK(state == exp_state);
    //PRINT_STATES();
}
