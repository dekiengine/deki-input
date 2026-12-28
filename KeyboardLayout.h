#pragma once

#include <cstdint>

#include "InputApi.h"

// What the keys of a USB keyboard type in each country's layout. A keyboard
// says only which key is pressed, by its place on a US keyboard (a USB key
// usage), so the layout printed on it has to be chosen.

namespace DekiInput
{

enum class KeyboardLayout : uint8_t
{
    UnitedStates = 0,
    // US keys whose ' ` " ^ and ~ accent the letter after them.
    UnitedStatesInternational = 1,
    UnitedKingdom = 2,
    Spanish = 3,
    LatinAmerican = 4,
    Portuguese = 5,
    Brazilian = 6,
    French = 7,
    Belgian = 8,
    SwissFrench = 9,
    CanadianFrench = 10,
    German = 11,
    SwissGerman = 12,
    Italian = 13,
    Danish = 14,
    Norwegian = 15,
    Swedish = 16,
    Finnish = 17,
    Icelandic = 18,
    Polish = 19,
    Czech = 20,
    Hungarian = 21,
    Turkish = 22
};

/// What a key types: a character, or an accent for the letter after it.
struct TypedKey
{
    // 0 when it types nothing.
    uint32_t character = 0;
    // For AccentedLetter; 0 when it is not an accent.
    uint8_t accent = 0;
};

namespace KeyboardLayouts
{
/// What the USB key `usage` types. Caps Lock makes letters capital and leaves
/// digits and signs as they are.
DEKI_INPUT_API TypedKey Type(KeyboardLayout layout, uint8_t usage, bool shift, bool altGr, bool capsLock);

/// The key (Keys.h) the USB key `usage` is: what it types without Shift, or
/// the digit on it where digits need Shift (French). 0 for a key Keys.h has
/// no name for: F1, Shift, the Spanish n with a tilde.
DEKI_INPUT_API uint32_t KeyFor(KeyboardLayout layout, uint8_t usage);

/// `letter` with an accent on it, 0 when the two do not go together.
DEKI_INPUT_API uint32_t AccentedLetter(uint8_t accent, uint32_t letter);

/// Whether the right Alt key is AltGr, which types, as on most keyboards
/// outside the US.
DEKI_INPUT_API bool HasAltGr(KeyboardLayout layout);
}  // namespace KeyboardLayouts

}  // namespace DekiInput
