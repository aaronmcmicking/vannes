# VANNES (WIP)

VANNES is a WIP basic emulator for the Nintendo Entertainment System, emulating the
NTSC NES-001. Written in C++20.

<p align="center">
  <img src="media/fourgames.webp" alt="Demo video showing four games" />
</p>

## Progress
Done/More done:
    - CPU
    - RAM
    - Structure/base class for mappers
    - Cartridges
    
To do:
    - Add more specific mappers
    - PPU
    - APU
    - Player input


## Build
```
mkdir build
cmake -B build -G Ninja
cd build
ninja
```
