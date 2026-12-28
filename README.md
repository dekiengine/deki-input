# Deki Input

Docs: https://dekiengine.github.io/deki-input/ (components and properties, generated from the code)

Input dispatch and collision detection system for the Deki Engine.

Part of [Deki Engine](https://github.com/dekiengine/deki-engine).

## Namespace

Types live in `DekiInput`. Scene files store the qualified name, and so does code:

```cpp
using namespace DekiInput;
obj->AddComponent<SomeComponent>();
```

## Keys

`Keys.h` names the keys every driver reports:

```cpp
#include "Keys.h"

if (DekiInput::DekiInput::IsKeyPressed(DekiInput::Keys::Space)) Jump();
```

A key event carries the key and, separately, what it typed: shift and the A key
is `key == Keys::A` with `character == 'A'`. Use `key` for controls and
`character` for text.

Drivers report through this package: `deki-sdl3-integration` for a desktop
keyboard and mouse, `deki-display` for a touch panel, and this
package's own for a keyboard or trackball wired to a board, or a USB keyboard
and mouse plugged into one (below).

## Sticks

`DekiInput::GetStick(stick, &x, &y)` says where an analog stick points: stick 0
is the left one, 1 the right, and x and y go from -1 to 1 with right and up
positive. It takes the source that has the stick pushed furthest, and returns
false when no source has that stick. A handheld's sticks
(`deki-anbernic-boards`) and a desktop gamepad (`deki-sdl3-integration`) report
them; they also send the arrow keys, for a game that reads only keys.

```cpp
float x = 0.0f, y = 0.0f;
if (DekiInput::DekiInput::GetStick(0, &x, &y)) Walk(x, y);
```

## Features

| Feature | Components | Needs |
| --- | --- | --- |
| Colliders | `InputCollider` | `deki-rendering`, for the camera that turns a screen position into a world one |
| I2C Keyboard | `I2CKeyboardComponent` | `deki-i2c` |
| Trackball | `TrackballComponent` | `deki-gpio` |
| GPIO Buttons | `GpioButtonComponent` | `deki-gpio` |
| USB Keyboard and Mouse | `UsbKeyboardMouseComponent` | a platform with a USB host driver: the ESP32-P4 (`deki-esp32-integration`) |

Installing this package installs none of the packages in the last column. A
feature whose package is missing builds as a step that logs what to install,
and the build says so. The board or project that uses the feature brings its
package: `deki-lilygo-boards` brings `deki-i2c` and `deki-gpio`. A desktop
project installs this package alone.

Each target's build contains only the features its scenes use.

### I2C Keyboard

For a keyboard that hands over one typed character per I2C read: the LilyGO
T-Deck's (address 0x55), the M5Stack CardKB (0x5F). Put it in the platform's
boot scene after the I2C Bus step. Such a keyboard reports presses and never
releases, so each character is a press and, on the next update, a release. Its
controller may still be starting at boot; it is looked for over the first five
seconds, and a board without one still boots.

### Trackball

Four lines that pulse once per step and a click switch, such as the T-Deck's
ball. `Keys` mode makes it the arrow keys and Enter: a frame with steps is one
press, released the next frame, so rolling repeats. `Pointer` mode makes it a
mouse, `pixelsPerStep` per step with the click as the button, so a scene built
for touch works unchanged. Steps are counted by interrupt, so a fast roll
loses none.

### GPIO Buttons

A board's own push buttons, such as the BOOT and USER buttons on most ESP32
boards: one `GpioButtonComponent` per button, each with its pin and the key it
presses. A button is read every frame, debounced (20 ms), and its key is down
for as long as it is held. A button held through boot counts only once it is
let go. Two buttons run a whole menu built with deki-2d: Tab moves the focus to
the next control and Enter presses it.

### USB Keyboard and Mouse

Keyboards and mice plugged into a board: one `UsbKeyboardMouseComponent` in the
boot scene, with the pin that resets the board's USB hub if it has one. They can
be plugged in at any time, several together, and wireless ones work through
their receiver.

- Keys are down for as long as they are held, and the last one pressed repeats.
- A USB keyboard does not say which country's it is, so choose its layout in
  **Keyboard Layout**: United States, United States International, United
  Kingdom, Spanish, Latin American, Portuguese, Brazilian, French, Belgian,
  Swiss French, Canadian French, German, Swiss German, Italian, Danish,
  Norwegian, Swedish, Finnish, Icelandic, Polish, Czech, Hungarian or Turkish.
  `character` is what the key types there, AltGr and accents (´ then a is á)
  included. The text's font needs those characters too: a **Last Character** of
  255 has the western European ones. The euro sign and the Polish, Czech,
  Hungarian and Turkish letters are past what a `.ttf` font takes, and need a
  `.bdf` one.
  A game with a setting for it calls `UsbKeyboardMouse::SetLayout`.
- The mouse moves a pointer, held to the screen, and its left button is the
  pointer's. The right and middle buttons and the wheel send events of their
  own (`MouseRightButtonDown`, `MouseMiddleButtonDown`, `MouseWheel`).
- Deki draws no pointer. Draw your own at `DekiInput::GetPointerPosition`, which
  returns false until a mouse is plugged in.
- Gamepads are not read.

A driver for another chip implements `IUsbHidHost` (`UsbHidHost.h`), and finds a
mouse's wheel with `UsbMouseFormat`.

## Install

Package Manager in the Deki Editor, or `DekiEditor --packages-add deki-input <project>`.

## Dependencies

| Dependency | Type |
|---|---|
| `deki-rendering` | Deki package |

## Community

Questions, ideas and what you made with Deki: [the Deki Discord](https://dekiengine.com/discord/).

## License

Apache 2.0. See [LICENSE](LICENSE).
