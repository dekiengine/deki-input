// Push buttons on GPIO pins, as keys: when a pin's level becomes a press or a
// release, and what a bounce, a button held through boot and a button wired
// the other way round do.

#include <gtest/gtest.h>

#include <GpioButtons.h>
#include <Keys.h>

#include <map>
#include <vector>

using namespace DekiInput;

namespace
{

struct Bench
{
    // Pin levels, true for high. A button that pulls low rests high.
    std::map<int, bool> level;
    uint32_t now = 0;
    std::vector<InputEvent> events;
    GpioButtons buttons;

    Bench()
        : buttons([this](int pin) { return level.count(pin) ? level[pin] : true; }, [this]() { return now; })
    {
        buttons.RegisterEventCallback([this](const InputEvent& e) { events.push_back(e); });
    }

    void Frame(uint32_t ms = 16)
    {
        now += ms;
        buttons.Update();
    }
    std::vector<InputEvent> Take()
    {
        std::vector<InputEvent> out;
        out.swap(events);
        return out;
    }
};

}  // namespace

TEST(GpioButtons, APressIsAKeyDownAndTheReleaseAKeyUp)
{
    Bench b;
    b.buttons.AddButton(21, Keys::Enter);
    ASSERT_TRUE(b.buttons.Initialize());
    b.Frame();
    EXPECT_TRUE(b.Take().empty());

    // Down once the pin has held low for the debounce time (20 ms).
    b.level[21] = false;
    b.Frame();
    b.Frame();
    EXPECT_TRUE(b.Take().empty());
    b.Frame();
    auto e = b.Take();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].type, InputEventType::KeyDown);
    EXPECT_EQ(e[0].key, Keys::Enter);
    EXPECT_TRUE(b.buttons.IsKeyPressed(Keys::Enter));

    // Held: no more events, still down.
    b.Frame();
    b.Frame();
    EXPECT_TRUE(b.Take().empty());
    EXPECT_TRUE(b.buttons.IsKeyPressed(Keys::Enter));

    b.level[21] = true;
    b.Frame();
    b.Frame(50);
    e = b.Take();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].type, InputEventType::KeyUp);
    EXPECT_FALSE(b.buttons.IsKeyPressed(Keys::Enter));
}

TEST(GpioButtons, ABounceShorterThanTheDebounceIsIgnored)
{
    Bench b;
    b.buttons.AddButton(0, Keys::Tab);
    b.buttons.SetDebounceMs(20);
    ASSERT_TRUE(b.buttons.Initialize());
    b.Frame();

    b.level[0] = false;
    b.Frame(5);
    b.level[0] = true;
    b.Frame(5);
    b.Frame(30);
    EXPECT_TRUE(b.Take().empty());
    EXPECT_FALSE(b.buttons.IsKeyPressed(Keys::Tab));
}

TEST(GpioButtons, AButtonHeldThroughBootCountsOnlyOnceLetGo)
{
    Bench b;
    b.level[0] = false;
    b.buttons.AddButton(0, Keys::Tab);
    ASSERT_TRUE(b.buttons.Initialize());
    b.Frame();
    b.Frame(50);
    EXPECT_TRUE(b.Take().empty());
    EXPECT_FALSE(b.buttons.IsKeyPressed(Keys::Tab));

    b.level[0] = true;
    b.Frame();
    b.Frame(50);
    EXPECT_TRUE(b.Take().empty());

    b.level[0] = false;
    b.Frame();
    b.Frame(50);
    auto e = b.Take();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].type, InputEventType::KeyDown);
}

TEST(GpioButtons, AButtonThatPullsHighIsPressedWhenHigh)
{
    Bench b;
    b.level[4] = false;
    b.buttons.AddButton(4, Keys::Space, false);
    ASSERT_TRUE(b.buttons.Initialize());
    b.Frame();

    b.level[4] = true;
    b.Frame();
    b.Frame(50);
    auto e = b.Take();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].key, Keys::Space);
    EXPECT_TRUE(b.buttons.IsKeyPressed(Keys::Space));
}

TEST(GpioButtons, TwoButtonsAreTwoKeys)
{
    Bench b;
    b.buttons.AddButton(0, Keys::Tab);
    b.buttons.AddButton(21, Keys::Enter);
    ASSERT_TRUE(b.buttons.Initialize());
    b.Frame();

    b.level[0] = false;
    b.Frame();
    b.Frame(50);
    EXPECT_TRUE(b.buttons.IsKeyPressed(Keys::Tab));
    EXPECT_FALSE(b.buttons.IsKeyPressed(Keys::Enter));
    auto e = b.Take();
    ASSERT_EQ(e.size(), 1u);
    EXPECT_EQ(e[0].key, Keys::Tab);
}

TEST(GpioButtons, AddingAPinAgainChangesItsKey)
{
    Bench b;
    b.buttons.AddButton(21, Keys::Enter);
    b.buttons.AddButton(21, Keys::Space);
    EXPECT_EQ(b.buttons.GetButtonCount(), 1u);
    ASSERT_TRUE(b.buttons.Initialize());
    b.Frame();
    b.level[21] = false;
    b.Frame();
    b.Frame(50);
    EXPECT_TRUE(b.buttons.IsKeyPressed(Keys::Space));
}
