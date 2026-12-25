#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

// Keyboard effects of the BYD N16 controller (command group 0x1_).
// Codes and names come from Medion's Control Center (TxBuf.Command_Index.Keyboard_Light).
// 0x1C (Music) is left out: it needs live audio data that even Medion's app never sends.
inline constexpr uint8_t kSaveKeyboard = 0x01;   // stores the current lighting in the keyboard (survives power-off)

enum class Fx { Static, Breath, Cycle, Flow, Wave, Starlight, Ripple, Snake, Mark, Radar };

struct FxInfo {
    Fx fx;
    const char *id;      // config / CLI name
    const char *label;   // UI name
    uint8_t code;        // [1] of the report
    bool color;          // honours a custom color (flag [2] bit 0)
    bool reactive;       // reacts to key presses
    const char *hint;
};

inline constexpr std::array<FxInfo, 10> kEffects{{
    {Fx::Static,    "static",    "Static",    0x12, true,  false, "One steady color"},
    {Fx::Breath,    "breath",    "Breath",    0x13, true,  false, "Fades in and out"},
    {Fx::Cycle,     "cycle",     "Cycle",     0x14, false, false, "Whole keyboard shifts through colors"},
    {Fx::Flow,      "flow",      "Rainbow",   0x15, false, false, "Rainbow flowing to the right"},
    {Fx::Wave,      "wave",      "Wave",      0x16, false, false, "Green wave"},
    {Fx::Starlight, "starlight", "Starlight", 0x17, false, false, "Random keys twinkle"},
    {Fx::Ripple,    "ripple",    "Ripple",    0x18, false, true,  "A ripple spreads from each key press"},
    {Fx::Snake,     "snake",     "Snake",     0x19, true,  false, "Streaks run across the keys"},
    {Fx::Mark,      "mark",      "Mark",      0x1A, false, true,  "Pressed keys glow, new color each press"},
    {Fx::Radar,     "radar",     "Radar",     0x1B, false, false, "Rainbow colors sweep around in a circle"},
}};

inline int effectIndex(const char *id)
{
    for (std::size_t i = 0; i < kEffects.size(); ++i) {
        const char *a = kEffects[i].id, *b = id;
        while (*a && *a == *b) { ++a; ++b; }
        if (!*a && !*b) return int(i);
    }
    return 0;
}
