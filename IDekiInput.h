#pragma once

#include <stdint.h>

#include <functional>

namespace DekiInput
{

// A touch panel, a trackball's pointer and the editor's Play view all send the
// Mouse events, so one handler covers a mouse and a finger. The Touch events
// are sent by no driver in the engine; colliders take one like the Mouse event
// it matches, for a driver of your own that sends them.
//
// MouseButtonDown and MouseButtonUp are the left button, or a finger. The other
// buttons have events of their own, so what is pressed with a click is not
// pressed with a right click.
enum class InputEventType
{
    MouseMove,
    MouseButtonDown,
    MouseButtonUp,
    KeyDown,
    KeyUp,
    TouchDown,
    TouchUp,
    TouchMove,
    // Application quit request
    AppQuit,
    MouseRightButtonDown,
    MouseRightButtonUp,
    // The wheel, pressed.
    MouseMiddleButtonDown,
    MouseMiddleButtonUp,
    // The wheel, turned: see InputEvent::wheel.
    MouseWheel,
    // Two fingers on the screen: see InputEvent::pinch. The first of them still
    // sends its Mouse events.
    Pinch
};

struct InputEvent
{
    InputEventType type;
    int32_t x, y;        // Position for mouse/touch events
    uint32_t key;        // Key id for keyboard events: see Keys.h
    bool pressed;        // Button/key state
    uint32_t timestamp;  // Event timestamp

    // What a KeyDown types, as a code point: 'A' for shift and the A key,
    // where `key` is Keys::A. 0 when the key types nothing (an arrow) or the
    // driver only knows keys, not text. Last and defaulted so drivers written
    // before it need no change.
    uint32_t character = 0;

    // The name the source that sent it was registered under (DekiInput::
    // SetInput): "I2CKeyboard", "Trackball", "SDL3", ... Set by DekiInput as
    // it passes the event on; nullptr in a driver's own callbacks.
    const char* source = nullptr;

    // How far a MouseWheel event turned the wheel, in steps: positive up, away
    // from the user. A fine wheel gives parts of a step.
    float wheel = 0.0f;

    // How much farther apart the two fingers of a Pinch event are than at the
    // one before it: 1.1 is a tenth farther. `x` and `y` are the middle between
    // them, which moves with them. `pressed` is true from the second finger's
    // touch, where this is 1, until one is lifted, which is the last event.
    float pinch = 1.0f;

    // A Mouse event that a finger made, where the driver can have both (SDL3).
    // A finger has no place while it is off the screen, so nothing is under it.
    bool touch = false;
};

// Input event callback function type
using InputEventCallback = std::function<void(const InputEvent& event)>;

/// What an input driver implements to work with the Deki engine: start-up,
/// events, and the state of the pointer and keys.
class IDekiInput
{
public:
    virtual ~IDekiInput() = default;

    /// Starts the driver. Returns false when it cannot.
    virtual bool Initialize() = 0;

    /// Stops the driver and frees its resources.
    virtual void Shutdown() = 0;

    /// Reads the device and sends its events; called once a frame.
    virtual void Update() = 0;

    /// Adds a callback that receives this driver's events.
    virtual void RegisterEventCallback(const InputEventCallback& callback) = 0;

    virtual bool IsInitialized() const = 0;

    /// The current mouse or touch position. Returns false when there is none.
    virtual bool GetPointerPosition(int32_t* x, int32_t* y) const = 0;

    /// True when `key` (see Keys.h) is down.
    virtual bool IsKeyPressed(uint32_t key) const = 0;

    /// Where analog stick `stick` points (0 the left, 1 the right): x and y
    /// each from -1 to 1, right and up positive, about 0 at rest. False when
    /// this driver has no such stick, as by default.
    virtual bool GetStick([[maybe_unused]] int stick, [[maybe_unused]] float* x, [[maybe_unused]] float* y) const
    {
        return false;
    }
};

}  // namespace DekiInput