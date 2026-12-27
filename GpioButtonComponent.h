#pragma once

#include <cstdint>
#include <deki/SetupComponent.h>
#include <deki/reflection/Property.h>
#include "InputApi.h"

namespace DekiInput
{

/// The key a GPIO button presses: the ones a game or Deki's UI reads.
/// Tab moves the focus to the next control and Enter presses it, so two
/// buttons are enough for a whole menu.
enum class ButtonKey : uint8_t
{
    Enter = 0,
    Space = 1,
    Tab = 2,
    Esc = 3,
    Backspace = 4,
    Up = 5,
    Down = 6,
    Left = 7,
    Right = 8,
    A = 9,
    B = 10,
    X = 11,
    Y = 12
};

/// Boot-scene component for one push button on a GPIO pin, as a key.
///
/// One per button: a board's BOOT and USER buttons are two. The button is
/// read every frame, debounced, and is down for as long as it is held.
/// Steps of this kind share one input source (GpioButtons).
///
/// A platform with no GPIO backend (the desktop) logs and boots on.
DEKI_CATEGORY("Input")
DEKI_DISPLAY_NAME("GPIO Button")
DEKI_DESCRIPTION("A push button on a GPIO pin, as a key.")
class DEKI_INPUT_API GpioButtonComponent : public Deki::SetupComponent
{
public:
    DEKI_EXPORT
    DEKI_TOOLTIP("The GPIO the button is on")
    DEKI_RANGE(0, 48)
    int32_t pin = 0;

    DEKI_EXPORT
    DEKI_TOOLTIP("The key the button presses. Tab moves Deki's UI to the next control and Enter presses it")
    ButtonKey key = ButtonKey::Enter;

    DEKI_EXPORT
    DEKI_TOOLTIP("The button pulls its pin low when pressed (on), as most boards wire it, or high (off)")
    bool activeLow = true;

    DEKI_EXPORT
    DEKI_TOOLTIP("Turn on the chip's own pull resistor, up for a button that pulls low. Off when the board has its "
                 "own")
    bool internalPull = true;

    DEKI_EXPORT
    DEKI_TOOLTIP("How long the pin must hold a new level before it counts, in milliseconds. Every GPIO button "
                 "uses the last one set")
    DEKI_RANGE(0, 200)
    int32_t debounceMs = 20;

    void Setup(SetupCallback onComplete) override;
    const char* GetSetupName() const override { return "GPIO Button"; }

    /// The key code (Keys.h) for `key`.
    static uint32_t KeyCode(ButtonKey key);
};

}  // namespace DekiInput
