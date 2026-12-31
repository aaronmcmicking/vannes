#include <vannes/vannes.hpp>

Vannes::Vannes(std::string const& rom_filename): 
    controller {KEYBOARD}, 
    cartridge {rom_filename}, 
    ram {cartridge, controller},
    ppu {cartridge, ram}, 
    cpu {ram, ppu}
{
}

void Vannes::run_frame(){
    cpu.run_frame();
}

void Vannes::step(){
    cpu.step();
}

Vannes::ppu_buffer_t& Vannes::ppu_buffer(){
    return ppu.buffer;
}

