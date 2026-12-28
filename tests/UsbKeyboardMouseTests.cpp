// USB keyboards and mice: what their reports become. Keys held, let go,
// repeated and typed; a pointer moved, held to the screen and clicked; and
// what an unplugged device leaves behind.

#include <gtest/gtest.h>

#include <Keys.h>
#include <KeyboardLayout.h>
#include <UsbKeyboardMouse.h>

#include <deque>
#include <initializer_list>
#include <string>
#include <vector>

using namespace DekiInput;

namespace
{

constexpr uint8_t kLeftShift = 0x02;
constexpr uint8_t kLeftCtrl = 0x01;
constexpr uint8_t kAltGr = 0x40;

constexpr KeyboardLayout kUs = KeyboardLayout::UnitedStates;

uint32_t KeyFor(uint8_t usage, KeyboardLayout layout = kUs)
{
    return KeyboardLayouts::KeyFor(layout, usage);
}

uint32_t CharacterFor(uint8_t usage, bool shift, bool capsLock, KeyboardLayout layout = kUs)
{
    return KeyboardLayouts::Type(layout, usage, shift, false, capsLock).character;
}

struct Bench
{
    std::deque<UsbHidReport> reports;
    int32_t width = 320;
    int32_t height = 240;
    uint32_t now = 1000;
    std::vector<InputEvent> events;
    UsbKeyboardMouse usb;

    Bench()
        : usb(
              [this](UsbHidReport& out)
              {
                  if (reports.empty())
                  {
                      return false;
                  }
                  out = reports.front();
                  reports.pop_front();
                  return true;
              },
              [this](int32_t& w, int32_t& h)
              {
                  w = width;
                  h = height;
              },
              [this]() { return now; })
    {
        usb.RegisterEventCallback([this](const InputEvent& e) { events.push_back(e); });
        usb.Initialize();
    }

    void Keyboard(uint8_t modifiers, std::initializer_list<uint8_t> held, uint16_t device = 1)
    {
        UsbHidReport r;
        r.device = device;
        r.kind = UsbHidReport::Kind::Keyboard;
        r.length = 8;
        r.bytes[0] = modifiers;
        size_t at = 2;
        for (const uint8_t usage : held)
        {
            r.bytes[at++] = usage;
        }
        reports.push_back(r);
    }
    void Mouse(uint8_t buttons, int16_t dx, int16_t dy, int16_t wheel = 0, uint16_t device = 2)
    {
        UsbHidReport r;
        r.device = device;
        r.kind = UsbHidReport::Kind::Mouse;
        r.buttons = buttons;
        r.moveX = dx;
        r.moveY = dy;
        r.wheel = wheel;
        reports.push_back(r);
    }
    // One key pressed and let go.
    void Tap(uint8_t usage, uint8_t modifiers = 0)
    {
        Keyboard(modifiers, { usage });
        Keyboard(0, {});
    }
    // What was typed in a frame.
    std::u16string Typed()
    {
        std::u16string typed;
        for (const InputEvent& e : Frame())
        {
            if (e.type == InputEventType::KeyDown && e.character != 0)
            {
                typed += static_cast<char16_t>(e.character);
            }
        }
        return typed;
    }
    void Unplug(uint16_t device)
    {
        UsbHidReport r;
        r.device = device;
        reports.push_back(r);
    }
    std::vector<InputEvent> Frame(uint32_t ms = 16)
    {
        now += ms;
        events.clear();
        usb.Update();
        return events;
    }
};

}  // namespace

TEST(UsbKeyboard, AKeyIsDownForAsLongAsItIsHeld)
{
    Bench b;
    b.Keyboard(0, { 0x04 });
    auto e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].type, InputEventType::KeyDown);
    EXPECT_EQ(e[0].key, Keys::A);
    EXPECT_EQ(e[0].character, static_cast<uint32_t>('a'));
    EXPECT_TRUE(b.usb.IsKeyPressed(Keys::A));

    EXPECT_TRUE(b.Frame().empty());
    EXPECT_TRUE(b.usb.IsKeyPressed(Keys::A));

    // A second key, then the first let go.
    b.Keyboard(0, { 0x04, 0x52 });
    b.Keyboard(0, { 0x52 });
    e = b.Frame();
    ASSERT_EQ(e.size(), 2u);
    EXPECT_EQ(e[0].key, Keys::Up);
    EXPECT_EQ(e[0].character, 0u);
    EXPECT_EQ(e[1].type, InputEventType::KeyUp);
    EXPECT_EQ(e[1].key, Keys::A);
    EXPECT_FALSE(b.usb.IsKeyPressed(Keys::A));
    EXPECT_TRUE(b.usb.IsKeyPressed(Keys::Up));
}

TEST(UsbKeyboard, EveryKeyOfAUsKeyboardTypesWhatIsPrintedOnIt)
{
    std::string plain;
    std::string shifted;
    for (int usage = 0; usage < 256; ++usage)
    {
        const auto u = static_cast<uint8_t>(usage);
        if (const uint32_t c = CharacterFor(u, false, false))
        {
            plain += static_cast<char>(c);
            EXPECT_EQ(KeyFor(u), c);
            shifted += static_cast<char>(CharacterFor(u, true, false));
        }
    }
    EXPECT_EQ(plain, "abcdefghijklmnopqrstuvwxyz1234567890 -=[]\\\\;'`,./"
                     "/*-+1234567890.\\");
    EXPECT_EQ(shifted, "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*() _+{}||:\"~<>?"
                       "/*-+1234567890.|");

    EXPECT_EQ(KeyFor(0x28), Keys::Enter);
    EXPECT_EQ(KeyFor(0x58), Keys::Enter);
    EXPECT_EQ(KeyFor(0x29), Keys::Esc);
    EXPECT_EQ(KeyFor(0x2A), Keys::Backspace);
    EXPECT_EQ(KeyFor(0x2B), Keys::Tab);
    EXPECT_EQ(KeyFor(0x4C), Keys::Delete);
    EXPECT_EQ(KeyFor(0x4F), Keys::Right);
    EXPECT_EQ(KeyFor(0x50), Keys::Left);
    EXPECT_EQ(KeyFor(0x51), Keys::Down);
    EXPECT_EQ(KeyFor(0x52), Keys::Up);
    // F1 and Caps Lock have no key in Deki.
    EXPECT_EQ(KeyFor(0x3A), 0u);
    EXPECT_EQ(KeyFor(0x39), 0u);
}

TEST(UsbKeyboard, ShiftAndCapsLockChangeWhatIsTypedNotTheKey)
{
    Bench b;
    b.Keyboard(kLeftShift, { 0x04 });
    auto e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].key, Keys::A);
    EXPECT_EQ(e[0].character, static_cast<uint32_t>('A'));

    // Caps Lock, let go, then a letter, a digit, and the letter with Shift.
    b.Keyboard(0, { 0x39 });
    b.Keyboard(0, {});
    b.Keyboard(0, { 0x05 });
    b.Keyboard(0, { 0x1E });
    b.Keyboard(kLeftShift, { 0x05 });
    std::string typed;
    for (const InputEvent& event : b.Frame())
    {
        if (event.type == InputEventType::KeyDown)
        {
            typed += static_cast<char>(event.character);
        }
    }
    EXPECT_EQ(typed, "B1b");
}

TEST(UsbKeyboard, AShortcutTypesNothing)
{
    Bench b;
    b.Keyboard(kLeftCtrl, { 0x06 });
    const auto e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].key, Keys::C);
    EXPECT_EQ(e[0].character, 0u);
}

TEST(UsbKeyboard, TheKeyPressedLastRepeats)
{
    Bench b;
    b.Keyboard(0, { 0x2A });
    EXPECT_EQ(b.Frame().size(), 1u);
    int repeats = 0;
    for (int ms = 0; ms < 480; ms += 16)
    {
        repeats += static_cast<int>(b.Frame().size());
    }
    EXPECT_EQ(repeats, 0);
    for (int ms = 0; ms < 1000; ms += 10)
    {
        for (const InputEvent& e : b.Frame(10))
        {
            EXPECT_EQ(e.type, InputEventType::KeyDown);
            EXPECT_EQ(e.key, Keys::Backspace);
            ++repeats;
        }
    }
    EXPECT_GE(repeats, 20);
    EXPECT_LE(repeats, 31);

    // One for a long frame, not all it missed.
    EXPECT_EQ(b.Frame(1000).size(), 1u);

    b.Keyboard(0, {});
    EXPECT_EQ(b.Frame().size(), 1u);
    EXPECT_TRUE(b.Frame(1000).empty());
}

TEST(UsbKeyboard, TooManyKeysAtOnceChangesNothing)
{
    Bench b;
    b.Keyboard(0, { 0x04, 0x05 });
    b.Frame();
    b.Keyboard(0, { 1, 1, 1, 1, 1, 1 });
    EXPECT_TRUE(b.Frame().empty());
    EXPECT_TRUE(b.usb.IsKeyPressed(Keys::A));
    EXPECT_TRUE(b.usb.IsKeyPressed(Keys::B));
}

TEST(UsbKeyboard, AKeyHeldOnTwoKeyboardsIsUpWhenBothLetGo)
{
    Bench b;
    b.Keyboard(0, { 0x28 }, 1);
    b.Keyboard(0, { 0x58 }, 7);
    b.Keyboard(0, {}, 1);
    b.Frame();
    EXPECT_TRUE(b.usb.IsKeyPressed(Keys::Enter));
    b.Keyboard(0, {}, 7);
    const auto e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].type, InputEventType::KeyUp);
    EXPECT_FALSE(b.usb.IsKeyPressed(Keys::Enter));
}

TEST(UsbKeyboard, UnpluggedItLetsGoOfItsKeys)
{
    Bench b;
    b.Keyboard(0, { 0x04 });
    b.Frame();
    b.Unplug(1);
    const auto e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].type, InputEventType::KeyUp);
    EXPECT_EQ(e[0].key, Keys::A);
    EXPECT_TRUE(b.Frame(1000).empty());
    // One nothing was heard from.
    b.Unplug(9);
    EXPECT_TRUE(b.Frame().empty());
}

TEST(UsbMouse, MovesAPointerFromTheMiddleOfTheScreen)
{
    Bench b;
    int32_t x = -1, y = -1;
    b.Frame();
    EXPECT_FALSE(b.usb.HasMouse());
    EXPECT_FALSE(b.usb.GetPointerPosition(&x, &y));

    // Many reports in a frame are one move.
    b.Mouse(0, 10, -5);
    b.Mouse(0, 10, -5);
    const auto e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].type, InputEventType::MouseMove);
    EXPECT_EQ(e[0].x, 180);
    EXPECT_EQ(e[0].y, 110);
    EXPECT_TRUE(b.usb.HasMouse());
    ASSERT_TRUE(b.usb.GetPointerPosition(&x, &y));
    EXPECT_EQ(x, 180);
    EXPECT_EQ(y, 110);
}

TEST(UsbMouse, ThePointerStaysOnTheScreen)
{
    Bench b;
    for (int i = 0; i < 5; ++i)
    {
        b.Mouse(0, 127, 127);
    }
    b.Frame();
    int32_t x = 0, y = 0;
    ASSERT_TRUE(b.usb.GetPointerPosition(&x, &y));
    EXPECT_EQ(x, 319);
    EXPECT_EQ(y, 239);
    // Pushed against the edge it does not build up a way back.
    b.Mouse(0, -10, 0);
    b.Frame();
    b.usb.GetPointerPosition(&x, &y);
    EXPECT_EQ(x, 309);
}

TEST(UsbMouse, ASlowSpeedLosesNoSteps)
{
    Bench b;
    b.usb.SetMouseSpeed(0.25f);
    for (int i = 0; i < 40; ++i)
    {
        b.Mouse(0, 1, 0);
        b.Frame();
    }
    int32_t x = 0, y = 0;
    ASSERT_TRUE(b.usb.GetPointerPosition(&x, &y));
    EXPECT_EQ(x, 170);
}

TEST(UsbMouse, TheLeftButtonPressesWhereThePointerHadGotTo)
{
    Bench b;
    b.Mouse(0, 20, 0);
    b.Mouse(1, 0, 0);
    b.Mouse(1, 30, 0);
    b.Mouse(0, 0, 0);
    const auto e = b.Frame();
    ASSERT_EQ(e.size(), 4u);
    EXPECT_EQ(e[0].type, InputEventType::MouseMove);
    EXPECT_EQ(e[1].type, InputEventType::MouseButtonDown);
    EXPECT_EQ(e[1].x, 180);
    EXPECT_EQ(e[2].type, InputEventType::MouseMove);
    EXPECT_TRUE(e[2].pressed);
    EXPECT_EQ(e[3].type, InputEventType::MouseButtonUp);
    EXPECT_EQ(e[3].x, 210);
}

TEST(UsbMouse, TheOtherButtonsHaveEventsOfTheirOwn)
{
    Bench b;
    b.Mouse(2, 5, 0);
    b.Mouse(2 | 1, 0, 0);
    b.Mouse(4, 0, 0);
    b.Mouse(0, 0, 0);
    const auto e = b.Frame();
    ASSERT_EQ(e.size(), 7u);
    EXPECT_EQ(e[0].type, InputEventType::MouseMove);
    EXPECT_FALSE(e[0].pressed);
    EXPECT_EQ(e[1].type, InputEventType::MouseRightButtonDown);
    EXPECT_EQ(e[1].x, 165);
    EXPECT_TRUE(e[1].pressed);
    EXPECT_EQ(e[2].type, InputEventType::MouseButtonDown);
    EXPECT_EQ(e[3].type, InputEventType::MouseButtonUp);
    EXPECT_EQ(e[4].type, InputEventType::MouseRightButtonUp);
    EXPECT_EQ(e[5].type, InputEventType::MouseMiddleButtonDown);
    EXPECT_EQ(e[6].type, InputEventType::MouseMiddleButtonUp);
}

TEST(UsbMouse, TheWheelsStepsInAFrameAreOneTurn)
{
    Bench b;
    b.Mouse(0, 4, 0, 1);
    b.Mouse(0, 0, 0, 2);
    auto e = b.Frame();
    ASSERT_EQ(e.size(), 2u);
    EXPECT_EQ(e[0].type, InputEventType::MouseMove);
    EXPECT_EQ(e[1].type, InputEventType::MouseWheel);
    EXPECT_FLOAT_EQ(e[1].wheel, 3.0f);
    EXPECT_EQ(e[1].x, 164);
    EXPECT_TRUE(b.Frame().empty());

    b.Mouse(0, 0, 0, -1);
    e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_FLOAT_EQ(e[0].wheel, -1.0f);
}

TEST(UsbMouse, UnpluggedWhilePressedItLetsGo)
{
    Bench b;
    b.Mouse(1, 0, 0);
    b.Frame();
    b.Unplug(2);
    const auto e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].type, InputEventType::MouseButtonUp);
    EXPECT_FALSE(b.usb.HasMouse());
}

TEST(UsbMouse, WithoutAScreenItWaits)
{
    Bench b;
    b.width = b.height = 0;
    b.Mouse(0, 5, 0);
    EXPECT_TRUE(b.Frame().empty());
    b.width = 100;
    b.height = 50;
    EXPECT_EQ(b.Frame().size(), 1u);
    int32_t x = 0, y = 0;
    ASSERT_TRUE(b.usb.GetPointerPosition(&x, &y));
    EXPECT_EQ(x, 55);
    EXPECT_EQ(y, 25);
}

TEST(UsbKeyboardLayouts, SpanishTypesItsLettersAndSigns)
{
    Bench b;
    b.usb.SetLayout(KeyboardLayout::Spanish);
    // The keys of ; / - and = on a US keyboard, and AltGr with 2 and E.
    b.Tap(0x33);
    b.Tap(0x33, kLeftShift);
    b.Tap(0x38);
    b.Tap(0x2D, kLeftShift);
    b.Tap(0x2E, kLeftShift);
    b.Tap(0x1F, kAltGr);
    b.Tap(0x08, kAltGr);
    EXPECT_EQ(b.Typed(), u"\u00f1\u00d1-?\u00bf@\u20ac");
}

TEST(UsbKeyboardLayouts, AnAccentGoesOnTheLetterAfterIt)
{
    Bench b;
    b.usb.SetLayout(KeyboardLayout::Spanish);
    b.Keyboard(0, { 0x34 });
    // The accent alone types nothing, and does not repeat.
    EXPECT_EQ(b.Typed(), u"");
    EXPECT_TRUE(b.Frame(1000).empty());
    b.Keyboard(0, {});
    b.Tap(0x04);
    b.Tap(0x04);
    EXPECT_EQ(b.Typed(), u"\u00e1a");
    // The two dots, over a u.
    b.Tap(0x34, kLeftShift);
    b.Tap(0x18);
    EXPECT_EQ(b.Typed(), u"\u00fc");
    // A capital: Shift is no letter.
    b.Tap(0x34);
    b.Keyboard(kLeftShift, {});
    b.Tap(0x08, kLeftShift);
    EXPECT_EQ(b.Typed(), u"\u00c9");
    // With Space it is itself, and before a letter it does not go on, both.
    b.Tap(0x34);
    b.Tap(0x2C);
    b.Tap(0x34);
    b.Tap(0x14);
    b.Tap(0x34);
    b.Tap(0x34);
    b.Tap(0x04);
    EXPECT_EQ(b.Typed(), u"\u00b4\u00b4q\u00b4\u00b4a");
    // An arrow drops it.
    b.Tap(0x34);
    b.Tap(0x50);
    b.Tap(0x04);
    EXPECT_EQ(b.Typed(), u"a");
}

TEST(UsbKeyboardLayouts, AKeyWithoutANameIsHeardOnlyAsItsCharacter)
{
    Bench b;
    b.usb.SetLayout(KeyboardLayout::Spanish);
    b.Keyboard(0, { 0x33 });
    auto e = b.Frame();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].key, 0u);
    EXPECT_EQ(e[0].character, 0xF1u);
    EXPECT_FALSE(b.usb.IsKeyPressed(0));
    // It repeats like any other.
    EXPECT_EQ(b.Frame(600).size(), 1u);
    b.Keyboard(0, {});
    EXPECT_TRUE(b.Frame().empty());
}

TEST(UsbKeyboardLayouts, RightAltIsAltGrOnlyWhereTheLayoutHasOne)
{
    Bench b;
    b.Tap(0x14, kAltGr);
    EXPECT_EQ(b.Typed(), u"");
    b.usb.SetLayout(KeyboardLayout::German);
    b.Tap(0x14, kAltGr);
    EXPECT_EQ(b.Typed(), u"@");
    // With Ctrl it is a shortcut.
    b.Tap(0x14, kAltGr | kLeftCtrl);
    EXPECT_EQ(b.Typed(), u"");
}

TEST(UsbKeyboardLayouts, AKeyIsWhatIsPrintedOnIt)
{
    // The key of Q on a US keyboard, and Z's.
    EXPECT_EQ(KeyFor(0x14, KeyboardLayout::French), Keys::A);
    EXPECT_EQ(KeyFor(0x1D, KeyboardLayout::German), Keys::Y);
    // French digits need Shift, and their keys are the digits all the same.
    EXPECT_EQ(CharacterFor(0x1E, false, false, KeyboardLayout::French), static_cast<uint32_t>('&'));
    EXPECT_EQ(CharacterFor(0x1E, true, false, KeyboardLayout::French), static_cast<uint32_t>('1'));
    EXPECT_EQ(KeyFor(0x1E, KeyboardLayout::French), Keys::Num1);
}

TEST(UsbKeyboardLayouts, CapsLockMakesLettersCapital)
{
    const auto caps = [](uint8_t usage, KeyboardLayout layout, bool altGr = false)
    { return KeyboardLayouts::Type(layout, usage, false, altGr, true).character; };
    EXPECT_EQ(caps(0x33, KeyboardLayout::Spanish), 0xD1u);
    EXPECT_EQ(caps(0x2D, KeyboardLayout::Spanish), static_cast<uint32_t>('\''));
    // A Turkish i keeps its dot, and the one without stays without.
    EXPECT_EQ(caps(0x34, KeyboardLayout::Turkish), 0x130u);
    EXPECT_EQ(caps(0x0C, KeyboardLayout::Turkish), static_cast<uint32_t>('I'));
    // Swiss: the key's Shift is another letter.
    EXPECT_EQ(caps(0x2F, KeyboardLayout::SwissGerman), 0xDCu);
    EXPECT_EQ(caps(0x04, KeyboardLayout::Polish, true), 0x104u);
    EXPECT_EQ(caps(0x1F, KeyboardLayout::Czech), 0x11Au);
}

TEST(UsbKeyboardLayouts, EveryLayoutHasTheAlphabetAndTheDigits)
{
    for (int i = 0; i <= static_cast<int>(KeyboardLayout::Turkish); ++i)
    {
        const auto layout = static_cast<KeyboardLayout>(i);
        std::string found(127, ' ');
        for (int usage = 4; usage < 0x54; ++usage)
        {
            for (const bool shift : { false, true })
            {
                const uint32_t c = CharacterFor(static_cast<uint8_t>(usage), shift, false, layout);
                if (c != 0 && c < 127)
                {
                    found[c] = static_cast<char>(c);
                }
            }
        }
        EXPECT_EQ(found.substr('0', 10), "0123456789") << i;
        EXPECT_EQ(found.substr('A', 26), "ABCDEFGHIJKLMNOPQRSTUVWXYZ") << i;
        EXPECT_EQ(found.substr('a', 26), "abcdefghijklmnopqrstuvwxyz") << i;
    }
}
