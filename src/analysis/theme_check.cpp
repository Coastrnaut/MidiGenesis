// MG-1270 theme check (see theme_check.h).
#include "midigenesis/analysis/theme_check.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <map>
#include <utility>

#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

// Scale steps as the plan compiler stores them in MotifDef::degrees: octaves count, a chromatic pitch takes the step
// below it, semitones when the scale is unknown.
class StepReader {
public:
    explicit StepReader(const KeySignature& key) : tonic_(key.tonic) {
        if (auto scale = theory::findScale(key.scale); scale.ok()) intervals_ = scale.value().intervals;
    }
    int step(int pitch) const {
        if (intervals_.empty()) return pitch;
        const int above = pitch - tonic_;
        const int octave = above >= 0 ? above / 12 : -((-above + 11) / 12);
        const int rest = above - octave * 12;
        int index = 0;
        for (std::size_t i = 0; i < intervals_.size(); ++i)
            if (intervals_[i] <= rest) index = static_cast<int>(i);
        return octave * static_cast<int>(intervals_.size()) + index;
    }

private:
    int tonic_;
    std::vector<int> intervals_;
};

KeySignature keyAtBar(const Composition& c, int bar) {
    KeySignature key = c.key;
    int from = -1;
    for (const auto& change : c.keyChanges)
        if (change.bar <= bar && change.bar >= from) {
            key = change.key;
            from = change.bar;
        }
    return key;
}

struct Statements {
    int count = 0;
    int notes = 0;
};

// Statements of the theme in the played steps, from left to right. The theme cut off by the end of the section counts
// when at least three of its notes (all but one for a shorter theme, never fewer than two) are played.
Statements findStatements(const std::vector<int>& played, const std::vector<int>& theme) {
    const std::size_t n = theme.size();
    const std::size_t shortest = std::max<std::size_t>(2, std::min<std::size_t>(3, n - 1));
    Statements out;
    for (std::size_t i = 0; i < played.size();) {
        std::size_t same = 1;
        while (same < n && i + same < played.size() && played[i + same] - played[i] == theme[same] - theme[0]) ++same;
        const bool whole = same == n;
        const bool cutOff = i + same == played.size() && same >= shortest;
        if (!whole && !cutOff) {
            ++i;
            continue;
        }
        ++out.count;
        out.notes += static_cast<int>(same);
        i += same;
    }
    return out;
}

// The highest tagged note per onset of one track in [from, to), by onset.
std::vector<Note> taggedLine(const Track& t, const std::string& motif, Tick from, Tick to) {
    std::map<Tick, Note> top;
    for (const auto& n : t.notes) {
        if (n.duration <= 0 || n.motifId != motif || n.start < from || n.start >= to) continue;
        const auto [it, added] = top.try_emplace(n.start, n);
        if (!added && n.pitch > it->second.pitch) it->second = n;
    }
    std::vector<Note> line;
    for (auto& entry : top) line.push_back(std::move(entry.second));
    return line;
}

std::string percent(double share) {
    char text[16];
    std::snprintf(text, sizeof text, "%.0f%%", share * 100.0);
    return text;
}

Finding notRealised(const Composition& c, const ThemeSection& s, const std::string& theme, int track, std::vector<StableId> ids) {
    const Section& section = c.sections[static_cast<std::size_t>(s.section)];
    Finding f;
    f.code = "theme.not_realised";
    f.severity = FindingSeverity::Advisory;
    f.status = FindingStatus::Violated;
    f.requested = "at least " + percent(kThemeRealisedShare) + " of the notes tagged " + theme + " play its intervals";
    f.actual = std::to_string(s.realisedNotes) + " of " + std::to_string(s.taggedNotes) + " tagged notes";
    f.evidence = "notes";
    f.location = locateNotes(c, track, std::move(ids), c.timeMap.barToTick(section.startBar), c.timeMap.barToTick(section.startBar + section.bars));
    f.message = "section '" + s.label + "' carries the tag of theme " + theme + " but its notes do not play the theme's intervals";
    f.extra["theme"] = theme;
    f.extra["section_index"] = Json(s.section);
    f.extra["realised_share"] = Json(s.share);
    return f;
}

}  // namespace

ThemeCheckReport themeCheck(const Composition& c) {
    ThemeCheckReport report;
    report.sectionCount = static_cast<int>(c.sections.size());
    if (c.motifs.empty()) {
        report.reason = "no recorded theme";
        return report;
    }
    if (c.sections.empty()) {
        report.reason = "no sections";
        return report;
    }
    const StepReader songKey(c.key);
    int mostSections = 0;
    for (const auto& motif : c.motifs) {
        ThemeResult result;
        result.theme = motif.id;
        result.themeNotes = static_cast<int>(motif.degrees.size());
        result.checkable = motif.degrees.size() >= 2;
        if (!result.checkable) result.reason = "a theme of fewer than two notes has no interval";
        int tagged = 0, realised = 0;  // sections
        int stated = 0, repeating = 0, repeats = 0;  // MG-2589: sections with a statement, with two or more; extra statements
        for (std::size_t i = 0; i < c.sections.size(); ++i) {
            const Section& section = c.sections[i];
            if (section.bars <= 0) continue;
            const Tick from = c.timeMap.barToTick(section.startBar), to = c.timeMap.barToTick(section.startBar + section.bars);
            const KeySignature localKey = keyAtBar(c, section.startBar);
            const StepReader sectionKey(localKey);
            ThemeSection s;
            s.section = static_cast<int>(i);
            s.label = section.label;
            std::vector<StableId> ids;
            int track = -1, tracks = 0;
            for (std::size_t t = 0; t < c.tracks.size(); ++t) {
                const auto line = taggedLine(c.tracks[t], motif.id, from, to);
                if (line.empty()) continue;
                ++tracks;
                track = static_cast<int>(t);
                s.taggedNotes += static_cast<int>(line.size());
                for (const auto& n : line) ids.push_back(n.id);
                if (!result.checkable) continue;
                auto read = [&](const StepReader& key) {
                    std::vector<int> played;
                    for (const auto& n : line) played.push_back(key.step(n.pitch));
                    return findStatements(played, motif.degrees);
                };
                Statements found = read(songKey);
                if (!(localKey == c.key)) {
                    const Statements local = read(sectionKey);
                    if (local.notes > found.notes) found = local;
                }
                s.statements += found.count;
                s.realisedNotes += found.notes;
            }
            if (s.taggedNotes == 0) continue;
            ++tagged;
            if (!result.checkable) continue;
            s.withinRepeats = s.statements > 1 ? s.statements - 1 : 0;  // MG-2589
            if (s.statements > 0) ++stated;
            if (s.statements > 1) ++repeating;
            repeats += s.withinRepeats;
            s.share = static_cast<double>(s.realisedNotes) / static_cast<double>(s.taggedNotes);
            s.realises = s.share >= kThemeRealisedShare;
            if (s.realises) ++realised;
            else report.findings.push_back(notRealised(c, s, motif.id, tracks == 1 ? track : -1, std::move(ids)));
            result.sections.push_back(std::move(s));
        }
        if (tagged == 0) continue;
        if (result.checkable) {  // MG-2589
            result.withinSectionRepeats = repeats;
            result.sectionsWithRepeats = repeating;
            result.crossSectionReturns = stated > 1 ? stated - 1 : 0;
            if (c.sections.size() > 1)
                result.crossSectionReturnShare = static_cast<double>(*result.crossSectionReturns) / static_cast<double>(c.sections.size() - 1);
        }
        if (tagged > mostSections) {  // the main theme of longform.theme_recurrence: most sections, first recorded on a tie
            mostSections = tagged;
            report.mainTheme = motif.id;
            report.taggedRecurrence = static_cast<double>(tagged) / static_cast<double>(c.sections.size());
            report.realisedRecurrence.reset();
            if (result.checkable) report.realisedRecurrence = static_cast<double>(realised) / static_cast<double>(c.sections.size());
            report.mainWithinSectionRepeats = result.withinSectionRepeats;
            report.mainCrossSectionReturns = result.crossSectionReturns;
        }
        report.themes.push_back(std::move(result));
    }
    report.checked = !report.themes.empty();
    if (!report.checked) report.reason = "no note is tagged with a recorded theme";
    return report;
}

Json themeCheckJson(const ThemeCheckReport& report) {
    auto number = [](const std::optional<double>& v) { return v ? Json(*v) : Json(); };
    auto count = [](const std::optional<int>& v) { return v ? Json(*v) : Json(); };
    Json j = Json::object();
    j["schema"] = kThemeCheckSchema;
    j["checked"] = Json(report.checked);
    if (!report.reason.empty()) j["reason"] = report.reason;
    j["main_theme"] = report.checked ? Json(report.mainTheme) : Json();
    j["sections"] = Json(report.sectionCount);
    j["tagged_recurrence"] = number(report.taggedRecurrence);
    j["realised_recurrence"] = number(report.realisedRecurrence);
    j["main_within_section_repeats"] = count(report.mainWithinSectionRepeats);  // MG-2589
    j["main_cross_section_returns"] = count(report.mainCrossSectionReturns);
    Json themes = Json::array();
    for (const auto& t : report.themes) {
        Json theme = Json::object();
        theme["theme"] = t.theme;
        theme["theme_notes"] = Json(t.themeNotes);
        theme["checkable"] = Json(t.checkable);
        if (!t.reason.empty()) theme["reason"] = t.reason;
        Json sections = Json::array();
        for (const auto& s : t.sections) {
            Json section = Json::object();
            section["section"] = Json(s.section);
            section["label"] = s.label;
            section["tagged_notes"] = Json(s.taggedNotes);
            section["realised_notes"] = Json(s.realisedNotes);
            section["statements"] = Json(s.statements);
            section["realised_share"] = Json(s.share);
            section["realises_theme"] = Json(s.realises);
            section["within_section_repeats"] = Json(s.withinRepeats);  // MG-2589
            sections.push(section);
        }
        theme["sections"] = sections;
        theme["within_section_repeats"] = count(t.withinSectionRepeats);  // MG-2589
        theme["sections_with_repeats"] = count(t.sectionsWithRepeats);
        theme["cross_section_returns"] = count(t.crossSectionReturns);
        theme["cross_section_return_share"] = number(t.crossSectionReturnShare);
        themes.push(theme);
    }
    j["themes"] = themes;
    Json findings = Json::array();
    for (const auto& f : report.findings) findings.push(findingJson(f));
    j["findings"] = findings;
    j["note"] = "intervals only; rhythm is not compared; not a quality judgement";
    return j;
}

}  // namespace mg::analysis
