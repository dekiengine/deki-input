#include "UsbKeyboardMouse.h"
#include "Keys.h"

#include <deki/Time.h>

#include <algorithm>
#include <utility>

namespace DekiInput
{

namespace
{

constexpr uint32_t kRepeatDelayMs = 500;
constexpr uint32_t kRepeatEveryMs = 33;

// USB key usages (HID Usage Tables, page 7).
constexpr uint8_t kUsageTooManyKeys = 0x01;
constexpr uint8_t kUsageA = 0x04;
constexpr uint8_t kUsageZ = 0x1D;
constexpr uint8_t kUsage1 = 0x1E;
constexpr uint8_t kUsage0 = 0x27;
constexpr uint8_t kUsageMinus = 0x2D;
constexpr uint8_t kUsageSlash = 0x38;
constexpr uint8_t kUsageCapsLock = 0x39;
constexpr uint8_t kUsagePadDivide = 0x54;
constexpr uint8_t kUsagePadEnter = 0x58;
constexpr uint8_t kUsagePadDot = 0x63;
constexpr uint8_t kUsageExtraBackslash = 0x64;

// Left and right of each: Ctrl, Shift, Alt and the Windows key.
constexpr uint8_t kShift = 0x22;
constexpr uint8_t kShortcut = 0x11 | 0x44 | 0x88;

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

uint32_t UsbKeyboardMouse::CharacterFor(uint8_t usage, bool shift, bool capsLock)
{
    if (usage >= kUsageA && usage <= kUsageZ)
    {
        return static_cast<uint32_t>((shift != capsLock ? 'A' : 'a') + (usage - kUsageA));
    }
    if (usage >= kUsage1 && usage <= kUsage0)
    {
        return static_cast<uint8_t>((shift ? "!@#$%^&*()" : "1234567890")[usage - kUsage1]);
    }
    if (usage >= kUsageMinus && usage <= kUsageSlash)
    {
        // The backslash twice: a US keyboard's and an ISO one's share a place.
        return static_cast<uint8_t>((shift ? "_+{}||:\"~<>?" : "-=[]\\\\;'`,./")[usage - kUsageMinus]);
    }
    // The number pad, as with Num Lock on.
    if (usage >= kUsagePadDivide && usage <= kUsagePadDot && usage != kUsagePadEnter)
    {
        return static_cast<uint8_t>("/*-+ 1234567890."[usage - kUsagePadDivide]);
    }
    switch (usage)
    {
        case 0x2C: return ' ';
        case kUsageExtraBackslash: return shift ? '|' : '\\';
        default: return 0;
    }
}

uint32_t UsbKeyboardMouse::KeyFor(uint8_t usage)
{
    switch (usage)
    {
        case 0x28:
        case kUsagePadEnter: return Keys::Enter;
        case 0x29: return Keys::Esc;
        case 0x2A: return Keys::Backspace;
        case 0x2B: return Keys::Tab;
        case 0x4C: return Keys::Delete;
        case 0x4F: return Keys::Right;
        case 0x50: return Keys::Left;
        case 0x51: return Keys::Down;
        case 0x52: return Keys::Up;
        // A key that types is what it types without Shift.
        default: return CharacterFor(usage, false, false);
    }
}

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
    m_ButtonDown = false;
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
            if (usage != 0 && KeyFor(usage) == key)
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
            report.length = sizeof(report.bytes);
            std::fill(std::begin(report.bytes), std::end(report.bytes), static_cast<uint8_t>(0));
            if (gone->second.isMouse)
            {
                TakeMouse(gone->second, report);
            }
            else
            {
                TakeKeyboard(gone->second, report);
            }
            m_Devices.erase(report.device);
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
        if (!IsKeyPressed(KeyFor(usage)))
        {
            EmitKey(usage, device.modifiers, false);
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
        if (KeyFor(usage) == 0)
        {
            continue;
        }
        EmitKey(usage, device.modifiers, true);
        m_RepeatUsage = usage;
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
    EmitKey(m_RepeatUsage, m_Devices[m_RepeatDevice].modifiers, true);
}

void UsbKeyboardMouse::TakeMouse(Device& device, const UsbHidReport& report)
{
    if (report.length < 3)
    {
        return;
    }
    m_MovedX += static_cast<float>(static_cast<int8_t>(report.bytes[1])) * m_MouseSpeed;
    m_MovedY += static_cast<float>(static_cast<int8_t>(report.bytes[2])) * m_MouseSpeed;
    device.buttons = report.bytes[0];
    const bool down = std::any_of(m_Devices.begin(), m_Devices.end(),
                                  [](const auto& d) { return d.second.isMouse && (d.second.buttons & 1) != 0; });
    if (down != m_ButtonDown)
    {
        // Pressed where the pointer had got to.
        MovePointer();
        SetButton(down);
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
    event.pressed = m_ButtonDown;
    Emit(event);
}

void UsbKeyboardMouse::SetButton(bool down)
{
    m_ButtonDown = down;
    InputEvent event{};
    event.type = down ? InputEventType::MouseButtonDown : InputEventType::MouseButtonUp;
    event.x = m_X;
    event.y = m_Y;
    event.pressed = down;
    Emit(event);
}

void UsbKeyboardMouse::EmitKey(uint8_t usage, uint8_t modifiers, bool down)
{
    InputEvent event{};
    event.type = down ? InputEventType::KeyDown : InputEventType::KeyUp;
    event.key = KeyFor(usage);
    event.pressed = down;
    if (event.key == 0)
    {
        return;
    }
    // Ctrl+C is a shortcut, not a typed c.
    if (down && (modifiers & kShortcut) == 0)
    {
        event.character = CharacterFor(usage, (modifiers & kShift) != 0, m_CapsLock);
    }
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
