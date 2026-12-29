#pragma once

#include <cstddef>
#include <cstdint>

#include "InputApi.h"
#include "UsbHidHost.h"

namespace DekiInput
{

/// Where a USB mouse puts its buttons, movement and wheel in what it sends.
///
/// Every mouse can send the simple "boot" format, which has no wheel; its own
/// format has one, and says where in its report descriptor. A driver reads
/// that descriptor with this, and turns each report into a UsbHidReport.
class DEKI_INPUT_API UsbMouseFormat
{
public:
    UsbMouseFormat();

    /// Reads a HID report descriptor. False when it describes no mouse this
    /// can follow; the format is then the boot one, as it is to begin with.
    bool Read(const uint8_t* descriptor, size_t length);

    /// Fills the mouse part of `out` from a report. False for one that is not
    /// the mouse's: a receiver also sends media keys this way.
    ///
    /// Some mice accept the request to speak their own format and go on in the
    /// boot one. The first report that can only be that one tells, and all are
    /// read so from then on.
    bool Translate(const uint8_t* report, size_t length, UsbHidReport& out);

    bool HasWheel() const { return m_Fields.wheel.bits != 0; }

private:
    static constexpr int kButtons = 3;

    // A number in the report, by its place in bits; no bits when there is none.
    struct Field
    {
        uint16_t at = 0;
        uint8_t bits = 0;
    };
    struct Fields
    {
        Field buttons[kButtons];
        Field x;
        Field y;
        Field wheel;
    };

    static Fields BootFields();
    static int32_t Value(const uint8_t* report, Field field);

    Fields m_Fields;
    uint8_t m_ReportId = 0;
    bool m_SpeaksBoot = false;
};

}  // namespace DekiInput
