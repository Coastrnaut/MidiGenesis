// MG-2964 core.genre_profiles.blocks_and_energy_entry: the MG-250 genre catalogue is exactly four named blocks (10 historical,
// 42 MG-250, the 5 MG-635 popular-family profiles, 2 MG-3743; 59 in all, the first 57 the catalogue after MG-635), and in
// every profile's default song a role with a minimum energy rests in sections below it and first enters at or above it.
// Planted lists and planted notes are rejected. Contract: specs/2964-mg-2964-additions-mg-250-eng/contracts/
// blocks-and-energy-entry.md. No profile, song or golden changes. Offline, Qt-free.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

struct Entry {
    std::string id, family;
    bool historical = false, bands = false;
};

const std::vector<std::string> kMg635 = {"pop", "rock", "lofi_hiphop", "rnb", "trap"};
const std::vector<std::string> kMg3743 = {"industrial_metal", "metal"};

// FR-001..FR-003: the problems of a catalogue list; empty = the four blocks hold.
std::vector<std::string> blockProblems(const std::vector<Entry>& all) {
    std::vector<std::string> out;
    if (all.size() != 59) out.push_back("total " + std::to_string(all.size()) + ", expected 59 (10 + 42 + 5 + 2)");
    std::set<std::string> ids;
    for (const auto& e : all)
        if (!ids.insert(e.id).second) out.push_back("duplicated id " + e.id);
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto& e = all[i];
        if (i < 10) {
            if (!e.historical || e.bands) out.push_back("historical block: " + e.id + " at " + std::to_string(i) + " is not a historical profile");
        } else if (i < 52) {
            if (e.historical || e.bands) out.push_back("mg250 block: " + e.id + " at " + std::to_string(i) + " is not an MG-250 profile");
        } else if (i < 57) {
            if (e.id != kMg635[i - 52] || e.family != "popular" || !e.bands)
                out.push_back("mg635 block: index " + std::to_string(i) + " is " + e.id + "/" + e.family + ", expected " + kMg635[i - 52] + "/popular with bands");
        } else if (i < 59) {
            if (e.id != kMg3743[i - 57]) out.push_back("mg3743 block: index " + std::to_string(i) + " is " + e.id + ", expected " + kMg3743[i - 57]);
        }
    }
    return out;
}

bool mentions(const std::vector<std::string>& problems, const std::string& what) {
    for (const auto& s : problems)
        if (s.find(what) != std::string::npos) return true;
    return false;
}

// FR-004: the section a note start belongs to (1/8 beat early counts for the next section; after the end = last).
constexpr Tick kEarly = 60;
int sectionOf(const Composition& c, Tick start) {
    const Tick t = start + kEarly;
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        const Tick a = c.timeMap.barToTick(c.sections[i].startBar), b = c.timeMap.barToTick(c.sections[i].startBar + c.sections[i].bars);
        if (t >= a && t < b) return static_cast<int>(i);
    }
    return c.sections.empty() ? -1 : static_cast<int>(c.sections.size()) - 1;
}

struct EntryResult {
    std::vector<std::string> problems;
    int firstSection = -1;
};

// The song engine's theme recurrence (song.cpp, recurTheme) states the main theme on the theme track (the first lead role,
// else the first role that is not drums or bass) in the theme sections: energy >= 0.75 or type breakdown, a, chorus or
// bloom, filled up to three in song order. Those statements are placed whatever the track's minimum energy, so on the
// theme track a theme section is the one declared exemption; it is recomputed here from that rule, not read from the song.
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

std::size_t themeTrackIndex(const gen::GenrePreset& p) {
    for (std::size_t i = 0; i < p.roles.size(); ++i)
        if (p.roles[i].role == TrackRole::Lead) return i;
    for (std::size_t i = 0; i < p.roles.size(); ++i)
        if (p.roles[i].role != TrackRole::Drums && p.roles[i].role != TrackRole::Bass) return i;
    return p.roles.size();
}

// exempt: section indices where the track may sound below its threshold (theme statements); first entry counts the
// first note outside them.
EntryResult energyEntry(const Composition& c, const Track& t, double threshold, const std::set<int>& exempt = {}) {
    EntryResult r;
    for (const auto& n : t.notes) {
        const int si = sectionOf(c, n.start);
        if (si < 0) continue;
        if (c.sections[si].energy < threshold && exempt.count(si)) continue;
        if (r.firstSection < 0 || si < r.firstSection) r.firstSection = si;
        if (c.sections[si].energy < threshold) {
            r.problems.push_back(t.name + " sounds at tick " + std::to_string(n.start) + " in section " + std::to_string(si) + " (energy " +
                                 std::to_string(c.sections[si].energy) + " < " + std::to_string(threshold) + ")");
            break;
        }
    }
    if (r.firstSection >= 0 && c.sections[r.firstSection].energy < threshold)
        r.problems.push_back(t.name + " first enters in section " + std::to_string(r.firstSection) + " below its threshold");
    return r;
}

}  // namespace

MG_TEST_MAIN(genre_blocks_energy_check) {
    const auto& profiles = gen::genreProfiles();
    std::vector<Entry> all;
    for (const auto& g : profiles) all.push_back({g.preset.id, g.family, g.historical, !g.bands.empty()});

    // ---- US1: blocks ----
    const auto problems = blockProblems(all);
    for (const auto& s : problems) std::printf("  block problem: %s\n", s.c_str());
    check(problems.empty(), "the catalogue is the four named blocks");
    std::printf("blocks: historical 0..9 (10), mg250 10..51 (42), mg635 52..56 (5), mg3743 57..58 (2); total %zu; first 57 = the MG-635 catalogue\n",
                all.size());
    for (const auto& id : kMg635) {
        auto p = gen::findGenreProfile(id);
        check(p.ok(), id + ": found");
        if (!p) continue;
        int minH = 99;
        std::string closest;
        for (const auto& o : profiles)
            if (o.preset.id != id) {
                const int h = gen::descriptorHamming(p.value(), o);
                if (h < minH) minH = h, closest = o.preset.id;
            }
        std::printf("  %s: family %s, minimum descriptor distance %d (to %s)\n", id.c_str(), p.value().family.c_str(), minH, closest.c_str());
        check(minH >= 4, id + ": descriptor distance at least 4 to every other profile (got " + std::to_string(minH) + " to " + closest + ")");
    }
    int planted = 0;
    {
        auto q = all;
        q.erase(q.begin() + 30);
        const bool ok = mentions(blockProblems(q), "total 58");
        check(ok, "planted: a removed profile is rejected");
        planted += ok;
    }
    {
        auto q = all;
        q[40].id = q[41].id;
        const bool ok = mentions(blockProblems(q), "duplicated id");
        check(ok, "planted: a duplicated id is rejected");
        planted += ok;
    }
    {
        auto q = all;
        q[54].family = "electronic";
        const bool ok = mentions(blockProblems(q), "mg635 block: index 54");
        check(ok, "planted: an MG-635 profile of another family is rejected");
        planted += ok;
    }

    // ---- US2: energy-threshold role entry ----
    int thresholded = 0, unreached = 0, ambiguous = 0, themeExempt = 0;
    const Composition* sample = nullptr;
    const Track* sampleTrack = nullptr;
    double sampleThreshold = 0;
    std::vector<Composition> songs;
    songs.reserve(profiles.size());
    for (const auto& g : profiles) {
        auto song = gen::composeSong(gen::profileRequest(g, 1));
        check(song.ok(), g.preset.id + ": default song composes");
        if (!song) {
            songs.emplace_back();
            continue;
        }
        songs.push_back(std::move(song).value());
    }
    for (std::size_t pi = 0; pi < profiles.size(); ++pi) {
        const auto& g = profiles[pi];
        const auto& c = songs[pi];
        if (c.sections.empty()) continue;
        std::map<std::string, int> nameCount;
        for (const auto& rs : g.preset.roles) ++nameCount[rs.name.empty() ? roleName(rs.role) : rs.name];
        const std::size_t themeIdx = themeTrackIndex(g.preset);
        const std::set<int> themeSecs = themeSectionsOf(c);
        for (std::size_t ri = 0; ri < g.preset.roles.size(); ++ri) {
            const auto& rs = g.preset.roles[ri];
            if (rs.minEnergy <= 0.0) continue;
            const std::string name = rs.name.empty() ? roleName(rs.role) : rs.name;
            if (nameCount[name] > 1) {
                ++ambiguous;
                continue;
            }
            ++thresholded;
            const Track* t = nullptr;
            for (const auto& tr : c.tracks)
                if (tr.name == name) t = &tr;
            bool reached = false;
            for (const auto& s : c.sections) reached = reached || s.energy >= rs.minEnergy;
            if (!t || t->notes.empty()) {
                if (reached)
                    std::printf("  %s/%s: threshold %.2f reached but no notes (arrangement leaves the role out)\n", g.preset.id.c_str(), name.c_str(),
                                rs.minEnergy);
                else
                    ++unreached;
                continue;
            }
            std::set<int> exempt;
            if (ri == themeIdx)
                for (int si : themeSecs)
                    if (c.sections[si].energy < rs.minEnergy) exempt.insert(si);
            int exemptWithNotes = 0;
            for (int si : exempt) {
                const Tick a = c.timeMap.barToTick(c.sections[si].startBar), b = c.timeMap.barToTick(c.sections[si].startBar + c.sections[si].bars);
                bool any = false;
                for (const auto& n : t->notes) any = any || (n.start + kEarly >= a && n.start + kEarly < b);
                exemptWithNotes += any;
            }
            themeExempt += exemptWithNotes;
            if (exemptWithNotes)
                std::printf("  %s/%s: theme track, %d theme section(s) below its threshold hold the theme statement (declared exemption)\n",
                            g.preset.id.c_str(), name.c_str(), exemptWithNotes);
            const auto r = energyEntry(c, *t, rs.minEnergy, exempt);
            for (const auto& s : r.problems) check(false, g.preset.id + ": " + s);
            std::printf("  %s/%s: threshold %.2f, enters in section %d (energy %.2f)\n", g.preset.id.c_str(), name.c_str(), rs.minEnergy, r.firstSection,
                        r.firstSection >= 0 ? c.sections[r.firstSection].energy : 0.0);
            if (!sample && ri != themeIdx) {
                for (const auto& s : c.sections)
                    if (s.energy < rs.minEnergy) {
                        sample = &c, sampleTrack = t, sampleThreshold = rs.minEnergy;
                        break;
                    }
            }
        }
    }
    check(thresholded > 0, "at least one thresholded role is checked");
    check(sample != nullptr, "at least one thresholded role has a section below its threshold");
    if (sample) {
        int low = -1;
        for (std::size_t i = 0; i < sample->sections.size(); ++i)
            if (sample->sections[i].energy < sampleThreshold) {
                low = static_cast<int>(i);
                break;
            }
        const Tick lowStart = sample->timeMap.barToTick(sample->sections[low].startBar);
        {  // a note in a low-energy section (after the entry)
            Track t = *sampleTrack;
            Note n;
            n.start = lowStart + 480, n.duration = 240, n.pitch = 60, n.velocity = 80;
            t.notes.push_back(n);
            t.sortEvents();
            const auto r = energyEntry(*sample, t, sampleThreshold);
            const bool ok = mentions(r.problems, "sounds at tick");
            check(ok, "planted: a note in a low-energy section is rejected");
            planted += ok;
        }
        {  // a first entry before the threshold: the whole track moved to start in the low section
            Track t;
            t.name = sampleTrack->name;
            Note n;
            n.start = lowStart, n.duration = 240, n.pitch = 60, n.velocity = 80;
            t.notes.push_back(n);
            const auto r = energyEntry(*sample, t, sampleThreshold);
            const bool ok = mentions(r.problems, "first enters in section");
            check(ok, "planted: a first entry below the threshold is rejected");
            planted += ok;
        }
    }
    {  // the exemption is bounded: a theme-track note below the threshold outside the theme sections is still rejected
        bool ok = false;
        for (std::size_t pi = 0; pi < profiles.size() && !ok; ++pi) {
            const auto& g = profiles[pi];
            const auto& c = songs[pi];
            const std::size_t ti = themeTrackIndex(g.preset);
            if (c.sections.empty() || ti >= g.preset.roles.size() || g.preset.roles[ti].minEnergy <= 0.0) continue;
            const double th = g.preset.roles[ti].minEnergy;
            const auto secs = themeSectionsOf(c);
            for (std::size_t si = 0; si < c.sections.size() && !ok; ++si)
                if (c.sections[si].energy < th && !secs.count(static_cast<int>(si))) {
                    Track t;
                    t.name = "planted";
                    Note n;
                    n.start = c.timeMap.barToTick(c.sections[si].startBar), n.duration = 240, n.pitch = 60, n.velocity = 80;
                    t.notes.push_back(n);
                    std::set<int> exempt;
                    for (int x : secs)
                        if (c.sections[x].energy < th) exempt.insert(x);
                    ok = mentions(energyEntry(c, t, th, exempt).problems, "sounds at tick");
                    std::printf("  planted: theme-track note in %s section %zu (not a theme section) -> %s\n", g.preset.id.c_str(), si, ok ? "rejected" : "accepted");
                }
        }
        check(ok, "planted: a theme-track note below its threshold outside the theme sections is rejected");
        planted += ok;
    }
    if (failures) {
        std::printf("genre_blocks_energy_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("genre_blocks_energy_check: OK (%zu profiles in 4 blocks, %d thresholded roles, %d never reached, %d skipped as shared names, %d theme statements below threshold (declared), %d planted faults rejected)\n",
                all.size(), thresholded, unreached, ambiguous, themeExempt, planted);
    return 0;
}
