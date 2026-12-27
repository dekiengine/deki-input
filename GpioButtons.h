#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "IDekiInput.h"
#include "InputApi.h"

namespace DekiInput
{

/// Push buttons on GPIO pins, each one a key.
///
/// A board's own buttons, such as the BOOT and USER buttons most ESP32
/// boards have. Each button is read every update and, once its pin has held
/// a new level for the debounce time, sends a KeyDown or KeyUp for its key.
/// A key is down for as long as the button is held, like a desktop key.
///
/// Every GpioButtonComponent in a boot scene adds its button to the one
/// GpioButtons source, registered under kSourceName.
///
/// Reading a pin is passed in, so the behaviour is testable without pins.
/// GpioButtonComponent supplies the GPIO one.
class DEKI_INPUT_API GpioButtons : public IDekiInput
{
public:
    /// The level of `pin` right now: true for high.
    using ReadLevel = std::function<bool(int pin)>;
    /// Milliseconds, monotonic.
    using Clock = std::function<uint32_t()>;

    /// `clock` defaults to the engine's.
    explicit GpioButtons(ReadLevel read, Clock clock = nullptr);

    /// The name GpioButtonComponent registers it under.
    static constexpr const char* kSourceName = "GpioButtons";

    /// The source GpioButtonComponents added their buttons to, or nullptr
    /// when there is none.
    static GpioButtons* Find();

    /// Adds the button on `pin` as `key` (see Keys.h), pressed when its pin
    /// is low (`activeLow`) or high. A pin already added takes the new key and
    /// level. It starts released, whatever the pin reads, so a button held
    /// through boot counts only once it is let go and pressed again.
    void AddButton(int pin, uint32_t key, bool activeLow = true);
    size_t GetButtonCount() const { return m_Buttons.size(); }

    /// How long a pin must hold a new level before it counts, in milliseconds.
    void SetDebounceMs(uint32_t ms) { m_DebounceMs = ms; }

    bool Initialize() override;
    void Shutdown() override;
    void Update() override;
    void RegisterEventCallback(const InputEventCallback& callback) override;
    bool IsInitialized() const override { return m_Initialized; }
    bool GetPointerPosition(int32_t* x, int32_t* y) const override;
    bool IsKeyPressed(uint32_t key) const override;

private:
    struct Button
    {
        int pin = -1;
        uint32_t key = 0;
        bool activeLow = true;
        // Whether it counts as pressed now, and whether it read pressed last
        // update.
        bool down = false;
        bool raw = false;
        // When the pin last changed level; the start-up level counts as one.
        uint32_t changedMs = 0;
        // Pressed through boot: ignored until it is first let go.
        bool waitForRelease = false;
        bool started = false;
    };

    void Emit(InputEventType type, uint32_t key, bool pressed);

    ReadLevel m_Read;
    Clock m_Clock;
    std::vector<InputEventCallback> m_Callbacks;
    std::vector<Button> m_Buttons;
    uint32_t m_DebounceMs = 20;
    bool m_Initialized = false;
};

}  // namespace DekiInput
