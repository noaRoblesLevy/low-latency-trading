#pragma once

// Kleine hulpmacro's die we overal gebruiken (hoofdstuk 4).

#include <cstdlib>
#include <iostream>
#include <string_view>

// Branch prediction hints: vertel de compiler welk pad het meest waarschijnlijk is,
// zodat hij de "warme" code achter elkaar in het geheugen zet.
#define LIKELY(x) __builtin_expect(!!(x), 1)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)

namespace Common {

// Faalt hard met een boodschap. In low latency code willen we geen exceptions
// op het kritieke pad: een kapotte invariant betekent gewoon stoppen.
[[noreturn]] inline void fatal(std::string_view msg) noexcept {
    std::cerr << "FATAL: " << msg << std::endl;
    std::exit(EXIT_FAILURE);
}

}  // namespace Common

// Een macro en geen functie: zo wordt `msg` (bv. een std::string die je opbouwt)
// alleen geevalueerd als de check faalt. Een functie zou de string ELKE keer bouwen,
// ook op het hete pad waar alles goed gaat.
#define ASSERT(cond, msg)                  \
    do {                                   \
        if (UNLIKELY(!(cond))) {           \
            ::Common::fatal(msg);          \
        }                                  \
    } while (0)
#define FATAL(msg) ::Common::fatal(msg)
