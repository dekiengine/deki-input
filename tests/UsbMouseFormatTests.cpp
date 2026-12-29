// Where a USB mouse's report has its buttons, movement and wheel, read from
// report descriptors of the shapes real mice send.

#include <gtest/gtest.h>

#include <UsbMouseFormat.h>

#include <vector>

using namespace DekiInput;

namespace
{

using Bytes = std::vector<uint8_t>;

// The mouse in appendix E.10 of the HID specification, with a wheel after Y:
// three buttons, 8-bit movement.
const Bytes kSimple = { 0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x09, 0x01, 0xA1, 0x00, 0x05, 0x09, 0x19,
                        0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01, 0x81, 0x02,
                        0x95, 0x01, 0x75, 0x05, 0x81, 0x01, 0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x09,
                        0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x03, 0x81, 0x06, 0xC0, 0xC0 };

// A wireless receiver: media keys as report 3, then the mouse as report 2 with
// 16 buttons, 12-bit movement, a wheel and a sideways one.
const Bytes kReceiver = {
    // Media keys.
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x03, 0x75, 0x10, 0x95, 0x02, 0x15, 0x01, 0x26, 0xFF, 0x02, 0x19, 0x01,
    0x2A, 0xFF, 0x02, 0x81, 0x00, 0xC0,
    // The mouse.
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x02, 0x09, 0x01, 0xA1, 0x00, 0x05, 0x09, 0x19, 0x01, 0x29, 0x10, 0x15,
    0x00, 0x25, 0x01, 0x95, 0x10, 0x75, 0x01, 0x81, 0x02, 0x05, 0x01, 0x16, 0x01, 0xF8, 0x26, 0xFF, 0x07, 0x75, 0x0C,
    0x95, 0x02, 0x09, 0x30, 0x09, 0x31, 0x81, 0x06, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x09, 0x38, 0x81,
    0x06, 0x05, 0x0C, 0x0A, 0x38, 0x02, 0x95, 0x01, 0x81, 0x06, 0xC0, 0xC0
};

// A tablet: a mouse that says where it is, not how far it moved.
const Bytes kTablet = { 0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x09, 0x30, 0x09, 0x31, 0x16, 0x00,
                        0x00, 0x26, 0xFF, 0x7F, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02, 0xC0 };

// 16-bit movement and no report ids.
const Bytes kWide = { 0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x05, 0x09, 0x19, 0x01, 0x29, 0x08, 0x95, 0x08, 0x75,
                      0x01, 0x81, 0x02, 0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x75, 0x10, 0x95, 0x02, 0x81, 0x06,
                      0x09, 0x38, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06, 0xC0 };

UsbHidReport Take(UsbMouseFormat& format, const Bytes& report)
{
    UsbHidReport out;
    EXPECT_TRUE(format.Translate(report.data(), report.size(), out));
    EXPECT_EQ(out.kind, UsbHidReport::Kind::Mouse);
    return out;
}

}  // namespace

TEST(UsbMouseFormat, StartsAsTheBootFormat)
{
    UsbMouseFormat format;
    EXPECT_FALSE(format.HasWheel());
    // What comes after the movement is the mouse's own business there.
    const auto out = Take(format, { 0x02, 5, 0xFB, 9 });
    EXPECT_EQ(out.buttons, 2);
    EXPECT_EQ(out.moveX, 5);
    EXPECT_EQ(out.moveY, -5);
    EXPECT_EQ(out.wheel, 0);
}

TEST(UsbMouseFormat, FindsTheWheelOfASimpleMouse)
{
    UsbMouseFormat format;
    ASSERT_TRUE(format.Read(kSimple.data(), kSimple.size()));
    EXPECT_TRUE(format.HasWheel());
    const auto out = Take(format, { 0x05, 0x7F, 0x81, 0xFF });
    EXPECT_EQ(out.buttons, 5);
    EXPECT_EQ(out.moveX, 127);
    EXPECT_EQ(out.moveY, -127);
    EXPECT_EQ(out.wheel, -1);
}

TEST(UsbMouseFormat, FollowsAReceiverWithReportIdsAndTwelveBitMovement)
{
    UsbMouseFormat format;
    ASSERT_TRUE(format.Read(kReceiver.data(), kReceiver.size()));
    // Buttons 1, 2 and 9; X 0x123, Y -2.
    const auto out = Take(format, { 2, 0x03, 0x01, 0x23, 0xE1, 0xFF, 0x01, 0x00 });
    EXPECT_EQ(out.buttons, 3);
    EXPECT_EQ(out.moveX, 0x123);
    EXPECT_EQ(out.moveY, -2);
    EXPECT_EQ(out.wheel, 1);

    // A media key.
    const uint8_t media[] = { 3, 0xE9, 0x00, 0x00, 0x00 };
    UsbHidReport none;
    EXPECT_FALSE(format.Translate(media, sizeof(media), none));
}

TEST(UsbMouseFormat, WhatItCannotFollowStaysTheBootFormat)
{
    UsbMouseFormat format;
    EXPECT_FALSE(format.Read(kTablet.data(), kTablet.size()));
    EXPECT_FALSE(format.Read(nullptr, 0));
    EXPECT_EQ(Take(format, { 1, 3, 4 }).moveY, 4);
    // Read again after a mouse, it is not left as the last one.
    ASSERT_TRUE(format.Read(kReceiver.data(), kReceiver.size()));
    EXPECT_FALSE(format.Read(kTablet.data(), kTablet.size()));
    EXPECT_EQ(Take(format, { 1, 3, 4 }).moveX, 3);
}

// Seen on a mouse plugged into an ESP32-P4-PC: it said yes to its own format
// and sent four bytes, and none of them reached the game.
TEST(UsbMouseFormat, AMouseThatStaysInTheBootFormatIsReadInIt)
{
    for (const Bytes& description : { kReceiver, kWide })
    {
        UsbMouseFormat format;
        ASSERT_TRUE(format.Read(description.data(), description.size()));
        const auto moved = Take(format, { 0x00, 0xFF, 0x07, 0x00 });
        EXPECT_EQ(moved.moveX, -1);
        EXPECT_EQ(moved.moveY, 7);
        EXPECT_EQ(moved.wheel, 0);
        // The left and right buttons look like report ids from now on.
        EXPECT_EQ(Take(format, { 0x01, 0x02, 0x00, 0x00 }).buttons, 1);
        const auto turned = Take(format, { 0x02, 0x00, 0x00, 0xFF });
        EXPECT_EQ(turned.buttons, 2);
        EXPECT_EQ(turned.wheel, -1);
        // Another mouse on the same port starts anew.
        ASSERT_TRUE(format.Read(description.data(), description.size()));
        EXPECT_TRUE(format.HasWheel());
    }
    UsbMouseFormat wide;
    ASSERT_TRUE(wide.Read(kWide.data(), kWide.size()));
    const auto own = Take(wide, { 0x01, 0x2C, 0x01, 0xFE, 0xFF, 0x01 });
    EXPECT_EQ(own.moveX, 300);
    EXPECT_EQ(own.moveY, -2);
    EXPECT_EQ(own.wheel, 1);
}

TEST(UsbMouseFormat, AShortReportOrABrokenDescriptorReadsNothingPastItsEnd)
{
    UsbMouseFormat format;
    ASSERT_TRUE(format.Read(kSimple.data(), kSimple.size()));
    UsbHidReport out;
    const uint8_t two[] = { 1, 2 };
    EXPECT_FALSE(format.Translate(two, sizeof(two), out));
    // Without its last byte only the wheel is missing.
    EXPECT_EQ(Take(format, { 1, 2, 3 }).wheel, 0);

    // Cut anywhere, and with any one byte wrong.
    for (const Bytes& whole : { kSimple, kReceiver })
    {
        for (size_t i = 0; i < whole.size(); ++i)
        {
            const Bytes cut(whole.begin(), whole.begin() + static_cast<ptrdiff_t>(i));
            format.Read(cut.data(), cut.size());
            for (const uint8_t wrong : { 0x00, 0x7F, 0xFE, 0xFF })
            {
                Bytes bad = whole;
                bad[i] = wrong;
                format.Read(bad.data(), bad.size());
                format.Translate(two, sizeof(two), out);
            }
        }
    }
}
