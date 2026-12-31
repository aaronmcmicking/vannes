#include <vannes/RAM.hpp>
#include <vannes/Controller.hpp>
#include <vannes/common/nes_assert.hpp>
#include <vannes/common/log.hpp>
#include <stdlib.h>
#include <fstream>
#include <stdio.h> // FILE* cause i dont like fstream 

//RAM::RAM(Cartridge& _cart, Controller& _controller, PPU& _ppu): cart {_cart}, controller {_controller}, ppu {_ppu} {
RAM::RAM(Cartridge& _cart, Controller& _controller): cart {_cart}, controller {_controller} {
    VNES_LOG::LOG(VNES_LOG::INFO, "Constructing RAM...");
    // init RAM to 0, although this shouldn't be relied upon as actual reset
    // values were undefined (and unpredictable) in real hardware
    //for(int i = 0; i < INTERNAL_MEM_ITEMS; i++){
    //    ram[i] = 0;
    //}
    //std::fill(std::begin(ram), std::end(ram), 0);
    ram.fill(0);
}

void RAM::write(uint16_t addr, uint8_t data){
    using namespace VNES_LOG;
    //if(addr <= 0x2000 && addr % 0x0800 == 0x0180) { printf("RAM.write(): addr 0x%x mirrors or is 0x0180, data is 0x%x\n", addr, data); }
    switch(addr){
        case 0x0000 ... 0x1FFF: // 2kb program RAM, 4 mirrored sections (each 0x0800 addrs)
            if(0x0100 <= (addr%0x800) && (addr%0x0800) <= 0x1FF){
                LOG(DEBUG, "Stack write to addr 0x%04x with data 0x%02x (mirrored addr from 0x%04x)", addr%0x0800, data, addr);
            }
            if((addr%0x800) == 0xFF || (addr%0x0800) == 0xFE){
                LOG(DEBUG, "Write to addr 0x%04x with data 0x%02x (mirrored addr from 0x%04x)", addr%0x0800, data, addr);
            }
            ram[(addr % 0x0800)] = data;
            break;
        case 0x2000 ... 0x3FFF: // PPU registers
            // check for locked registers after reset
            //ram[(addr % 0x8) + 0x2000] = data; // mirrors every 8 bytes
            //ppu.register_write(addr, data);
            LOG(ERROR, "RAM shouldn't be trying to write to PPU register %u with data %u, CPU should have handled this!", addr, data);
            break;
        case 0x4000 ... 0x4015: // APU
            ram[addr] = data;
            break;
        case 0x4016 ... 0x4017: //  I/O registers (controllers)
            controller.write(addr, data); 
            break;
        case 0x4018 ... 0x401F: // Normally APU and I/O, for CPU Test
            ram[addr] = data;
            LOG(WARN, "Write to normally unused (CPU Test mode only) address 0x%x", addr);
            break;
        case 0x4020 ... 0xFFFF: // cartridge ROM
            //LOG(WARN, "RAM.write(): Usually cannot write to read-only ROM address 0x%x, maybe the mapper is allowing this?", addr);
            cart.write(addr, data);
            break;
        default: // unreachable
            LOG(FATAL, "RAM.write(): Bad address 0x%x could not be mapped to mapper or internal RAM! How is this possible??", addr);
            exit(1);
            break;
    }
    LOG(DEBUG, "Write value 0x%x to address 0x%x", data, addr);
}

uint8_t RAM::read(uint16_t addr){
    using namespace VNES_LOG;
    uint8_t data = 0;
    switch(addr){
        case 0x0000 ... 0x1FFF: // 2kb program RAM, 4 mirrored sections (each 0x0800 addrs)
            data = ram[(addr % 0x0800)];
            break;
        case 0x2000 ... 0x3FFF: // PPU registers
            //ppu.register_read(addr);
            LOG(ERROR, "RAM shouldn't be trying to read PPU register %u, CPU should have handled this!", addr);
            //data = ram[(addr % 0x8) + 0x2000]; // mirrors every eight bytes
            break;
        case 0x4000 ... 0x4015:
            data = ram[addr];
            break;
        case 0x4016 ... 0x4017:
            data = controller.read(addr);
            break;
        case 0x4018 ... 0x401F:
            LOG(WARN, "Read to normally unused (CPU Test mode only) address 0x%x returns value 0x%x", addr, ram[addr]);
            data = ram[addr];
            break;
        case 0x4020 ... 0xFFFF:
            data = cart.read(addr);
            break;
        default:
            LOG(FATAL, "RAM.read(): Bad address 0x%x could not be mapped to mapper or internal RAM! How is this possible??", addr);
            exit(1);
            break;
    }
    LOG(DEBUG, "Read value 0x%x from address 0x%x", data, addr);
    if(addr <= 0x2000 && addr % 0x0800 == 0x0180) { printf("RAM.read(): addr 0x%x mirrors or is 0x0180, data is 0x%x\n", addr, data); }
    return data;
}

void RAM::dump(){
    VNES_LOG::LOG(VNES_LOG::INFO, "Dumping RAM as accessed by RAM::read() (not resilient to cartridge/mapper/RAM bugs)");
    FILE* file = fopen("ram.dump", "w");
    //std::ofstream file {};
    //file.open("ram.dump", std::ios::out);

    //VNES_LOG::Severity old_log_level = VNES_LOG::log_level;
    //VNES_LOG::log_level = VNES_LOG::FATAL; // disable DEBUG/INFO/WARN 
    VNES_LOG::Severity old_log_level = VNES_LOG::get_log_level();
    VNES_LOG::set_log_level(VNES_LOG::FATAL); // disable DEBUG/INFO/WARN 
    for(int i = 0x0000; i <= 0xFFFF; i++){
        if(i && !(i % 2)){ fprintf(file, " "); }
        if(!(i % 32)){ 
            fprintf(file, "\n0x");
            if(!(i & 0xF000)){ fprintf(file, "0"); }
            if(!(i & 0xFF00)){ fprintf(file, "0"); }
            if(!(i & 0xFFF0)){ fprintf(file, "0"); }
            fprintf(file, "%x  ", i); 
        }

        int data = read(i);
        if(!(data & 0xF0)){ fprintf(file, "0"); }
        fprintf(file, "%x", read(i));
    }
    fprintf(file, "\n");
    fclose(file);
    //VNES_LOG::log_level = old_log_level; // re-enable logging
    VNES_LOG::set_log_level(old_log_level); // re-enable logging
}
