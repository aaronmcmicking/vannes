#pragma once

/*
Implementation details of this PPU borrow heavily from Nicholas Terek's NES
emulator. See his project at https://github.com/NicholasTerek/NES.

Portions of this file are derived from:
NES
Copyright (c) 2026 Nicholas Terek

Licensed under the MIT License.
https://github.com/NicholasTerek/NES/

Modifications Copyright (c) 2026 Aaron McMicking
*/

#include "include/PPU.hpp"
#include "../common/log.hpp"
#include <algorithm>

PPU::PPU(Cartridge& _cart, RAM& _ram): ram {_ram}, cart {_cart} { 
    VNES_LOG::LOG(VNES_LOG::INFO, "Constructing PPU");
    power_up();
    VNES_LOG::LOG(VNES_LOG::INFO, "Done constructing PPU");
}

uint8_t PPU::register_read(uint16_t addr){

    // hack to get proper address: OAM DMA register is at 0x4014, and all other PPU
    // register are in 0x2000 - 0x2007, but are also mirrored every 8 bytes
    // (ie. 0x2000 and 0x2008 are treated the same)
    uint16_t mod_addr; 
    if(addr == 0x4014){
        mod_addr = addr;
    }else{
        mod_addr = (addr % 0x8) + 0x2000; // the RAM address range for PPU registers mirrors every 8 bytes
    }

    uint8_t open_bus = 0; // reads from write-only regs should return latched bus value, see 'MMIO Registers' on https://www.nesdev.org/wiki/PPU_registers#MMIO_registers
    uint8_t data = 0;
    switch(mod_addr){
        case PPU_CTRL:	// W 	PPU Control 1
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to read from write-only register at address 0x%x -> 0x%x", addr, mod_addr);
            data = open_bus;
			break;
        case PPU_MASK:	// W 	PPU Control 2
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to read from write-only register at address 0x%x -> 0x%x", addr, mod_addr);
            data = open_bus;
			break;
        case PPU_STATUS:	// R 	PPU Status
            data = (ppu_status & 0xE0) | (open_bus & 0x1F); // only top 0xE0 bits readable, rest are open bus

            ppu_register_w = 0; // reading PPU_STATUS resets the w register
            ppu_status &= ~STATUS_VBLANK_MASK; // reading PPU_STATUS returns and then resets the value of the vblank flag
			break;
        case PPU_OAM_ADDR:	// W 	OAM Address
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to read from write-only register at address 0x%x -> 0x%x", addr, mod_addr);
            data = open_bus;
			break;
        case PPU_OAM_DATA:	// R/W 	OAM Data
            //data = OAM_PRIMARY[ppu_oam_addr];
            data = OAM_PRIMARY[ppu_oam_addr] & ((ppu_oam_addr & 0x03U) == 0x02U ? 0xE3U : 0xFFU); // why?

			break;
        case PPU_SCROLL:	// W 2x 	Background Scroll Position \newline (write X then Y)
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to read from write-only register at address 0x%x -> 0x%x", addr, mod_addr);
            data = open_bus;
			break;
        case PPU_ADDR:	// W 2x 	PPU Address \newline (write upper then lower)
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to read from write-only register at address 0x%x -> 0x%x", addr, mod_addr);
            data = open_bus;
			break;
        case PPU_DATA:	// R/W 	PPU Data
            /* https://www.nesdev.org/wiki/PPU_registers#PPUDATA
             * Later PPUs added an unreliable feature for reading palette data from $3F00-$3FFF. These reads work differently than standard VRAM reads, as palette RAM is a separate memory space internal to the PPU that is overlaid onto the PPU address space. The referenced 6-bit palette data is returned immediately instead of going to the internal read buffer, and hence no priming read is required. Simultaneously, the PPU also performs a normal read from PPU memory at the specified address, "underneath" the palette data, and the result of this read goes into the read buffer as normal. The old contents of the read buffer are discarded when reading palettes, but by changing the address to point outside palette RAM and performing one read, the contents of this shadowed memory (usually mirrored nametables) can be accessed. On PPUs that do not support reading palette RAM, this memory range behaves the same as the rest of PPU memory.
             */
            { // open scope for new variables
            const uint16_t saved_ppu_register_v = ppu_register_v;
            const uint8_t imm_data = vram_read(saved_ppu_register_v);
            if((saved_ppu_register_v & 0x3FFF) >= 0x3F00){
                data = (imm_data & 0x3F) | (open_bus & 0xC0);
                ppu_data_read_buffer = vram_read(saved_ppu_register_v - 0x1000);
            }else{
                data = ppu_data_read_buffer;
                ppu_data_read_buffer = vram_read(ppu_register_v);
            }
            } // close scope

            if(ppu_ctrl | CTRL_VRAM_ADDR_INCREMENT_MODE_MASK){ // after access, addr increments by 1 or 32, specified by bit 2 of PPU_CTRL
                ppu_addr += 32;
                ppu_register_v += 32;
            }else{
                ppu_addr++;
                ppu_register_v++;
            }
            ppu_register_t &= 0x7FFF;
			break;
        case PPU_OAM_DMA:	// W 	Sprite Page DMA Transfer 
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to read from write-only register at address 0x%x -> 0x%x", addr, mod_addr);
            data = open_bus;
			break;
        default:
            VNES_LOG::LOG(VNES_LOG::ERROR, "Tried to read to bad PPU register address 0x%x -> 0x%x", addr, mod_addr);
            break;
    }

    return data;
}

void PPU::register_write(uint16_t addr, uint8_t data){

    // hack to get proper address: OAM DMA register is at 0x4014, and all other PPU
    // register are in 0x2000 - 0x2007, but are also mirrored every 8 bytes
    // (ie. 0x2000 and 0x2008 are treated the same)
    uint16_t mod_addr; 
    if(addr == 0x4014){
        mod_addr = addr;
    }else{
        mod_addr = (addr % 0x8) + 0x2000; // the RAM address range for PPU registers mirrors every 8 bytes
    }

    // Some registers are write-locked for about 29658 CPU cycles after reset
    // 29658*3 = 88974 ppu cycles
    //
    // Right now, this behaviour is hard-coded, but in original hardware it was
    // a side effect of the PPU's startup state (a flag being cleared a during a PPU operation
    // eventually causes the register to be writtable). Emulating that hardward side
    // effect would be more accurate.
    const std::vector<PPU_regs> write_locked_after_reset {PPU_CTRL, PPU_MASK, PPU_SCROLL, PPU_ADDR};
    if(cycles_since_reset < 88974 
            && std::find(write_locked_after_reset.begin(), write_locked_after_reset.end(), mod_addr) != write_locked_after_reset.end())
    {
        VNES_LOG::LOG(VNES_LOG::DEBUG, "Write to PPU register address 0x%x ignored at %lld CPU cycles after reset", addr, cycles_since_reset / 3);
        return;
    }

    // TODO: check for read-only registers
    switch(mod_addr){
        case PPU_CTRL:	// W 	PPU Control 1
            ppu_ctrl = data;

            ppu_register_t &= 0xF3FF;
            ppu_register_t |= static_cast<uint16_t>(data & 0x03);
			break;
        case PPU_MASK:	// W 	PPU Control 2
            ppu_mask = data;
			break;
        case PPU_STATUS:	// R 	PPU Status
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to write to read-only register at address 0x%x -> 0x%x", addr, mod_addr);
			break;
        case PPU_OAM_ADDR:	// W 	OAM Address
            ppu_oam_addr = data;
			break;
        case PPU_OAM_DATA:	// R/W 	OAM Data
            OAM_PRIMARY[ppu_oam_addr] = data;
            ppu_oam_addr++; // writes automatically increment PPU_OAM_ADDR
			break;
        case PPU_SCROLL:	// W 2x 	Background Scroll Position \newline (write X then Y)
            // PPU_SCROLL is 16 bits wide writing to PPU_SCROLL 
            
            // t register? x register?
            if(!(ppu_register_w & 0x1)){
                ppu_register_x = data & 0x07;
                ppu_register_t &= 0xFFE0;
                ppu_register_t |= static_cast<uint16_t>(data >> 3);

                // w=0, first write, X scroll bits
                ppu_scroll &= 0xFF00; // preserve bits 15-8 and clear 7-0
                ppu_scroll |= data; // update 7-0
                ppu_register_w = 1;
            }else{
                ppu_register_t &= 0x8C1F;
                ppu_register_t |= static_cast<uint16_t>(data & 0x07) << 12;
                ppu_register_t |= static_cast<uint16_t>(data & 0xF8) << 2;

                // w=1, second write, Y scroll bits
                ppu_scroll &= 0x00FF; // preserve bits 7-0 and clear 15-8
                ppu_scroll |= (data << 8); // update bits 15-8
                ppu_register_w = 0;
            }
			break;
        case PPU_ADDR:	// W 2x 	PPU Address \newline (write upper then lower)
            // t register? v register?
            if(!(ppu_register_w & 0x1)){
                ppu_register_t &= 0x00FF;
                ppu_register_t |= static_cast<uint16_t>(data & 0x3F) << 8;
                // w=0, first write, high byte
                //ppu_addr &= 0x00FF; // preserve bits 7-0 and clear 15-8
                ppu_scroll &= 0x00FF; // preserve bits 7-0 and clear 15-8
                ppu_scroll |= (data << 8); // update 15-8
                ppu_register_w = 1;
            }else{
                ppu_register_t &= 0x7F00;
                ppu_register_t |= static_cast<uint16_t>(data);
                ppu_register_v = ppu_register_t;
                // w=1, second write, low byte
                ppu_scroll &= 0xFF00; // preserve bits 15-8 and clear 7-0
                ppu_scroll |= data; // update bits 7-0
                ppu_register_w = 0;
            }
			break;
        case PPU_DATA:	// R/W 	PPU Data
            // After access, the video memory address will increment by an amount determined by bit 2 of $2000. 
            // v register?

            vram_write(addr, data);
            //if(ppu_addr <= 0x1FFF){
            //    cart.write_pattern_table(addr, data);
            //}else{
            //    vram[ppu_addr] = data;
            //}

            if(ppu_ctrl | CTRL_VRAM_ADDR_INCREMENT_MODE_MASK){ // after access, addr increments by 1 or 32, specified by bit 2 of PPU_CTRL
                ppu_addr += 32;
                ppu_register_v += 32;
            }else{
                ppu_addr++;
                ppu_register_v++;
            }
            ppu_register_v &= 0x7FFF;
            ppu_addr &= 0x7FFF;
			break;
        case PPU_OAM_DMA:	// W 	Sprite Page DMA Transfer 

            // DMA is 256 pairs of READ FROM RAM (starting from address 0x[data]00) and writing to OAMDATA (will use current OAMADDR, programmer's responsibility to set proper starting address)
            for(int i = 0x0; i <= 0xFF; i++){
                // DMABus reads, OMADATA writes
                uint8_t current_addr = (data << 8) | i;
                //register_write(PPU_OAM_DATA, dmabus.read(current_addr));
                register_write(PPU_OAM_DATA, ram.read(current_addr));
            }

            VNES_LOG::LOG(VNES_LOG::WARN, "PPU OAM DMA should add 514 cycles to the CPU");
            
			break;
        default:
            VNES_LOG::LOG(VNES_LOG::ERROR, "Tried to read to bad PPU register address 0x%x", mod_addr);
            break;
    }
}

/*
 * TODO: PPU is never written to directly:
 *  CPU writes to PPU memory using PPU_ADDR and PPU_DATA
 *  CPU also writes to OAM using PPU_OAM_ADDR and PPU_OAM_DATA
 *  Cartridge mapper maps some of VRAM to CHR ROM
 *
 *  see:    https://www.nesdev.org/wiki/PPU_memory_map
 *          https://forums.nesdev.org/viewtopic.php?t=10297
 *          https://www.nesdev.org/wiki/CHR_ROM_vs._CHR_RAM
 *          https://www.nesdev.org/wiki/PPU_pattern_tables
 */

// private read function, only used by PPU itself
uint8_t PPU::vram_read(uint16_t addr){
    uint16_t addr_14b = addr & 0x3FFF; // VRAM address line is only 14 bits wide
    uint8_t data = 0;
    switch(addr){
        case 0x0000 ... 0x1FFF:
            // 
            data = cart.read_pattern_table(addr_14b);
            break;

        default:
            data = vram[addr_14b];
            break;
    }

    return data;
}

// private write function, only used by PPU itself
void PPU::vram_write(uint16_t addr, uint8_t data){
    uint16_t addr_14b = addr & 0x3FFF; // VRAM address line is only 14 bits wide
    switch(addr){
        case 0x0000 ... 0x1FFF:
            // 
            VNES_LOG::LOG(VNES_LOG::ERROR, "Attempted to write to CHR ROM address 0x%x (16 bit address was 0x%x)", addr_14b, addr);
            break;

        default:
            vram[addr_14b] = data;
            break;
    }
}

bool PPU::check_nmi(){
    //return (ppu_ctrl & CTRL_NMI_ENABLE_MASK) && (ppu_status & STATUS_VBLANK_MASK);
    return (register_read(PPU_regs::PPU_CTRL) & CTRL_NMI_ENABLE_MASK) && 
            (register_read(PPU_regs::PPU_STATUS) & STATUS_VBLANK_MASK);
}

void PPU::power_up(){
    VNES_LOG::LOG(VNES_LOG::INFO, "Powering up PPU");
    reset();
    ppu_oam_addr = 0x00;
    ppu_addr = 0x00;
    ppu_data = 0x00;

    std::fill(std::begin(vram), std::end(vram), 0);

    VNES_LOG::LOG(VNES_LOG::INFO, "Done powering up PPU");
}

void PPU::reset(){
    VNES_LOG::LOG(VNES_LOG::INFO, "Resetting PPU");
    cycles_since_reset = 0;
    frame_cycle = 0;
    scanline = 0;
    dot = 0;
    std::fill(std::begin(buffer), std::end(buffer), 0);
    //for(int i = 0; i < 256*224; i++){
    //    buffer[i] = 0;
    //}
    frame_done = false;
    odd_frame = false;

	ppu_ctrl = 0x00;
	ppu_mask = 0x00;
	ppu_status = 0x00;
	ppu_scroll = 0x00;
	ppu_data = 0x00;

    VNES_LOG::LOG(VNES_LOG::INFO, "PPU reset done");
}

void PPU::do_cycles(int cycles_to_do){
    for(int i = 0; i < cycles_to_do; i++){
        cycle();
    }
}

void PPU::cycle(){
    // see https://www.nesdev.org/wiki/PPU_rendering

    int dot_modulo = 0; // declare before entering switch
    switch(scanline){

        //case 0 ... 239:
        case -1 ... 239:
            // pre-render line and visible lines

            if(scanline == -1 && dot == 1){
                // clear vblank/sprite 0/overflow bits in status register
                //uint8_t status = ram.read(PPU_regs::PPU_STATUS);
                uint8_t status = register_read(PPU_regs::PPU_STATUS);
                status &= ~(STATUS_VBLANK_MASK | STATUS_SPRITE_OVERFLOW_MASK | STATUS_SPRITE0_HIT_MASK);
                //ram.write(PPU_regs::PPU_STATUS, status);
                register_write(PPU_regs::PPU_STATUS, status);
            }
            
            /*
             * The dummy line, -1 (aka 261) is included in this block since it
             * behaves the same as scanlines 0-239 (loads the tile data into 
             * the shift registers for scanline 0), but doesn't render
             */
            
            switch(dot){
                case 0:
                    // idle cycle
                    break;

                case 1 ... 256:
                    // fetch tile data
                    
                    /*
                     * At the start of every scanline, the first two tiles are 
                     * already loaded/ready for rendering since the previous 
                     * scanline loads them. So the tile 3 is the first tile 
                     * loaded this scanline.
                     *
                     * Loading a tile requires 4 memory access at 2 cycles/dots per access
                     * (8 dots per tile). The 4 access are:
                     *     - Nametable byte
                     *     - Attribute byte
                     *     - Pattern table tile low
                     *     - Pattern table tile high ("+8 bytes from patter table tile low")
                     *
                     * Every 8 cycles, this data is loaded to the appropriate shift registers.
                     * This also means each 8 sequential pixels must have the same palette attribute
                     *
                     * Sprite 0 hit acts as if image starts on cycle 2 (same 
                     * cycle shift register shifts for first time), and so 
                     * sprite 0 flag raised on cycle 2 at the earliest. Due 
                     * to render pipelining, first pixel is output on cycle 4.
                     *
                     * Then, shifters are reloaded on cycles 9, 17, 25, ..., 257.
                     * 
                     * Also, sprite evaluation for next scanline occurs parallel/independant to these cycles
                     * 
                     */

                    if(dot == 2){
                        // sprite 0 hit
                    }

                    if(dot >= 9 && (dot % 8) == 1){
                        // reload shift registers every 8 cycles
                    }

                    if(dot == 65){
                        // check for dot where sprite overflow will occur on the
                        // next scanline
                        sprite_overflow_dot = calculate_sprite_overflow_cycle(scanline+1);
                    }

                    if(dot == sprite_overflow_dot){
                      //uint8_t status = ram.read(PPU_regs::PPU_STATUS);
                      uint8_t status = register_read(PPU_regs::PPU_STATUS);
                      status |= STATUS_SPRITE_OVERFLOW_MASK;
                      //ram.write(PPU_regs::PPU_STATUS, status);
                      register_write(PPU_regs::PPU_STATUS, status);
                    }

                    if(dot >= 2 && dot <= 257){
                        update_background_shift_registers();
                        update_sprite_shift_registers();
                        fetch_background_data();
                    }

                    if(dot == 256){
                        increment_scroll_y();
                    }

                    if(dot == 257){
                        load_background_shift_registers();
                        transfer_scroll_y();
                    }

                    dot_modulo = ((dot-1) % 8) + 1; // dot mod 8, rolling over to 1 instead of 0
                    switch(dot_modulo){ 
                        case 1 ... 2:
                            // nametable byte
                            break;

                        case 3 ... 4:
                            // attribute byte
                            break;

                        case 5 ... 6:
                            // pattern table tile low byte
                            break;

                        case 7 ... 8:
                            // pattern table tile high byte
                            break;

                        default:
                            VNES_LOG::LOG(VNES_LOG::ERROR, "PPU reached bad memory fetch: tried to do memory fetch for cycle %d: cycle %d, scanline %d", dot, dot, scanline);
                            break;

                    }

                    break;

                case 257 ... 320:
                    // fetch sprite tile data for next scanline

                    /*
                     * Need to do the same 4 accesses as scanlines 0-256 for each of the 8 sprites:
                     *     - Garbage nametable byte
                     *     - Garbage attribute byte
                     *     - Pattern table tile low
                     *     - Pattern table tile high ("+8 bytes from patter table tile low")
                     *
                     */
                    if(scanline == -1 && dot >= 280 && dot < 305){
                        transfer_scroll_y();
                    }

                    if(dot == 257){
                        evaluate_sprites();
                        fetch_sprite_patterns(scanline+1);
                    }
                    break;

                case 321 ... 336:
                    // fetch first two tiles for next scanline and load into shift registers
                    break;

                case 337 ... 340:
                    // fetch 2 unused bytes, both the same nametable as fetched 
                    // at the start of the next scanline (MMC5 mapper uses this 
                    // sequence to count scanlines)
                    if(dot >= 321 && dot <= 337){
                        update_background_shift_registers();
                        fetch_background_data();
                    }
                    
                    if(dot == 338 || dot == 340){
                        next_tile_id = vram_read(0x2000 | (ppu_addr & 0x0FFF));
                    }

                    break;

                default:
                    VNES_LOG::LOG(VNES_LOG::ERROR, "PPU reached bad dot: dot %d, scanline %d", dot, scanline);
                    break;
            }

            if(scanline >= 0 && dot >= 1 && dot <= SCREEN_WIDTH_PIXELS){
                render_pixel();
            }

            if(odd_frame && scanline == -1 && dot == 339){
                dot++; // scanline -1 skips dot 340 on odd frames and jumps to scanline 0, dot 0
            }
            
            break;

        case 240:
            // post-render line, idle scanline
            break;

        case 241 ... 260:
            // vertical blanking lines

            if(scanline == 241 && dot == 1){
                // set vblank flag and attempt to raise NMI
                //uint8_t status = ram.read(PPU_regs::PPU_STATUS);
                uint8_t status = register_read(PPU_regs::PPU_STATUS);
                status |= STATUS_VBLANK_MASK;
                register_write(PPU_regs::PPU_STATUS, status);
                // do we need to raise nmi right here or does someone else get it?
            }
            break;

        //case 261:
        //    // pre-render line (aka scanline -1)
        //    break;

        default:
            VNES_LOG::LOG(VNES_LOG::ERROR, "PPU reached bad scanline: dot %d, scanline %d", dot, scanline);
            break;
    }

    dot++;
    if(dot > 340){
        scanline++;
        dot = 0;
    }
    
    if(scanline > 260){
        odd_frame = !odd_frame;
        frame_done = true;
        scanline = -1;
    }

}

// dummy stubs
void PPU::update_background_shift_registers(){
}

void PPU::update_sprite_shift_registers(){
}

void PPU::load_background_shift_registers(){
}

void PPU::transfer_scroll_x(){
    ppu_register_v = (ppu_register_v & ~0x041F) | (ppu_register_t & 0x041F); 
}

void PPU::transfer_scroll_y(){
    ppu_register_v = (ppu_register_v & ~0x7BE0) | (ppu_register_t & 0x7BE0); 
}

void PPU::increment_scroll_x(){
    if((ppu_register_v & 0x001F) == 31){
        ppu_register_v &= ~0x001F;
        ppu_register_v ^= 0x0400;
    }else{
        ppu_register_v++;
    }
    
    /*
    uint16_t addr = register_read(PPU_regs::PPU_ADDR);
    if((addr & 0x001F) == 31){
        addr &= ~0x001F;
        addr ^= 0x0400;
    }else{
        addr++;
    }
    register_write(PPU_regs::PPU_ADDR, addr);
    */
}

void PPU::increment_scroll_y(){
    if((ppu_register_v & 0x7000) != 0x7000){
        ppu_register_v += 0x1000;
        return;
    }

    ppu_register_v &= ~0x7000;
    uint8_t course_y = static_cast<uint8_t>((ppu_register_v >> 5) & 0x0001F);
    if(course_y == 29){
        course_y = 0;
        ppu_register_v ^= 0x8000;
    }else if(course_y == 31){
        course_y = 0;
    }else{
        course_y++;
    }

    ppu_register_v &= ~0x03E0;
    ppu_register_v |= static_cast<uint16_t>(course_y) << 5;

    /*
    uint16_t addr = register_read(PPU_regs::PPU_ADDR);
    if((addr & 0x7000) != 0x7000){
        register_write(PPU_regs::PPU_ADDR, addr + 0x1000);
        return;
    }

    register_write(PPU_regs::PPU_ADDR, addr & ~0x7000);
    addr = register_read(PPU_regs::PPU_ADDR);
    uint8_t course_y = static_cast<uint8_t>((addr >> 5) & 0x0001F);
    if(course_y == 29){
        course_y = 0;
        register_write(PPU_regs::PPU_ADDR, addr ^ 0x0800);
    }else if(course_y == 31){
        course_y = 0;
    }else{
        course_y++;
    }

    addr = register_read(PPU_regs::PPU_ADDR);
    addr &= ~0x03E0;
    addr |= static_cast<uint16_t>(course_y) << 5;
    register_write(PPU_regs::PPU_ADDR, addr);
    */
}

void PPU::evaluate_sprites(){
}

void PPU::fetch_background_data(){
}

void PPU::fetch_sprite_patterns(int16_t target_scanline){
    (void)target_scanline;
}

int16_t PPU::calculate_sprite_overflow_cycle(int16_t target_scanline){
    (void)target_scanline;
    return -1;
}

void PPU::render_pixel(){
}


/*
void PPU::cycle(){
    cycles_since_reset++;
    frame_cycles++;
    if(scanline_cycles == 341){
        scanline_cycles = 0;
        scanline++;
        if(scanline > 262){
            scanline = -1;
            // TODO: signal frame complete
            //vblank = true;
        }
    }else{
        scanline_cycles++;
    }

    if(scanline == 241 && dot == 1){ // start of vBlank
        internal_write(PPU_STATUS, internal_read(PPU_STATUS) | 0x80);
    }else if(scanline == 261 && dot == 1){ // end of vBlank
                                           // at dot 1 (second dot) of pre-render line (20 lines after start of vBlank)
                                           // clear all of PPU_STATUS except PPU open bus
        internal_write(PPU_STATUS, internal_read(PPU_STATUS) & 0x1F);
    }

}
*/


