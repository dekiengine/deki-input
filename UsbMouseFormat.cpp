#include "UsbMouseFormat.h"

#include <algorithm>
#include <limits>
#include <map>
#include <vector>

namespace DekiInput
{

namespace
{

// HID usages: the page in the upper half, as a descriptor writes a long one.
constexpr uint32_t kMouse = 0x00010002;
constexpr uint32_t kX = 0x00010030;
constexpr uint32_t kY = 0x00010031;
constexpr uint32_t kWheel = 0x00010038;
constexpr uint32_t kFirstButton = 0x00090001;

// The items of a report descriptor (Device Class Definition for HID 1.11,
// section 6.2.2), without the two bits that say how much data follows.
constexpr uint8_t kItemInput = 0x80;
constexpr uint8_t kItemCollection = 0xA0;
constexpr uint8_t kItemEndCollection = 0xC0;
constexpr uint8_t kItemUsagePage = 0x04;
constexpr uint8_t kItemReportSize = 0x74;
constexpr uint8_t kItemReportId = 0x84;
constexpr uint8_t kItemReportCount = 0x94;
constexpr uint8_t kItemPush = 0xA4;
constexpr uint8_t kItemPop = 0xB4;
constexpr uint8_t kItemUsage = 0x08;
constexpr uint8_t kItemUsageMinimum = 0x18;
constexpr uint8_t kItemUsageMaximum = 0x28;
constexpr uint8_t kLongItem = 0xFE;

constexpr uint32_t kApplication = 1;
constexpr uint32_t kConstant = 1;
constexpr uint32_t kVariable = 2;
constexpr uint32_t kRelative = 4;

// What holds from one item to the next.
struct Global
{
    uint32_t page = 0;
    uint32_t size = 0;
    uint32_t count = 0;
    uint8_t id = 0;
};

// What holds until the next field or collection.
struct Local
{
    std::vector<uint32_t> usages;
    uint32_t first = 0;
    uint32_t last = 0;

    uint32_t Of(uint32_t index) const
    {
        if (!usages.empty())
        {
            return usages[std::min<size_t>(index, usages.size() - 1)];
        }
        return first != 0 ? std::min(first + index, last) : 0;
    }
};

// No mouse sends reports longer than this, and no field in one is wider.
constexpr uint32_t kMaxReportBits = 64 * 8;
constexpr uint32_t kMaxFieldBits = 32;

constexpr uint16_t kBootBytes = 3;

}  // namespace

UsbMouseFormat::UsbMouseFormat()
    : m_Fields(BootFields())
{
}

UsbMouseFormat::Fields UsbMouseFormat::BootFields()
{
    // A byte of buttons, one right, one down.
    Fields fields;
    for (int i = 0; i < kButtons; ++i)
    {
        fields.buttons[i] = { static_cast<uint16_t>(i), 1 };
    }
    fields.x = { 8, 8 };
    fields.y = { 16, 8 };
    return fields;
}

bool UsbMouseFormat::Read(const uint8_t* descriptor, size_t length)
{
    *this = UsbMouseFormat();

    Global global;
    std::vector<Global> pushed;
    Local local;
    int depth = 0;
    bool inMouse = false;
    // How far each report is laid out, by its id.
    std::map<uint8_t, uint32_t> ends;
    std::map<uint8_t, Fields> reports;

    for (size_t at = 0; at < length;)
    {
        const uint8_t head = descriptor[at++];
        if (head == kLongItem)
        {
            at += at < length ? 2u + descriptor[at] : 0u;
            continue;
        }
        const size_t bytes = (head & 3) == 3 ? 4 : (head & 3);
        if (at + bytes > length)
        {
            break;
        }
        uint32_t data = 0;
        for (size_t i = 0; i < bytes; ++i)
        {
            data |= static_cast<uint32_t>(descriptor[at + i]) << (8 * i);
        }
        at += bytes;
        // A usage of four bytes brings its own page.
        const uint32_t usage = bytes == 4 ? data : (global.page << 16) | data;

        switch (head & 0xFC)
        {
            case kItemUsagePage: global.page = data; break;
            case kItemReportSize: global.size = data; break;
            case kItemReportCount: global.count = data; break;
            case kItemReportId: global.id = static_cast<uint8_t>(data); break;
            case kItemPush: pushed.push_back(global); break;
            case kItemPop:
                if (!pushed.empty())
                {
                    global = pushed.back();
                    pushed.pop_back();
                }
                break;
            case kItemUsage: local.usages.push_back(usage); break;
            case kItemUsageMinimum: local.first = usage; break;
            case kItemUsageMaximum: local.last = usage; break;
            case kItemCollection:
                if (depth++ == 0)
                {
                    inMouse = data == kApplication && local.Of(0) == kMouse;
                }
                local = Local();
                break;
            case kItemEndCollection:
                depth = std::max(0, depth - 1);
                inMouse = inMouse && depth > 0;
                local = Local();
                break;
            case kItemInput:
            {
                // A report with an id starts with it.
                uint32_t& end = ends.try_emplace(global.id, global.id != 0 ? 8 : 0).first->second;
                const uint32_t start = end;
                if (global.size > kMaxReportBits || global.count > kMaxReportBits ||
                    start + global.size * global.count > kMaxReportBits)
                {
                    // Nothing after it can be placed.
                    end = kMaxReportBits + 1;
                    local = Local();
                    break;
                }
                end += global.size * global.count;
                const bool isField = (data & kConstant) == 0 && (data & kVariable) != 0 && global.size != 0 &&
                                     global.size <= kMaxFieldBits;
                if (inMouse && isField)
                {
                    Fields& fields = reports[global.id];
                    for (uint32_t i = 0; i < global.count; ++i)
                    {
                        const Field field = { static_cast<uint16_t>(start + i * global.size),
                                              static_cast<uint8_t>(global.size) };
                        const uint32_t what = local.Of(i);
                        // A place on a tablet is not a movement.
                        const bool moves = (data & kRelative) != 0;
                        if (what >= kFirstButton && what < kFirstButton + kButtons)
                        {
                            fields.buttons[what - kFirstButton] = field;
                        }
                        else if (moves && what == kX)
                        {
                            fields.x = field;
                        }
                        else if (moves && what == kY)
                        {
                            fields.y = field;
                        }
                        else if (moves && what == kWheel)
                        {
                            fields.wheel = field;
                        }
                    }
                }
                local = Local();
                break;
            }
            default: break;
        }
    }
    for (const auto& [id, fields] : reports)
    {
        if (fields.x.bits != 0 && fields.y.bits != 0)
        {
            m_ReportId = id;
            m_Fields = fields;
            return true;
        }
    }
    return false;
}

int32_t UsbMouseFormat::Value(const uint8_t* report, Field field)
{
    uint32_t value = 0;
    for (uint32_t i = 0; i < field.bits; ++i)
    {
        const uint32_t bit = field.at + i;
        value |= static_cast<uint32_t>((report[bit / 8] >> (bit % 8)) & 1) << i;
    }
    // Negative when its top bit is set.
    if (field.bits > 1 && field.bits < 32 && (value >> (field.bits - 1)) != 0)
    {
        value |= ~0u << field.bits;
    }
    return static_cast<int32_t>(value);
}

bool UsbMouseFormat::Translate(const uint8_t* report, size_t length, UsbHidReport& out)
{
    const auto tooShort = [&]()
    { return length * 8 < static_cast<size_t>(std::max(m_Fields.x.at + m_Fields.x.bits, m_Fields.y.at + m_Fields.y.bits)); };
    // No report has the id 0, and none ends before its movement.
    if (!m_SpeaksBoot && length >= kBootBytes && (m_ReportId != 0 ? report[0] == 0 : tooShort()))
    {
        m_SpeaksBoot = true;
        m_ReportId = 0;
        m_Fields = BootFields();
        if (length > kBootBytes)
        {
            // Not in the standard, which leaves what follows to the maker:
            // the wheel, in every mouse that sends it.
            m_Fields.wheel = { kBootBytes * 8, 8 };
        }
    }
    if (m_ReportId != 0 && (length == 0 || report[0] != m_ReportId))
    {
        return false;
    }
    const auto read = [&](Field field) { return field.at + field.bits <= length * 8 ? Value(report, field) : 0; };
    if (tooShort())
    {
        return false;
    }

    constexpr int32_t kLimit = std::numeric_limits<int16_t>::max();
    out.kind = UsbHidReport::Kind::Mouse;
    out.buttons = 0;
    for (int i = 0; i < kButtons; ++i)
    {
        out.buttons |= read(m_Fields.buttons[i]) != 0 ? 1 << i : 0;
    }
    out.moveX = static_cast<int16_t>(std::clamp<int32_t>(read(m_Fields.x), -kLimit, kLimit));
    out.moveY = static_cast<int16_t>(std::clamp<int32_t>(read(m_Fields.y), -kLimit, kLimit));
    out.wheel = static_cast<int16_t>(std::clamp<int32_t>(read(m_Fields.wheel), -kLimit, kLimit));
    return true;
}

}  // namespace DekiInput
