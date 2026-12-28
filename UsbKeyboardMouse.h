#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <vector>

#include "IDekiInput.h"
#include "InputApi.h"
#include "UsbHidHost.h"

namespace DekiInput
{

/// USB keyboards and mice plugged into a board, as one input source.
///
/// A key is down for as long as it is held, and the one pressed last repeats
/// while it is, as on a desktop. InputEvent::character is what it types on a
/// US keyboard, with Shift and Caps Lock. A mouse moves a pointer, held to
/// the screen, and its left button is the pointer's; the other buttons and
/// the wheel are not reported.
///
/// Several keyboards and mice work together: a key is down while any keyboard
/// holds it, and every mouse moves the one pointer.
///
/// Taking a report is passed in, so the behaviour is testable without USB.
/// UsbKeyboardMouseComponent supplies the platform's (IUsbHidHost).
class DEKI_INPUT_API UsbKeyboardMouse : public IDekiInput
{
public:
    using TakeReport = std::function<bool(UsbHidReport& out)>;
    /// The size of the screen the pointer moves on, in pixels; 0 when there
    /// is none yet.
    using ScreenSize = std::function<void(int32_t& width, int32_t& height)>;
    /// Milliseconds, monotonic.
    using Clock = std::function<uint32_t()>;

    /// `clock` defaults to the engine's.
    UsbKeyboardMouse(TakeReport take, ScreenSize screen, Clock clock = nullptr);

    /// The name UsbKeyboardMouseComponent registers it under.
    static constexpr const char* kSourceName = "UsbKeyboardMouse";

    /// How many pixels the pointer moves for one step of the mouse.
    void SetMouseSpeed(float pixelsPerStep) { m_MouseSpeed = pixelsPerStep; }

    /// Whether a mouse is plugged in, for a game that draws a pointer only
    /// then.
    bool HasMouse() const;

    bool Initialize() override;
    void Shutdown() override;
    void Update() override;
    void RegisterEventCallback(const InputEventCallback& callback) override;
    bool IsInitialized() const override { return m_Initialized; }
    /// False until a mouse is plugged in.
    bool GetPointerPosition(int32_t* x, int32_t* y) const override;
    bool IsKeyPressed(uint32_t key) const override;

    /// The key (Keys.h) a USB key usage is, 0 for one Deki has no name for
    /// (F1, Shift).
    static uint32_t KeyFor(uint8_t usage);
    /// What a USB key usage types on a US keyboard, 0 for nothing.
    static uint32_t CharacterFor(uint8_t usage, bool shift, bool capsLock);

private:
    static constexpr int kHeldKeys = 6;

    struct Device
    {
        bool isMouse = false;
        uint8_t modifiers = 0;
        uint8_t held[kHeldKeys] = {};
        uint8_t buttons = 0;
    };

    void TakeKeyboard(Device& device, const UsbHidReport& report);
    void TakeMouse(Device& device, const UsbHidReport& report);
    void MovePointer();
    void SetButton(bool down);
    void EmitKey(uint8_t usage, uint8_t modifiers, bool down);
    void Emit(InputEvent& event);
    void Repeat();

    TakeReport m_Take;
    ScreenSize m_Screen;
    Clock m_Clock;
    std::vector<InputEventCallback> m_Callbacks;
    std::map<uint16_t, Device> m_Devices;
    bool m_CapsLock = false;

    // The key that repeats, and when it next does.
    uint8_t m_RepeatUsage = 0;
    uint16_t m_RepeatDevice = 0;
    uint32_t m_RepeatAtMs = 0;

    // The pointer; its place is known once there is a screen. Movement not
    // sent yet collects in m_Moved, so a frame has one move, not one for
    // each of a fast mouse's reports.
    int32_t m_X = 0;
    int32_t m_Y = 0;
    bool m_Placed = false;
    float m_MovedX = 0.0f;
    float m_MovedY = 0.0f;
    float m_MouseSpeed = 1.0f;
    bool m_ButtonDown = false;
    bool m_Initialized = false;
};

}  // namespace DekiInput
