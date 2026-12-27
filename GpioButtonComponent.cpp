#include "GpioButtonComponent.h"
#include "GpioButtons.h"
#include "Keys.h"

#include "DekiInput.h"
// A button needs deki-gpio, which installing deki-input does not bring: a
// project without it (a desktop one, typically) builds this step as a stub.
#if __has_include("DekiGPIO.h")
#define DEKI_INPUT_HAS_GPIO 1
#include "DekiGPIO.h"  // from deki-gpio
#endif

#include <deki/LogSystem.h>

#include <memory>

namespace DekiInput
{

uint32_t GpioButtonComponent::KeyCode(ButtonKey key)
{
    switch (key)
    {
    case ButtonKey::Enter: return Keys::Enter;
    case ButtonKey::Space: return Keys::Space;
    case ButtonKey::Tab: return Keys::Tab;
    case ButtonKey::Esc: return Keys::Esc;
    case ButtonKey::Backspace: return Keys::Backspace;
    case ButtonKey::Up: return Keys::Up;
    case ButtonKey::Down: return Keys::Down;
    case ButtonKey::Left: return Keys::Left;
    case ButtonKey::Right: return Keys::Right;
    case ButtonKey::A: return Keys::A;
    case ButtonKey::B: return Keys::B;
    case ButtonKey::X: return Keys::X;
    case ButtonKey::Y: return Keys::Y;
    }
    return Keys::Enter;
}

#if DEKI_INPUT_HAS_GPIO

void GpioButtonComponent::Setup(SetupCallback onComplete)
{
    // Like the trackball: a control that is not there is reported, and the
    // boot carries on.
    DekiGpio::IDekiGPIO* gpio = DekiGpio::DekiGPIO::GetCurrent();
    if (!gpio)
    {
        DEKI_LOG_WARNING("GpioButtonComponent: this platform has no GPIO backend; no button on GPIO %d", pin);
        if (onComplete)
        {
            onComplete(true);
        }
        return;
    }

    DekiGpio::Pull pull = DekiGpio::Pull::None;
    if (internalPull)
    {
        pull = activeLow ? DekiGpio::Pull::Up : DekiGpio::Pull::Down;
    }
    if (!gpio->SetInput(pin, pull))
    {
        DEKI_LOG_ERROR("GpioButtonComponent: cannot read GPIO %d; no button there", pin);
        if (onComplete)
        {
            onComplete(true);
        }
        return;
    }

    GpioButtons* buttons = GpioButtons::Find();
    if (!buttons)
    {
        auto source = std::make_unique<GpioButtons>([gpio](int p) { return gpio->Read(p); });
        source->Initialize();
        ::DekiInput::DekiInput::SetInput(std::move(source), GpioButtons::kSourceName);
        buttons = GpioButtons::Find();
    }
    if (buttons)
    {
        buttons->AddButton(pin, KeyCode(key), activeLow);
        buttons->SetDebounceMs(static_cast<uint32_t>(debounceMs > 0 ? debounceMs : 0));
        DEKI_LOG_INFO("GpioButtonComponent: button on GPIO %d", pin);
    }

    if (onComplete)
    {
        onComplete(true);
    }
}

#else

void GpioButtonComponent::Setup(SetupCallback onComplete)
{
    DEKI_LOG_ERROR("GpioButtonComponent: this build has no deki-gpio, so there is no button on GPIO %d; install "
                   "deki-gpio",
                   pin);
    if (onComplete)
    {
        onComplete(true);
    }
}

#endif

}  // namespace DekiInput
