// The place of a section (MG-3561).
#include "midigenesis/core/section_place.h"

#include <algorithm>

namespace mg {

namespace {

constexpr std::size_t kMaxPlaces = 8;  // sections listed in one text

std::string placesText(const std::vector<Section>& sections, const std::vector<std::size_t>& which) {
    std::string out;
    for (std::size_t i = 0; i < which.size(); ++i) {
        if (i == kMaxPlaces) return out + " and " + std::to_string(which.size() - i) + " more";
        out += (i ? "; " : "") + sectionPlace(sections[which[i]]);
    }
    return out;
}

}  // namespace

std::string sectionPlace(const Section& s) { return s.label + ", bar " + std::to_string(s.startBar + 1); }

Result<std::size_t> findSection(const std::vector<Section>& sections, std::string_view text) {
    using R = Result<std::size_t>;
    std::vector<std::size_t> named, placed;
    for (std::size_t i = 0; i < sections.size(); ++i) {
        if (sections[i].label == text) named.push_back(i);
        if (sectionPlace(sections[i]) == text) placed.push_back(i);
    }
    if (named.size() == 1) return named.front();
    if (placed.size() == 1) return placed.front();
    const std::string asked(text);
    if (placed.size() > 1) {
        const Section& s = sections[placed.front()];
        return R::fail("section.several", std::to_string(placed.size()) + " sections named \"" + s.label + "\" begin at bar " + std::to_string(s.startBar + 1) +
                                              "; rename one of them first");
    }
    if (named.size() > 1)
        return R::fail("section.several", "\"" + asked + "\" is the name of " + std::to_string(named.size()) + " sections: " + placesText(sections, named) +
                                              ". Name one of them in this form; nothing was changed");
    // "Chorus, bar 9" where a Chorus exists, but not there.
    std::vector<std::size_t> elsewhere;
    if (const auto at = text.rfind(", bar "); at != std::string_view::npos)
        for (std::size_t i = 0; i < sections.size(); ++i)
            if (sections[i].label == text.substr(0, at)) elsewhere.push_back(i);
    std::string message = "there is no section \"" + asked + "\"";
    if (!elsewhere.empty()) message += "; sections with that name: " + placesText(sections, elsewhere);
    return R::fail("section.none", message);
}

}  // namespace mg
