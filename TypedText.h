#pragma once

#include <cstdint>

#include "IDekiInput.h"
#include "Keys.h"

// Text a desktop gives an input source, as the KeyDown events a game hears.

namespace DekiInput::TypedText
{

/// The next code point of UTF-8 text, moving `text` past it. 0 at the end. A
/// broken sequence is skipped a byte at a time and gives nothing.
inline uint32_t NextCodePoint(const char*& text)
{
    while (*text)
    {
        const auto lead = static_cast<unsigned char>(*text);
        int length = 0;
        uint32_t point = 0;
        if (lead < 0x80)
        {
            ++text;
            return lead;
        }
        if ((lead & 0xE0) == 0xC0)
        {
            length = 2;
            point = lead & 0x1F;
        }
        else if ((lead & 0xF0) == 0xE0)
        {
            length = 3;
            point = lead & 0x0F;
        }
        else if ((lead & 0xF8) == 0xF0)
        {
            length = 4;
            point = lead & 0x07;
        }
        bool whole = length > 0;
        for (int i = 1; whole && i < length; ++i)
        {
            const auto next = static_cast<unsigned char>(text[i]);
            whole = (next & 0xC0) == 0x80;
            point = (point << 6) | (next & 0x3F);
        }
        if (!whole)
        {
            ++text;
            continue;
        }
        text += length;
        return point;
    }
    return 0;
}

/// Sends typed text, a KeyDown per character, with the key a plain character
/// would have, or 0 past ASCII. No KeyUp follows: no key is held.
template <typename Send>
void SendTyped(const char* utf8, uint32_t timestamp, Send&& send)
{
    while (const uint32_t character = NextCodePoint(utf8))
    {
        if (character < 32 || character == 127)
        {
            continue;
        }
        InputEvent typed{};
        typed.type = InputEventType::KeyDown;
        typed.key = character < 127 ? Keys::ForCharacter(character) : 0;
        typed.pressed = true;
        typed.timestamp = timestamp;
        typed.character = character;
        send(typed);
    }
}

/// Sends pasted text, a KeyDown per character and no key: a space or a line
/// end from the clipboard must not act as Space or Enter. A line end is the
/// character '\n', which a text box of one line leaves out, and a tab a space.
template <typename Send>
void SendPasted(const char* utf8, uint32_t timestamp, Send&& send)
{
    bool afterReturn = false;
    while (uint32_t character = NextCodePoint(utf8))
    {
        // "\r\n" is one line end.
        const bool secondHalf = afterReturn && character == '\n';
        afterReturn = character == '\r';
        if (secondHalf)
        {
            continue;
        }
        if (character == '\r')
        {
            character = '\n';
        }
        else if (character == '\t')
        {
            character = ' ';
        }
        if ((character < 32 && character != '\n') || character == 127)
        {
            continue;
        }
        InputEvent pasted{};
        pasted.type = InputEventType::KeyDown;
        pasted.pressed = true;
        pasted.timestamp = timestamp;
        pasted.character = character;
        send(pasted);
    }
}

}  // namespace DekiInput::TypedText
