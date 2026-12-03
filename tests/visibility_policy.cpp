#include "VisibilityPolicy.h"
#include <cstdlib>
#include <iostream>

int main()
{
    using namespace AVT;
    unsigned checks = 0;
    const auto check = [&](bool value, const char* message) {
        ++checks;
        if (!value) {
            std::cerr << "FAIL: " << message << '\n';
            std::exit(EXIT_FAILURE);
        }
    };
    check(Slot(29) == 0 && Slot(62) == 0, "out-of-range shifts rejected");
    check(Slot(30) == 1 && Slot(61) == 0x80000000u, "slot endpoints");
    for (unsigned slot : {30u, 31u, 32u, 33u, 34u, 37u, 38u}) {
        check(ShouldHide(Slot(slot), false, false, false), "major clothing hidden");
    }
    for (unsigned slot : {35u, 36u, 42u, 43u, 55u, 58u, 60u}) {
        check(!ShouldHide(Slot(slot), false, false, false), "accessory retained");
    }
    check(!ShouldHide(Slot(32), false, false, true), "actor skin never suppressed");
    check(!ShouldHide(Slot(39), false, true, false), "shield retained");
    check(!ShouldHide(0, false, false, false), "slotless forms retained");
    check(ShouldHide(Slot(49), false, false, false), "separate pelvis clothing hidden");
    check(ShouldHide(Slot(56), false, false, false), "separate chest clothing hidden");
    check(!ShouldHide(Slot(49), true, false, false), "jewelry keyword protects custom accessory");
    check(ShouldHide(Slot(32) | Slot(42), false, false, false), "hooded robe hidden as one piece");
    check(ShouldHide(Slot(30) | Slot(31) | Slot(42), false, false, false), "helmet claiming circlet slot hidden");
    check(!ShouldHide(Slot(49), false, false, false, Slot(49)), "configurable accessory protection");
    const auto helmet = Slot(30) | Slot(31) | Slot(42);
    check(RenderedMask(helmet, helmet, 0) == 0, "hidden helmet releases head and hair");
    check(RenderedMask(helmet, helmet, Slot(42)) == Slot(42), "kept circlet coverage survives");
    check(RenderedMask(Slot(32) | Slot(35), Slot(32), Slot(35)) == Slot(35), "necklace retained");
    check(RenderedMask(0xFFFFFFFFu, 0, 0) == 0xFFFFFFFFu, "no-hide mask unchanged");
    check(RenderedMask(0xFFFFFFFFu, Slot(61), 0) == 0x7FFFFFFFu, "highest slot handled unsigned");
    std::cout << checks << " visibility policy checks passed\n";
}
