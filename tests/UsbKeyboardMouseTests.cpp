// USB keyboards and mice: what their reports become. Keys held, let go,
// repeated and typed; a pointer moved, held to the screen and clicked; and
// what an unplugged device leaves behind.

#include <gtest/gtest.h>

#include <Keys.h>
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
    void Mouse(uint8_t buttons, int8_t dx, int8_t dy, uint16_t device = 2)
    {
        UsbHidReport r;
        r.device = device;
        r.kind = UsbHidReport::Kind::Mouse;
        r.length = 4;
        r.bytes[0] = buttons;
        r.bytes[1] = static_cast<uint8_t>(dx);
        r.bytes[2] = static_cast<uint8_t>(dy);
        reports.push_back(r);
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
        if (const uint32_t c = UsbKeyboardMouse::CharacterFor(u, false, false))
        {
            plain += static_cast<char>(c);
            EXPECT_EQ(UsbKeyboardMouse::KeyFor(u), c);
            shifted += static_cast<char>(UsbKeyboardMouse::CharacterFor(u, true, false));
        }
    }
    EXPECT_EQ(plain, "abcdefghijklmnopqrstuvwxyz1234567890 -=[]\\\\;'`,./" "/*-+1234567890.\\");
    EXPECT_EQ(shifted, "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*() _+{}||:\"~<>?" "/*-+1234567890.|");

    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x28), Keys::Enter);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x58), Keys::Enter);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x29), Keys::Esc);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x2A), Keys::Backspace);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x2B), Keys::Tab);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x4C), Keys::Delete);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x4F), Keys::Right);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x50), Keys::Left);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x51), Keys::Down);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x52), Keys::Up);
    // F1 and Caps Lock have no key in Deki.
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x3A), 0u);
    EXPECT_EQ(UsbKeyboardMouse::KeyFor(0x39), 0u);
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

    // The right button is not the pointer's.
    b.Mouse(2, 0, 0);
    EXPECT_TRUE(b.Frame().empty());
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
