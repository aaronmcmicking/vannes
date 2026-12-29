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

#include <vannes/RAM.hpp>
#include <vannes/cartridge.hpp>
#include <vannes/common/typedefs.hpp>

class PPU{
    public:
        PPU(Cartridge& _cart, RAM& _ram);
        void power_up();
        void reset();
        void do_cycles(int cycles_to_do);

        void register_write(uint16_t addr, uint8_t data);
        uint8_t register_read(uint16_t addr);

        bool poll_nmi();

        bool frame_done;

        //int buffer[256*224]; 
        static const int SCREEN_WIDTH_PIXELS = 256;
        static const int SCREEN_HEIGHT_PIXELS = 240;
        std::array<uint8_t, SCREEN_WIDTH_PIXELS*SCREEN_HEIGHT_PIXELS> buffer {}; 


        // see https://8bitworkshop.com/blog/platforms/nintendo-nes.md.html for
        // bit-values in specific registers
        enum PPU_regs{
            PPU_CTRL 	    = 0x2000,  // W 	PPU Control 1
            PPU_MASK 	    = 0x2001,  // W 	PPU Control 2
            PPU_STATUS 	    = 0x2002,  // R 	PPU Status
            PPU_OAM_ADDR 	= 0x2003,  // W 	OAM Address
            PPU_OAM_DATA 	= 0x2004,  // R/W 	OAM Data
            PPU_SCROLL 	    = 0x2005,  // W 2x 	Background Scroll Position \newline (write X then Y)
            PPU_ADDR 	    = 0x2006,  // W 2x 	PPU Address \newline (write upper then lower)
            PPU_DATA 	    = 0x2007,  // R/W 	PPU Data
            PPU_OAM_DMA     = 0x4014   // W 	Sprite Page DMA Transfer 
        };

    private:
        RAM& ram; // RAM is only needed in PPU for DMA transfers
        Cartridge& cart;
        
        void cycle();

        bool check_nmi_conditions();
        bool rendering_enabled();

        uint8_t vram_read(uint16_t addr);
        void vram_write(uint16_t addr, uint8_t data);
        
        size_t nametable_addr(uint16_t addr);
        size_t palette_addr(uint16_t addr);


        void update_background_shift_registers();
        void update_sprite_shift_registers();
        void load_background_shift_registers();
        void transfer_scroll_x();
        void transfer_scroll_y();
        void increment_scroll_x();
        void increment_scroll_y();
        void evaluate_sprites();
        void fetch_background_data();
        void fetch_sprite_patterns(int16_t target_scanline);
        int16_t calculate_sprite_overflow_cycle(int16_t target_scanline);
        void render_pixel();




        /* OAM
        * Object Attribute Memory stores information about sprites that may be
        * rendered on the current frame. A sprite is 4 bytes long.  
        * The 256 Primary and 32 Secondary bytes are in one contiguous block
        * of 32 rows, each 9 bytes long. In a single row, the first 8 bytes are Primary
        * and 9th byte is Secondary. 
        *
        * OAM1 uses an 8-bit address where addr[7:3] address the row and addr[2:0]
        * addresses the byte/attribute. OAM2 uses a 5 bit address which selects
        * the row only.
        *
        * Here, OAM1 and OAM2 are separated into two sections since the program
        * never sees OAM2 anyway. OAM2 is stores Sprite structs instead of raw
        * bytes since it is never accessed by the program, so emulation can differ
        * from hardware. The Sprite struct only contains and additional oam_index
        * variable to store the OAM1 index that sprite originated from, to check
        * for sprite zero during pixel generation.
        */
        struct Sprite {
            // 0xFF considered 'cleared' value: https://www.nesdev.org/wiki/PPU_OAM#Internal_operation
            uint8_t y = 0xFF;
            uint8_t tile = 0xFF;
            uint8_t attributes = 0xFF;
            uint8_t x = 0xFF;
            uint8_t oam_index = 0xFF; // only needed to check sprite-zero rendering
        };

        static const uint8_t SPRITE_ATTRIBUTE_PALETTE_MASK = 0x03;
        static const uint8_t SPRITE_ATTRIBUTE_PRIORITY_MASK = 0x20;
        static const uint8_t SPRITE_ATTRIBUTE_FLIP_HORI_MASK = 0x40;
        static const uint8_t SPRITE_ATTRIBUTE_FLIP_VERT_MASK = 0x80;

        static const uint8_t SPRITE_TILE_BANK_MASK = 0x01;
        static const uint8_t SPRITE_TILE_TILENUM_MASK = 0xFE;

        static const int OAM_SPRITE_SIZE_BYTES = 4;
        static const int OAM_PRIMARY_SIZE = 64;
        std::array<uint8_t, OAM_SPRITE_SIZE_BYTES*OAM_PRIMARY_SIZE> oam_primary {}; // primary OAM can hold 64 sprites, each 4 bytes long
        
        static const int OAM_SECONDARY_SIZE = 8;
        //std::array<Sprite, sizeof(Sprite)*OAM_SECONDARY_SIZE> oam_secondary {}; // Secondary OAM is an internal buffer than holds up to 8 sprites that 
        std::array<Sprite, OAM_SECONDARY_SIZE> oam_secondary {}; // Secondary OAM is an internal buffer than holds up to 8 sprites that 
                                                                                 // are active on (visible on, ie. within the y range of) the next scanline.
                                                                                 // Physically this is 4*8 = 32 bytes, but we also store the index this sprite
                                                                                 // originated in from Primary OAM to remember whether it was sprite 0 or not.
                                    
        /*
         * The VRAM address space contains graphics data, including pattern tables,
         * nametables, attribute tables, and pallete data. Most of the address
         * space is mapped by the cartridge, meaning that reads/writes to these
         * areas will pass through the cartridge mapper. The mapper may route the
         * R/W to on-cartridge ROM/RAM, such as CHR ROM/RAM, or it may reflect
         * the R/W to the PPU's internal VRAM.
         *
         * From https://www.nesdev.org/wiki/PPU_memory_map:
         *  $0000-1FFF is normally mapped by the cartridge to a CHR-ROM or CHR-RAM, often with a bank switching mechanism.
         *  $2000-2FFF is normally mapped to the 2kB NES internal VRAM, providing 2 nametables with a mirroring configuration controlled by the cartridge, but it can be partly or fully remapped to ROM or RAM on the cartridge, allowing up to 4 simultaneous nametables.
         *  $3000-3EFF is usually a mirror of the 2kB region from $2000-2EFF. The PPU does not render from this address range, so this space has negligible utility.
         *  $3F00-3FFF is not configurable, always mapped to the internal palette control.
         *
         *
         * Table from https://www.nesdev.org/wiki/PPU_memory_map
         * Range                Size    Function                Mapped by
         * 0x0000 - 0x0FFF:     0x1000 	Pattern table 0 	    Cartridge
         * 0x1000 - 0x1FFF: 	0x1000 	Pattern table 1 	    Cartridge
         * 0x2000 - 0x23BF: 	0x03c0 	Nametable 0 	        Cartridge
         * 0x23C0 - 0x23FF: 	0x0040 	Attribute table 0 	    Cartridge
         * 0x2400 - 0x27BF: 	0x03c0 	Nametable 1 	        Cartridge
         * 0x27C0 - 0x27FF: 	0x0040 	Attribute table 1 	    Cartridge
         * 0x2800 - 0x2BBF: 	0x03c0 	Nametable 2 	        Cartridge
         * 0x2BC0 - 0x2BFF: 	0x0040 	Attribute table 2 	    Cartridge
         * 0x2C00 - 0x2FBF: 	0x03c0 	Nametable 3 	        Cartridge
         * 0x2FC0 - 0x2FFF: 	0x0040 	Attribute table 3 	    Cartridge
         * 0x3000 - 0x3EFF: 	0x0F00 	Unused 	                Cartridge
         * 0x3F00 - 0x3F1F: 	0x0020 	Palette RAM indexes 	Internal to PPU
         * 0x3F20 - 0x3FFF: 	0x00E0 	Mirrors of $3F00-$3F1F 	Internal to PPU
         */
        //uint8_t vram[0x4000]; // 0x4000 = 16384 bytes = 14-bit address line
        std::array<uint8_t, 0x4000> vram {}; // 0x4000 = 16384 bytes = 14-bit address line
                                 // see https://www.nesdev.org/wiki/PPU_memory_map
                              // 0x0000 - 0x1FFF of this array are unused since
                              // accesses there are rerouted to pattern table data on the cart,
                              // but keeping the array this size makes addressing easier

        std::array<uint8_t, 32> palette_ram {};

        // external registers
        uint8_t ppu_ctrl;
        uint8_t ppu_mask;
        uint8_t ppu_status;
        uint8_t ppu_oam_addr;
        uint8_t ppu_oam_data;
        uint16_t ppu_scroll;
        uint16_t ppu_addr;
        uint8_t ppu_data;
        uint8_t ppu_oam_dma;

        // register masks
        static const uint8_t STATUS_VBLANK_MASK = 0x80;
        static const uint8_t STATUS_SPRITE_OVERFLOW_MASK = 0x20;
        static const uint8_t STATUS_SPRITE0_HIT_MASK = 0x40;

        static const uint8_t CTRL_BASE_NAMETABLE_ADDR_MASK = 0x03;
        static const uint8_t CTRL_VRAM_ADDR_INCREMENT_MODE_MASK = 0x04;
        static const uint8_t CTRL_SPRITE_8X8_PATTERN_TABLE_ADDR_MASK = 0x08;
        static const uint8_t CTRL_BACKGROUND_PATTERN_TABLE_ADDR_MASK = 0x10;
        static const uint8_t CTRL_SPRITE_SIZE_MASK = 0x20;
        static const uint8_t CTRL_MASTERSLAVE_SELECT_MASK = 0x40;
        static const uint8_t CTRL_NMI_ENABLE_MASK = 0x80;

        static const uint8_t MASK_GRAYSCALE_MASK = 0x01;
        static const uint8_t MASK_RENDER_BACKGROUND_LEFT_MASK = 0x02;
        static const uint8_t MASK_RENDER_SPRITES_LEFT_MASK = 0x04;
        static const uint8_t MASK_RENDER_BACKGROUND_MASK = 0x08;
        static const uint8_t MASK_RENDER_SPRITES_MASK = 0x10;


        //  VRAM reads are too slow to keep up the the CPU, so when data is read from PPU_DATA, the previous value is returned and the newly fetched value is stored in the buffer. This causes the byte read from PPU_DATA to be 'delayed' by one read.
        // see https://www.nesdev.org/wiki/PPU_registers#The_PPUDATA_read_buffer_(post-fetch)
        uint8_t ppu_data_read_buffer;

        // internal registers, see https://www.nesdev.org/wiki/PPU_scrolling
        uint16_t ppu_register_v; // 15 bits, current VRAM address. Note PPU address is 14 bits wide, so top bit unused through 0x2007 but used for scrolling/rendering
        uint16_t ppu_register_t; // 15 bits, temp VRAM address (also thought as address of top left onscreen tile)
        uint8_t ppu_register_x; // 3 bits, fine X scroll
        bit ppu_register_w; // 1 bit, first or second write toggle
                    
        uint64_t cycles_since_reset;
        int frame_cycle;
        int scanline;
        int dot;

        bool odd_frame;
        bool nmi_pending = false;
        uint8_t nmi_delay_cycles = 0;

        int sprite_overflow_dot;
        bool sprite_zero_possible;
        int sprite_count;
        std::array<uint8_t, 8> sprite_pattern_low{};
        std::array<uint8_t, 8> sprite_pattern_high{};
        std::array<uint8_t, 8> sprite_x_counters{};
        //std::array<Sprite, 8> active_sprites{}; OAM2

        uint8_t next_tile_id;
        uint8_t next_tile_attribute;
        uint8_t next_tile_low;
        uint8_t next_tile_high;

        uint16_t pattern_shift_low;
        uint16_t pattern_shift_high;
        uint16_t attribute_shift_low;
        uint16_t attribute_shift_high;

        //uint8_t fine_x;
};
