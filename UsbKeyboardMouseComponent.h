#pragma once

#include <cstdint>
#include <deki/SetupComponent.h>
#include <deki/reflection/Property.h>
#include "InputApi.h"
#include "KeyboardLayout.h"

namespace DekiInput
{

/// Boot-scene component for USB keyboards and mice plugged into a board.
///
/// Starts the chip's USB host. Keyboards and mice can be plugged in before or
/// while the game runs, also through a hub, and arrive as KeyDown / KeyUp and
/// Mouse events like a desktop's. Deki draws no pointer: a game that wants
/// one draws it at DekiInput::GetPointerPosition.
///
/// The ESP32-P4 has the driver (deki-esp32-integration). A platform without
/// one, the desktop included, logs and boots on.
DEKI_CATEGORY("Input")
DEKI_DISPLAY_NAME("USB Keyboard and Mouse")
DEKI_DESCRIPTION("Keyboards and mice plugged into a board's USB ports.")
class DEKI_INPUT_API UsbKeyboardMouseComponent : public Deki::SetupComponent
{
public:
    DEKI_EXPORT
    DEKI_TOOLTIP("The GPIO that resets the USB hub on the board, low to reset. -1 when the board has no hub, or none "
                 "with a reset pin")
    DEKI_RANGE(-1, 54)
    int32_t hubResetPin = -1;

    DEKI_EXPORT
    DEKI_TOOLTIP("The layout printed on the keyboard. A USB keyboard does not say which one it has")
    KeyboardLayout keyboardLayout = KeyboardLayout::UnitedStates;

    DEKI_EXPORT
    DEKI_TOOLTIP("How many pixels the pointer moves for one step of the mouse")
    DEKI_RANGE(0.1, 10)
    float mouseSpeed = 1.0f;

    void Setup(SetupCallback onComplete) override;
    const char* GetSetupName() const override { return "USB Keyboard and Mouse"; }
};

}  // namespace DekiInput
