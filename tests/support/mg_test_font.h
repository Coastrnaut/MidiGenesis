// Fixed test font of the GUI test programs off Windows (MAC-TEST-026 cause B, fix round F5, 2026-12-07; reversible
// lead decision). Included by mg_test_main.h only when QT_GUI_LIB is defined and _WIN32 is not; Windows never compiles
// this file, so Windows test runs keep the platform default and stay byte-identical. No product code uses it.
//
// Why a generated font: on Windows the offscreen platform has no font database, so every QtTest program lays out with
// Qt's box font engine (QFontEngineBox): every glyph is a square of the pixel size, ascent = pixel size, descent and
// leading 0. With the 96-dpi attribute the default "Sans Serif" 9 pt is 12 px, so each character is 12x12 px. The layout
// tests (minimum window size, dock widths, the dock fold of StudioShell::fitToWindow) were written against those
// metrics. The box engine draws each glyph as a hollow square, a 1-px outline from pixel 2 to pixel size-3 (its
// alpha map), not a filled one; the font draws the same outline (chore F6-4), so pixel-reading tests such as
// test_contrast_audit see thin glyph strokes on the control face, as on Windows, instead of solid blocks. On macOS and Linux the offscreen platform uses the real font database ("Sans Serif" resolves to
// .AppleSystemUIFont on macOS, DejaVu or Ubuntu on stock Linux), so heights and widths differ and the right docks fold
// by design. The same box metrics are reproduced here with a TrueType font built in memory: unitsPerEm 1200 (100 units
// are 1 px at 12 px), advance 1200, ascender 1200, descender 0, line gap 200 (the box engine's 2 px leading at 12 px);
// every glyph is the box engine's outline, an outer square 200..1000 minus an inner square 300..900 (pixels 2..9 at
// 12 px, 1 px wide), covering U+0020..U+2FFF
// (Latin, Greek, Cyrillic, punctuation, arrows, math, shapes, symbols, dingbats). It is registered as an application
// font (process-local, never installed) and set as the application font at 12 px. If the platform refuses it, a fixed
// family list (Arial on macOS; Liberation Sans or Arimo, metric-compatible with it, on Linux) is used at 12 px, and when
// none exists the default stays.
#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtGui/QFont>
#include <QtGui/QFontDatabase>
#include <QtGui/QFontInfo>
#include <QtGui/QGuiApplication>
#include <cstdint>
#include <string>
#include <vector>

namespace mg::test {

inline constexpr int kFixedTestFontPixelSize = 12;              // Windows offscreen: "Sans Serif" 9 pt at 96 dpi
inline constexpr double kFixedTestFontPointSize = 9.0;
inline constexpr char kFixedTestFontFamily[] = "MidiGenesis Test Box";

namespace detail {

class FontWriter {
public:
    std::string bytes;
    void u8(unsigned v) { bytes.push_back(static_cast<char>(v & 0xFF)); }
    void u16(unsigned v) { u8(v >> 8); u8(v); }
    void s16(int v) { u16(static_cast<unsigned>(v) & 0xFFFF); }
    void u32(std::uint32_t v) { u16(v >> 16); u16(v & 0xFFFF); }
    void tag(const char* t) { bytes.append(t, 4); }
    void zeros(std::size_t n) { bytes.append(n, '\0'); }
};

inline std::uint32_t tableChecksum(const std::string& t) {
    std::uint32_t sum = 0;
    for (std::size_t i = 0; i < t.size(); i += 4) {
        std::uint32_t word = 0;
        for (std::size_t k = 0; k < 4; ++k)
            word = (word << 8) | (i + k < t.size() ? static_cast<unsigned char>(t[i + k]) : 0u);
        sum += word;
    }
    return sum;
}

// The box font as TrueType bytes (see the file comment).
inline QByteArray boxFontData() {
    constexpr unsigned kEm = 1200, kFirst = 0x20, kLast = 0x2FFF;
    constexpr int kGap = 200;  // leading 2 px at 12 px, as the box engine reports (line spacing 14)
    constexpr int kIn = 200, kOut = 1000, kLine = 100;       // outline 200..1000, 1 px (100 units) wide at 12 px
    constexpr unsigned kGlyphs = 1 + (kLast - kFirst + 1);  // .notdef + one glyph per mapped code point
    constexpr unsigned kGlyphBytes = 56;                     // two contours of 4 points, a multiple of 4 bytes

    FontWriter glyf;  // the same outline for every glyph (the box engine draws a box for every glyph too)
    for (unsigned g = 0; g < kGlyphs; ++g) {
        glyf.s16(2);                                              // numberOfContours
        glyf.s16(kIn); glyf.s16(kIn); glyf.s16(kOut); glyf.s16(kOut);  // xMin yMin xMax yMax
        glyf.u16(3); glyf.u16(7);                                 // endPtsOfContours
        glyf.u16(0);                                              // instructionLength
        for (int p = 0; p < 8; ++p) glyf.u8(0x01);                // on-curve, 16-bit deltas
        // Outer square clockwise (200,200) (200,1000) (1000,1000) (1000,200); inner square counter-clockwise
        // (300,300) (900,300) (900,900) (300,900), so the inside is left empty.
        constexpr int kSide = kOut - kIn, kInner = kSide - 2 * kLine;
        glyf.s16(kIn); glyf.s16(0); glyf.s16(kSide); glyf.s16(0);                                   // x deltas, outer
        glyf.s16(kLine - kSide); glyf.s16(kInner); glyf.s16(0); glyf.s16(-kInner);                  // x deltas, inner
        glyf.s16(kIn); glyf.s16(kSide); glyf.s16(0); glyf.s16(-kSide);                              // y deltas, outer
        glyf.s16(kLine); glyf.s16(0); glyf.s16(kInner); glyf.s16(0);                                // y deltas, inner
    }
    FontWriter loca;  // long offsets
    for (unsigned g = 0; g <= kGlyphs; ++g) loca.u32(g * kGlyphBytes);

    FontWriter head;
    head.u32(0x00010000); head.u32(0x00010000); head.u32(0);  // version, fontRevision, checkSumAdjustment (set below)
    head.u32(0x5F0F3CF5); head.u16(0x000B); head.u16(kEm);   // magic, flags, unitsPerEm
    head.zeros(16);                                           // created, modified
    head.s16(kIn); head.s16(kIn); head.s16(kOut); head.s16(kOut);  // bounding box
    head.u16(0); head.u16(6); head.s16(2); head.s16(1); head.s16(0);  // macStyle, lowestRecPPEM, direction, long loca, 0

    FontWriter hhea;
    hhea.u32(0x00010000); hhea.s16(kEm); hhea.s16(0); hhea.s16(kGap);  // ascender 1200, descender 0, lineGap
    hhea.u16(kEm); hhea.s16(kIn); hhea.s16(kEm - kOut); hhea.s16(kOut);  // advanceWidthMax, minLSB, minRSB, xMaxExtent
    hhea.s16(1); hhea.s16(0); hhea.s16(0); hhea.zeros(8);           // caret rise/run/offset, reserved
    hhea.s16(0); hhea.u16(1);                                       // metricDataFormat, numberOfHMetrics

    FontWriter hmtx;  // one long metric (advance 1200), then the left side bearings (200, = xMin) of the other glyphs
    hmtx.u16(kEm); hmtx.s16(kIn);
    for (unsigned g = 1; g < kGlyphs; ++g) hmtx.s16(kIn);

    FontWriter maxp;
    maxp.u32(0x00010000); maxp.u16(kGlyphs); maxp.u16(8); maxp.u16(2);  // version 1.0, numGlyphs, points, contours
    maxp.u16(0); maxp.u16(0); maxp.u16(2);                              // composite points/contours, zones
    maxp.zeros(16);                                                     // twilight .. component depth

    FontWriter os2;  // version 4
    os2.u16(4); os2.s16(kEm); os2.u16(400); os2.u16(5); os2.u16(0);  // version, xAvgCharWidth, weight, width, fsType
    os2.s16(600); os2.s16(600); os2.s16(0); os2.s16(120);            // subscript
    os2.s16(600); os2.s16(600); os2.s16(0); os2.s16(600);            // superscript
    os2.s16(60); os2.s16(360); os2.s16(0);                           // strikeout size/position, family class
    os2.zeros(10);                                                   // panose
    os2.u32(0x8000000Fu);  // Basic Latin, Latin-1, Latin Extended-A/B, General Punctuation
    os2.u32((1u << 5) | (1u << 6) | (1u << 11) | (1u << 13) | (1u << 14) | (1u << 15));  // arrows .. dingbats
    os2.u32(0); os2.u32(0);
    os2.tag("NONE"); os2.u16(0x00C0); os2.u16(kFirst); os2.u16(kLast);  // vendor, REGULAR|USE_TYPO_METRICS, range
    os2.s16(kEm); os2.s16(0); os2.s16(kGap);                            // typo ascender, descender, line gap
    os2.u16(kEm); os2.u16(0);                                           // win ascent, win descent
    os2.u32(1); os2.u32(0);                                             // code pages: Latin 1
    os2.s16(600); os2.s16(kEm); os2.u16(0); os2.u16(0x20); os2.u16(1);  // xHeight, capHeight, default, break, context

    FontWriter cmap;  // format 4, one range plus the 0xFFFF end segment; same subtable for Unicode and Windows BMP
    cmap.u16(0); cmap.u16(2);
    cmap.u16(0); cmap.u16(3); cmap.u32(4 + 2 * 8);
    cmap.u16(3); cmap.u16(1); cmap.u32(4 + 2 * 8);
    cmap.u16(4); cmap.u16(32); cmap.u16(0);       // format, length, language
    cmap.u16(4); cmap.u16(4); cmap.u16(1); cmap.u16(0);  // segCountX2, searchRange, entrySelector, rangeShift
    cmap.u16(kLast); cmap.u16(0xFFFF); cmap.u16(0);      // endCode[], reservedPad
    cmap.u16(kFirst); cmap.u16(0xFFFF);                  // startCode[]
    cmap.u16((1u - kFirst) & 0xFFFF); cmap.u16(1);       // idDelta[]: glyph = code - 0x1F; 0xFFFF -> 0
    cmap.u16(0); cmap.u16(0);                            // idRangeOffset[]

    FontWriter name;  // Windows platform, US English, UTF-16BE
    const char* const strings[][2] = {{"1", kFixedTestFontFamily},
                                      {"2", "Regular"},
                                      {"3", "MidiGenesis Test Box Regular"},
                                      {"4", kFixedTestFontFamily},
                                      {"5", "Version 1.0"},
                                      {"6", "MidiGenesisTestBox"}};
    constexpr unsigned kNames = sizeof(strings) / sizeof(strings[0]);
    name.u16(0); name.u16(kNames); name.u16(6 + 12 * kNames);
    FontWriter storage;
    for (const auto& s : strings) {
        const std::string text = s[1];
        name.u16(3); name.u16(1); name.u16(0x0409); name.u16(static_cast<unsigned>(s[0][0] - '0'));
        name.u16(static_cast<unsigned>(2 * text.size())); name.u16(static_cast<unsigned>(storage.bytes.size()));
        for (const char c : text) storage.u16(static_cast<unsigned char>(c));
    }
    name.bytes += storage.bytes;

    FontWriter post;  // version 3: no glyph names
    post.u32(0x00030000); post.u32(0); post.s16(-120); post.s16(60); post.u32(1); post.zeros(16);

    struct Table { const char* tag; std::string data; };
    std::vector<Table> tables{{"OS/2", os2.bytes}, {"cmap", cmap.bytes}, {"glyf", glyf.bytes}, {"head", head.bytes},
                              {"hhea", hhea.bytes}, {"hmtx", hmtx.bytes}, {"loca", loca.bytes}, {"maxp", maxp.bytes},
                              {"name", name.bytes}, {"post", post.bytes}};  // sorted by tag
    FontWriter font;
    const unsigned n = static_cast<unsigned>(tables.size());  // 10: searchRange 128, entrySelector 3
    font.u32(0x00010000); font.u16(n); font.u16(128); font.u16(3); font.u16(n * 16 - 128);
    std::uint32_t offset = 12 + 16 * n;
    std::size_t headOffset = 0;
    for (const Table& t : tables) {
        font.tag(t.tag); font.u32(tableChecksum(t.data)); font.u32(offset); font.u32(static_cast<std::uint32_t>(t.data.size()));
        if (std::string(t.tag) == "head") headOffset = offset;
        offset += static_cast<std::uint32_t>((t.data.size() + 3) & ~std::size_t{3});
    }
    for (const Table& t : tables) {
        font.bytes += t.data;
        font.zeros(((t.data.size() + 3) & ~std::size_t{3}) - t.data.size());
    }
    const std::uint32_t adjustment = 0xB1B0AFBAu - tableChecksum(font.bytes);
    for (int k = 0; k < 4; ++k) font.bytes[headOffset + 8 + k] = static_cast<char>((adjustment >> (24 - 8 * k)) & 0xFF);
    return QByteArray(font.bytes.data(), static_cast<qsizetype>(font.bytes.size()));
}

}  // namespace detail

// Sets the fixed test font as the application font (call after the application object exists). Returns the family
// in use, or an empty string when the default font stays.
inline QString applyFixedTestFont() {
    QString family;
    const int id = QFontDatabase::addApplicationFontFromData(detail::boxFontData());
    if (id >= 0) {
        const QStringList families = QFontDatabase::applicationFontFamilies(id);
        if (!families.isEmpty()) family = families.front();
    }
    if (family.isEmpty()) {
        const QStringList available = QFontDatabase::families();
        for (const char* candidate : {"Arial", "Liberation Sans", "Arimo", "Helvetica"})
            if (available.contains(QString::fromLatin1(candidate), Qt::CaseInsensitive)) {
                family = QString::fromLatin1(candidate);
                break;
            }
    }
    if (family.isEmpty()) return family;
    // A point size, not a pixel size: the studio's text scale (and its tests) scale the application font's point size.
    // 9 pt is 12 px at the 96-dpi attribute the test mains set; at another logical dpi the size is corrected to 12 px.
    QFont font(family);
    // Chore F6-6: no antialiasing, as the box engine (its alpha map is 0 or 255). With antialiasing a widget grab
    // (an opaque pixmap, so subpixel antialiasing with colour fringes) and a direct paint into an ARGB32 image
    // (greyscale antialiasing) drew the same text differently, and the raster tests compare exactly those two.
    font.setStyleStrategy(QFont::NoAntialias);
    font.setPointSizeF(kFixedTestFontPointSize);
    const int px = QFontInfo(font).pixelSize();
    if (px > 0 && px != kFixedTestFontPixelSize) font.setPointSizeF(kFixedTestFontPointSize * kFixedTestFontPixelSize / px);
    QGuiApplication::setFont(font);
    return family;
}

}  // namespace mg::test
