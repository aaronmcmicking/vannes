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

#include <vannes/vannes.hpp>

#include <lyra.hpp>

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


int main(int argc, char** argv){

    // arg parsing
    std::string rom_filename {};
    auto cli = lyra::cli()
    | lyra::arg( rom_filename, "ROM file" )
        ("Path to the ROM file to load");

    auto result = cli.parse( { argc, argv } );
    if ( !result )
    {
        std::cerr << "Error in command line: " << result.message() << std::endl;
        exit(1);
    }

    if(rom_filename == ""){
        std::cout << cli << std::endl;
        exit(1);
    }



    const int NES_WIDTH = 256;
    const int NES_HEIGHT = 240;
    const int WIN_DEFAULT_WIDTH = NES_WIDTH*3;
    const int WIN_DEFAULT_HEIGHT = NES_HEIGHT*3;
    const int TARGET_FPS = 120;

    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);

    Vannes vannes {rom_filename};

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(WIN_DEFAULT_WIDTH, WIN_DEFAULT_HEIGHT, "vannes");
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    SetTargetFPS(TARGET_FPS);

    Image image = GenImageColor(NES_WIDTH, NES_HEIGHT, BLACK);
    Texture2D text = LoadTextureFromImage(image);
    UnloadImage(image);

    std::vector<std::uint8_t> pixels(NES_WIDTH*NES_HEIGHT * 3);

    bool paused = false;
    float speed = 1.0;

    auto min = [](float a, float b){ return a > b ? b : a; };
    auto max = [](float a, float b){ return a < b ? b : a; };
    (void)min;
    (void)max;

    int frame_count = 0;
    (void)frame_count;
    while(!WindowShouldClose()){

        if(IsKeyPressed(KEY_P)){
            paused = !paused;
        }

        if(IsKeyPressed(KEY_MINUS)){
            speed = max(0, speed - 0.1);
        }
        if(IsKeyPressed(KEY_EQUAL)){
            speed += 0.1;
        }

        std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();

        if(paused && IsKeyPressed(KEY_S)){
            vannes.run_frame();
            frame_count++;
        }else if(!paused){
            vannes.run_frame();
            frame_count++;
        }

        BeginDrawing();

        static std::array<uint8_t, NES_WIDTH*NES_HEIGHT>& frame = vannes.ppu_buffer();
        static float texture_scale = std::min((float)GetScreenWidth() / NES_WIDTH, (float)GetScreenHeight() / NES_HEIGHT);
        static Vector2 texture_pos = {(GetScreenWidth() - NES_WIDTH*texture_scale) / 2, 0};

        static std::vector<Color> rl_pixels(NES_WIDTH * NES_HEIGHT);
        rl_pixels.resize(NES_WIDTH*NES_HEIGHT);
         
        for (std::size_t index = 0; index < frame.size(); ++index) {
            const auto& color = palette[frame[index] & 0x3FU];

            rl_pixels[index] = {
                color[0],
                color[1],
                color[2],
                255
            };
        }

        UpdateTexture(text, rl_pixels.data());
        DrawTextureEx(text, texture_pos, 0, texture_scale, WHITE);

        EndDrawing();

        std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
        auto nano = std::chrono::duration_cast<std::chrono::nanoseconds> (end - begin).count();
        auto milli = nano / (1000.0f*1000.0f);
        while(milli < 1000/(60.0988*speed)){
            end = std::chrono::steady_clock::now();
            nano = std::chrono::duration_cast<std::chrono::nanoseconds> (end - begin).count();
            milli = nano / (1000.0f*1000.0f);
        }
        //std::cout << "(" << frame_count << ") " << milli << "ms" << std::endl;

    }

    CloseWindow();
}
