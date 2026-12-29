#include <iostream>

#include <vannes/common/log.hpp>
#include <vannes/common/nes_assert.hpp>
#include <vannes/Controller.hpp>
#include <vannes/cartridge.hpp>
#include <vannes/RAM.hpp>
#include <vannes/CPU.hpp>
#include <vannes/APU.hpp>
#include <vannes/PPU.hpp>

#include <chrono>
#include <iostream>
#include <algorithm>

int main(){
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    //VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);

    //std::string rom_filename {"roms/Super Mario Bros. (Japan, USA).nes"};
    std::string rom_filename {"../roms/nestest.nes"};

    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(rom_filename);
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    cpu.write_reset_vec(0xC000);
    cpu.reset();

    int steps = 10000;
    
    for(int i = 0; i < steps; i++){
        //std::cout << i << std::endl;
        cpu.step();
    }
}
