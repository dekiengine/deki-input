#include "UsbKeyboardMouseComponent.h"
#include "DekiInput.h"
#include "UsbHidHost.h"
#include "UsbKeyboardMouse.h"

#include <deki/Engine.h>
#include <deki/LogSystem.h>

#include <memory>

namespace DekiInput
{

void UsbKeyboardMouseComponent::Setup(SetupCallback onComplete)
{
    // Like the other controls: one that is not there is reported, and the
    // boot carries on.
    IUsbHidHost* host = UsbHidHost::GetCurrent();
    UsbHostSettings settings;
    settings.hubResetPin = hubResetPin;
    if (!host)
    {
        DEKI_LOG_WARNING("UsbKeyboardMouseComponent: this platform has no USB host driver; no USB keyboard or mouse");
    }
    else if (!host->Start(settings))
    {
        DEKI_LOG_ERROR("UsbKeyboardMouseComponent: the USB host did not start; no USB keyboard or mouse");
    }
    else
    {
        auto source = std::make_unique<UsbKeyboardMouse>([host](UsbHidReport& out) { return host->TakeReport(out); },
                                                         [](int32_t& w, int32_t& h)
                                                         {
                                                             auto& engine = Deki::Engine::GetInstance();
                                                             w = engine.GetScreenWidth();
                                                             h = engine.GetScreenHeight();
                                                         });
        source->SetLayout(keyboardLayout);
        source->SetMouseSpeed(mouseSpeed);
        source->Initialize();
        ::DekiInput::DekiInput::SetInput(std::move(source), UsbKeyboardMouse::kSourceName);
        DEKI_LOG_INFO("UsbKeyboardMouseComponent: USB host started");
    }

    if (onComplete)
    {
        onComplete(true);
    }
}

}  // namespace DekiInput
