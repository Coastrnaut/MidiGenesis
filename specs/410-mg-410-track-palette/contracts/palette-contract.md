# Contract: track palette (MG-410)

```cpp
namespace mg::roll {
enum class Theme : std::uint8_t { Light, Dark, HighContrast };
enum class Cvd : std::uint8_t { Normal, Protan, Deutan, Tritan };
std::string_view themeName(Theme);
Result<Rgba> parseHexColor(std::string_view);           // "#RRGGBB"
double relativeLuminance(Rgba); double contrastRatio(Rgba, Rgba);
std::array<double, 3> labView(Rgba, Cvd); double deltaE(const std::array<double,3>&, const std::array<double,3>&);

class TrackPalette {
 public:
  static Result<TrackPalette> fromTokens(const Json& tokens);   // pianoroll.tokens_malformed
  static const TrackPalette& builtin();                         // embedded docs/round3/design/tokens.json
  static std::string_view embeddedTokens();
  const std::vector<Rgba>& colors(Theme) const;
  const std::vector<FillPattern>& patterns() const;
  Rgba themeColor(Theme, std::string_view token) const;        // canvas, canvasAlt, text, gridBar, textDisabled, focus
};
struct TrackStyle { Rgba color; FillPattern pattern; std::string label; bool custom; bool customRejected; double customRatio; };
TrackStyle trackStyle(const TrackPalette&, StableId trackId, Theme, const TrackLayer* layer = nullptr);
Status checkCustomColor(const TrackPalette&, Rgba, Theme, double* ratio = nullptr);   // pianoroll.color_low_contrast
struct PaletteReport { double minContrast; std::array<double,4> minDeltaE; };
PaletteReport paletteReport(const TrackPalette&, Theme);

enum NoteState : std::uint32_t { kContext = 1, kLocked = 2, kSelected = 4, kProposedAdd = 8, kProposedRemove = 16 };
struct NoteCues { Outline outline; std::optional<FillPattern> overlay; std::string text; };
NoteCues cuesFor(std::uint32_t states, std::string_view trackLabel);
Rgba labelInk(Rgba displayedFill);                              // black or white, higher contrast
Rgba blend(Rgba over, Rgba under);                             // source-over with over.a
RenderTheme makeRenderTheme(const TrackPalette&, Theme, const TrackLayerModel* layers = nullptr);
}
```

Draw-list additions (MG-407 contract extension): `RenderTheme::noteLabel(const NoteItem&, bool active) -> string`,
`RenderTheme::labelInk(Rgba fill) -> Rgba`, `RenderTheme::labelMinWidth = 24`, `labelMinRowHeight = 8`; labels are
`TextCmd`s in the Label layer at (x0 + 2, y0), batched by ink colour.

Checker dump (`pianoroll_palette_check --dump`): JSON with per theme the colours, contrast to each canvas, Lab per
view, minimum ΔE per view with pair, and `track_style` for IDs 0..10000; compared by
`tests/scripts/pianoroll_palette_oracle.py` against `scripts/design_tokens.py`.
