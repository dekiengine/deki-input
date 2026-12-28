#include "KeyboardLayout.h"
#include "Keys.h"

#include <iterator>
#include <string_view>

namespace DekiInput
{

namespace
{

// A layout is its keys in the order of their USB usages: the letters, the
// digits, "-=[]\;'`,./", the key left of Z on an ISO keyboard, and the one
// right of / on a Brazilian one, each named as on a US keyboard.
struct Layout
{
    std::u16string_view plain;
    std::u16string_view shift;
    std::u16string_view altGr;
    std::u16string_view shiftAltGr;
    char16_t padPoint;
};

constexpr char16_t kFirstDeadKey = 0xE000;

// The tables below come from the Windows layouts in Unicode CLDR 43: see
// NOTICE.
// clang-format off

// The dead keys: U+E000 + n in a layout is kDeadKeys[n].
constexpr char16_t kDeadKeys[] = u"'^`~\"\u00a8\u00b0\u00b4\u00b8\u02c7\u02d8\u02d9\u02db\u02dd~";

// What a dead key and the letter after it make, for each dead key: a letter
// and what it becomes, in turn.
constexpr const char16_t* kAccented[] = {
    u"A\u00c1C\u00c7E\u00c9I\u00cdO\u00d3U\u00daY\u00dda\u00e1c\u00e7e\u00e9i\u00edo\u00f3u\u00fay\u00fd",
    u"A\u00c2E\u00caI\u00ceO\u00d4U\u00dba\u00e2e\u00eai\u00eeo\u00f4u\u00fb\u0130\u00ce\u0131\u00ee",
    u"A\u00c0E\u00c8I\u00ccO\u00d2U\u00d9a\u00e0e\u00e8i\u00eco\u00f2u\u00f9\u0130\u00cc\u0131\u00ec",
    u"A\u00c3N\u00d1O\u00d5a\u00e3n\u00f1o\u00f5",
    u"A\u00c4E\u00cbI\u00cfO\u00d6U\u00dca\u00e4e\u00ebi\u00efo\u00f6u\u00fcy\u00ff",
    u"A\u00c4E\u00cbI\u00cfO\u00d6U\u00dcY\u0178a\u00e4e\u00ebi\u00efo\u00f6u\u00fcy\u00ff\u0130\u00cf\u0131\u00ef",
    u"A\u00c5U\u016ea\u00e5u\u016f",
    u"A\u00c1C\u0106E\u00c9I\u00cdL\u0139N\u0143O\u00d3R\u0154S\u015aU\u00daY\u00ddZ\u0179a\u00e1c\u0107e\u00e9i\u00edl\u013an\u0144o\u00f3r\u0155s\u015bu\u00fay\u00fdz\u017a\u0130\u00cd\u0131\u00ed",
    u"C\u00c7G\u0122K\u0136L\u013bN\u0145R\u0156S\u015eT\u0162c\u00e7g\u0123k\u0137l\u013cn\u0146r\u0157s\u015ft\u0163",
    u"C\u010cD\u010eE\u011aL\u013dN\u0147R\u0158S\u0160T\u0164Z\u017dc\u010dd\u010fe\u011bl\u013en\u0148r\u0159s\u0161t\u0165z\u017e",
    u"A\u0102G\u011ea\u0103g\u011f",
    u"E\u0116I\u0130Z\u017be\u0117i\u0131z\u017c",
    u"A\u0104E\u0118I\u012eU\u0172a\u0105e\u0119i\u012fu\u0173",
    u"O\u0150U\u0170o\u0151u\u0171",
    u"A\u0104C\u0106E\u0118L\u0141N\u0143O\u00d3S\u015aX\u0179Z\u017ba\u0105c\u0107e\u0119l\u0142n\u0144o\u00f3s\u015bx\u017az\u017c",
};

// Plain, Shift, AltGr, Shift and AltGr, and the number pad's decimal key. A
// space is a key that types nothing.
constexpr Layout kLayouts[] = {
    // US.
    { u"abcdefghijklmnopqrstuvwxyz1234567890-=[]\\;'`,./\\",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()_+{}|:\"~<>?|",
      u"",
      u"",
      u'.' },
    // United States-International.
    { u"abcdefghijklmnopqrstuvwxyz1234567890-=[]\\;\ue000\ue002,./\\",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%\ue001&*()_+{}|:\ue004\ue003<>?|",
      u"\u00e1 \u00a9\u00f0\u00e9   \u00ed  \u00f8\u00b5\u00f1\u00f3\u00f6\u00e4\u00ae\u00df\u00fe\u00fa \u00e5 \u00fc\u00e6\u00a1\u00b2\u00b3\u00a4\u20ac\u00bc\u00bd\u00be\u2018\u2019\u00a5\u00d7\u00ab\u00bb\u00ac\u00b6\u00b4 \u00e7 \u00bf",
      u"\u00c1 \u00a2\u00d0\u00c9   \u00cd  \u00d8 \u00d1\u00d3\u00d6\u00c4 \u00a7\u00de\u00da \u00c5 \u00dc\u00c6\u00b9  \u00a3       \u00f7  \u00a6\u00b0\u00a8 \u00c7",
      u'.' },
    // United Kingdom.
    { u"abcdefghijklmnopqrstuvwxyz1234567890-=[]#;'`,./\\",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"\u00a3$%^&*()_+{}~:@\u00ac<>?|",
      u"\u00e1   \u00e9   \u00ed     \u00f3     \u00fa        \u20ac          \\  \u00a6",
      u"\u00c1   \u00c9   \u00cd     \u00d3     \u00da                   |",
      u'.' },
    // Spanish.
    { u"abcdefghijklmnopqrstuvwxyz1234567890'\u00a1\ue002+\u00e7\u00f1\ue007\u00ba,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"\u00b7$%&/()=?\u00bf\ue001*\u00c7\u00d1\ue005\u00aa;:_>",
      u"    \u20ac                     |@#\ue003\u20ac\u00ac      []} {\\",
      u"",
      u'.' },
    // Latin American.
    { u"abcdefghijklmnopqrstuvwxyz1234567890'\u00bf\ue007+}\u00f1{|,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#$%&/()=?\u00a1\ue005*]\u00d1[\u00b0;:_>",
      u"                @                   \\  ~\ue002 \ue001\u00ac",
      u"",
      u'.' },
    // Portuguese.
    { u"abcdefghijklmnopqrstuvwxyz1234567890'\u00ab+\ue007\ue003\u00e7\u00ba\\,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#$%&/()=?\u00bb*\ue002\ue001\u00c7\u00aa|;:_>",
      u"    \u20ac                      @\u00a3\u00a7\u20ac {[]}  \ue005]",
      u"",
      u'.' },
    // Portuguese (Brazil ABNT).
    { u"abcdefghijklmnopqrstuvwxyz1234567890-=\ue007[]\u00e7\ue003',.;\\/",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%\ue005&*()_+\ue002{}\u00c7\ue001\"<>:|?",
      u"  \u20a2 \u00b0           /     ?   \u00b9\u00b2\u00b3\u00a3\u00a2\u00ac     \u00a7 \u00aa\u00ba       \u00b0",
      u"",
      u',' },
    // French.
    { u"qbcdefghijkl,noparstuvzxyw&\u00e9\"'(-\u00e8_\u00e7\u00e0)=\ue001$*m\u00f9\u00b2;:!<",
      u"QBCDEFGHIJKL?NOPARSTUVZXYW1234567890\u00b0+\ue005\u00a3\u00b5M% ./\u00a7>",
      u"    \u20ac                      \ue003#{[|\ue002\\^@]} \u00a4",
      u"",
      u'.' },
    // Belgian French.
    { u"qbcdefghijkl,noparstuvzxyw&\u00e9\"'(\u00a7\u00e8!\u00e7\u00e0)-\ue001$\u00b5m\u00f9\u00b2;:=<",
      u"QBCDEFGHIJKL?NOPARSTUVZXYW1234567890\u00b0_\ue005*\u00a3M%\u00b3./+>",
      u"    \u20ac                     |@#{[^  {}  []\ue002 \ue007   \ue003\\",
      u"                                        \ue002 \ue007   \ue003",
      u'.' },
    // Swiss French.
    { u"abcdefghijklmnopqrstuvwxzy1234567890'\ue001\u00e8\ue005$\u00e9\u00e0\u00a7,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXZY+\"*\u00e7%&/()=?\ue002\u00fc!\u00a3\u00f6\u00e4\u00b0;:_>",
      u"    \u20ac                     \u00a6@#\u00b0\u00a7\u00ac|\u00a2  \ue007\ue003[]} {    \\",
      u"",
      u'.' },
    // Canadian French.
    { u"abcdefghijklmnopqrstuvwxyz1234567890-=\ue001\ue008<;\ue002#,.\u00e9\u00ab",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"/$%?&*()_+\ue001\ue005>:\ue002|'.\u00c9\u00bb",
      u"    \u20ac       \u00b5 \u00a7\u00b6          \u00b1@\u00a3\u00a2\u00a4\u00ac\u00a6\u00b2\u00b3\u00bc\u00bd\u00be[]}~{\\\u00af\u00ad\ue007\u00b0",
      u"",
      u'.' },
    // German.
    { u"abcdefghijklmnopqrstuvwxzy1234567890\u00df\ue007\u00fc+#\u00f6\u00e4\ue001,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXZY!\"\u00a7$%&/()=?\ue002\u00dc*'\u00d6\u00c4\u00b0;:_>",
      u"    \u20ac       \u00b5   @          \u00b2\u00b3   {[]}\\  ~       |",
      u"                                    \u1e9e",
      u',' },
    // Swiss German.
    { u"abcdefghijklmnopqrstuvwxzy1234567890'\ue001\u00fc\ue005$\u00f6\u00e4\u00a7,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXZY+\"*\u00e7%&/()=?\ue002\u00e8!\u00a3\u00e9\u00e0\u00b0;:_>",
      u"    \u20ac                     \u00a6@#\u00b0\u00a7\u00ac|\u00a2  \ue007\ue003[]} {    \\",
      u"",
      u'.' },
    // Italian.
    { u"abcdefghijklmnopqrstuvwxyz1234567890'\u00ec\u00e8+\u00f9\u00f2\u00e0\\,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"\u00a3$%&/()=?^\u00e9*\u00a7\u00e7\u00b0|;:_>",
      u"    \u20ac                         \u20ac       [] @#",
      u"                                      {}",
      u'.' },
    // Danish.
    { u"abcdefghijklmnopqrstuvwxyz1234567890+\ue007\u00e5\ue005'\u00e6\u00f8\u00bd,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#\u00a4%&/()=?\ue002\u00c5\ue001*\u00c6\u00d8\u00a7;:_>",
      u"    \u20ac       \u00b5              @\u00a3$\u20ac {[]} | \ue003       \\",
      u"",
      u',' },
    // Norwegian.
    { u"abcdefghijklmnopqrstuvwxyz1234567890+\\\u00e5\ue005'\u00f8\u00e6|,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#\u00a4%&/()=?\ue002\u00c5\ue001*\u00d8\u00c6\u00a7;:_>",
      u"    \u20ac       \u00b5              @\u00a3$\u20ac {[]} \ue007 \ue003",
      u"",
      u',' },
    // Swedish.
    { u"abcdefghijklmnopqrstuvwxyz1234567890+\ue007\u00e5\ue005'\u00f6\u00e4\u00a7,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#\u00a4%&/()=?\ue002\u00c5\ue001*\u00d6\u00c4\u00bd;:_>",
      u"    \u20ac       \u00b5              @\u00a3$\u20ac {[]}\\  \ue003       |",
      u"",
      u',' },
    // Finnish, the same as Swedish.
    { u"abcdefghijklmnopqrstuvwxyz1234567890+\ue007\u00e5\ue005'\u00f6\u00e4\u00a7,.-<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#\u00a4%&/()=?\ue002\u00c5\ue001*\u00d6\u00c4\u00bd;:_>",
      u"    \u20ac       \u00b5              @\u00a3$\u20ac {[]}\\  \ue003       |",
      u"",
      u',' },
    // Icelandic.
    { u"abcdefghijklmnopqrstuvwxyz1234567890\u00f6-\u00f0'+\u00e6\ue007\ue006,.\u00fe<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!\"#$%&/()=\u00d6_\u00d0?*\u00c6'\ue005;:\u00de>",
      u"    \u20ac       \u00b5   @             \u20ac {[]}\\  ~\ue002 \ue001\u00b0   |",
      u"",
      u',' },
    // Polish (Programmers).
    { u"abcdefghijklmnopqrstuvwxyz1234567890-=[]\\;'`,./\\",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()_+{}|:\"\ue00e<>?|",
      u"\u0105 \u0107 \u0119      \u0142 \u0144\u00f3   \u015b \u20ac  \u017a \u017c",
      u"\u0104 \u0106 \u0118      \u0141 \u0143\u00d3   \u015a    \u0179 \u017b",
      u',' },
    // Czech.
    { u"abcdefghijklmnopqrstuvwxzy+\u011b\u0161\u010d\u0159\u017e\u00fd\u00e1\u00ed\u00e9=\ue007\u00fa)\ue005\u016f\u00a7;,.-\\",
      u"ABCDEFGHIJKLMNOPQRSTUVWXZY1234567890%\ue009/('\"!\ue006?:_|",
      u" {&\u0110\u20ac[]   \u0142\u0141 }  \\ \u0111  @|#  ~\ue009\ue001\ue00a\ue006\ue00c\ue002\ue00b\ue007\ue00d\ue005\ue008\u00f7\u00d7\u00a4$\u00df <>*",
      u"",
      u',' },
    // Hungarian.
    { u"abcdefghijklmnopqrstuvwxzy123456789\u00f6\u00fc\u00f3\u0151\u00fa\u0171\u00e9\u00e10,.-\u00ed",
      u"ABCDEFGHIJKLMNOPQRSTUVWXZY'\"+!%/=()\u00d6\u00dc\u00d3\u0150\u00da\u0170\u00c9\u00c1\u00a7?:_\u00cd",
      u"\u00e4{&\u0110\u00c4[] \u00cd\u00ed\u0142\u0141<}  \\ \u0111 \u20ac@|# >~\ue009\ue001\ue00a\ue006\ue00c`\ue00b\ue007\ue00d\ue005\ue008\u00f7\u00d7\u00a4$\u00df ;>*<",
      u"",
      u',' },
    // Turkish Q.
    { u"abcdefgh\u0131jklmnopqrstuvwxyz1234567890*-\u011f\u00fc,\u015fi\"\u00f6\u00e7.<",
      u"ABCDEFGHIJKLMNOPQRSTUVWXYZ!'\ue001+%&/()=?_\u011e\u00dc;\u015e\u0130\u00e9\u00d6\u00c7:>",
      u"\u00e6   \u20ac   i       @ \u00df\u20ba      >\u00a3#$\u00bd {[]}\\|\ue005\ue003\ue002\ue007 <   |",
      u"\u00c6       \u0130",
      u',' },
};

// clang-format on

static_assert(std::size(kLayouts) == static_cast<size_t>(KeyboardLayout::Turkish) + 1);
static_assert(std::size(kAccented) == std::size(kDeadKeys) - 1);

constexpr uint8_t kUsageA = 0x04;
constexpr uint8_t kUsage1 = 0x1E;
constexpr uint8_t kUsage0 = 0x27;
constexpr uint8_t kUsageMinus = 0x2D;
constexpr uint8_t kUsageBackslash = 0x31;
constexpr uint8_t kUsageSlash = 0x38;
constexpr uint8_t kUsagePadDivide = 0x54;
constexpr uint8_t kUsagePadEnter = 0x58;
constexpr uint8_t kUsagePadDot = 0x63;

const Layout& Of(KeyboardLayout layout)
{
    const auto index = static_cast<size_t>(layout);
    return kLayouts[index < std::size(kLayouts) ? index : 0];
}

// Where a key is in a Layout, or -1.
int PlaceOf(uint8_t usage)
{
    if (usage >= kUsageA && usage <= kUsage0)
    {
        return usage - kUsageA;
    }
    if (usage >= kUsageMinus && usage <= kUsageSlash)
    {
        // An ANSI keyboard's backslash and the ISO key in its place have a
        // usage each, and type the same.
        const int place = kUsage0 - kUsageA + 1 + usage - kUsageMinus;
        return usage > kUsageBackslash ? place - 1 : place;
    }
    switch (usage)
    {
        case 0x64: return 47;
        case 0x87: return 48;
        default: return -1;
    }
}

char16_t At(std::u16string_view level, int place)
{
    if (place < 0 || static_cast<size_t>(place) >= level.size() || level[place] == u' ')
    {
        return 0;
    }
    return level[place];
}

// A letter's capital, or a capital's small letter; anything else as it is.
char16_t OtherCase(char16_t c)
{
    if ((c >= u'a' && c <= u'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7))
    {
        return c - 0x20;
    }
    if ((c >= u'A' && c <= u'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7))
    {
        return c + 0x20;
    }
    switch (c)
    {
        case 0x0130: return u'i';
        case 0x0131: return u'I';
        case 0x0138:
        case 0x0149:
        case 0x017F: return c;
        case 0x0178: return 0x00FF;
        case 0x00FF: return 0x0178;
        default: break;
    }
    // Latin Extended-A has them in pairs, the capital first.
    if (c >= 0x0100 && c <= 0x017E)
    {
        const bool capitalIsOdd = (c >= 0x0139 && c <= 0x0148) || c >= 0x0179;
        return ((c & 1) != 0) == capitalIsOdd ? c + 1 : c - 1;
    }
    return c;
}

char16_t WithCapsLock(char16_t c, char16_t otherLevel)
{
    // The key's own pair first: a Turkish i goes with a dotted capital.
    return OtherCase(otherLevel) == c ? otherLevel : OtherCase(c);
}

}  // namespace

namespace KeyboardLayouts
{

TypedKey Type(KeyboardLayout layout, uint8_t usage, bool shift, bool altGr, bool capsLock)
{
    if (usage == 0x2C)
    {
        return { .character = ' ' };
    }
    const Layout& keys = Of(layout);
    // The number pad, as with Num Lock on.
    if (usage == kUsagePadDot)
    {
        return { .character = keys.padPoint };
    }
    if (usage >= kUsagePadDivide && usage < kUsagePadDot && usage != kUsagePadEnter)
    {
        return { .character = static_cast<uint8_t>("/*-+ 1234567890"[usage - kUsagePadDivide]) };
    }

    const int place = PlaceOf(usage);
    const char16_t low = At(altGr ? keys.altGr : keys.plain, place);
    const char16_t high = At(altGr ? keys.shiftAltGr : keys.shift, place);
    char16_t typed = shift ? high : low;
    if (typed >= kFirstDeadKey)
    {
        const auto index = static_cast<uint8_t>(typed - kFirstDeadKey);
        return { .character = kDeadKeys[index], .accent = static_cast<uint8_t>(index + 1) };
    }
    if (capsLock)
    {
        typed = WithCapsLock(typed, shift ? low : high);
    }
    return { .character = typed };
}

uint32_t KeyFor(KeyboardLayout layout, uint8_t usage)
{
    switch (usage)
    {
        case 0x28:
        case kUsagePadEnter: return Keys::Enter;
        case 0x29: return Keys::Esc;
        case 0x2A: return Keys::Backspace;
        case 0x2B: return Keys::Tab;
        case 0x4C: return Keys::Delete;
        case 0x4F: return Keys::Right;
        case 0x50: return Keys::Left;
        case 0x51: return Keys::Down;
        case 0x52: return Keys::Up;
        default: break;
    }
    uint32_t key = Type(layout, usage, false, false, false).character;
    if (usage >= kUsage1 && usage <= kUsage0 && (key < '0' || key > '9'))
    {
        const uint32_t shifted = Type(layout, usage, true, false, false).character;
        if (shifted >= '0' && shifted <= '9')
        {
            key = shifted;
        }
    }
    return key < 127 ? key : 0;
}

uint32_t AccentedLetter(uint8_t accent, uint32_t letter)
{
    if (accent == 0 || accent > std::size(kAccented))
    {
        return 0;
    }
    const std::u16string_view pairs = kAccented[accent - 1];
    for (size_t i = 0; i + 1 < pairs.size(); i += 2)
    {
        if (pairs[i] == letter)
        {
            return pairs[i + 1];
        }
    }
    return 0;
}

bool HasAltGr(KeyboardLayout layout)
{
    return !Of(layout).altGr.empty();
}

}  // namespace KeyboardLayouts

}  // namespace DekiInput
