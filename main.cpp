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
#include <chrono>
#include <ostream>

#include <vannes/vannes.hpp>

#include <lyra.hpp>
#include <raylib.h>
#include <SDL3/SDL.h>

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

float clamp(float min, float max, float value){ 
    return min < value ? (value < max ? value : max) : min; 
}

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

    const float NES_FRAMERATE = 60.0988f;

    const int NES_WIDTH = 256;
    const int NES_HEIGHT = 240;
    const int WIN_DEFAULT_WIDTH = NES_WIDTH*3;
    const int WIN_DEFAULT_HEIGHT = NES_HEIGHT*3;

    // SDL Initialization
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        throw std::runtime_error(SDL_GetError());
    }
    using Window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
    using Renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;
    using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
    Window window(SDL_CreateWindow("Vannes", WIN_DEFAULT_WIDTH, WIN_DEFAULT_HEIGHT, SDL_WINDOW_RESIZABLE), SDL_DestroyWindow);
    if (!window) {
        throw std::runtime_error(SDL_GetError());
    }
    Renderer renderer(SDL_CreateRenderer(window.get(), nullptr),
            SDL_DestroyRenderer);
    if (!renderer) {
        throw std::runtime_error(SDL_GetError());
    }
    Texture texture(SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGB24,
                SDL_TEXTUREACCESS_STREAMING,
                static_cast<int>(NES_WIDTH),
                static_cast<int>(NES_HEIGHT)),
            SDL_DestroyTexture);
    if (!texture) {
        throw std::runtime_error(SDL_GetError());
    }
    SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST);
    SDL_SetRenderLogicalPresentation(renderer.get(), static_cast<int>(NES_WIDTH), static_cast<int>(NES_HEIGHT), SDL_LOGICAL_PRESENTATION_LETTERBOX);



    // Vannes Initialization
    VNES_LOG::set_log_level(VNES_LOG::Severity::WARN);
    Vannes vannes {rom_filename};

    // Other Initialization
    std::vector<std::uint8_t> pixels(NES_WIDTH*NES_HEIGHT * 3);

    bool paused = false;
    float speed = 1.0;
    const float MAX_SPEED = 3.0;
    const float MIN_SPEED = 0.1;

    int frame_count = 0;
    (void)frame_count;
    float frame_ms = (NES_FRAMERATE*speed);
    bool running = true;

    const auto KEY_PAUSE        = SDL_SCANCODE_P;
    const auto KEY_SPEEDUP      = SDL_SCANCODE_EQUALS;
    const auto KEY_SPEEDDOWN    = SDL_SCANCODE_MINUS;
    const auto KEY_STEP         = SDL_SCANCODE_S;
    while(running){
        std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();

        bool pause_pressed = false, step_pressed = false, speedup_pressed = false, speeddown_pressed = false;

        SDL_Event event{};
        while (SDL_PollEvent(&event) != 0) {
            if (event.type == SDL_EVENT_QUIT ||
                    (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) {
                running = false;
                continue;
            }

            if(event.type == SDL_EVENT_KEY_DOWN){
                switch(event.key.scancode){ case KEY_PAUSE:
                        pause_pressed = true;
                        break;
                    
                    case KEY_STEP:
                        step_pressed = true;
                        break;

                    case KEY_SPEEDUP:
                        speedup_pressed = true;
                        break;

                    case KEY_SPEEDDOWN:
                        speeddown_pressed = true;
                        break;

                    default:
                        break;
                }
            }
        }

        if(pause_pressed){
            paused = !paused;
        }
        if(speeddown_pressed){
            speed = clamp(MIN_SPEED, MAX_SPEED, speed - 0.1);
            std::cout << static_cast<int>(speed*100) << "%" << std::endl; 
        }
        if(speedup_pressed){
            speed = clamp(MIN_SPEED, MAX_SPEED, speed + 0.1);
            std::cout << static_cast<int>(speed*100) << "%" << std::endl; 
        }
        frame_ms = NES_FRAMERATE * speed;

        // Run/generate the next frame
        if(paused && step_pressed){
            vannes.run_frame();
            frame_count++;
        }else if(!paused){
            vannes.run_frame();
            frame_count++;
        }

        // Render the frame from the PPU buffer
        std::array<uint8_t, NES_WIDTH*NES_HEIGHT>& ppu_buffer = vannes.ppu_buffer();
        std::vector<uint8_t> pixels (NES_WIDTH*NES_HEIGHT*3);
        for (std::size_t index = 0; index < ppu_buffer.size(); ++index) {
            const auto& color = palette[ppu_buffer[index] & 0x3FU];

            pixels[index * 3]      = color[0];
            pixels[index * 3 + 1] = color[1];
            pixels[index * 3 + 2] = color[2];
        }

        if (!SDL_UpdateTexture(texture.get(), nullptr, pixels.data(), static_cast<int>(NES_WIDTH * 3))) {
            throw std::runtime_error(SDL_GetError());
        }
        SDL_RenderClear(renderer.get());
        SDL_RenderTexture(renderer.get(), texture.get(), nullptr, nullptr);
        SDL_RenderPresent(renderer.get());

        // Wait until its time for the next frame
        std::chrono::steady_clock::time_point end;
        double milli;
        do{
            end = std::chrono::steady_clock::now();
            auto nano = std::chrono::duration_cast<std::chrono::nanoseconds> (end - begin).count();
            milli = nano / (1000.0f*1000.0f);
        }while(milli < 1000.f/frame_ms);
        //std::cout << "(" << frame_count << ") " << milli << "ms" << std::endl;
    }

    SDL_Quit();
    return 0;

}
