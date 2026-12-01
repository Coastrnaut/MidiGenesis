#include "midigenesis/pianoroll/naming.h"

#include <algorithm>
#include <cmath>

namespace mg::roll {

std::string colorWords(Rgba c) {
    const double r = c.r / 255.0, g = c.g / 255.0, b = c.b / 255.0;
    const double mx = std::max({r, g, b}), mn = std::min({r, g, b});
    const double l = (mx + mn) / 2.0, d = mx - mn;
    const double s = d == 0.0 ? 0.0 : d / (1.0 - std::abs(2.0 * l - 1.0));
    if (s < 0.15 || d < 0.04) {
        if (l < 0.12) return "black";
        if (l > 0.92) return "white";
        return l < 0.35 ? "dark grey" : l > 0.70 ? "light grey" : "grey";
    }
    double h = 0.0;
    if (mx == r) h = 60.0 * std::fmod((g - b) / d, 6.0);
    else if (mx == g) h = 60.0 * ((b - r) / d) + 120.0;
    else h = 60.0 * ((r - g) / d) + 240.0;
    if (h < 0.0) h += 360.0;
    std::string family;
    if (h < 15.0 || h >= 345.0) family = l > 0.70 ? "pink" : "red";
    else if (h < 45.0) family = l < 0.40 ? "brown" : "orange";
    else if (h < 65.0) family = "yellow";
    else if (h < 150.0) family = "green";
    else if (h < 175.0) family = "teal";
    else if (h < 195.0) family = "cyan";
    else if (h < 255.0) family = "blue";
    else if (h < 290.0) family = "purple";
    else if (h < 320.0) family = "fuchsia";
    else family = "pink";
    if (family == "brown") return family;
    if (l < 0.35) return "dark " + family;
    if (l > 0.70) return "light " + family;
    return family;
}

std::string_view patternName(FillPattern p) {
    switch (p) {
        case FillPattern::Solid: return "solid";
        case FillPattern::Diagonal: return "diagonal";
        case FillPattern::Dots: return "dots";
        case FillPattern::CrossHatch: return "cross-hatch";
    }
    return "solid";
}

std::string trackDescription(const TrackStyle& style, std::string_view trackName, std::string_view role, TrackStates states) {
    std::string out = "Track " + style.label;
    if (!trackName.empty()) out += ", " + std::string(trackName);
    out += ", colour " + colorWords(style.color) + ", " + std::string(patternName(style.pattern)) + " pattern";
    if (!role.empty()) out += ", role " + std::string(role);
    if (states.muted) out += ", muted";
    if (states.solo) out += ", soloed";
    if (states.locked) out += ", locked";
    return out;
}

}  // namespace mg::roll
