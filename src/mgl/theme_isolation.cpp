// MG-3577: shared-theme isolation (see theme_isolation.h).
#include "midigenesis/mgl/theme_isolation.h"

#include <algorithm>
#include <set>

namespace mg::mgl {
namespace {

const ThemeStmt* findTheme(const Document& d, const std::string& name) {
    for (const auto& t : d.themes)
        if (t.name == name) return &t;
    return nullptr;
}

const PhraseStmt* findPhrase(const Document& d, const std::string& name) {
    for (const auto& p : d.phrases)
        if (p.name == name) return &p;
    return nullptr;
}

// True when phrase `name` refers to `theme`, directly or through nested phrases (each phrase visited once).
bool phraseUses(const Document& d, const std::string& name, const std::string& theme, std::set<std::string>& seen) {
    if (!seen.insert(name).second) return false;
    const PhraseStmt* p = findPhrase(d, name);
    if (!p) return false;
    for (const auto& item : p->items) {
        if (!item.ref) continue;
        if (*item.ref == theme) return true;
        if (findPhrase(d, *item.ref) && phraseUses(d, *item.ref, theme, seen)) return true;
    }
    return false;
}

const SectionOverride* overrideOf(const TrackStmt& t, const std::string& section) {
    for (const auto& o : t.overrides)
        if (o.section == section) return &o;
    return nullptr;
}

struct CellMaterial {
    bool sounds = false;   // played and not muted
    std::string engine;    // empty when the cell tiles its material
    std::string material;  // theme or phrase name, empty when none
};

// The same rules as the arrangement cells (arrangement.cpp) and replace_motif's cellTheme and cellEngine.
CellMaterial cellOf(const TrackStmt& t, const std::string& section) {
    CellMaterial c;
    if (!t.sections.empty() && std::find(t.sections.begin(), t.sections.end(), section) == t.sections.end()) return c;
    const SectionOverride* o = overrideOf(t, section);
    c.sounds = !(o && o->mute);
    if (o && !o->anchors.empty()) return c;  // MG-3812: a melody around the anchors plays, no engine and no theme
    c.engine = (o && o->engine) ? *o->engine : (o && o->theme) ? std::string() : t.engine.value_or("");
    c.material = (o && o->theme) ? *o->theme : t.theme.value_or("");
    return c;
}

// The cell's use of `theme`: 0 none, 1 direct, 2 through a phrase.
int useOf(const Document& d, const CellMaterial& c, const std::string& theme, std::string* phrase) {
    if (!c.sounds || !c.engine.empty() || c.material.empty()) return 0;
    if (c.material == theme) return 1;
    std::set<std::string> seen;
    if (findPhrase(d, c.material) && phraseUses(d, c.material, theme, seen)) {
        if (phrase) *phrase = c.material;
        return 2;
    }
    return 0;
}

bool nameTaken(const Document& d, const std::string& name) {
    return findTheme(d, name) != nullptr || findPhrase(d, name) != nullptr;
}

}  // namespace

std::vector<ThemeCell> themeConsumers(const Document& plan, const std::string& theme) {
    std::vector<ThemeCell> out;
    if (!findTheme(plan, theme)) return out;
    for (const auto& t : plan.tracks)
        for (const auto& s : plan.sections) {
            std::string phrase;
            const int use = useOf(plan, cellOf(t, s.name), theme, &phrase);
            if (use == 0) continue;
            out.push_back(ThemeCell{t.name, s.name, use == 2, use == 2 ? phrase : std::string()});
        }
    return out;
}

Result<ThemeClone> cloneThemeForCell(const Document& plan, const std::string& theme, const std::string& track,
                                     const std::string& section) {
    const ThemeStmt* th = findTheme(plan, theme);
    if (!th) return Result<ThemeClone>::fail("mgl.clone.unknown_theme", "the plan has no theme '" + theme + "'");
    auto ti = std::find_if(plan.tracks.begin(), plan.tracks.end(), [&](const TrackStmt& t) { return t.name == track; });
    if (ti == plan.tracks.end()) return Result<ThemeClone>::fail("mgl.clone.unknown_track", "the plan has no track '" + track + "'");
    if (std::none_of(plan.sections.begin(), plan.sections.end(), [&](const SectionStmt& s) { return s.name == section; }))
        return Result<ThemeClone>::fail("mgl.clone.unknown_section", "the plan has no section '" + section + "'");
    std::string phrase;
    const int use = useOf(plan, cellOf(*ti, section), theme, &phrase);
    if (use == 0)
        return Result<ThemeClone>::fail("mgl.clone.not_used", "track '" + track + "' does not play theme '" + theme + "' in section '" +
                                                                  section + "'; nothing was changed");
    if (use == 2)
        return Result<ThemeClone>::fail("mgl.clone.via_phrase", "track '" + track + "' plays theme '" + theme + "' in section '" +
                                                                    section + "' through phrase '" + phrase +
                                                                    "'; give that cell its own phrase first. Nothing was changed");
    ThemeClone c{plan, theme + "_" + track + "_" + section};
    for (int n = 2; nameTaken(plan, c.name); ++n) c.name = theme + "_" + track + "_" + section + "_" + std::to_string(n);
    ThemeStmt copy = *th;
    copy.name = c.name;
    copy.loc = SourceLocation{};
    c.plan.themes.push_back(std::move(copy));
    TrackStmt& t = *std::find_if(c.plan.tracks.begin(), c.plan.tracks.end(), [&](const TrackStmt& x) { return x.name == track; });
    auto o = std::find_if(t.overrides.begin(), t.overrides.end(), [&](const SectionOverride& x) { return x.section == section; });
    if (o != t.overrides.end()) {
        o->theme = c.name;
    } else {
        SectionOverride added;
        added.section = section;
        added.theme = c.name;
        t.overrides.push_back(std::move(added));
    }
    return c;
}

}  // namespace mg::mgl
