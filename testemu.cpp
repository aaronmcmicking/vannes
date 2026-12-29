/*
Pixel/palette calculations taken from Nicholas Terek's NES emulator.
See his project at https://github.com/NicholasTerek/NES.

Portions of this file are derived from:
NES
Copyright (c) 2026 Nicholas Terek

Licensed under the MIT License.
https://github.com/NicholasTerek/NES/

Modifications Copyright (c) 2026 Aaron McMicking
*/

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
#include <ostream>
#include <algorithm>

#include <raylib.h>

constexpr std::array<std::array<std::uint8_t, 3>, 64> palette{{
    {{84, 84, 84}}, {{0, 30, 116}}, {{8, 16, 144}}, {{48, 0, 136}},
    {{68, 0, 100}}, {{92, 0, 48}}, {{84, 4, 0}}, {{60, 24, 0}},
    {{32, 42, 0}}, {{8, 58, 0}}, {{0, 64, 0}}, {{0, 60, 0}},
    {{0, 50, 60}}, {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}},
    {{152, 150, 152}}, {{8, 76, 196}}, {{48, 50, 236}}, {{92, 30, 228}},
    {{136, 20, 176}}, {{160, 20, 100}}, {{152, 34, 32}}, {{120, 60, 0}},
    {{84, 90, 0}}, {{40, 114, 0}}, {{8, 124, 0}}, {{0, 118, 40}},
    {{0, 102, 120}}, {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}},
    {{236, 238, 236}}, {{76, 154, 236}}, {{120, 124, 236}}, {{176, 98, 236}},
    {{228, 84, 236}}, {{236, 88, 180}}, {{236, 106, 100}}, {{212, 136, 32}},
    {{160, 170, 0}}, {{116, 196, 0}}, {{76, 208, 32}}, {{56, 204, 108}},
    {{56, 180, 204}}, {{60, 60, 60}}, {{0, 0, 0}}, {{0, 0, 0}},
    {{236, 238, 236}}, {{168, 204, 236}}, {{188, 188, 236}}, {{212, 178, 236}},
    {{236, 174, 236}}, {{236, 174, 212}}, {{236, 180, 176}}, {{228, 196, 144}},
    {{204, 210, 120}}, {{180, 222, 120}}, {{168, 226, 144}}, {{152, 226, 180}},
    {{160, 214, 228}}, {{160, 162, 160}}, {{0, 0, 0}}, {{0, 0, 0}},
}};


int main(){
    const int NES_WIDTH = 256;
    const int NES_HEIGHT = 240;
    const int WIN_DEFAULT_WIDTH = NES_WIDTH*3;
    const int WIN_DEFAULT_HEIGHT = NES_HEIGHT*3;
    const int TARGET_FPS = 60;

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    //VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);

    std::string rom_filename {"../roms/Super Mario Bros. (Japan, USA).nes"};
    //std::string rom_filename {"../roms/nestest.nes"};

    Controller controller = Controller(KEYBOARD);
    Cartridge cart = Cartridge(rom_filename);
    RAM ram = RAM(cart, controller);
    PPU ppu = PPU(cart, ram);
    CPU cpu = CPU(ram, ppu);

    //cpu.program_counter = 0xC000;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(WIN_DEFAULT_WIDTH, WIN_DEFAULT_HEIGHT, "vannes");
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    SetTargetFPS(TARGET_FPS);


    //Texture2D text = LoadTexture("textures/default_texture_768x720.png");
    Texture2D text = LoadTexture("../textures/default_texture_256x240.png");

    std::vector<std::uint8_t> pixels(NES_WIDTH*NES_HEIGHT * 3);

    std::cout << NES_WIDTH*NES_HEIGHT*3 << std::endl;
    std::cout << text.height*text.width << std::endl;

    //cassert(NES_WIDTH*NES_HEIGHT * 3 == text.height*text.width);

    //std::array<uint8_t, NES_WIDTH*NES_HEIGHT> frame_buffer {};

    int frame_count = 0;
    while(!WindowShouldClose()){

        std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
        while(!ppu.frame_done){
            controller.get_input();
            cpu.step();
        }
        ppu.frame_done = false;
        frame_count++;


        BeginDrawing();

        //printf("Drawing frame %d\n", frame_count++);

        std::array<uint8_t, NES_WIDTH*NES_HEIGHT>& frame = ppu.buffer;
        float texture_scale = std::min((float)GetScreenWidth() / NES_WIDTH, (float)GetScreenHeight() / NES_HEIGHT);
        Vector2 texture_pos = {(GetScreenWidth() - NES_WIDTH*texture_scale) / 2, 0};

        //UpdateTexture(text, frame_buffer.data());
        //for(int i = 0; i < frame_buffer.size(); i++){
        //    frame_buffer.data()[i];
        //}
        
        std::vector<uint32_t> rl_pixels {};
        rl_pixels.resize(NES_WIDTH*NES_HEIGHT);

        //if(frame_count % 50 == 0){
        //    for(int r = 0; r < NES_HEIGHT; r++){
        //        for(int c = 0; c < NES_WIDTH; c++){
        //            std::cout << static_cast<int>(frame.data()[r*NES_WIDTH + c]) << ",";
        //        }
        //        std::cout << std::endl;
        //    }
        //}
         
        for (std::size_t index = 0; index < frame.size(); ++index) {
            const auto& color = palette[frame[index] & 0x3FU];
            pixels[index * 3U] = color[0];
            pixels[index * 3U + 1U] = color[1];
            pixels[index * 3U + 2U] = color[2];

            //rl_pixels[index] = color[0] << 24 | color[1] << 16 | color[0] << 8 | 0xFF;
            rl_pixels[index] = 0xFF << 24 | color[0] << 16 | color[1] << 8 | color[2];
        }

        //std::array<uint32_t, pixels.size()> 
        //assert(rl_pixels.size() == pixels.size());


        //printf("Updating texture\n");
        UpdateTexture(text, rl_pixels.data());
        //printf("Updated texture\n");
        DrawTextureEx(text, texture_pos, 0, texture_scale, WHITE);

        EndDrawing();

        std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
        auto nano = std::chrono::duration_cast<std::chrono::nanoseconds> (end - begin).count();
        auto milli = nano / 1000.0f*1000.0f;
        while(milli < 1000/60.0988){
            end = std::chrono::steady_clock::now();
            nano = std::chrono::duration_cast<std::chrono::nanoseconds> (end - begin).count();
            milli = nano / 1000.0f*1000.0f;
        }
        std::cout << "(" << frame_count << ") " << milli << "ms" << std::endl;

        //if(frame_count == 20) break;

    }

    //int d;
    //std::cin >> d;

    CloseWindow();
}
