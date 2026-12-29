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

#include <vannes/PPU.hpp>
#include <vannes/common/log.hpp>
#include <algorithm>
#include <iostream>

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
            nmi_delay_cycles = 0;
			break;
        case PPU_OAM_ADDR:	// W 	OAM Address
            VNES_LOG::LOG(VNES_LOG::WARN, "Attempted to read from write-only register at address 0x%x -> 0x%x", addr, mod_addr);
            data = open_bus;
			break;
        case PPU_OAM_DATA:	// R/W 	OAM Data
            //data = OAM_PRIMARY[ppu_oam_addr];
            data = oam_primary[ppu_oam_addr] & ((ppu_oam_addr & 0x03U) == 0x02U ? 0xE3U : 0xFFU); // why?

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

            if(ppu_ctrl & CTRL_VRAM_ADDR_INCREMENT_MODE_MASK){ // after access, addr increments by 1 or 32, specified by bit 2 of PPU_CTRL
                ppu_addr += 32;
                ppu_register_v += 32;
            }else{
                ppu_addr++;
                ppu_register_v++;
            }
            ppu_register_v &= 0x7FFF;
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
            if(!(ppu_ctrl & CTRL_NMI_ENABLE_MASK) // if(rising edge of NMI should be enabled) 
                && (data & CTRL_NMI_ENABLE_MASK)
                && (ppu_status & STATUS_VBLANK_MASK)){

                nmi_delay_cycles = 2;
            }else if(!(data & CTRL_NMI_ENABLE_MASK)){
                nmi_delay_cycles = 0;
            }
            
            ppu_ctrl = data;

            ppu_register_t &= 0xF3FF;
            ppu_register_t |= static_cast<uint16_t>(data & 0x03) << 10;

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
            oam_primary[ppu_oam_addr] = data;
            ppu_oam_addr++; // writes automatically increment PPU_OAM_ADDR
			break;
        case PPU_SCROLL:	// W 2x 	Background Scroll Position \newline (write X then Y)
            // PPU_SCROLL is 16 bits wide writing to PPU_SCROLL 
            
            // t register? x register?
            if(!(ppu_register_w & 0x1)){
                //fine_x = data & 0x07;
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

            vram_write(ppu_register_v, data);
            //if(ppu_addr <= 0x1FFF){
            //    cart.write_pattern_table(addr, data);
            //}else{
            //    vram[ppu_addr] = data;
            //}

            if(ppu_ctrl & CTRL_VRAM_ADDR_INCREMENT_MODE_MASK){ // after access, addr increments by 1 or 32, specified by bit 2 of PPU_CTRL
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
                uint16_t current_addr = (static_cast<uint16_t>(data) << 8) | i;
                //register_write(PPU_OAM_DATA, dmabus.read(current_addr));
                register_write(PPU_OAM_DATA, ram.read(current_addr));
            }

            // TODO: DMA should add 514 cycles to the CPU
            VNES_LOG::LOG(VNES_LOG::DEBUG, "PPU OAM DMA should add 514 cycles to the CPU");
            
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
    switch(addr_14b){
        case 0x0000 ... 0x1FFF:
            // 
            data = cart.read_pattern_table(addr_14b);
            break;

        case 0x2000 ... 0x3EFF:
            data = vram[nametable_addr(addr_14b)];
            break;

        default:
            data = palette_ram[palette_addr(addr_14b)] & 
                ((ppu_mask & MASK_GRAYSCALE_MASK) != 0 ? 0x30 : 0x3F);
            // possibly could delete palette_ram and just r/w from vram[palette_addr + 0x3E00]

    }

    return data;
}

size_t PPU::nametable_addr(uint16_t addr){
    const uint16_t offset = (addr - 0x2000) & 0x0FFF;
    const uint8_t table = offset / 0x0400;
    const size_t cell = offset & 0x03FFU;
    const Cartridge::NametableLayout layout = cart.nametable_layout;

    uint8_t physical_table = 0;
    switch(layout){
        case Cartridge::NametableLayout::HORIZONTAL:
            physical_table = table & 0x01;
            break;
        case Cartridge::NametableLayout::VERTICAL:
            physical_table = table >> 1;
            break;
        // case four_screen?
        // case one_screen_low?
        // case one_scree_high?
    }
    return static_cast<size_t>(physical_table) * 0x0400 + cell;
}

size_t PPU::palette_addr(uint16_t addr){
    uint8_t index = static_cast<uint8_t>(addr & 0x001F);
    if(index == 0x10 || index == 0x14 || index == 0x18 || index == 0x1C){
        index -= 0x10;
    }
    return index;
}

// private write function, only used by PPU itself
void PPU::vram_write(uint16_t addr, uint8_t data){
    uint16_t addr_14b = addr & 0x3FFF; // VRAM address line is only 14 bits wide
    switch(addr_14b){
        case 0x0000 ... 0x1FFF:
            // 
            //VNES_LOG::LOG(VNES_LOG::ERROR, "Attempted to write to CHR ROM address 0x%x (16 bit address was 0x%x)", addr_14b, addr);
            cart.write_pattern_table(addr_14b, data);
            break;

        case 0x2000 ... 0x3EFF:
            vram[nametable_addr(addr_14b)] = data;
            break;
        default:
            palette_ram[palette_addr(addr_14b)] = data & 0x3FU;
            break;
    }
}

bool PPU::check_nmi_conditions(){
    return (ppu_ctrl & CTRL_NMI_ENABLE_MASK) && (ppu_status & STATUS_VBLANK_MASK);
    //return (register_read(PPU_regs::PPU_CTRL) & CTRL_NMI_ENABLE_MASK) && 
    //        (register_read(PPU_regs::PPU_STATUS) & STATUS_VBLANK_MASK);
}

bool PPU::poll_nmi(){
    bool pending = nmi_pending;
    nmi_pending = false;
    return pending;
}

bool PPU::rendering_enabled(){
    return ((ppu_mask & (MASK_RENDER_BACKGROUND_MASK | MASK_RENDER_SPRITES_MASK)) != 0);
}

void PPU::power_up(){
    VNES_LOG::LOG(VNES_LOG::INFO, "Powering up PPU");
    reset();
    ppu_oam_addr = 0x00;
    ppu_addr = 0x00;
    ppu_data = 0x00;


    //std::fill(std::begin(vram), std::end(vram), 0);
    vram.fill(0);

    VNES_LOG::LOG(VNES_LOG::INFO, "Done powering up PPU");
}

void PPU::reset(){
    VNES_LOG::LOG(VNES_LOG::INFO, "Resetting PPU");
    cycles_since_reset = 0;
    frame_cycle = 0;
    scanline = -1;
    dot = 0;
    //std::fill(std::begin(buffer), std::end(buffer), 0);
    buffer.fill(0);

	ppu_ctrl = 0x00;
	ppu_mask = 0x00;
	ppu_status = 0x00;
	ppu_scroll = 0x00;
	ppu_data = 0x00;

    sprite_count = 0;
    //std::fill(std::begin(sprite_pattern_low), std::end(sprite_pattern_low), 0);
    //std::fill(std::begin(sprite_pattern_high), std::end(sprite_pattern_high), 0);
    //std::fill(std::begin(sprite_x_counters), std::end(sprite_x_counters), 0);
    sprite_pattern_low.fill(0);
    sprite_pattern_high.fill(0);
    sprite_x_counters.fill(0);

    frame_done = false;
    odd_frame = false;
    nmi_pending = false;
    nmi_delay_cycles = 0;

    ppu_register_v = 0;
    ppu_register_t = 0;
    ppu_register_x = 0;
    ppu_register_w = 0;

    next_tile_id = 0;
    sprite_overflow_dot = 0;

    ppu_data_read_buffer = 0;

    sprite_overflow_dot = 0;
    sprite_zero_possible = 0;
    sprite_count = 0;

    next_tile_id = 0;
    next_tile_attribute = 0;
    next_tile_low = 0;
    next_tile_high = 0;
    pattern_shift_low = 0;
    pattern_shift_high = 0;
    attribute_shift_low = 0;
    attribute_shift_high = 0;

    VNES_LOG::LOG(VNES_LOG::INFO, "PPU reset done");
}

void PPU::do_cycles(int cycles_to_do){
    for(int i = 0; i < cycles_to_do; i++){
        cycle();
        cycles_since_reset++;
    }
}

void PPU::cycle(){
    // see https://www.nesdev.org/wiki/PPU_rendering
    //std::cout << "cycle" << std::endl;

    if(nmi_delay_cycles != 0){
        nmi_delay_cycles--;
        if(!nmi_delay_cycles && check_nmi_conditions()){
            nmi_pending = true;
        }
    }

    int dot_modulo = 0; // declare before entering switch
    switch(scanline){

        //case 0 ... 239:
        case -1 ... 239:
            // pre-render line and visible lines

            if(!rendering_enabled()){
                break;
            }

            if(scanline == -1 && dot == 1){
                // clear vblank/sprite 0/overflow bits in status register
                
                //uint8_t status = register_read(PPU_regs::PPU_STATUS);
                ppu_status &= ~(STATUS_VBLANK_MASK | STATUS_SPRITE_OVERFLOW_MASK | STATUS_SPRITE0_HIT_MASK);
                nmi_delay_cycles = 0;
                //register_write(PPU_regs::PPU_STATUS, status);
            }
            
            /*
             * The dummy line, -1 (aka 261) is included in this block since it
             * behaves the same as scanlines 0-239 (loads the tile data into 
             * the shift registers for scanline 0), but doesn't render
             */

            if(dot >= 1 && dot < 258){
                update_background_shift_registers();
                update_sprite_shift_registers();
                fetch_background_data();
            }

            if(dot == 257){
                load_background_shift_registers();
                transfer_scroll_x();

                evaluate_sprites();
                fetch_sprite_patterns(scanline + 1);
            }
            
            switch(dot){
                case 0:
                    // idle cycle
                    break;

                //case 1 ... 256:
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
                      //uint8_t status = register_read(PPU_regs::PPU_STATUS);
                      ppu_status |= STATUS_SPRITE_OVERFLOW_MASK;
                      //register_write(PPU_regs::PPU_STATUS, status);
                    }

                    //if(dot >= 2 && dot <= 257){
                    //    //std::cout << "updated regs" << std::endl;
                    //    update_background_shift_registers();
                    //    update_sprite_shift_registers();
                    //    fetch_background_data();
                    //}

                    //if(dot == 257){
                    //    load_background_shift_registers();
                    //    transfer_scroll_x();
                    //}

                    if(dot == 256){
                        increment_scroll_y();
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

                    //if(dot == 257){
                    //    evaluate_sprites();
                    //    fetch_sprite_patterns(scanline+1);
                    //}
                    break;

                //case 321 ... 336:
                //    // fetch first two tiles for next scanline and load into shift registers
                //    break;

                case 321 ... 340:
                //case 337 ... 340:
                    // fetch 2 unused bytes, both the same nametable as fetched 
                    // at the start of the next scanline (MMC5 mapper uses this 
                    // sequence to count scanlines)
                    if((dot >= 321 && dot <= 337) && rendering_enabled()){
                        update_background_shift_registers();
                        fetch_background_data();
                    }
                    
                    if((dot == 338 || dot == 340) && rendering_enabled()){
                        next_tile_id = vram_read(0x2000 | (ppu_addr & 0x0FFF));
                    }

                    break;

                default:
                    VNES_LOG::LOG(VNES_LOG::ERROR, "PPU reached bad dot: dot %d, scanline %d", dot, scanline);
                    break;
            }

            // 100,100 just chosen to only print once per frame
            //if(scanline == 100 && dot == 100){
            //    std::cout << "check for render pixel" << std::endl;
            //}
            if(scanline >= 0 && dot >= 1 && dot <= SCREEN_WIDTH_PIXELS){
                render_pixel();
            }

            if(odd_frame && scanline == -1 && dot == 339){
                if((ppu_mask & (MASK_RENDER_BACKGROUND_MASK | MASK_RENDER_SPRITES_MASK)) != 0){
                    dot++; // scanline -1 skips dot 340 on odd frames and jumps to scanline 0, dot 0
                }
            }
            
            break;

        case 240:
            // post-render line, idle scanline
            break;

        case 241 ... 260:
            // vertical blanking lines

            if(scanline == 241 && dot == 1){
                // set vblank flag and attempt to raise NMI
                //uint8_t status = register_read(PPU_regs::PPU_STATUS);
                ppu_status |= STATUS_VBLANK_MASK;
                nmi_delay_cycles = 2;
                //register_write(PPU_regs::PPU_STATUS, status);
                // do we need to raise nmi right here or does someone else get it?
                //  CPU::step() checks check_nmi()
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
    if((ppu_mask & MASK_RENDER_BACKGROUND_MASK) == 0){
        return;
    }

    pattern_shift_low <<= 1;
    pattern_shift_high <<= 1;
    attribute_shift_low <<= 1;
    attribute_shift_high <<= 1;
}

void PPU::update_sprite_shift_registers(){
    if((ppu_mask & MASK_RENDER_SPRITES_MASK) == 0){
        return;
    }

    for(int i = 0; i < sprite_count; i++){
        if(sprite_x_counters[i] > 0){
            --sprite_x_counters[i];
        }else{
            sprite_pattern_low[i] <<= 1;
            sprite_pattern_high[i] <<= 1;
        }
    }

}

void PPU::load_background_shift_registers(){
    pattern_shift_low = (pattern_shift_low & 0xFF00) | next_tile_low;
    pattern_shift_high = (pattern_shift_high & 0xFF00) | next_tile_high;
    
    attribute_shift_low &= 0xFF00U;
    if((next_tile_attribute & 0x01U) != 0U){
        attribute_shift_low |= 0x00FF;
    }

    attribute_shift_high &= 0xFF00U;
    if((next_tile_attribute & 0x02U) != 0U){
        attribute_shift_high |= 0x00FF;
    }

}

void PPU::transfer_scroll_x(){
    if(!rendering_enabled()){
        return;
    }
    ppu_register_v = (ppu_register_v & ~0x041F) | (ppu_register_t & 0x041F); 
}

void PPU::transfer_scroll_y(){
    if(!rendering_enabled()){
        return;
    }
    ppu_register_v = (ppu_register_v & ~0x7BE0) | (ppu_register_t & 0x7BE0); 
}

void PPU::increment_scroll_x(){
    if(!rendering_enabled()){
        return;
    }
    if((ppu_register_v & 0x001F) == 31){
        ppu_register_v &= ~0x001F;
        ppu_register_v ^= 0x0400;
    }else{
        ppu_register_v++;
    }
    
}

void PPU::increment_scroll_y(){
    if(!rendering_enabled()){
        return;
    }
    if((ppu_register_v & 0x7000) != 0x7000){
        ppu_register_v += 0x1000;
        return;
    }

    ppu_register_v &= ~0x7000;
    uint8_t coarse_y = static_cast<uint8_t>((ppu_register_v >> 5) & 0x0001F);
    if(coarse_y == 29){
        coarse_y = 0;
        //ppu_register_v ^= 0x8000;
        ppu_register_v ^= 0x0800;
    }else if(coarse_y == 31){
        coarse_y = 0;
    }else{
        coarse_y++;
    }

    ppu_register_v &= ~0x03E0;
    ppu_register_v |= static_cast<uint16_t>(coarse_y) << 5;

}


void PPU::fetch_background_data(){
    const uint8_t phase = static_cast<uint8_t>((dot-1) & 0x0007);
    const uint8_t coarse_x = static_cast<uint8_t>(ppu_register_v & 0x001F);
    const uint8_t coarse_y = static_cast<uint8_t>((ppu_register_v >> 5) & 0x001F);

    switch(phase){
        case 0:
            load_background_shift_registers();
            next_tile_id = vram_read(0x2000U | (ppu_register_v & 0x0FFFU));

            break;
        case 2:
            { // open scope
            const uint16_t attribute_addr = static_cast<uint16_t>(
                    0x23C0U | (ppu_register_v & 0x0C00U) |
                    (static_cast<uint16_t>(coarse_y >> 2U) << 3U) |
                    static_cast<uint16_t>(coarse_x >> 2U));

            uint8_t attribute = vram_read(attribute_addr);
            if((coarse_y & 0x02) != 0){
                attribute >>= 4;
            }
            if((coarse_x & 0x02) != 0){
                attribute >>= 2;
            }
            next_tile_attribute = attribute & 0x03;
            } // close scope
            break;
        case 4:
            { // open scope
            const uint16_t pattern_base = (ppu_ctrl & CTRL_BACKGROUND_PATTERN_TABLE_ADDR_MASK) != 0 ? 0x1000 : 0x0000;
            const uint16_t fine_y = (ppu_register_v >> 12) & 0x0007;
            next_tile_low = vram_read(pattern_base + static_cast<uint16_t>(next_tile_id)*16 + fine_y);
            } // close scope
            break;
        case 6:
            { // open scope
            const uint16_t pattern_base = (ppu_ctrl & CTRL_BACKGROUND_PATTERN_TABLE_ADDR_MASK) != 0 ? 0x1000 : 0x0000;
            const uint16_t fine_y = (ppu_register_v >> 12) & 0x0007;
            next_tile_high = vram_read(pattern_base + static_cast<uint16_t>(next_tile_id)*16 + fine_y + 8);
            } // close scope
            break;
        case 7:
            increment_scroll_x();
            break;
        default:
            break;
    }
}

void PPU::evaluate_sprites(){
    //active_sprites.fill({});
    oam_secondary.fill({});
    sprite_count = 0;
    sprite_zero_possible = false;

    int target_scanline = scanline + 1;
    if(target_scanline < 0 || target_scanline > SCREEN_HEIGHT_PIXELS){
        return;
    }

    const uint16_t sprite_height = (ppu_ctrl & CTRL_SPRITE_SIZE_MASK) ? 16 : 8;
    int visible_count = 0;

    for(int i = 0; i < 64; i++){
        const size_t offset = i*4;
        const int top = oam_primary[offset] + 1;
        const int row = target_scanline - top;
        if(row < 0 || row >= sprite_height){
            continue;
        }

        if(visible_count < 8){
            oam_secondary[visible_count] = (Sprite){
                .y          = oam_primary[offset],
                .tile       = oam_primary[offset+1],
                .attributes = oam_primary[offset+2],
                .x          = oam_primary[offset+3],
                .oam_index  = static_cast<uint8_t>(i)
            };
            if(i == 0){
                sprite_zero_possible = true;
            }
        }
        visible_count++; // outside visible_count<8 ?
    }
    sprite_count = visible_count > 8 ? 8 : visible_count;
}

void PPU::fetch_sprite_patterns(int16_t target_scanline){
    auto reverse_bits = [](uint8_t value) constexpr {
        uint8_t result = 0;
        for (int i = 0; i < 8; ++i){
            result <<= 1U;
            result |= (value & 1U);
            value >>= 1U;
        }
        return result;
    };

    sprite_pattern_low.fill(0);
    sprite_pattern_high.fill(0);
    sprite_x_counters.fill(0);

    const bool sprite_16 = (ppu_ctrl & CTRL_SPRITE_SIZE_MASK) != 0;

    for(int i = 0; i < sprite_count; i++){
        const Sprite& sprite = oam_secondary[i];
        const int16_t top = static_cast<int16_t>(sprite.y) + 1;
        int16_t row = target_scanline - top;

        const int16_t height = sprite_16 ? 16 : 8;
        if(row < 0 || row >= height){
            continue;
        }

        if((sprite.attributes & SPRITE_ATTRIBUTE_FLIP_VERT_MASK) != 0){
            row = height - 1 - row;
        }

        uint16_t pattern_addr = 0;
        if(!sprite_16){
            uint16_t table = 0;
            if((ppu_ctrl & CTRL_SPRITE_8X8_PATTERN_TABLE_ADDR_MASK) != 0){
                table = 0x1000;
            }

            pattern_addr = table + static_cast<uint16_t>(sprite.tile)*16 + static_cast<uint16_t>(row);
        }else{

            uint16_t table = static_cast<uint16_t>((sprite.tile & SPRITE_TILE_BANK_MASK) << 12);
            uint8_t tile = sprite.tile & SPRITE_TILE_TILENUM_MASK;

            if(row >= 8){
                tile++;
                row -= 8;
            }

            pattern_addr = table + static_cast<uint16_t>(tile)*16 + static_cast<uint16_t>(row);
        }

        uint8_t low = vram_read(pattern_addr);
        uint8_t high = vram_read(pattern_addr + 8);

        if((sprite.attributes & SPRITE_ATTRIBUTE_FLIP_HORI_MASK) != 0){
            low = reverse_bits(low);
            high = reverse_bits(high);
        }

        sprite_pattern_low[i] = low;
        sprite_pattern_high[i] = high;
        sprite_x_counters[i] = sprite.x;
    }

}

int16_t PPU::calculate_sprite_overflow_cycle(int16_t target_scanline){
    (void)target_scanline;
    if(target_scanline < 0 || target_scanline >= SCREEN_HEIGHT_PIXELS){
        return -1;
    }

    const int16_t sprite_height = (ppu_ctrl & CTRL_SPRITE_SIZE_MASK) ? 16 : 8;
    uint8_t sprite = 0;
    uint8_t byte = 0;
    uint8_t visible = 0;
    uint16_t cycle = 65;

    while(sprite < 64 && cycle <= 255){
        const size_t value = oam_primary[static_cast<size_t>(sprite) * 4 + byte];
        const int16_t top = static_cast<int16_t>(value) + 1;
        const int16_t row = static_cast<int16_t>(target_scanline - top);
        const bool in_range = (row >= 0) && (row < sprite_height);

        if(visible < 8){
            ++sprite;
            if(in_range){
                ++visible;
                cycle += 8;
            }else{
                cycle += 2;
            }
            continue;
        }

        if(in_range){
            return cycle+1;
        }

        ++sprite;
        byte = (byte+1) & 0x03;
        cycle += 2;
    }

    return -1;
}

void PPU::render_pixel(){
    uint8_t background_pixel = 0;
    uint8_t background_palette = 0;
    const bool left_edge_visible = dot > 8 || ((ppu_mask & MASK_RENDER_BACKGROUND_LEFT_MASK) != 0);

    if((ppu_mask & MASK_RENDER_BACKGROUND_MASK) != 0 && left_edge_visible){
        const uint16_t bit = 0x8000 >> ppu_register_x;

        const uint8_t low_pixel = (pattern_shift_low & bit) != 0U;
        const uint8_t high_pixel = (pattern_shift_high & bit) != 0U;
        background_pixel = (high_pixel << 1U) | low_pixel;

        const uint8_t low_palette = (attribute_shift_low & bit) != 0U;
        const uint8_t high_palette = (attribute_shift_high & bit) != 0U;
        background_palette = (high_palette << 1U) | low_palette;
    }

    uint8_t sprite_pixel = 0;
    uint8_t sprite_palette = 0;
    bool sprite_in_front = false;
    bool sprite_zero_rendering = false;

    const bool sprite_left_edge_visible = dot > 8 || (ppu_mask & MASK_RENDER_SPRITES_LEFT_MASK) != 0;

    if((ppu_mask & MASK_RENDER_SPRITES_MASK) != 0 && sprite_left_edge_visible){
        for(int i = 0; i < sprite_count; i++){
            if(sprite_x_counters[i] != 0){
                continue;
            }
            const uint8_t low = (sprite_pattern_low[i] & 0x80) != 0;
            const uint8_t high = (sprite_pattern_high[i] & 0x80) != 0;
            const uint8_t candidate = (high << 1) | low;

            if(candidate != 0){
                sprite_pixel = candidate;
                sprite_palette = 4 + (oam_secondary[i].attributes & SPRITE_ATTRIBUTE_PALETTE_MASK);
                sprite_in_front = (oam_secondary[i].attributes & SPRITE_ATTRIBUTE_PRIORITY_MASK) == 0;
                sprite_zero_rendering = oam_secondary[i].oam_index == 0;
                break;
            }
        }
    }

    uint8_t final_pixel = background_pixel;
    uint8_t final_palette = background_pixel == 0 ? 0 : background_palette;
    if(sprite_pixel != 0 && (background_pixel == 0 || sprite_in_front)){
        final_pixel = sprite_pixel;
        final_palette = sprite_palette;
    }

    if(background_pixel != 0 &&
            sprite_pixel != 0 &&
            sprite_zero_possible &&
            sprite_zero_rendering &&
            (ppu_mask & MASK_RENDER_BACKGROUND_MASK) != 0 &&
            (ppu_mask & MASK_RENDER_SPRITES_MASK) != 0 &&
            dot >= 1 &&
            dot < 256){
        ppu_status |= STATUS_SPRITE0_HIT_MASK;
    }

    const uint16_t palette_addr = 0x3F00 + final_palette*4 + final_pixel;
    const size_t pixel_index = scanline * SCREEN_WIDTH_PIXELS + dot-1;

    uint8_t rendered_pixel = vram_read(palette_addr);

    // 100,100 just chosen to only print once per frame
    //if(scanline == 100 && dot == 100){
    //    std::cout << "palette_addr was " << static_cast<int>(palette_addr & 0x00FF) << std::endl;
    //    std::cout << "rendered buffer[" << static_cast<int>(pixel_index) << "] = " << static_cast<int>(rendered_pixel) << std::endl;
    //}

    buffer[pixel_index] = rendered_pixel;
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


