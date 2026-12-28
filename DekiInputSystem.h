#pragma once

#include <cstdint>

#include <deki/providers/IInputSystem.h>

// Forward declarations
namespace Deki
{
class Object;
}

namespace DekiRendering
{
class CameraComponent;
}

namespace DekiInput
{
struct InputEvent;

/// Sends input events to InputCollider components. The package's
/// Deki::IInputSystem, set on Deki::Engine with SetInputSystem() when the
/// package starts.
///
/// On a device it registers a callback on DekiInput and dispatches as events
/// arrive. In editor play mode, PlayViewPanel calls DispatchInput() directly.
///
/// DispatchInput takes WORLD UNITS (float). OnInputEvent converts the device
/// pixels in an InputEvent with Camera::ScreenToWorld before dispatching.
class DekiInputSystem : public Deki::IInputSystem
{
public:
    DekiInputSystem();
    ~DekiInputSystem() override;

    void Initialize() override;
    void Shutdown() override;
    void DispatchInput(Deki::Scene* scene, float x, float y, bool down, bool move, bool up) override;

    /// Injects a key state change from the host (the editor play view).
    /// Backed by an "Injected" IDekiInput driver registered on demand, so
    /// DekiInput::IsKeyPressed() counts injected keys exactly like keys from
    /// a real driver (SDL3 on the desktop simulator).
    void DispatchKey(uint32_t key, bool down) override;
    bool DispatchPointer(int32_t screenX, int32_t screenY, bool down, bool move, bool up) override;
    /// Feeds a host's analog stick, read back through DekiInput::GetStick.
    void DispatchStick(int stick, float x, float y) override;
    /// Sends what the host's keyboard typed, or its clipboard held, as a
    /// KeyDown per character.
    void DispatchText(const char* utf8, bool pasted) override;
    bool WantsText() const override;

    bool IsInitialized() const override { return m_Initialized; }

    void Update() override;
    bool ShouldExit() const override;

private:
    bool m_Initialized = false;

    // Camera used for screen->world, found once per scene so a mouse move
    // does not walk the whole tree. Reset when the root scene changes, told
    // by its serial: a new scene can sit at the old one's address.
    DekiRendering::CameraComponent* m_CachedCamera = nullptr;
    uint32_t m_CachedCameraSerial = 0;
    DekiRendering::CameraComponent* FindCamera(Deki::Scene* scene);

    // Callback from DekiInput: converts screen to world and dispatches.
    void OnInputEvent(const InputEvent& event);

    // Dispatches input to an object and its children, children first, so the
    // innermost (frontmost) elements take priority over their parents.
    // Returns true when a collider with consumeInput=true handled it.
    bool DispatchToObject(Deki::Object* obj, float x, float y, bool down, bool move, bool up);

    // Offers a turn of the wheel to the colliders under the pointer, children
    // first and the later of two siblings first, as it is drawn on top. The
    // first that uses it ends it.
    static bool DispatchWheelToObject(Deki::Object* obj, float x, float y, float steps);
};

}  // namespace DekiInput
