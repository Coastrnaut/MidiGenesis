#pragma once
// Layered piano roll: accessible track palette from the MG-312 design tokens (MG-410). Qt-free, part of mg_core.
// The colour values live only in resources/design/tokens.json; the build embeds that file and this module parses it.
// Rule (tokens.trackPalette.rule): colour index = track ID mod 12, pattern index = (ID div 12) mod 4, label = ID.
// Contrast: WCAG 2.2 relative luminance and ratio. Colour vision: Machado et al. (2009) severity 1.0 on linearised
// sRGB, CIELAB D65, delta E 1976 - the same formulas as `mg_repo_check design-tokens` (the reference checker).
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/layers.h"

namespace mg::roll {

enum class Theme : std::uint8_t { Light, Dark, HighContrast };
enum class Cvd : std::uint8_t { Normal, Protan, Deutan, Tritan };

inline constexpr double kPaletteMinContrast = 3.0;   // palette and custom colours vs roll canvases
inline constexpr double kPaletteMinDeltaE = 15.0;    // pairwise, every simulated view
inline constexpr double kLabelMinContrast = 4.5;     // label ink vs displayed note fill

std::string_view themeName(Theme t);  // "light", "dark", "high-contrast"
Result<Rgba> parseHexColor(std::string_view s);  // "#RRGGBB"
std::string toHex(Rgba c);                       // "#RRGGBB" upper case
double relativeLuminance(Rgba c);
double contrastRatio(Rgba a, Rgba b);
std::array<double, 3> labView(Rgba c, Cvd view);
double deltaE(const std::array<double, 3>& a, const std::array<double, 3>& b);

class TrackPalette {
public:
    // Errors: pianoroll.tokens_malformed (missing/short palettes, bad hex, missing canvas or theme colours, bad patterns).
    static Result<TrackPalette> fromTokens(const Json& tokens);
    static const TrackPalette& builtin();         // parsed once from the embedded token file (throws only if the build embedded a broken file)
    static std::string_view embeddedTokens();     // raw bytes of resources/design/tokens.json as built

    const std::vector<Rgba>& colors(Theme t) const;  // 12 colours; high contrast uses the palette named by tokens
    const std::vector<FillPattern>& patterns() const { return patterns_; }
    // Theme colour token used by the roll: canvas, canvasAlt, text, gridBar, textDisabled, focus.
    Rgba themeColor(Theme t, std::string_view token) const;

private:
    std::vector<Rgba> light_, dark_;
    bool hcUsesDark_ = true;
    std::vector<FillPattern> patterns_;
    std::array<std::array<Rgba, 6>, 3> theme_{};
};

struct TrackStyle {
    Rgba color{};
    FillPattern pattern = FillPattern::Solid;
    std::string label;            // track number (stable ID in decimal)
    bool custom = false;          // a custom colour was applied
    bool customRejected = false;  // a custom colour exists but fails contrast in this theme (palette colour used)
    double customRatio = 0.0;     // lowest measured contrast of the custom colour vs the theme's canvases
};

TrackStyle trackStyle(const TrackPalette& p, StableId trackId, Theme t, const TrackLayer* layer = nullptr);
// Errors: pianoroll.color_low_contrast (ratio < 3 against canvas or canvasAlt of the theme).
Status checkCustomColor(const TrackPalette& p, Rgba c, Theme t, double* ratio = nullptr);

struct PaletteReport {
    double minContrast = 0.0;               // lowest palette colour vs canvas/canvasAlt
    std::array<double, 4> minDeltaE{};      // per Cvd view
    std::array<std::array<int, 2>, 4> worstPair{};
};
PaletteReport paletteReport(const TrackPalette& p, Theme t);

// Note states for non-colour cues.
enum NoteState : std::uint32_t { kContext = 1, kLocked = 2, kSelected = 4, kProposedAdd = 8, kProposedRemove = 16 };
struct NoteCues {
    Outline outline = Outline::None;
    std::optional<FillPattern> overlay;
    std::string text;
    bool operator==(const NoteCues&) const = default;
};
// Selected -> Thick; else Locked or Proposed -> Dashed; else Context -> Thin; else None.
// Text = badges ("L" locked, "+" proposed addition, "x" proposed removal) + label; label in parentheses for context.
NoteCues cuesFor(std::uint32_t states, std::string_view trackLabel);

Rgba labelInk(Rgba displayedFill);  // black or white, whichever contrasts more
inline Rgba blend(Rgba over, Rgba under) { return blendOver(over, under); }  // source-over onto an opaque colour

// Render theme for the MG-407 draw list: token canvas/grid/text/focus colours, track colours (custom when accepted),
// track patterns, outline cues and labels. `layers` may be null (no custom colours).
RenderTheme makeRenderTheme(const TrackPalette& p, Theme t, const TrackLayerModel* layers = nullptr);

// MG-1558: the four colour pairs the operating system's high-contrast theme defines for content and selection.
struct SystemContrastPairs {
    Rgba window{}, windowText{}, highlight{}, highlightedText{};
    bool operator==(const SystemContrastPairs&) const = default;
};
// `base` drawn in the system pairs: background and rowAlt = window; text, gridBar and gridBeat = windowText; selection
// (selected-note outline, lasso, previews, playhead and loop band) = highlight. Each colour is made opaque. Track
// colours, note styles, labels, label ink and ghost settings are unchanged.
RenderTheme withSystemContrast(RenderTheme base, const SystemContrastPairs& pairs);

}  // namespace mg::roll
