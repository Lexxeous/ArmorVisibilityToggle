#include "AppearancePolicy.h"
#include "CategoryPolicy.h"
#include <cstdlib>
#include <iostream>
int main()
{
    unsigned checks = 0;
    const auto check = [&](bool value) { ++checks; if (!value) std::abort(); };
    check(AVT::DeathBodyName("charred corpse"));
    check(AVT::DeathBodyName("burnt body"));
    check(AVT::DeathBodyName("burned remains"));
    check(AVT::DeathBodyName("scorched corpse"));
    check(AVT::DeathBodyName("skeletonized body"));
    check(!AVT::DeathBodyName("solitude guard helmet"));
    check(!AVT::DeathBodyName("steel breastplate"));
    for (unsigned slot : {30u,31u,41u,42u,43u,44u}) {
        const auto coverage = AVT::HeadCoverage(AVT::Slot(slot));
        check((coverage & AVT::Slot(30)) != 0);
        check((coverage & AVT::Slot(31)) != 0);
        check((coverage & AVT::Slot(32)) == 0);
        check(AVT::RenderedMask(coverage, coverage, AVT::Slot(42)) == AVT::Slot(42));
    }
    check(AVT::HeadCoverage(AVT::Slot(32)) == AVT::Slot(32));
    check(AVT::HeadPartitionCoverage(130) == AVT::Slot(30));
    check(AVT::HeadPartitionCoverage(230) == AVT::Slot(30));
    check(AVT::HeadPartitionCoverage(131) == AVT::Slot(31));
    check(AVT::HeadPartitionCoverage(132) == AVT::Slot(31));
    check((AVT::HeadPartitionCoverage(132) & AVT::Slot(32)) == 0);
    check(AVT::HeadPartitionCoverage(141) == AVT::Slot(41));
    check(AVT::HeadPartitionCoverage(142) == AVT::Slot(42));
    check(AVT::HeadPartitionCoverage(143) == AVT::Slot(43));
    // Neck gore/cap partitions must not be restored as normal hair/head.
    for (unsigned part : {0u, 101u, 113u, 150u, 201u, 213u, 1000u, 65535u})
        check(AVT::HeadPartitionCoverage(part) == 0);
    for (unsigned part : {30u, 31u, 41u, 130u, 131u, 132u, 141u}) {
        const auto hidden = AVT::HeadCoverage(AVT::Slot(31));
        check((AVT::HeadPartitionCoverage(part) & hidden) != 0);
        const auto keepHair = AVT::Slot(31) | AVT::Slot(41) | AVT::Slot(30);
        check((AVT::HeadPartitionCoverage(part) & (hidden & ~keepHair)) == 0);
    }
    check(!AVT::MayRepairHead(true, false));
    check(!AVT::MayRepairHead(false, true));
    std::cout << checks << " appearance policy checks passed\n";
}
