#pragma once

#include <memory>
#include <string>
#include <vector>
#include <map>
#include <set>

#include "IDekiInput.h"

namespace DekiInput
{

/// The registry of input sources (mouse, keyboard, touch, gamepad and so on).
/// Several can be active at once; events from every active source go into
/// one global event stream.
///
/// Drivers live in platform integration packages and register with
/// SetInput(); this package owns the interface and the dispatch logic.
class DekiInput
{
private:
    static std::map<std::string, std::unique_ptr<IDekiInput>> s_ActiveInputs;
    static std::vector<InputEventCallback> s_GlobalCallbacks;
    static bool s_Initialized;
    static bool s_ShouldExit;
    // BeginSession .. EndSession: the sources there were at its start, and
    // the callbacks registered since.
    static bool s_InSession;
    static int s_TextInputWanted;
    static std::set<std::string> s_HostInputs;
    static std::set<size_t> s_SessionCallbacks;

public:
    /// Adds an initialized input source under `name` and takes ownership of
    /// it. A name already registered is left as it is. Returns false only for
    /// a null input.
    static bool SetInput(std::unique_ptr<IDekiInput> input, const std::string& name);

    /// Shuts down and removes the input source registered under `name`.
    /// Returns false when there is none.
    static bool RemoveInput(const std::string& name);

    /// Shuts down and removes every input source and callback.
    static void Shutdown();

    /// What is registered when a session begins is the host's; EndSession
    /// removes every input source and callback added after that. The editor
    /// brackets Play mode with them, so what a game added does not outlive
    /// the game, or the code it lives in when packages are rebuilt.
    static void BeginSession();
    static void EndSession();

    /// The input source registered under `name`, or nullptr.
    static IDekiInput* GetInput(const std::string& name);

    /// Adds a callback that receives events from ALL input sources. Returns
    /// an id for UnregisterEventCallback, never 0.
    static size_t RegisterEventCallback(const InputEventCallback& callback);

    /// Removes the callback RegisterEventCallback returned `id` for. A
    /// component that listens must stop in its destructor, or the callback is
    /// called on a freed object. Safe from inside a callback, including the
    /// one being removed. An id of 0 removes nothing, so a component that never
    /// started can pass the id it never set.
    static void UnregisterEventCallback(size_t id);

    /// Removes every global event callback. Call it before freeing a DLL that
    /// registered callbacks, or the std::function objects point into freed
    /// code.
    static void ClearEventCallbacks();

    /// Updates every active input source, once a frame, which delivers their
    /// events.
    static void Update();

    /// The pointer position from the first input source that has one. Returns
    /// false when none does.
    static bool GetPointerPosition(int32_t* x, int32_t* y);

    /// True when `key` (see Keys.h) is down on any active input source.
    static bool IsKeyPressed(uint32_t key);

    /// Where analog stick `stick` points (0 the left, 1 the right), from the
    /// input source that has it pushed furthest: x and y each from -1 to 1,
    /// right and up positive, about 0 at rest. A stick also sends the arrow
    /// keys, for games that only read keys. False, with 0 and 0, when no
    /// source has that stick.
    static bool GetStick(int stick, float* x, float* y);

    /// True once any input source has sent a quit event.
    static bool ShouldExit();

    /// Sets the exit flag. Input packages call it on a quit event.
    static void SetShouldExit(bool exit);

    static bool IsInitialized() { return s_Initialized; }

    /// Asks the input sources for typed text (true) or stops asking (false):
    /// a text box calls it with true when it gets the focus and with false
    /// when it loses it. Each true needs its false. While anything asks, a
    /// desktop source turns the system's text typing on, so KeyDown events
    /// carry the typed character (capitals, accents, an input method's
    /// Japanese, Chinese or Korean) and not only the key. Off otherwise, so
    /// keys a game plays with never go to an input method.
    static void WantTextInput(bool want);

    /// True while anything has asked for typed text with WantTextInput.
    static bool WantsTextInput() { return s_TextInputWanted > 0; }

    /// The names of all active input sources.
    static std::vector<std::string> GetActiveInputs();

private:
    // Passes an event from any source to the global callbacks.
    static void DistributeEvent(const InputEvent& event);
};

}  // namespace DekiInput
