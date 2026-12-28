#include "UsbKeyboardMouse.h"
#include "Keys.h"

#include <deki/Time.h>

#include <algorithm>
#include <iterator>
#include <utility>

namespace DekiInput
{

namespace
{

constexpr uint32_t kRepeatDelayMs = 500;
constexpr uint32_t kRepeatEveryMs = 33;

// USB key usages (HID Usage Tables, page 7).
constexpr uint8_t kUsageTooManyKeys = 0x01;
constexpr uint8_t kUsageCapsLock = 0x39;

// Left and right of each: Ctrl, Shift, Alt and the Windows key.
constexpr uint8_t kShift = 0x22;
constexpr uint8_t kShortcut = 0x11 | 0x44 | 0x88;
constexpr uint8_t kRightAlt = 0x40;

// The buttons Deki has events for, by their bit in a report.
constexpr struct
{
    InputEventType down;
    InputEventType up;
} kButtonEvents[] = {
    { InputEventType::MouseButtonDown, InputEventType::MouseButtonUp },
    { InputEventType::MouseRightButtonDown, InputEventType::MouseRightButtonUp },
    { InputEventType::MouseMiddleButtonDown, InputEventType::MouseMiddleButtonUp },
};

IUsbHidHost* s_Current = nullptr;

bool Holds(const uint8_t* keys, int count, uint8_t usage)
{
    return std::find(keys, keys + count, usage) != keys + count;
}

}  // namespace

namespace UsbHidHost
{

IUsbHidHost* GetCurrent()
{
    return s_Current;
}

void SetCurrent(IUsbHidHost* host)
{
    s_Current = host;
}

}  // namespace UsbHidHost

UsbKeyboardMouse::UsbKeyboardMouse(TakeReport take, ScreenSize screen, Clock clock)
    : m_Take(std::move(take)),
      m_Screen(std::move(screen)),
      m_Clock(std::move(clock))
{
    if (!m_Clock)
    {
        m_Clock = []() { return Deki::Time::GetTime(); };
    }
}

bool UsbKeyboardMouse::Initialize()
{
    m_Initialized = static_cast<bool>(m_Take);
    return m_Initialized;
}

void UsbKeyboardMouse::Shutdown()
{
    m_Initialized = false;
    m_Callbacks.clear();
    m_Devices.clear();
    m_RepeatUsage = 0;
    m_Accent = {};
    m_Wheel = 0;
    m_Buttons = 0;
}

void UsbKeyboardMouse::RegisterEventCallback(const InputEventCallback& callback)
{
    m_Callbacks.push_back(callback);
}

bool UsbKeyboardMouse::HasMouse() const
{
    return std::any_of(m_Devices.begin(), m_Devices.end(), [](const auto& d) { return d.second.isMouse; });
}

bool UsbKeyboardMouse::GetPointerPosition(int32_t* x, int32_t* y) const
{
    if (!m_Placed || !HasMouse())
    {
        return false;
    }
    if (x)
    {
        *x = m_X;
    }
    if (y)
    {
        *y = m_Y;
    }
    return true;
}

bool UsbKeyboardMouse::IsKeyPressed(uint32_t key) const
{
    if (key == 0)
    {
        return false;
    }
    for (const auto& [id, device] : m_Devices)
    {
        for (const uint8_t usage : device.held)
        {
            if (usage != 0 && KeyboardLayouts::KeyFor(m_Layout, usage) == key)
            {
                return true;
            }
        }
    }
    return false;
}

void UsbKeyboardMouse::Update()
{
    if (!m_Initialized)
    {
        return;
    }

    UsbHidReport report;
    while (m_Take(report))
    {
        if (report.kind == UsbHidReport::Kind::Gone)
        {
            const auto gone = m_Devices.find(report.device);
            if (gone == m_Devices.end())
            {
                continue;
            }
            // What it held is let go, as if by its last report.
            report = {};
            report.device = gone->first;
            report.length = sizeof(report.bytes);
            if (gone->second.isMouse)
            {
                TakeMouse(gone->second, report);
            }
            else
            {
                TakeKeyboard(gone->second, report);
            }
            m_Devices.erase(gone);
            continue;
        }
        Device& device = m_Devices[report.device];
        device.isMouse = report.kind == UsbHidReport::Kind::Mouse;
        if (device.isMouse)
        {
            TakeMouse(device, report);
        }
        else
        {
            TakeKeyboard(device, report);
        }
    }
    MovePointer();
    TurnWheel();
    Repeat();
}

void UsbKeyboardMouse::TakeKeyboard(Device& device, const UsbHidReport& report)
{
    if (report.length < 3)
    {
        return;
    }
    uint8_t now[kHeldKeys] = {};
    std::copy(report.bytes + 2, report.bytes + std::min<int>(report.length, 2 + kHeldKeys), now);
    device.modifiers = report.bytes[0];
    // More keys than it can tell apart: it says only that, so what was held
    // still is.
    if (now[0] == kUsageTooManyKeys)
    {
        return;
    }

    uint8_t before[kHeldKeys];
    std::copy(std::begin(device.held), std::end(device.held), before);
    std::copy(std::begin(now), std::end(now), device.held);

    for (const uint8_t usage : before)
    {
        if (usage == 0 || Holds(now, kHeldKeys, usage))
        {
            continue;
        }
        if (usage == m_RepeatUsage && report.device == m_RepeatDevice)
        {
            m_RepeatUsage = 0;
        }
        // Another key or keyboard may still hold the same one (both Enters).
        const uint32_t key = KeyboardLayouts::KeyFor(m_Layout, usage);
        if (key != 0 && !IsKeyPressed(key))
        {
            EmitKeyUp(key);
        }
    }
    for (const uint8_t usage : now)
    {
        if (usage == 0 || Holds(before, kHeldKeys, usage))
        {
            continue;
        }
        if (usage == kUsageCapsLock)
        {
            m_CapsLock = !m_CapsLock;
            continue;
        }
        // F1, say.
        if (KeyboardLayouts::KeyFor(m_Layout, usage) == 0 &&
            KeyboardLayouts::Type(m_Layout, usage, false, false, false).character == 0)
        {
            continue;
        }
        m_RepeatUsage = PressKey(usage, device.modifiers) ? usage : 0;
        m_RepeatDevice = report.device;
        m_RepeatAtMs = m_Clock() + kRepeatDelayMs;
    }
}

void UsbKeyboardMouse::Repeat()
{
    if (m_RepeatUsage == 0)
    {
        return;
    }
    const uint32_t now = m_Clock();
    if (static_cast<int32_t>(now - m_RepeatAtMs) < 0)
    {
        return;
    }
    // From now, not from when it was due: a long frame gives one repeat, not
    // a burst of them.
    m_RepeatAtMs = now + kRepeatEveryMs;
    PressKey(m_RepeatUsage, m_Devices[m_RepeatDevice].modifiers);
}

void UsbKeyboardMouse::TakeMouse(Device& device, const UsbHidReport& report)
{
    m_MovedX += static_cast<float>(report.moveX) * m_MouseSpeed;
    m_MovedY += static_cast<float>(report.moveY) * m_MouseSpeed;
    m_Wheel += report.wheel;
    device.buttons = report.buttons;
    // A button is down while any mouse holds it.
    uint8_t held = 0;
    for (const auto& [id, other] : m_Devices)
    {
        held |= other.buttons;
    }
    for (int button = 0; button < static_cast<int>(std::size(kButtonEvents)); ++button)
    {
        const uint8_t bit = 1 << button;
        if ((held & bit) != (m_Buttons & bit))
        {
            // Pressed where the pointer had got to.
            MovePointer();
            SetButton(button, (held & bit) != 0);
        }
    }
}

void UsbKeyboardMouse::MovePointer()
{
    int32_t width = 0;
    int32_t height = 0;
    if (m_Screen)
    {
        m_Screen(width, height);
    }
    if (width <= 0 || height <= 0)
    {
        return;
    }
    if (!m_Placed)
    {
        m_Placed = true;
        m_X = width / 2;
        m_Y = height / 2;
    }
    const auto stepX = static_cast<int32_t>(m_MovedX);
    const auto stepY = static_cast<int32_t>(m_MovedY);
    m_MovedX -= static_cast<float>(stepX);
    m_MovedY -= static_cast<float>(stepY);
    const int32_t x = std::clamp<int32_t>(m_X + stepX, 0, width - 1);
    const int32_t y = std::clamp<int32_t>(m_Y + stepY, 0, height - 1);
    if (x == m_X && y == m_Y)
    {
        return;
    }
    m_X = x;
    m_Y = y;
    InputEvent event{};
    event.type = InputEventType::MouseMove;
    event.x = m_X;
    event.y = m_Y;
    event.pressed = (m_Buttons & 1) != 0;
    Emit(event);
}

void UsbKeyboardMouse::SetButton(int button, bool down)
{
    m_Buttons ^= 1 << button;
    InputEvent event{};
    event.type = down ? kButtonEvents[button].down : kButtonEvents[button].up;
    event.x = m_X;
    event.y = m_Y;
    event.pressed = down;
    Emit(event);
}

void UsbKeyboardMouse::TurnWheel()
{
    // Turned over something: that waits for a pointer.
    if (m_Wheel == 0 || !m_Placed)
    {
        return;
    }
    InputEvent event{};
    event.type = InputEventType::MouseWheel;
    event.x = m_X;
    event.y = m_Y;
    event.wheel = static_cast<float>(m_Wheel);
    m_Wheel = 0;
    Emit(event);
}

bool UsbKeyboardMouse::PressKey(uint8_t usage, uint8_t modifiers)
{
    const uint32_t key = KeyboardLayouts::KeyFor(m_Layout, usage);
    // AltGr types; any other Alt, Ctrl or Windows key makes a shortcut, and
    // Ctrl+C is not a typed c.
    const uint8_t altGr = KeyboardLayouts::HasAltGr(m_Layout) ? modifiers & kRightAlt : 0;
    TypedKey typed;
    if ((modifiers & kShortcut & ~altGr) == 0)
    {
        typed = KeyboardLayouts::Type(m_Layout, usage, (modifiers & kShift) != 0, altGr != 0, m_CapsLock);
    }

    const TypedKey accent = std::exchange(m_Accent, {});
    if (typed.accent != 0 && accent.accent == 0)
    {
        m_Accent = typed;
        EmitKeyDown(key, 0);
        return false;
    }
    if (accent.accent != 0 && typed.character == ' ')
    {
        typed.character = accent.character;
    }
    else if (accent.accent != 0 && typed.character != 0)
    {
        const uint32_t letter = typed.accent == 0 ? KeyboardLayouts::AccentedLetter(accent.accent, typed.character) : 0;
        if (letter != 0)
        {
            typed.character = letter;
        }
        else
        {
            // Not a letter it goes on: both, one after the other.
            EmitKeyDown(0, accent.character);
        }
    }
    EmitKeyDown(key, typed.character);
    return typed.accent == 0;
}

void UsbKeyboardMouse::EmitKeyDown(uint32_t key, uint32_t character)
{
    if (key == 0 && character == 0)
    {
        return;
    }
    InputEvent event{};
    event.type = InputEventType::KeyDown;
    event.key = key;
    event.pressed = true;
    event.character = character;
    Emit(event);
}

void UsbKeyboardMouse::EmitKeyUp(uint32_t key)
{
    InputEvent event{};
    event.type = InputEventType::KeyUp;
    event.key = key;
    Emit(event);
}

void UsbKeyboardMouse::Emit(InputEvent& event)
{
    event.timestamp = m_Clock();
    for (const auto& callback : m_Callbacks)
    {
        callback(event);
    }
}

}  // namespace DekiInput
