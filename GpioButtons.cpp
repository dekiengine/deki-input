#include "GpioButtons.h"
#include "DekiInput.h"

#include <deki/Time.h>

#include <utility>

namespace DekiInput
{

GpioButtons::GpioButtons(ReadLevel read, Clock clock)
    : m_Read(std::move(read)),
      m_Clock(std::move(clock))
{
    if (!m_Clock)
    {
        m_Clock = []() { return Deki::Time::GetTime(); };
    }
}

GpioButtons* GpioButtons::Find()
{
    // Only a GpioButtonComponent registers under this name, with a GpioButtons.
    return static_cast<GpioButtons*>(DekiInput::GetInput(kSourceName));
}

void GpioButtons::AddButton(int pin, uint32_t key, bool activeLow)
{
    for (Button& b : m_Buttons)
    {
        if (b.pin == pin)
        {
            b.key = key;
            b.activeLow = activeLow;
            return;
        }
    }
    Button b;
    b.pin = pin;
    b.key = key;
    b.activeLow = activeLow;
    m_Buttons.push_back(b);
}

bool GpioButtons::Initialize()
{
    m_Initialized = static_cast<bool>(m_Read);
    for (Button& b : m_Buttons)
    {
        b.down = false;
        b.started = false;
    }
    return m_Initialized;
}

void GpioButtons::Shutdown()
{
    m_Initialized = false;
    m_Callbacks.clear();
}

void GpioButtons::RegisterEventCallback(const InputEventCallback& callback)
{
    m_Callbacks.push_back(callback);
}

bool GpioButtons::GetPointerPosition([[maybe_unused]] int32_t* x, [[maybe_unused]] int32_t* y) const
{
    return false;
}

bool GpioButtons::IsKeyPressed(uint32_t key) const
{
    for (const Button& b : m_Buttons)
    {
        if (b.key == key && b.down)
        {
            return true;
        }
    }
    return false;
}

void GpioButtons::Emit(InputEventType type, uint32_t key, bool pressed)
{
    InputEvent event{};
    event.type = type;
    event.key = key;
    event.pressed = pressed;
    event.timestamp = m_Clock();
    for (const auto& callback : m_Callbacks)
    {
        callback(event);
    }
}

void GpioButtons::Update()
{
    if (!m_Initialized)
    {
        return;
    }
    const uint32_t now = m_Clock();
    for (Button& b : m_Buttons)
    {
        const bool raw = m_Read(b.pin) != b.activeLow;
        if (!b.started)
        {
            b.started = true;
            b.raw = raw;
            b.changedMs = now;
            b.waitForRelease = raw;
            continue;
        }
        if (raw != b.raw)
        {
            b.raw = raw;
            b.changedMs = now;
        }
        if (now - b.changedMs < m_DebounceMs)
        {
            continue;
        }
        if (b.waitForRelease)
        {
            if (!b.raw)
            {
                b.waitForRelease = false;
            }
            continue;
        }
        if (b.raw != b.down)
        {
            b.down = b.raw;
            Emit(b.down ? InputEventType::KeyDown : InputEventType::KeyUp, b.key, b.down);
        }
    }
}

}  // namespace DekiInput
