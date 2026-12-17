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
        uint8_t status;

        bool operator==(const CPU_STATE&) const = default;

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

TEST_CASE("CPU LDA"){

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(); // dummy cartridge
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    // LDA_IMM
    // TODO check status flags
    uint8_t lda_value = 0x17;
    CPU_STATE exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8002;
    exp_state.accumulator = lda_value;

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

    CHECK(cpu.accumulator == lda_value);
    CHECK(state == exp_state);
    //std::cout << "state:\t\t";
    //state.print();
    //std::cout << "exp_state:\t";
    //exp_state.print(); 


    // LDA_ABS
    // TODO check status flags
    lda_value = 0x18;
    exp_state = CPU_STATE(cpu);
    exp_state.program_counter = 0x8003;
    exp_state.accumulator = lda_value;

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

    CHECK(cpu.accumulator == lda_value);
    CHECK(state == exp_state);

}
