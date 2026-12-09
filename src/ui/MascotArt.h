// MascotArt.h — pixel mascots: wolf, cat, owl (ported from the HTML version).
//
// Each picture is rows of characters, one character = one pixel:
//   0 — transparent, 1 — outline (near black), 2 — fur, 3 — fur shadow,
//   4 — muzzle (light), 5 — eyes (accent colour), 7 — light fur,
//   8 — pupil (dark accent), 9 — pink nose, P — light pink, B — beak.
// Two frames: eyes open and blinking (only the eye rows differ).

#pragma once

#include <QColor>

#include <array>
#include <string_view>

namespace compass::MascotArt {

using Frame = std::array<std::string_view, 13>;   // up to 13 rows; the owl has 12, the last one empty

inline constexpr Frame kWolfOpen{{
    "01000000000010", "01700000000710", "01273000037210", "11777777777711", "12222233222221",
    "13211222211231", "13258222285231", "13222222222231", "11223444432211", "01234411443210",
    "00123411432100", "00011333311000", "00001111110000",
}};
inline constexpr Frame kWolfBlink{{
    "01000000000010", "01700000000710", "01273000037210", "11777777777711", "12222233222221",
    "13211222211231", "13211222211231", "13222222222231", "11223444432211", "01234411443210",
    "00123411432100", "00011333311000", "00001111110000",
}};

inline constexpr Frame kCatOpen{{
    "000010000000010000", "000011000000110000", "000111100001111000", "001177711117771100",
    "001222223322222100", "001321122221123100", "001328522225823100", "001322222222223100",
    "011122344443221110", "101123449944321101", "00001234PP43210000", "000001133331100000",
    "000000111111000000",
}};
inline constexpr Frame kCatBlink{{
    "000010000000010000", "000011000000110000", "000111100001111000", "001177711117771100",
    "001222223322222100", "001321122221123100", "001321122221123100", "001322222222223100",
    "011122344443221110", "101123449944321101", "00001234PP43210000", "000001133331100000",
    "000000111111000000",
}};

inline constexpr Frame kOwlOpen{{
    "00000111100000", "00001122110000", "00112222221100", "11777777777711", "12222233222221",
    "13211222211231", "13258222285231", "13222222222231", "112232BB232211", "01122222222110",
    "00112222221100", "00011222211000", "",
}};
inline constexpr Frame kOwlBlink{{
    "00000111100000", "00001122110000", "00112222221100", "11777777777711", "12222233222221",
    "13211222211231", "13211222211231", "13222222222231", "112232BB232211", "01122222222110",
    "00112222221100", "00011222211000", "",
}};

// Coat: fur, shadow, light fur.
struct Fur
{
    const char *name;
    QRgb fur;
    QRgb dark;
    QRgb light;
};

inline constexpr std::array<Fur, 4> kWolfFurs{{
    {"grey", 0x8B9484, 0x5A6255, 0xABB59E},
    {"white", 0xD8D4C6, 0xA8A398, 0xEDEAE0},
    {"black", 0x4A4A45, 0x2E2E2A, 0x6B6B63},
    {"brown", 0x8A6D52, 0x5E4837, 0xA98F72},
}};
inline constexpr std::array<Fur, 4> kCatFurs{{
    {"ginger", 0xD9924A, 0xB5732E, 0xE8B37A},
    {"black", 0x3A3A38, 0x232322, 0x55554F},
    {"white", 0xE8E4D8, 0xBFB9A8, 0xF5F2E8},
    {"grey", 0x9A9A94, 0x6B6B64, 0xBDBDB5},
}};
inline constexpr std::array<Fur, 4> kOwlFurs{{
    {"brown", 0x8A6D52, 0x5E4837, 0xA98F72},
    {"grey", 0x8B9484, 0x5A6255, 0xABB59E},
    {"white", 0xE8E4D8, 0xBFB9A8, 0xF5F2E8},
    {"black", 0x3A3A38, 0x232322, 0x55554F},
}};

inline constexpr QRgb kInk = 0x1A1A14;
inline constexpr QRgb kMuzzle = 0xEDE9DC;
inline constexpr QRgb kNose = 0xC96B85;
inline constexpr QRgb kNoseLight = 0xF0B8CB;
inline constexpr QRgb kBeak = 0xE8A855;

} // namespace compass::MascotArt
