// MG-3844 Qt-free check (core.mg3844_theme_entry_energy): in every genre profile's default song (seed 1) the theme track
// holds no note in a section whose energy is below the track's minimum energy. Each default song is composed by both
// routes (the default and the earlier route, ComposeRequest::themeBelowEntryEnergy): every other track, the sections,
// chords, tempo and metadata are identical, and the theme track differs only by notes removed from its theme sections
// below the threshold. One line per changed profile names the track, the sections, the notes removed and the old and new
// MIDI hash. A package written by the earlier route without the switch still reproduces, and a planted early theme note
// is rejected. The report of the default route names each section where the theme is left out. Contract: specs/3844-mg-3844-theme-respects-entry-energy/contracts/theme-entry.md. Offline, Qt-free.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

std::string midiHash(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

// The section a note start belongs to (MG-2964: up to 1/8 beat early counts for the next section; after the end = last).
int sectionOf(const Composition& c, Tick start) {
    const Tick t = start + c.timeMap.ticksPerBeat(0) / 8;
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        const Tick a = c.timeMap.barToTick(c.sections[i].startBar), b = c.timeMap.barToTick(c.sections[i].startBar + c.sections[i].bars);
        if (t >= a && t < b) return static_cast<int>(i);
    }
    return c.sections.empty() ? -1 : static_cast<int>(c.sections.size()) - 1;
}

// The theme sections of song.cpp's rule (energy >= 0.75 or type breakdown, a, chorus, bloom; filled to three in order).
std::set<int> themeSectionsOf(const Composition& c) {
    std::vector<std::string> labels;
    for (const auto& s : c.sections)
        if (s.energy >= 0.75 || s.type == "breakdown" || s.type == "a" || s.type == "chorus" || s.type == "bloom") labels.push_back(s.label);
    for (const auto& s : c.sections)
        if (labels.size() < 3 && std::find(labels.begin(), labels.end(), s.label) == labels.end()) labels.push_back(s.label);
    std::set<int> out;
    for (std::size_t i = 0; i < c.sections.size(); ++i)
        if (std::find(labels.begin(), labels.end(), c.sections[i].label) != labels.end()) out.insert(static_cast<int>(i));
    return out;
}

std::size_t themeTrackIndex(const std::vector<gen::RoleSpec>& roles) {
    for (std::size_t i = 0; i < roles.size(); ++i)
        if (roles[i].role == TrackRole::Lead) return i;
    for (std::size_t i = 0; i < roles.size(); ++i)
        if (roles[i].role != TrackRole::Drums && roles[i].role != TrackRole::Bass) return i;
    return roles.size();
}

// FR-001: the theme-track notes in a section below the threshold ("" = none).
std::string entryProblem(const Composition& c, std::size_t ti, double threshold) {
    if (ti >= c.tracks.size() || threshold <= 0.0) return {};
    for (const auto& n : c.tracks[ti].notes) {
        const int si = sectionOf(c, n.start);
        if (si >= 0 && c.sections[si].energy < threshold)
            return c.tracks[ti].name + " sounds at tick " + std::to_string(n.start) + " in section " + c.sections[si].label + " (energy " +
                   std::to_string(c.sections[si].energy) + " < " + std::to_string(threshold) + ")";
    }
    return {};
}

using Key = std::tuple<Tick, Tick, int, int, int>;
Key keyOf(const Note& n) { return {n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.id)}; }
std::multiset<Key> keys(const Track& t) {
    std::multiset<Key> k;
    for (const auto& n : t.notes) k.insert(keyOf(n));
    return k;
}

struct Change {
    std::string profile, track, sections, oldHash, newHash;
    int removed = 0;
};

}  // namespace

MG_TEST_MAIN_ARGS(theme_entry_energy_check, int argc, char** argv) {
    // `earlier PRESET SEED OUT.mgproj`: the project `midigenesis generate --preset PRESET --seed SEED --project OUT` wrote
    // before MG-3844, by the earlier rule asked for by name (FR-004). Used by r6_studio_analyze_composite.cmake.
    if (argc == 5 && std::string(argv[1]) == "earlier") {
        gen::ComposeRequest req;
        req.preset = argv[2];
        req.seed = std::stoull(argv[3]);
        req.themeBelowEntryEnergy = true;
        auto song = gen::composeSong(req);
        if (!song) return 1;
        Composition c = std::move(song).take();
        c.metadata["request"] = exporter::requestToJson(req).dump();
        return saveProject(argv[4], c).ok() ? 0 : 1;
    }
    const auto& profiles = gen::genreProfiles();
    std::vector<Change> changes;
    int expectedChanged = 0, planted = 0;
    const Composition* plantSong = nullptr;
    std::size_t plantTrack = 0;
    int plantSection = -1;
    double plantThreshold = 0;
    std::vector<Composition> keep;
    keep.reserve(profiles.size());
    struct Old { std::string id; gen::ComposeRequest req; Composition song; };
    std::vector<Old> olds;

    for (const auto& g : profiles) {
        auto req = gen::profileRequest(g, 1);
        auto earlierReq = req;
        earlierReq.themeBelowEntryEnergy = true;
        gen::ComposeReport report;
        auto now = gen::composeSong(req, &report);
        auto earlier = gen::composeSong(earlierReq);
        check(now.ok() && earlier.ok(), g.preset.id + ": default song composes by both routes");
        if (!now || !earlier) continue;
        const Composition& a = earlier.value();
        const Composition& b = now.value();
        std::printf("song %s earlier=%s default=%s\n", g.preset.id.c_str(), midiHash(a).c_str(), midiHash(b).c_str());
        const std::size_t ti = themeTrackIndex(g.preset.roles);
        const double th = ti < g.preset.roles.size() ? g.preset.roles[ti].minEnergy : 0.0;
        // AC-1: the default route never sounds the theme track below its entry energy.
        const std::string p = entryProblem(b, ti, th);
        if (!p.empty()) std::printf("  %s: %s\n", g.preset.id.c_str(), p.c_str());
        check(p.empty(), g.preset.id + ": no theme-track note below the entry energy");
        // The earlier route's violations, in theme sections only (the rule the change removes).
        const bool earlierBelow = !entryProblem(a, ti, th).empty();
        expectedChanged += earlierBelow ? 1 : 0;
        // FR-003: everything but the theme track is identical: put the new theme notes into the old song, same MIDI.
        check(a.tracks.size() == b.tracks.size(), g.preset.id + ": same tracks");
        if (a.tracks.size() != b.tracks.size() || ti >= a.tracks.size()) continue;
        Composition merged = a;
        merged.tracks[ti].notes = b.tracks[ti].notes;
        check(midiHash(merged) == midiHash(b), g.preset.id + ": only the theme track's notes differ between the routes");
        check(a.metadata == b.metadata, g.preset.id + ": metadata identical");
        for (std::size_t k = 0; k < a.tracks.size(); ++k)
            if (k != ti) {
                bool same = a.tracks[k].notes.size() == b.tracks[k].notes.size();
                for (std::size_t m = 0; same && m < a.tracks[k].notes.size(); ++m)
                    same = keyOf(a.tracks[k].notes[m]) == keyOf(b.tracks[k].notes[m]) && a.tracks[k].notes[m].id == b.tracks[k].notes[m].id;
                check(same, g.preset.id + ": track " + a.tracks[k].name + " identical, note ids included");
            }
        // FR-002/FR-003: the new theme notes are the old ones minus notes in theme sections below the threshold.
        auto ka = keys(a.tracks[ti]), kb = keys(b.tracks[ti]);
        const bool subset = std::includes(ka.begin(), ka.end(), kb.begin(), kb.end());
        check(subset, g.preset.id + ": the theme track only loses notes");
        std::multiset<Key> gone;
        std::set_difference(ka.begin(), ka.end(), kb.begin(), kb.end(), std::inserter(gone, gone.begin()));
        const auto themeSecs = themeSectionsOf(a);
        std::set<int> secs;
        std::map<int, int> perSection;
        for (const auto& k : gone) {
            const int si = sectionOf(a, std::get<0>(k));
            secs.insert(si);
            ++perSection[si];
            check(si >= 0 && themeSecs.count(si) && a.sections[si].energy < th,
                  g.preset.id + ": removed note at tick " + std::to_string(std::get<0>(k)) + " lies in a theme section below the threshold");
        }
        // The report has one line for each of these sections: its name, both energies and the number of notes left out.
        std::multiset<std::string> wanted, told;
        for (const auto& [si, count] : perSection) {
            if (si < 0) continue;
            char line[200];
            std::snprintf(line, sizeof line, "theme not stated in %s: energy %.2f below the %s entry energy %.2f (%d notes)", a.sections[si].label.c_str(),
                          a.sections[si].energy, b.tracks[ti].name.c_str(), th, count);
            wanted.insert(line);
        }
        for (const auto& line : report.notes)
            if (line.rfind("theme not stated in ", 0) == 0) told.insert(line);
        check(told == wanted, g.preset.id + ": the report names the " + std::to_string(wanted.size()) + " section(s) without the theme (it has " +
                                  std::to_string(told.size()) + (told.empty() ? ")" : ", first: " + *told.begin() + ")"));
        check(gone.empty() == !earlierBelow, g.preset.id + ": changed exactly when the earlier route sounded below the threshold");
        if (!gone.empty()) {
            Change ch;
            ch.profile = g.preset.id;
            ch.track = b.tracks[ti].name;
            for (int si : secs) ch.sections += (ch.sections.empty() ? "" : ",") + a.sections[si].label;
            ch.removed = static_cast<int>(gone.size());
            ch.oldHash = midiHash(a);
            ch.newHash = midiHash(b);
            changes.push_back(ch);
            if (plantSection < 0) {
                olds.push_back({g.preset.id, req, a});
                plantSection = *secs.begin();
                plantTrack = ti;
                plantThreshold = th;
                keep.push_back(b);
                plantSong = &keep.back();
            }
        } else {
            check(midiHash(a) == midiHash(b), g.preset.id + ": unchanged song is byte-identical");
        }
    }

    // US2: one line per changed default song.
    for (const auto& ch : changes)
        std::printf("changed %s track=%s sections=%s removed=%d old=%s new=%s\n", ch.profile.c_str(), ch.track.c_str(), ch.sections.c_str(), ch.removed,
                    ch.oldHash.c_str(), ch.newHash.c_str());
    check(static_cast<int>(changes.size()) == expectedChanged, "the changed songs are exactly the songs that sounded below the threshold");
    check(!changes.empty(), "at least one default song changed (the MG-2964 finding)");

    // US2 scenario 2 / FR-004 (new songs only, the MG-1544 owner rule): a request stored before MG-3844 has no
    // themeEntryEnergy key and replays the old notes; a request made now is stored with the key and replays the new ones.
    if (!olds.empty()) {
        const auto& o = olds.front();
        auto fresh = o.req;
        fresh.themeBelowEntryEnergy = false;  // what a request built in code holds
        const Json now = exporter::requestToJson(fresh);
        check(now["themeEntryEnergy"].asBool(false), "a new request is stored with themeEntryEnergy: true");
        check(!now.contains("themeBelowEntryEnergy"), "the earlier key is not written");
        check(!exporter::requestFromJson(now).themeBelowEntryEnergy, "a stored new request reads back with the new rule");
        Json before = now;  // the same request as written before MG-3844: no theme key at all
        before.mutObject().erase("themeEntryEnergy");
        const auto oldReq = exporter::requestFromJson(before);
        check(oldReq.themeBelowEntryEnergy, "a stored request without the key reads back with the earlier route");
        auto again = gen::composeSong(oldReq);
        check(again.ok() && midiHash(again.value()) == midiHash(o.song), "a request stored before MG-3844 regenerates the old notes");
        auto newSong = gen::composeSong(exporter::requestFromJson(now));
        check(newSong.ok() && midiHash(newSong.value()) != midiHash(o.song), "a request stored now regenerates the new notes");
        // A package written before MG-3844: its manifest request has no key, and it reproduces directly (no fallback).
        Json m = exporter::reproducibilityManifest(o.song, &fresh);
        m.mutObject()["request"].mutObject().erase("themeEntryEnergy");
        const auto r = exporter::reproduce(m, midiHash(o.song));
        std::printf("reproduce %s (package written before MG-3844): %s\n", o.id.c_str(), r.reason.c_str());
        check(r.identical && r.reason == "identical canonical MIDI", "a package written before MG-3844 reproduces the old notes");
        if (newSong) {
            const Json m2 = exporter::reproducibilityManifest(newSong.value(), &fresh);
            check(m2["request"]["themeEntryEnergy"].asBool(false), "a new package records the new rule");
            const auto r2 = exporter::reproduce(m2, midiHash(newSong.value()));
            check(r2.identical, "a new package reproduces the new notes");
        }
    }

    // US3: a planted early theme note is rejected.
    if (plantSong && plantSection >= 0) {
        Composition c = *plantSong;
        Note n;
        n.start = c.timeMap.barToTick(c.sections[plantSection].startBar);
        n.duration = c.timeMap.ticksPerBeat(0);
        n.pitch = 72;
        n.velocity = 90;
        c.tracks[plantTrack].notes.push_back(n);
        const std::string p = entryProblem(c, plantTrack, plantThreshold);
        std::printf("planted: theme-track note in section %s -> %s\n", c.sections[plantSection].label.c_str(), p.empty() ? "accepted" : "rejected");
        check(!p.empty() && p.find(c.sections[plantSection].label) != std::string::npos, "planted: an early theme note is rejected, naming its section");
        planted += p.empty() ? 0 : 1;
    }

    if (failures) {
        std::printf("mg3844_theme_entry_energy_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mg3844_theme_entry_energy_check: OK (%zu profiles, %zu default songs changed, %d planted fault rejected)\n", profiles.size(), changes.size(),
                planted);
    return 0;
}
