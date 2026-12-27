// MG-4024: see theme_tiles.h. Moved from the lint's strong-beat rule (MG-619), which uses it unchanged.
#include "midigenesis/mgl/theme_tiles.h"

#include <algorithm>

#include "midigenesis/mgl/directives.h"

namespace mg::mgl {

std::optional<std::vector<ThemeTile>> tileTheme(const Document& doc, const MotifResolution& motifs, const std::string& theme,
                                                const std::vector<MotifNote>& notes, const ArrangementSection& section, const MusicalTimeline& tl,
                                                const std::string* development, const KeySignature& key) {
    std::vector<ThemeTile> out;
    if (notes.empty()) return out;
    const Tick whole = static_cast<Tick>(tl.ppq()) * 4;
    std::vector<ThemeItem> items;
    for (const auto& n : notes) {
        const Rational ticks = n.length * Rational(whole, 1);
        if (ticks.den != 1 || ticks.num <= 0) return std::nullopt;
        items.emplace_back(n.pitch, ticks.num);
    }
    const auto meterBars = themeBars(doc, theme, tl, section.startBar, section.bars);  // MG-1400
    Tick pos = section.startTick;
    // MG-1478: an upbeat sounds before bar 1, or is left out the first time.
    std::size_t skipped = 0;
    if (const auto m = motifs.motifs.find(theme); m != motifs.motifs.end() && m->second.upbeatItems > 0) {
        const std::size_t upbeat = std::min(m->second.upbeatItems, items.size());
        Tick length = 0;
        for (std::size_t k = 0; k < upbeat; ++k) length += items[k].second;
        if (section.startBar == 1 && tl.pickupTicks() >= length) pos -= length;
        else skipped = upbeat;
    }
    for (std::size_t statement = 0; pos < section.endTick; ++statement) {
        std::vector<ThemeItem> placed = development ? developStatement(items, *development, static_cast<int>(statement % 6), key) : items;
        bool asWritten = placed.size() == items.size() &&
                         (!development || statement % 2 == 0 || development->find("retrograde") == std::string::npos);
        for (std::size_t k = 0; asWritten && k < items.size(); ++k) asWritten = placed[k].second == items[k].second;
        if (meterBars) placed = regroupBars(placed, *meterBars, pos);
        const Tick before = pos;
        for (std::size_t k = statement == 0 ? skipped : 0; k < placed.size() && pos < section.endTick; ++k) {
            const auto& [pitch, length] = placed[k];
            if (pitch) out.push_back({pos, length, *pitch, k, statement, asWritten});
            pos += length;
        }
        if (pos <= before && statement > 0) break;  // nothing placed: never repeat without end
    }
    return out;
}

}  // namespace mg::mgl
