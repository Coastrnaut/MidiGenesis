// Layered piano roll accessible track palette (MG-410). Qt-free. Values come only from the embedded MG-312 tokens.
// Formulas mirror `mg_repo_check design-tokens` (WCAG 2.2 contrast; Machado et al. 2009 severity 1.0; CIELAB D65; dE76).
#include "midigenesis/pianoroll/palette.h"

#include <optional>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <stdexcept>

namespace mg::roll {

namespace detail {
extern const unsigned char kDesignTokens[];
extern const std::size_t kDesignTokensSize;
}  // namespace detail

namespace {

constexpr const char* kThemeTokens[6] = {"canvas", "canvasAlt", "text", "gridBar", "textDisabled", "focus"};
constexpr double kMachado[3][3][3] = {
    {{0.152286, 1.052583, -0.204868}, {0.114503, 0.786281, 0.099216}, {-0.003882, -0.048116, 1.051998}},  // protan
    {{0.367322, 0.860646, -0.227968}, {0.280085, 0.672501, 0.047413}, {-0.011820, 0.042940, 0.968881}},  // deutan
    {{1.255528, -0.076749, -0.178779}, {-0.078411, 0.930809, 0.147602}, {0.004733, 0.691367, 0.303900}},  // tritan
};

double lin(std::uint8_t c8) {
    const double c = c8 / 255.0;
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

std::array<double, 3> lab(double r, double g, double b) {
    const double x = 0.4124 * r + 0.3576 * g + 0.1805 * b;
    const double y = 0.2126 * r + 0.7152 * g + 0.0722 * b;
    const double z = 0.0193 * r + 0.1192 * g + 0.9505 * b;
    auto f = [](double t) { return t > 216.0 / 24389.0 ? std::pow(t, 1.0 / 3.0) : (24389.0 / 27.0 * t + 16.0) / 116.0; };
    const double fx = f(x / 0.95047), fy = f(y / 1.0), fz = f(z / 1.08883);
    return {116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz)};
}

int themeIndex(Theme t) { return int(t); }

Result<FillPattern> patternFromName(const std::string& s) {
    if (s == "solid") return FillPattern::Solid;
    if (s == "diagonal") return FillPattern::Diagonal;
    if (s == "dots") return FillPattern::Dots;
    if (s == "cross-hatch") return FillPattern::CrossHatch;
    return Result<FillPattern>::fail("pianoroll.tokens_malformed", "unknown pattern '" + s + "'");
}

Error tokensError(const std::string& why) { return Error{"pianoroll.tokens_malformed", why}; }

Result<std::vector<Rgba>> palette(const Json& arr, const char* name) {
    if (!arr.isArray() || arr.asArray().size() != 12) return tokensError(std::string("trackPalette.") + name + " needs 12 colours");
    std::vector<Rgba> out;
    for (const auto& c : arr.asArray()) {
        auto rgba = parseHexColor(c.asString());
        if (!rgba.ok()) return tokensError(std::string("trackPalette.") + name + ": " + rgba.error().message);
        out.push_back(rgba.value());
    }
    return out;
}

}  // namespace

std::string_view themeName(Theme t) {
    switch (t) {
        case Theme::Light: return "light";
        case Theme::Dark: return "dark";
        case Theme::HighContrast: return "high-contrast";
    }
    return "light";
}

Result<Rgba> parseHexColor(std::string_view s) {
    if (!isHexColor(s)) return Result<Rgba>::fail("pianoroll.color_malformed", "colour must be #RRGGBB");
    auto nib = [](char c) { return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10; };
    auto byte = [&](std::size_t i) { return std::uint8_t(nib(s[i]) * 16 + nib(s[i + 1])); };
    return Rgba{byte(1), byte(3), byte(5), 255};
}

std::string toHex(Rgba c) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "#%02X%02X%02X", c.r, c.g, c.b);
    return buf;
}

double relativeLuminance(Rgba c) { return 0.2126 * lin(c.r) + 0.7152 * lin(c.g) + 0.0722 * lin(c.b); }

double contrastRatio(Rgba a, Rgba b) {
    const double la = relativeLuminance(a), lb = relativeLuminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

std::array<double, 3> labView(Rgba c, Cvd view) {
    double v[3] = {lin(c.r), lin(c.g), lin(c.b)};
    if (view != Cvd::Normal) {
        const auto& m = kMachado[int(view) - 1];
        double o[3];
        for (int i = 0; i < 3; ++i) o[i] = std::min(1.0, std::max(0.0, m[i][0] * v[0] + m[i][1] * v[1] + m[i][2] * v[2]));
        v[0] = o[0];
        v[1] = o[1];
        v[2] = o[2];
    }
    return lab(v[0], v[1], v[2]);
}

double deltaE(const std::array<double, 3>& a, const std::array<double, 3>& b) {
    const double d0 = a[0] - b[0], d1 = a[1] - b[1], d2 = a[2] - b[2];
    return std::pow(d0 * d0 + d1 * d1 + d2 * d2, 0.5);
}

Result<TrackPalette> TrackPalette::fromTokens(const Json& tokens) {
    if (!tokens.isObject()) return tokensError("token document must be an object");
    const Json& tp = tokens["trackPalette"];
    if (!tp.isObject()) return tokensError("trackPalette missing");
    TrackPalette p;
    auto light = palette(tp["light"], "light");
    if (!light.ok()) return light.error();
    auto dark = palette(tp["dark"], "dark");
    if (!dark.ok()) return dark.error();
    p.light_ = light.value();
    p.dark_ = dark.value();
    const std::string hc = tp["highContrast"].asString();
    if (hc != "light" && hc != "dark") return tokensError("trackPalette.highContrast must name light or dark");
    p.hcUsesDark_ = hc == "dark";
    if (!tp["patterns"].isArray() || tp["patterns"].asArray().size() != 4) return tokensError("trackPalette.patterns needs 4 entries");
    for (const auto& n : tp["patterns"].asArray()) {
        auto pat = patternFromName(n.asString());
        if (!pat.ok()) return pat.error();
        p.patterns_.push_back(pat.value());
    }
    for (Theme t : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        const Json& colors = tokens["themes"][std::string(themeName(t))]["colors"];
        if (!colors.isObject()) return tokensError("themes." + std::string(themeName(t)) + ".colors missing");
        for (int k = 0; k < 6; ++k) {
            auto c = parseHexColor(colors[kThemeTokens[k]].asString());
            if (!c.ok()) return tokensError("theme colour " + std::string(themeName(t)) + "." + kThemeTokens[k] + " missing or malformed");
            p.theme_[std::size_t(themeIndex(t))][std::size_t(k)] = c.value();
        }
    }
    return p;
}

std::string_view TrackPalette::embeddedTokens() {
    return {reinterpret_cast<const char*>(detail::kDesignTokens), detail::kDesignTokensSize};
}

const TrackPalette& TrackPalette::builtin() {
    static const TrackPalette p = [] {
        auto doc = Json::parse(embeddedTokens());
        if (!doc.ok()) throw std::logic_error("embedded design tokens do not parse: " + doc.error().message);
        auto pal = fromTokens(doc.value());
        if (!pal.ok()) throw std::logic_error("embedded design tokens: " + pal.error().message);
        return pal.value();
    }();
    return p;
}

const std::vector<Rgba>& TrackPalette::colors(Theme t) const {
    if (t == Theme::Light) return light_;
    if (t == Theme::Dark) return dark_;
    return hcUsesDark_ ? dark_ : light_;
}

Rgba TrackPalette::themeColor(Theme t, std::string_view token) const {
    for (int k = 0; k < 6; ++k)
        if (token == kThemeTokens[k]) return theme_[std::size_t(themeIndex(t))][std::size_t(k)];
    throw std::invalid_argument("unknown theme colour token");
}

Status checkCustomColor(const TrackPalette& p, Rgba c, Theme t, double* ratio) {
    const double r = std::min(contrastRatio(c, p.themeColor(t, "canvas")), contrastRatio(c, p.themeColor(t, "canvasAlt")));
    if (ratio) *ratio = r;
    if (r < kPaletteMinContrast) {
        char buf[160];
        std::snprintf(buf, sizeof buf, "custom colour %s has %.2f:1 against the %s roll; at least 3:1 is needed, the palette colour is used",
                      toHex(c).c_str(), r, std::string(themeName(t)).c_str());
        return Status::fail("pianoroll.color_low_contrast", buf);
    }
    return okStatus();
}

TrackStyle trackStyle(const TrackPalette& p, StableId trackId, Theme t, const TrackLayer* layer) {
    TrackStyle s;
    const auto& pal = p.colors(t);
    s.color = pal[std::size_t(trackId % pal.size())];
    s.pattern = p.patterns()[std::size_t((trackId / pal.size()) % p.patterns().size())];
    s.label = std::to_string(trackId);
    if (layer && layer->color) {
        auto c = parseHexColor(*layer->color);
        if (c.ok()) {
            double ratio = 0;
            if (checkCustomColor(p, c.value(), t, &ratio).ok()) {
                s.color = c.value();
                s.custom = true;
            } else {
                s.customRejected = true;
            }
            s.customRatio = ratio;
        }
    }
    return s;
}

PaletteReport paletteReport(const TrackPalette& p, Theme t) {
    PaletteReport r;
    const auto& pal = p.colors(t);
    r.minContrast = 1e9;
    for (Rgba c : pal)
        for (const char* cv : {"canvas", "canvasAlt"}) r.minContrast = std::min(r.minContrast, contrastRatio(c, p.themeColor(t, cv)));
    for (int v = 0; v < 4; ++v) {
        std::vector<std::array<double, 3>> labs;
        for (Rgba c : pal) labs.push_back(labView(c, Cvd(v)));
        bool first = true;
        for (std::size_t i = 0; i < labs.size(); ++i)
            for (std::size_t j = i + 1; j < labs.size(); ++j) {
                const double d = deltaE(labs[i], labs[j]);
                if (first || d < r.minDeltaE[std::size_t(v)]) {
                    r.minDeltaE[std::size_t(v)] = d;
                    r.worstPair[std::size_t(v)] = {int(i), int(j)};
                    first = false;
                }
            }
    }
    return r;
}

NoteCues cuesFor(std::uint32_t states, std::string_view trackLabel) {
    NoteCues c;
    if (states & kSelected) c.outline = Outline::Thick;
    else if (states & (kLocked | kProposedAdd | kProposedRemove)) c.outline = Outline::Dashed;
    else if (states & kContext) c.outline = Outline::Thin;
    if (states & kProposedRemove) c.overlay = FillPattern::CrossHatch;
    std::string badges;
    if (states & kLocked) badges += "L";
    if (states & kProposedAdd) badges += "+";
    if (states & kProposedRemove) badges += "x";
    const std::string label = (states & kContext) ? "(" + std::string(trackLabel) + ")" : std::string(trackLabel);
    c.text = badges.empty() ? label : badges + " " + label;
    return c;
}

Rgba labelInk(Rgba fill) {
    const Rgba black{0, 0, 0, 255}, white{255, 255, 255, 255};
    return contrastRatio(black, fill) >= contrastRatio(white, fill) ? black : white;
}

RenderTheme makeRenderTheme(const TrackPalette& p, Theme t, const TrackLayerModel* layers) {
    RenderTheme th;
    th.background = p.themeColor(t, "canvas");
    th.rowAlt = p.themeColor(t, "canvasAlt");
    th.gridBar = p.themeColor(t, "gridBar");
    th.gridBeat = p.themeColor(t, "textDisabled");
    th.text = p.themeColor(t, "text");
    th.selection = p.themeColor(t, "focus");
    std::map<StableId, TrackLayer> overrides;
    if (layers)
        for (const auto& l : layers->layers())
            if (l.color) overrides[l.trackId] = l;
    auto style = [pal = p, t, overrides](StableId id) {
        auto it = overrides.find(id);
        return trackStyle(pal, id, t, it == overrides.end() ? nullptr : &it->second);
    };
    // MG-3081: notes come track by track, so the style of the track asked for last is kept (looking it up checks a custom
    // colour's contrast, which is far dearer than drawing the note).
    auto lastStyle = [style, last = std::optional<std::pair<StableId, TrackStyle>>{}](StableId id) mutable -> const TrackStyle& {
        if (!last || last->first != id) last.emplace(id, style(id));
        return last->second;
    };
    th.trackColor = [lastStyle](StableId id) mutable { return lastStyle(id).color; };
    struct LastLook { StableId track; std::uint32_t states; FillPattern pattern; Outline outline; };
    th.noteStyle = [lastStyle, look = std::optional<LastLook>{}](const NoteItem& n, bool active, DrawStyle base) mutable {
        const std::uint32_t states = (active ? 0u : std::uint32_t(kContext)) | (n.locked ? std::uint32_t(kLocked) : 0u);
        if (!look || look->track != n.trackId || look->states != states) {
            const TrackStyle& s = lastStyle(n.trackId);
            const NoteCues cues = cuesFor(states, s.label);
            look = LastLook{n.trackId, states, cues.overlay ? *cues.overlay : s.pattern, cues.outline};
        }
        base.pattern = look->pattern;
        base.outline = look->outline;
        return base;
    };
    th.noteLabel = [style](const NoteItem& n, bool active) {
        return cuesFor((active ? 0u : std::uint32_t(kContext)) | (n.locked ? std::uint32_t(kLocked) : 0u), style(n.trackId).label).text;
    };
    th.labelInk = [](Rgba fill) { return labelInk(fill); };
    return th;
}

RenderTheme withSystemContrast(RenderTheme th, const SystemContrastPairs& pairs) {
    auto opaque = [](Rgba c) { c.a = 255; return c; };
    th.background = th.rowAlt = opaque(pairs.window);
    th.text = th.gridBar = th.gridBeat = opaque(pairs.windowText);
    th.selection = opaque(pairs.highlight);
    return th;
}

}  // namespace mg::roll
