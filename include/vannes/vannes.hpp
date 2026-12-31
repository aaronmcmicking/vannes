#include <iostream>

#include <vannes/common/log.hpp>
#include <vannes/common/nes_assert.hpp>
#include <vannes/Controller.hpp>
#include <vannes/cartridge.hpp>
#include <vannes/RAM.hpp>
#include <vannes/CPU.hpp>
#include <vannes/APU.hpp>
#include <vannes/PPU.hpp>

class Vannes{
    public:

    Controller controller;
    Cartridge cartridge;
    RAM ram;
    PPU ppu;
    CPU cpu;

    Vannes() = delete;
    Vannes(std::string const& rom_filename);

    void run_frame();
    void step();

    using ppu_buffer_t = std::array<uint8_t, PPU::SCREEN_HEIGHT_PIXELS*PPU::SCREEN_WIDTH_PIXELS>;
    ppu_buffer_t& ppu_buffer();
};
