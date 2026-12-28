#pragma once

#include <cstdint>

#include "InputApi.h"

// What the chip's USB host has to give for USB keyboards and mice to work:
// their reports. A keyboard's are in the "boot" format every keyboard can send;
// a mouse's are taken apart by the driver, with UsbMouseFormat. The driver
// lives in the chip's integration package (deki-esp32-integration);
// UsbKeyboardMouse turns the reports into events.

namespace DekiInput
{

struct UsbHidReport
{
    enum class Kind : uint8_t
    {
        Keyboard,
        Mouse,
        // Unplugged: whatever it held is let go.
        Gone
    };

    // The same number for every report of one device.
    uint16_t device = 0;
    Kind kind = Kind::Gone;

    // A keyboard's: modifiers, 0, then up to six keys held (USB key usages).
    uint8_t length = 0;
    uint8_t bytes[8] = {};

    // A mouse's: bit 0 the left button, 1 the right, 2 the wheel's; then its
    // steps right and down, and the wheel's steps, up positive.
    uint8_t buttons = 0;
    int16_t moveX = 0;
    int16_t moveY = 0;
    int16_t wheel = 0;
};

struct UsbHostSettings
{
    // The pin that resets a hub on the board, which is held low to reset and
    // is then left high. -1 when there is none.
    int hubResetPin = -1;
};

/// The chip's USB host, for keyboards and mice.
class DEKI_INPUT_API IUsbHidHost
{
public:
    virtual ~IUsbHidHost() = default;

    /// Starts the host. Devices can be plugged in before or after. False when
    /// it cannot; true when it already runs.
    virtual bool Start(const UsbHostSettings& settings) = 0;

    /// Takes the oldest report not taken yet. False when there is none.
    virtual bool TakeReport(UsbHidReport& out) = 0;
};

namespace UsbHidHost
{
/// The platform's driver, or nullptr when it has no USB host.
DEKI_INPUT_API IUsbHidHost* GetCurrent();
/// Set by a platform package as it starts. Not owned.
DEKI_INPUT_API void SetCurrent(IUsbHidHost* host);
}  // namespace UsbHidHost

}  // namespace DekiInput
