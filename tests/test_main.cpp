
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>

#include <vannes/common/log.hpp>
#include <vannes/common/nes_assert.hpp>
#include <vannes/Controller.hpp>
#include <vannes/cartridge.hpp>
#include <vannes/RAM.hpp>
#include <vannes/CPU.hpp>
#include <vannes/APU.hpp>
#include <vannes/PPU.hpp>

#include "test_cpu.cpp"


TEST_CASE("Check doctest.h fetched") {
    CHECK(1 + 1 == 2);
}
