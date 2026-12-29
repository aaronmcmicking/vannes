#include <vannes/Mapper.hpp>
#include <vector>
#include <array>

class Mapper000 : public Mapper{
    public:
        Mapper000(std::vector<uint8_t>& prg_rom, std::vector<uint8_t>& chr_rom);
        ~Mapper000();

        uint8_t read(uint16_t addr) override;
        void write(uint16_t addr, uint8_t data) override;

    private:
        // provided by constructor
        std::vector<uint8_t>& prg_rom;
        std::vector<uint8_t>& chr_rom;
        std::array<uint8_t, 0x2000> prg_ram {}; // Original hardware Mapper000 doesn't contain this memory, but some emulators included it,
                                    // so for compatibility 8KiB is included just in case

        // if the program data loaded from the cart is less than 16kb, then 
        // address 0xc000-0xFFFF mirrors 0x8000-0xBFFF
        bool mirror_prg_16kb = false;
};

