#pragma once

#include <cstdint>

#include "InputApi.h"

// What the chip's USB host has to give for USB keyboards and mice to work:
// their reports, in the "boot" format every keyboard and mouse can send. The
// driver lives in the chip's integration package (deki-esp32-integration);
// UsbKeyboardMouse turns the reports into events.

namespace DekiInput
{

struct UsbHidReport
{
    enum class Kind : uint8_t
    {
        Keyboard,  // modifiers, 0, then up to six keys held (USB key usages)
        Mouse,     // buttons (bit 0 the left), movement right, movement down
        Gone       // unplugged: whatever it held is let go
    };

    uint16_t device = 0;  // the same number for every report of one device
    Kind kind = Kind::Gone;
    uint8_t length = 0;
    uint8_t bytes[8] = {};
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
