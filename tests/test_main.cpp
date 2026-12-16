
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>

#include "../core/include/RAM.hpp"
#include "../core/include/CPU.hpp"
#include "../core/include/PPU.hpp"
#include "../core/include/APU.hpp"
#include "../cartridge/cartridge.hpp"
#include "../mappers/Mapper.hpp"
#include "../mappers/Mapper000.hpp"
#include "../controllers/Controller.hpp"


TEST_CASE("Check doctest.h fetched") {
    CHECK(1 + 1 == 2);
}
