# Changelog

Notable changes to `deki-input`. Engine and editor changes are in the
[engine changelog](https://github.com/dekiengine/deki-engine/blob/master/CHANGELOG.md).

A package's `minEngine` names the engine version it needs. Before 1.0 a
breaking change bumps the minor across the editor, the engine and every
package together, so a package with no changes of its own is still released
alongside one that has them.

## Unreleased

### Added
- **USB keyboards and mice** (`UsbKeyboardMouseComponent`, the
  `usb_keyboard_mouse` feature) on a board whose platform has a USB host
  driver, the ESP32-P4 first. Keys are held, repeat and type in the layout
  chosen, one of 23, with AltGr and accents; a mouse is a pointer. A driver
  implements `IUsbHidHost`.
- **Right click, middle click and the mouse wheel** as events:
  `MouseRightButtonDown` / `Up`, `MouseMiddleButtonDown` / `Up` and
  `MouseWheel`, with the steps turned in `InputEvent::wheel`, up positive.
  `MouseButtonDown` and `MouseButtonUp` stay the left button's, so buttons and
  colliders do not take a right click for a click.
- **An Input Collider hears the wheel** (`onWheel`, `ProcessWheel`): the
  innermost one under the pointer first, then what is around it until one uses
  the turn. Lists scroll with it.
- **The editor's Play view sends right click, middle click and the wheel**,
  with an engine that has `deki/HostMouse.h`.
- **GPIO buttons** (`GpioButtonComponent`, the `gpio_buttons` feature, needs
  deki-gpio): a push button on a GPIO pin as a key, one component per button
  in a board's boot scene. Debounced, held for as long as the button is, and a
  button held through boot counts only once it is let go. Tab and Enter run a
  deki-2d menu with two buttons. The Heltec Vision Master T190 uses it.

## 0.71.1

### Added
- **GPIO buttons** (`GpioButtonComponent`, the `gpio_buttons` feature, needs
  deki-gpio): a push button on a GPIO pin as a key, one component per button
  in a board's boot scene. Debounced, held for as long as the button is, and a
  button held through boot counts only once it is let go. Tab and Enter run a
  deki-2d menu with two buttons. The Heltec Vision Master T190 uses it.

## 0.70.0

### Added
- **Text from a desktop's clipboard** (`TypedText.h`): an input source sends
  pasted text as a KeyDown per character, with no key, so a pasted space or
  line end never acts as Space or Enter.

## 0.60.1

### Added
- **A text box can ask for typed text** (`DekiInput::WantTextInput`,
  `WantsTextInput`). While anything asks, a desktop input source turns the
  system's typing on, so KeyDown events carry the typed character. Asks are
  counted, and a game that stops in the editor stops asking.

## 0.60.0

### Changed
- Code moved off C idioms, with no change in behaviour: `[[maybe_unused]]` in
  place of `(void)x`, `()` in place of `(void)` in parameter lists.

## 0.40.0

### Changed
- `minEngine` 0.40.0: built against engine 0.40.0. A build of this package
  from before does not load and is rebuilt.

### Added
- **Sticks.** `DekiInput::GetStick(stick, &x, &y)` says where an analog
  stick points (0 the left, 1 the right): x and y from -1 to 1, right and
  up positive, from the input source that has it pushed furthest. A driver
  reports its sticks with `IDekiInput::GetStick`, which reports none by
  default, so drivers without sticks need no change; a host feeds one
  through `IInputSystem::DispatchStick`. Sticks still send the arrow keys
  too, for games that only read keys.
- `DekiInput::RemoveInput(name)`, which shuts down and removes one input source.
- `DekiInput::BeginSession` and `EndSession`. Everything registered after a
  session begins, sources and event callbacks, is removed when it ends. The
  editor brackets Play mode with them, so what a game adds goes when it stops.
- `Trackball::TakeRoll`: how far the ball rolled since the last call, in
  either mode, so a game can steer with it while it moves the pointer.
  `Trackball::Find()` gets the one a TrackballComponent set up.
- **Report Held Keys** on the I2C Keyboard: the LilyGO T-Deck's keyboard
  hands over its key matrix, so a key is down for as long as it is held and
  comes up when it is let go, as a desktop keyboard's does. Off by default:
  it needs keyboard firmware with the matrix mode (register 0x03).
- `DispatchPointer` (`Deki::IInputSystem`): a host's pointer, in the game
  screen's pixels, sent as an input event from a source named
  "Injected pointer".

### Fixed
- **A component that never started no longer silences every collider.** Callback ids from
  `RegisterEventCallback` are counted from 1, and `UnregisterEventCallback(0)` removes nothing. Ids were
  positions from 0, and 0 was the input system's own callback, the one that sends pointer events to Input
  Colliders: a component keeping its id in a member that starts at 0, destroyed before `Start` (the editor
  does that each time it loads a scene to edit), removed it, and no collider got a tap until the editor
  was restarted.
- Stopping the game and rebuilding no longer crashes the next run in
  `IsKeyPressed`. An input source the game added stayed registered after Play,
  and the rebuild unloaded its code.
- In the editor, pointer events from an input source reach colliders. They
  were dropped because the editor runs games without `Engine::Initialize`.
- A click in the editor's Play view is an input event, as a touch is on a
  device: `RegisterEventCallback` listeners hear `MouseButtonDown`. It used to
  go to the colliders only.
- A `TouchDown`, `TouchMove` or `TouchUp` event reaches colliders as the
  matching Mouse event. No driver in the engine sends them (touch panels send
  Mouse events, as `IDekiInput.h` now says), but one of your own may.
- `UnregisterEventCallback`'s comment named an `OnDestroy` that components do
  not have; a listener stops in its destructor.

## 0.22.0

### Changed
- Translations are keyed by the editor's names with their acronyms ("I2C Port",
  "SPI Host" rather than "I 2c Port", "Spi Host"), which the 0.22 editor shows.
- `minEngine` 0.22.0: built against engine 0.22.0. A build of this package
  from before does not load and is rebuilt.

## 0.21.0

### Changed
- `minEngine` 0.21.0: built against engine 0.21.0. A build of this package
  from before does not load and is rebuilt.

### Fixed
- A touch or click after a scene switch no longer crashes. The camera used to
  turn screen positions into world positions was kept per scene by the
  scene's address, and a new scene can now be allocated at the old one's
  address: the next press used the freed camera. It is kept by the engine's
  root scene serial instead (`SceneSystem::GetRootSceneSerial`). Needs the
  engine with that serial.

## 0.20.0

### Fixed
- The component display names the translation check had missed are translated into Japanese, Simplified Chinese and Korean.

## 0.19.0

### Changed
- `minEngine` 0.19.0: built against engine 0.19.0, whose component metadata records the package each class is in. A build of this package from before does not load and is rebuilt.

### Added
- Japanese, Simplified Chinese and Korean: `editor/lang/ja.json`, `zh.json`
  and `ko.json` translate the names, tooltips and enum values this
  package's components show in the Inspector.

## 0.18.2

### Added
- **The keyboard's backlight**: `I2CKeyboard::SetBacklight(0-255)`, for a
  keyboard that sets it itself over the bus (`hasBacklight` on
  I2CKeyboardComponent; the LilyGO T-Deck's takes it in register 0x01).
- **The trackball can move like a ThinkPad TrackPoint** (pointer mode,
  `glideMs` and `acceleration` on TrackballComponent): rolling sets the
  pointer going and it glides on briefly after the ball stops, and spinning
  the ball fast carries it further per step. `glideMs` 0, the default, moves
  it exactly by the steps rolled, as before.
- `InputEvent::source`: the name the source that sent an event was
  registered under ("I2CKeyboard", "Trackball", "SDL3", ...), so a listener
  can tell a trackball's arrows from a keyboard's.
- `RegisterEventCallback` returns an id, and `UnregisterEventCallback(id)`
  removes the callback. A component that listens must stop before it is
  destroyed; there was no way to.

## 0.18.0

### Changed
- `minEngine` 0.18.0. Reflection ABI 21: the package must be rebuilt.
- **Names follow the code style** (deki-engine/docs/codestyle): types, functions and enum values are PascalCase, constants kPascalCase, members m_PascalCase, locals and parameters camelCase. The code is formatted with clang-format 22.
- The functions the editor finds by name are PascalCase: DekiInputRegisterComponents, DekiInputGetAutoComponentCount, DekiInputEnsureRegistered and the rest. Built against engine ABI 21; a build of this package from before does not load and is rebuilt.
- Renamed: `InputEventType` values are PascalCase (`KeyDown`, `MouseButtonDown`, `TouchMove`, `AppQuit`, ...).

### Removed
- The former names from before 0.16.0 (bare class names, and deki-gpio's
  `DekiEsp32::ESP32PinSetup`). A scene that old is upgraded with 0.17 first.

## 0.17.0

### Added
- **`Keys.h`: the key ids, in public.** `DekiInput::Keys::Space`, `Enter`,
  `Up`, `A`..`Z`, `Num0`..`Num9`. They are the values drivers have always
  reported; the list was private to the engine, so every driver restated it
  and games wrote bare numbers. `Keys::ForCharacter` gives the key a typed
  character sits on.
- **`InputEvent::character`**: what a `KEY_DOWN` types, where `key` is the key.
  Shift and the A key is `Keys::A` typing `'A'`. 0 when the key types nothing
  or the driver only knows keys. It is the struct's last field and defaults to
  0, so existing drivers need no change.
- **`I2CKeyboardComponent`**: a boot-scene step for a keyboard that hands over
  one typed character per I2C read - the LilyGO T-Deck's (0x55), the M5Stack
  CardKB (0x5F). Each character is a `KEY_DOWN` and, on the next update, its
  `KEY_UP`. The keyboard's controller may still be starting at boot: it is
  looked for over the first five seconds, then left alone. A missing keyboard
  never stops the boot. Needs `deki-i2c`.
- **`TrackballComponent`**: a trackball on four pulse lines and a click, as the
  arrow keys and Enter (`Keys`) or as a pointer whose click is a mouse button
  (`Pointer`). Steps are counted by interrupt, so none are lost between
  frames. Needs `deki-gpio`.

Both are tested against fake devices; neither has run on hardware yet.

### Changed
- `minEngine` 0.17.0. Reflection ABI 20: the package must be rebuilt.
- **Features name what they need, and nothing is required of every project.**
  `requires` is empty. Colliders need `deki-rendering` (the camera, for screen
  to world), the keyboard `deki-i2c`, the trackball `deki-gpio`, each declared
  on its feature. Installing this package installs none of them; a feature
  whose package is missing builds as a step that logs what to install. A
  desktop project gets this package alone.
- `InputCollider::GetBounds()` is gone. It returned a `deki-2d` type, which
  made this package include `deki-2d` without depending on it. Read the
  collider's size and padding fields instead.

### Fixed
- The trackball pointer reads the screen size while it runs. It used to take it
  at setup, before a display existed.

## 0.16.0

### Fixed
- `DekiInput_InitSystem` and `DekiInput_ShutdownSystem` stay at global scope.
  The namespace move swept up these two, but they are link-time glue: the
  editor generates a translation unit declaring them as plain externs to bring
  a static simulator or firmware build up, and that generated file cannot know
  a package's namespace. Which is why the symbol carries the package prefix
  itself, as `DekiInput_RegisterComponents` from the reflection codegen always
  has. Namespaced, they broke every simulator and firmware link.

### Changed
- **Moved into the `DekiInput` namespace.** Every component was declared at global
  scope, which made its identity a bare class name — the name a scene file
  stores and the name the registry keys on — so two packages defining one name
  collided there with nothing to tell them apart. Each component carries
  `DEKI_FORMER_NAME` with the name it was saved under before, so existing
  scenes load unchanged and are written back qualified on the next save.
  Code naming these types needs the namespace: `using namespace DekiInput;` or a
  qualified name.
- Enum properties are stored by name rather than by number, so appending to an
  enum or reordering one no longer changes what a saved scene means. Files
  written before this still read.
- `minEngine` 0.16.0. Reflection ABI 17: the package must be rebuilt.

## 0.15.0

### Added
- Unit tests for the gesture claim protocol and the hit test's world-to-bounds
  coordinate flip, with each padding edge checked separately.

### Fixed
- `DEKI_INPUT_API` has one definition. `InputDispatch.h` and
  `DekiInputPackage.h` each spelled it out and the two disagreed about
  `DEKI_ENGINE_EXPORTS`, so the linkage a symbol got depended on which header
  was included first. It now lives in `InputApi.h`, which both include.
