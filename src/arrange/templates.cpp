// MG-442 arrangement templates (see include/midigenesis/arrange/templates.h). Qt-free.
#include "midigenesis/arrange/templates.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <utility>

#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::arrange {

namespace {

constexpr std::size_t kMaxListed = 20;

std::string lower(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

bool contains(std::string_view hay, const std::string& needleLower) {
    return lower(hay).find(needleLower) != std::string::npos;
}

std::string fixed2(double v) {
    std::ostringstream os;
    os.setf(std::ios::fixed);
    os.precision(2);
    os << v;
    return os.str();
}

std::string bars1(int start, int bars) {  // 1-based inclusive bar range
    return "bars " + std::to_string(start + 1) + "-" + std::to_string(start + bars);
}

TemplateSummary summarize(const gen::ArrangementTemplate& t) {
    TemplateSummary s;
    s.id = t.id;
    s.name = t.name;
    s.family = t.family;
    s.aliases = t.aliases;
    s.meterNumerator = t.meterNumerator;
    s.meterDenominator = t.meterDenominator;
    s.tempo = t.tempo;
    s.sectionCount = t.sections.size();
    for (const auto& sec : t.sections) s.bars += sec.bars;
    s.minutes = gen::templateMinutes(t, t.tempo);
    s.historical = t.historical;
    return s;
}

std::string rolesText(const gen::TemplateSection& s) {
    if (s.roles.empty()) return "all roles";
    std::string out;
    for (auto r : s.roles) out += (out.empty() ? "" : ", ") + roleName(r);
    return out;
}

// Section type used for matching: lower-case type, or the label without trailing digits when the type is empty.
std::string matchType(const Section& s) {
    if (!s.type.empty()) return lower(s.type);
    std::string l = lower(s.label);
    while (!l.empty() && std::isdigit(static_cast<unsigned char>(l.back()))) l.pop_back();
    return l;
}

KeySignature keyAt(const KeySignature& base, const std::vector<KeyChange>& changes, int bar) {
    KeySignature k = base;
    int best = -1;
    for (const auto& c : changes)
        if (c.bar <= bar && c.bar >= best) {
            best = c.bar;
            k = c.key;
        }
    return k;
}

std::vector<std::string> lockKeys(const orch::LockSummary& l) {
    std::vector<std::string> out;
    for (const auto& t : l.tracks) out.push_back("track:" + t);
    for (auto n : l.notes) out.push_back("note:" + std::to_string(n));
    for (auto c : l.chords) out.push_back("chord:" + std::to_string(c));
    for (const auto& s : l.sections) out.push_back("section:" + s);
    for (const auto& r : l.regions) out.push_back("region:" + r);  // MG-443
    std::sort(out.begin(), out.end());
    return out;
}

// Every lock the alternative would break under the workspace rule (summary unchanged, locked material unchanged).
std::vector<std::string> brokenLocks(const Composition& before, const Composition& after) {
    std::set<std::string> out;
    for (auto& v : orch::lockViolations(before, after)) out.insert(v);
    for (auto& v : orch::heardOtherwiseKeys(before, after)) out.insert(v);  // MG-3561
    const auto a = lockKeys(orch::lockSummaryOf(before));
    const auto b = lockKeys(orch::lockSummaryOf(after));
    std::vector<std::string> diff;
    std::set_symmetric_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(diff));
    for (auto& d : diff) out.insert(d);
    return {out.begin(), out.end()};
}

struct Source {
    int index = -1;  // into song.sections; -1 = whole song
    std::string label, type;
    int startBar = 0, bars = 1;
    double energy = 0.5;
    // Owned material, by track index.
    std::vector<std::vector<std::size_t>> notes, controls;
    std::vector<std::size_t> chords;
    std::vector<std::size_t> keyChanges;
};

}  // namespace

std::vector<TemplateSummary> templateSummaries() {
    std::vector<TemplateSummary> out;
    for (const auto& t : gen::arrangementTemplates()) out.push_back(summarize(t));
    return out;
}

std::vector<TemplateSummary> filterTemplates(std::string_view text, std::string_view family) {
    const std::string q = lower(text);
    const std::string fam = lower(family);
    std::vector<TemplateSummary> out;
    for (auto& s : templateSummaries()) {
        if (!fam.empty() && lower(s.family) != fam) continue;
        bool hit = q.empty() || contains(s.id, q) || contains(s.name, q) || contains(s.family, q);
        for (const auto& a : s.aliases) hit = hit || contains(a, q);
        if (hit) out.push_back(std::move(s));
    }
    return out;
}

std::vector<std::string> templateFamilies() {
    std::set<std::string> f;
    for (const auto& t : gen::arrangementTemplates()) f.insert(t.family);
    return {f.begin(), f.end()};
}

std::string templateSummaryLine(const TemplateSummary& s) {
    std::ostringstream os;
    os << s.name << " (" << s.id << ") - " << s.family << ", " << s.meterNumerator << "/" << s.meterDenominator << ", "
       << static_cast<int>(s.tempo + 0.5) << " BPM, " << s.sectionCount << " sections, " << s.bars << " bars, about "
       << fixed2(s.minutes) << " min" << (s.historical ? ", historical form" : "");
    return os.str();
}

std::string templateDetailText(const gen::ArrangementTemplate& t) {
    std::ostringstream os;
    os << t.name << " (" << t.id << "), family " << t.family << ", " << t.meterNumerator << "/" << t.meterDenominator
       << ", nominal " << static_cast<int>(t.tempo + 0.5) << " BPM\n";
    if (!t.description.empty()) os << t.description << "\n";
    int bar = 0;
    for (std::size_t i = 0; i < t.sections.size(); ++i) {
        const auto& s = t.sections[i];
        os << (i + 1) << ". " << s.label << " (" << s.type << "): " << bars1(bar, s.bars) << " (" << s.bars
           << " bars), energy " << fixed2(s.energy) << ", " << rolesText(s) << "\n";
        bar += s.bars;
    }
    os << "Total: " << bar << " bars";
    return os.str();
}

std::string TemplateAdaptation::branchStem() const { return std::string("template/") + templateId; }

std::string TemplateAdaptation::text() const {
    std::ostringstream os;
    os << "Alternative from template '" << templateName << "' (" << templateId << "): " << totalBars << " bars, about "
       << fixed2(minutes) << " min at the song tempo. The open song is not changed.\n";
    // MG-2394: what the alternative keeps from the song (its preset first).
    os << "Kept from the song: preset " << kept.preset << ", key " << kept.key << ", tempo " << kept.tempoBpm << " BPM, metre "
       << kept.meterNumerator << "/" << kept.meterDenominator << ", instruments of " << kept.tracks << (kept.tracks == 1 ? " track" : " tracks") << "\n";
    for (std::size_t i = 0; i < sections.size(); ++i) {
        const auto& m = sections[i];
        os << (i + 1) << ". " << m.label << " (" << m.type << ", " << bars1(m.startBar, m.bars) << ") <- ";
        if (m.match == "whole")
            os << "the whole song (" << m.sourceBars << " bars; the song has no sections)";
        else
            os << "'" << m.sourceLabel << "' (" << m.sourceBars << " bars, "
               << (m.match == "type" ? "same type" : "closest energy; the song has no section of this type") << ")";
        if (m.repeats > 1) os << ", repeated " << m.repeats << " times";
        if (m.cutBars > 0) os << ", last " << m.cutBars << " bars cut";
        if (!m.silentTracks.empty()) {
            os << "; silent:";
            for (std::size_t k = 0; k < m.silentTracks.size(); ++k) os << (k ? ", " : " ") << m.silentTracks[k];
        }
        os << "\n";
    }
    os << "Placed: " << notesPlaced << " notes, " << controlsPlaced << " controller events, " << chordsPlaced << " chords.";
    for (const auto& n : notices) os << "\nNote: " << n;
    if (!lockViolations.empty()) {
        os << "\nLocked material would change (unlock it first or choose another template): ";
        for (std::size_t i = 0; i < lockViolations.size() && i < kMaxListed; ++i) os << (i ? ", " : "") << lockViolations[i];
        if (lockViolations.size() > kMaxListed) os << " and " << (lockViolations.size() - kMaxListed) << " more";
    }
    return os.str();
}

Result<TemplateAdaptation> adaptToTemplate(const Composition& song, std::string_view idOrAlias, const TemplateAdaptOptions& options) {
    auto t = gen::findArrangementTemplate(std::string(idOrAlias));
    if (!t.ok()) return Result<TemplateAdaptation>::fail("template.unknown", "no arrangement template '" + std::string(idOrAlias) + "'");
    return adaptToTemplate(song, t.value(), options);
}

Result<TemplateAdaptation> adaptToTemplate(const Composition& song, const gen::ArrangementTemplate& t, const TemplateAdaptOptions& options) {
    using R = Result<TemplateAdaptation>;
    if (auto v = gen::validateArrangementTemplate(t); !v.ok()) return R::fail("template.invalid", v.error().message);
    const auto& meters = song.timeMap.meters();
    const MeterChange m0 = song.timeMap.meterAtBar(0);
    for (const auto& m : meters)
        if (m.numerator != m0.numerator || m.denominator != m0.denominator)
            return R::fail("template.meter_varies", "the song's bars do not all have one length (metre " + std::to_string(m0.numerator) + "/" +
                                                        std::to_string(m0.denominator) + " and " + std::to_string(m.numerator) + "/" +
                                                        std::to_string(m.denominator) + "); material cannot be placed bar for bar");
    const Tick B = song.timeMap.ticksPerBar(0);

    TemplateAdaptation a;
    a.templateId = t.id;
    a.templateName = t.name;
    a.baseFingerprint = tl::songFingerprint(song);

    // ---- sources in start-bar order ----
    std::vector<Source> sources;
    {
        std::vector<std::size_t> order(song.sections.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) { return song.sections[x].startBar < song.sections[y].startBar; });
        for (auto i : order) {
            const auto& s = song.sections[i];
            if (s.bars < 1 || s.startBar < 0) continue;
            Source src;
            src.index = static_cast<int>(i);
            src.label = s.label;
            src.type = matchType(s);
            src.startBar = s.startBar;
            src.bars = s.bars;
            src.energy = s.energy;
            sources.push_back(std::move(src));
        }
        if (sources.empty()) {
            Source whole;
            const Tick end = song.endTick();
            whole.label = "whole song";
            whole.bars = std::max<int>(1, static_cast<int>((end + B - 1) / B));
            sources.push_back(std::move(whole));
        }
    }
    const bool wholeSong = sources.front().index < 0;
    for (auto& s : sources) {
        s.notes.resize(song.tracks.size());
        s.controls.resize(song.tracks.size());
    }
    auto ownerOfBar = [&](std::int64_t bar) -> int {
        for (std::size_t i = 0; i < sources.size(); ++i)
            if (bar >= sources[i].startBar && bar < sources[i].startBar + sources[i].bars) return static_cast<int>(i);
        return -1;
    };
    auto ownerOfTick = [&](Tick tick) { return tick < 0 ? -1 : ownerOfBar(tick / B); };
    int outside = 0;
    for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
        const auto& tr = song.tracks[ti];
        for (std::size_t ni = 0; ni < tr.notes.size(); ++ni) {
            int o = ownerOfTick(tr.notes[ni].start);
            if (o < 0) ++outside;
            else sources[static_cast<std::size_t>(o)].notes[ti].push_back(ni);
        }
        for (std::size_t ci = 0; ci < tr.controls.size(); ++ci) {
            const auto& c = tr.controls[ci];
            if (c.tick == 0 && c.type == ControlType::ProgramChange) continue;  // track setup, kept at tick 0
            int o = ownerOfTick(c.tick);
            if (o < 0) ++outside;
            else sources[static_cast<std::size_t>(o)].controls[ti].push_back(ci);
        }
    }
    for (std::size_t i = 0; i < song.chords.size(); ++i) {
        int o = ownerOfTick(song.chords[i].start);
        if (o < 0) ++outside;
        else sources[static_cast<std::size_t>(o)].chords.push_back(i);
    }
    for (std::size_t i = 0; i < song.keyChanges.size(); ++i) {
        int o = ownerOfBar(song.keyChanges[i].bar);
        if (o >= 0) sources[static_cast<std::size_t>(o)].keyChanges.push_back(i);
    }

    // ---- result skeleton ----
    Composition& r = a.result;
    r = song;
    r.sections.clear();
    r.chords.clear();
    r.keyChanges.clear();
    for (auto& tr : r.tracks) {
        tr.notes.clear();
        std::vector<ControlEvent> setup;
        for (const auto& c : tr.controls)
            if (c.tick == 0 && c.type == ControlType::ProgramChange) setup.push_back(c);
        tr.controls = std::move(setup);
    }
    r.timeMap = TimeMap(song.timeMap.ppq());
    r.timeMap.setTempoMicros(0, song.timeMap.microsAt(0));
    r.timeMap.setMeter(0, m0.numerator, m0.denominator);
    r.metadata.erase("mgl.plan");  // the plan described the original arrangement; never carried as if it produced this one
    r.metadata["arrangement.template"] = t.id;
    r.key = keyAt(song.key, song.keyChanges, 0);

    std::set<StableId> placedIds;
    std::set<std::size_t> placedChords;
    StableId next = song.nextId;
    std::map<std::string, std::size_t> typeCursor;

    int tempoCarried = 0;
    std::vector<std::string> tempoLeftOut;  // MG-2118: one notice for each section that was placed too short for them
    auto placeTempo = [&](Tick at, std::uint32_t micros) {
        if (r.timeMap.microsAt(at) == micros) return false;
        r.timeMap.setTempoMicros(at, micros);
        return true;
    };

    int bar = 0;
    for (const auto& ts : t.sections) {
        SectionMapping m;
        m.label = ts.label;
        m.type = ts.type;
        m.startBar = bar;
        m.bars = ts.bars;
        m.energy = ts.energy;
        // choose the source
        std::size_t si = 0;
        if (wholeSong) {
            m.match = "whole";
        } else {
            const std::string want = lower(ts.type);
            std::vector<std::size_t> same;
            for (std::size_t k = 0; k < sources.size(); ++k)
                if (sources[k].type == want) same.push_back(k);
            if (!same.empty()) {
                auto& cur = typeCursor[want];
                si = same[cur % same.size()];
                ++cur;
                m.match = "type";
            } else {
                double best = 2.0;
                for (std::size_t k = 0; k < sources.size(); ++k) {
                    double d = std::abs(sources[k].energy - ts.energy);
                    if (d < best - 1e-12) {
                        best = d;
                        si = k;
                    }
                }
                m.match = "energy";
            }
        }
        const Source& src = sources[si];
        m.source = src.index;
        m.sourceLabel = src.label;
        m.sourceBars = src.bars;
        m.repeats = (ts.bars + src.bars - 1) / src.bars;
        m.cutBars = m.repeats * src.bars - ts.bars;
        std::vector<bool> silent(song.tracks.size(), false);
        if (options.applyRoles && !ts.roles.empty())
            for (std::size_t ti = 0; ti < song.tracks.size(); ++ti)
                if (!gen::templateSectionHasRole(ts, song.tracks[ti].role)) {
                    silent[ti] = true;
                    m.silentTracks.push_back(song.tracks[ti].name);
                }

        // key in force: the placed bars keep their original key
        const KeySignature want = keyAt(song.key, song.keyChanges, src.startBar);
        if (bar == 0) r.key = want;
        else if (!(keyAt(r.key, r.keyChanges, bar) == want)) r.keyChanges.push_back(KeyChange{bar, want});

        const Tick S0 = static_cast<Tick>(bar) * B;
        const Tick end = S0 + static_cast<Tick>(ts.bars) * B;
        const Tick srcStart = static_cast<Tick>(src.startBar) * B;
        const Tick srcLen = static_cast<Tick>(src.bars) * B;
        {
            int count = 0, last = 0;
            std::string inBars;
            for (const auto& tc : song.timeMap.tempos()) {
                if (tc.tick <= srcStart || tc.tick >= srcStart + srcLen || S0 + (tc.tick - srcStart) < end) continue;
                ++count;
                const int at = static_cast<int>(tc.tick / B) + 1;
                if (at != last) inBars += (inBars.empty() ? "" : ", ") + std::to_string(at);
                last = at;
            }
            if (count > 0)
                tempoLeftOut.push_back(std::to_string(count) + " tempo change(s) left out of '" + ts.label + "', in bar(s) " + inBars + " of the song: only " +
                                       std::to_string(ts.bars) + " of the " + std::to_string(src.bars) + " bars were placed");
        }
        for (int rep = 0; rep < m.repeats; ++rep) {
            const Tick base = S0 + static_cast<Tick>(rep) * srcLen;
            // MG-1585: the tempo travels with the material: the source's starting tempo at each placement, then its
            // interior tempo changes at the same offsets before the template section's end.
            placeTempo(base, song.timeMap.microsAt(srcStart));
            for (const auto& tc : song.timeMap.tempos())
                if (tc.tick > srcStart && tc.tick < srcStart + srcLen && base + (tc.tick - srcStart) < end)
                    if (placeTempo(base + (tc.tick - srcStart), tc.microsPerQuarter)) ++tempoCarried;
            for (std::size_t ti = 0; ti < song.tracks.size(); ++ti) {
                if (silent[ti]) continue;
                const auto& from = song.tracks[ti];
                auto& to = r.tracks[ti];
                for (auto ni : src.notes[ti]) {
                    Note n = from.notes[ni];
                    const Tick pos = base + (n.start - srcStart);
                    if (pos >= end) continue;
                    n.start = pos;
                    n.duration = std::min(n.duration, end - pos);
                    if (n.duration <= 0) continue;
                    if (!placedIds.insert(n.id).second) {
                        n.id = next++;
                        n.locked = false;
                    }
                    to.notes.push_back(n);
                    ++a.notesPlaced;
                }
                for (auto ci : src.controls[ti]) {
                    ControlEvent c = from.controls[ci];
                    const Tick pos = base + (c.tick - srcStart);
                    if (pos >= end) continue;
                    c.tick = pos;
                    to.controls.push_back(c);
                    ++a.controlsPlaced;
                }
            }
            for (auto ci : src.chords) {
                ChordEvent ch = song.chords[ci];
                const Tick pos = base + (ch.start - srcStart);
                if (pos >= end) continue;
                ch.start = pos;
                ch.duration = std::min(ch.duration, end - pos);
                if (ch.duration <= 0) continue;
                if (!placedChords.insert(ci).second) ch.locked = false;
                r.chords.push_back(ch);
                ++a.chordsPlaced;
            }
            if (rep == 0)
                for (auto ki : src.keyChanges) {
                    const auto& kc = song.keyChanges[ki];
                    if (kc.bar == src.startBar) continue;  // covered by the key in force above
                    const int at = bar + (kc.bar - src.startBar);
                    if (at < bar + ts.bars) r.keyChanges.push_back(KeyChange{at, kc.key});
                }
        }
        Section sec;
        sec.label = ts.label;
        sec.type = ts.type;
        sec.startBar = bar;
        sec.bars = ts.bars;
        sec.energy = ts.energy;
        sec.tension = 0.5;
        r.sections.push_back(sec);
        a.sections.push_back(std::move(m));
        bar += ts.bars;
    }
    a.totalBars = bar;
    r.nextId = next;
    for (auto& tr : r.tracks) tr.sortEvents();
    std::stable_sort(r.chords.begin(), r.chords.end(), [](const ChordEvent& x, const ChordEvent& y) { return x.start < y.start; });
    std::stable_sort(r.keyChanges.begin(), r.keyChanges.end(), [](const KeyChange& x, const KeyChange& y) { return x.bar < y.bar; });
    a.minutes = r.timeMap.tickToSeconds(static_cast<Tick>(a.totalBars) * B) / 60.0;

    // ---- notices ----
    if (t.meterNumerator != m0.numerator || t.meterDenominator != m0.denominator)
        a.notices.push_back("the template is written in " + std::to_string(t.meterNumerator) + "/" + std::to_string(t.meterDenominator) +
                            "; the song's " + std::to_string(m0.numerator) + "/" + std::to_string(m0.denominator) +
                            " is kept and template bars count as song bars");
    if (tempoCarried > 0) a.notices.push_back(std::to_string(tempoCarried) + " tempo change(s) carried with their sections");
    for (auto& notice : tempoLeftOut) a.notices.push_back(std::move(notice));
    if (outside > 0) a.notices.push_back(std::to_string(outside) + " item(s) outside every song section were not placed");
    if (wholeSong) a.notices.push_back("the song has no sections; the whole song is the source of every template section");
    if (a.notesPlaced == 0 && a.chordsPlaced == 0) a.notices.push_back("there is no material to place; the alternative holds only the template's sections");
    if (song.metadata.count("mgl.plan")) a.notices.push_back("the stored plan describes the original arrangement and is not carried into the alternative");
    if (!options.applyRoles) a.notices.push_back("role filtering is off: every track plays in every section");
    a.lockViolations = brokenLocks(song, r);
    {  // MG-2394: the kept features, read from the song (the alternative starts as its copy)
        static const char* const names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        if (auto it = song.metadata.find("preset"); it != song.metadata.end() && !it->second.empty()) a.kept.preset = it->second;
        const KeySignature k0 = keyAt(song.key, song.keyChanges, 0);
        a.kept.key = std::string(names[((k0.tonic % 12) + 12) % 12]) + " " + k0.scale;
        const std::uint32_t micros = song.timeMap.microsAt(0);
        a.kept.tempoBpm = micros > 0 ? static_cast<int>(std::lround(60000000.0 / static_cast<double>(micros))) : 120;
        a.kept.meterNumerator = m0.numerator;
        a.kept.meterDenominator = m0.denominator;
        a.kept.tracks = static_cast<int>(song.tracks.size());
    }
    return a;
}

Status checkAdaptationStorable(const Composition& song, const TemplateAdaptation& a) {
    if (tl::songFingerprint(song) != a.baseFingerprint)
        return Status::fail("template.stale_preview", "the song changed since this preview was made; preview again");
    if (!a.lockViolations.empty()) {
        std::string list;
        for (std::size_t i = 0; i < a.lockViolations.size() && i < kMaxListed; ++i) list += (i ? ", " : "") + a.lockViolations[i];
        if (a.lockViolations.size() > kMaxListed) list += " and " + std::to_string(a.lockViolations.size() - kMaxListed) + " more";
        return Status::fail("template.locked", "the alternative would change locked material (" + list + "); unlock it first or choose another template");
    }
    return okStatus();
}

}  // namespace mg::arrange
