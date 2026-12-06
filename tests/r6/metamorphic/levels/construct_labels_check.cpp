// MG-717 (R6-145) core.r6_construct_levels_labels: for every planting of the level set, an independent recount on the
// output compared with the input (counting code here, not in the generator) equals the label and the level rule; a
// planted label defect is reported; MG-287's degradation equals its former algorithm and the pitch_order level-5
// preset. Qt-free, offline.
#include "mg_test_main.h"

#include <map>
#include <set>
#include <tuple>

#include "levels_test_util.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_validity.h"

using namespace mrtest;
namespace an = mg::analysis;

namespace {

bool pitchedTrack(const mg::Track& t) { return t.channel != 9 && t.role != mg::TrackRole::Drums && t.role != mg::TrackRole::Percussion; }

int bars(const mg::Composition& c) {
    int b = 0;
    for (const auto& t : c.tracks)
        if (pitchedTrack(t))
            for (const auto& n : t.notes) b = std::max(b, c.timeMap.tickToBar(n.start).bar + 1);
    return b;
}

using Cell = std::tuple<int, mg::Tick, mg::Tick, int, int>;
std::vector<Cell> content(const mg::Composition& c, int bar, int track = -1) {
    const mg::Tick a = c.timeMap.barToTick(bar), e = c.timeMap.barToTick(bar + 1);
    std::vector<Cell> v;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        if (!pitchedTrack(c.tracks[ti]) || (track >= 0 && static_cast<int>(ti) != track)) continue;
        for (const auto& n : c.tracks[ti].notes)
            if (n.start >= a && n.start < e) v.emplace_back(static_cast<int>(ti), n.start - a, n.duration, n.pitch, n.velocity);
    }
    std::sort(v.begin(), v.end());
    return v;
}

double mean(const mg::Track& t) {
    double s = 0;
    for (const auto& n : t.notes) s += n.pitch;
    return t.notes.empty() ? 0 : s / static_cast<double>(t.notes.size());
}
int topVoice(const mg::Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitchedTrack(c.tracks[i]) && !c.tracks[i].notes.empty() && c.tracks[i].role == mg::TrackRole::Lead) return static_cast<int>(i);
    int best = -1;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitchedTrack(c.tracks[i]) && !c.tracks[i].notes.empty() && (best < 0 || mean(c.tracks[i]) > mean(c.tracks[static_cast<std::size_t>(best)])))
            best = static_cast<int>(i);
    return best;
}

struct NoteAt {
    int track;
    mg::Note note;
};
std::map<mg::StableId, NoteAt> byId(const mg::Composition& c) {
    std::map<mg::StableId, NoteAt> m;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
        for (const auto& n : c.tracks[ti].notes) m[n.id] = {static_cast<int>(ti), n};
    return m;
}

int rule(int level, int eligible) { return (2 * level * eligible + 5) / 10; }

std::set<int> unitSet(const mg::Json& L) {
    std::set<int> s;
    for (const auto& u : L["units"].asArray()) s.insert(static_cast<int>(u.asInt()));
    return s;
}

// Independent recount; returns one message per disagreement with the label.
std::vector<std::string> recount(const mg::Composition& in, const mg::Composition& out, const mg::Json& L) {
    std::vector<std::string> bad;
    auto want = [&](bool ok, const std::string& m) {
        if (!ok) bad.push_back(m);
    };
    const std::string c = L["construct"].asString();
    const int level = static_cast<int>(L["level"].asInt());
    const int eligible = static_cast<int>(L["eligible"].asInt());
    const int planted = static_cast<int>(L["planted"].asInt());
    const auto units = unitSet(L);
    want(static_cast<int>(units.size()) == planted, "units listed = planted");
    if (c == "motif_recurrence") want(planted == std::min(level, eligible), "motif planted = min(level, eligible)");
    else want(planted == rule(level, eligible), "planted = round_half_up(level/5 x eligible)");

    if (c == "repetition" || c == "motif_recurrence") {
        const int nb = bars(in);
        const int top = c == "motif_recurrence" ? topVoice(in) : -1;
        const auto motif = top >= 0 ? content(in, 0, top) : std::vector<Cell>{};
        std::set<int> changed;
        int el = 0, existing = 0;
        for (int b = 0; b < nb; ++b) {
            if (content(out, b) != content(in, b)) changed.insert(b);
            if (b == 0) continue;
            if (c == "repetition") {
                if (in.timeMap.ticksPerBar(b) == in.timeMap.ticksPerBar(b - 1) && content(in, b) != content(in, b - 1)) ++el;
            } else if (motif.size() >= 2 && in.timeMap.ticksPerBar(b) == in.timeMap.ticksPerBar(0)) {
                if (content(in, b, top) == motif) ++existing;
                else ++el;
            }
        }
        want(static_cast<int>(changed.size()) == planted, c + ": changed bars counted on the output = planted");
        want(changed == units, c + ": changed bars are the labelled bars");
        want(el == eligible, c + ": eligible bars recounted");
        for (int b : changed) {
            if (c == "repetition") want(content(out, b) == content(in, b - 1), "repetition: bar " + std::to_string(b) + " repeats its preceding input bar");
            else want(content(out, b, top) == motif && content(out, b) != content(in, b), "motif: bar " + std::to_string(b) + " carries the motif");
        }
        if (c == "motif_recurrence") want(existing == L["existing"].asInt(), "motif: existing occurrences recounted");
    } else if (c == "loop_form") {
        const int nb = bars(in) / 4;
        auto block = [&](const mg::Composition& x, int k) {
            std::vector<std::vector<Cell>> v;
            for (int i = 0; i < 4; ++i) v.push_back(content(x, 4 * k + i));
            return v;
        };
        std::set<int> changed;
        for (int k = 0; k < nb; ++k)
            if (block(out, k) != block(in, k)) changed.insert(k);
        want(static_cast<int>(changed.size()) == planted && changed == units, "loop_form: changed blocks = labelled blocks");
        for (int k : changed) want(block(out, k) == block(in, 0), "loop_form: block " + std::to_string(k) + " loops block 0");
    } else if (c == "chord_fit") {
        want(in.chords.size() == out.chords.size(), "chord_fit: chord count kept");
        std::set<int> changed;
        int el = 0;
        for (std::size_t i = 0; i < in.chords.size() && i < out.chords.size(); ++i) {
            if (!in.chords[i].pitchClasses.empty()) ++el;
            if (!(in.chords[i] == out.chords[i])) {
                changed.insert(static_cast<int>(i));
                want((out.chords[i].root - in.chords[i].root + 12) % 12 == 6, "chord_fit: moved a tritone");
            }
        }
        want(changed == units && el == eligible, "chord_fit: changed chords = labelled chords, eligible recounted");
    } else {
        // Note constructs: match by note id.
        const auto a = byId(in), b = byId(out);
        std::set<int> changed;
        for (const auto& [id, x] : a) {
            auto it = b.find(id);
            if (it == b.end()) {
                bad.push_back("note " + std::to_string(id) + " missing in the output");
                continue;
            }
            const auto& y = it->second;
            if (!(x.note == y.note) || x.track != y.track) changed.insert(static_cast<int>(id));
        }
        if (c == "pitch_order") {
            int el = 0, pitchChanged = 0;
            for (const auto& t : in.tracks)
                if (t.role != mg::TrackRole::Drums && t.role != mg::TrackRole::Percussion && t.channel != 9 && t.notes.size() >= 2) el += static_cast<int>(t.notes.size());
            std::map<int, std::multiset<int>> before, after;
            for (int id : units) {
                const auto& x = a.at(static_cast<mg::StableId>(id));
                const auto& y = b.at(static_cast<mg::StableId>(id));
                before[x.track].insert(x.note.pitch);
                after[y.track].insert(y.note.pitch);
                if (x.note.pitch != y.note.pitch) ++pitchChanged;
            }
            for (int id : changed) want(units.count(id) == 1, "pitch_order: only selected notes change");
            want(before == after, "pitch_order: selected pitches are permuted within their track");
            want(pitchChanged == L["changed"].asInt() && static_cast<int>(changed.size()) == pitchChanged, "pitch_order: changed pitches recounted");
            want(L["selected"].asInt() == planted && el == eligible, "pitch_order: selected = planted, eligible recounted");
        } else if (c == "density") {
            const int top = topVoice(in);
            want(top >= 0 || planted == 0, "density: top voice");
            if (top >= 0) {
                const auto dIn = in.tracks[static_cast<std::size_t>(top)].notes.size();
                const auto dOut = out.tracks[static_cast<std::size_t>(top)].notes.size();
                want(static_cast<int>(dOut - dIn) == planted, "density: added notes counted on the output = planted");
            }
            want(changed == units, "density: shortened notes = labelled notes");
            for (int id : units)
                want(b.at(static_cast<mg::StableId>(id)).note.duration == a.at(static_cast<mg::StableId>(id)).note.duration / 2, "density: note split in half");
        } else {
            want(static_cast<int>(changed.size()) == planted && changed == units, c + ": changed notes counted on the output = labelled notes");
            const mg::Tick j = std::max<mg::Tick>(1, in.timeMap.ppq() / 16);
            for (int id : units) {
                const auto& x = a.at(static_cast<mg::StableId>(id)).note;
                const auto& y = b.at(static_cast<mg::StableId>(id)).note;
                if (c == "onset_regularity") want(std::abs(y.start - x.start) == j && y.pitch == x.pitch, "onset: moved by ppq/16 only");
                if (c == "register_separation")
                    want(y.pitch % 12 == x.pitch % 12 && y.pitch != x.pitch && a.at(static_cast<mg::StableId>(id)).track == L["bass_track"].asInt(),
                         "register: bass note moved by octaves");
                if (c == "dynamics") want(y.velocity == L["velocity"].asInt() && y.pitch == x.pitch, "dynamics: velocity flattened");
            }
        }
    }
    return bad;
}

mg::Composition legacyDegrade(const mg::Composition& c, std::uint64_t seed) {  // MG-287's algorithm before MG-717
    mg::Composition d = c;
    mg::RandomStream rng(seed);
    for (auto& t : d.tracks) {
        if (t.role == mg::TrackRole::Drums || t.channel == 9 || t.notes.size() < 2) continue;
        std::vector<int> p;
        for (const auto& n : t.notes) p.push_back(n.pitch);
        for (int i = static_cast<int>(p.size()) - 1; i > 0; --i) std::swap(p[static_cast<std::size_t>(i)], p[static_cast<std::size_t>(rng.range(0, i))]);
        for (std::size_t i = 0; i < t.notes.size(); ++i) t.notes[i].pitch = p[i];
    }
    return d;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_construct_labels_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: r6_construct_labels_check <songs dir>\n");
        return 2;
    }
    const auto songs = loadSongs(argv[1]);
    check(songs.size() == 24, "24 main-set songs loaded");
    for (const auto& s : songs) {
        std::set<mg::StableId> ids;
        std::size_t n = 0;
        for (const auto& t : s.comp.tracks)
            for (const auto& x : t.notes) { ids.insert(x.id); ++n; }
        check(ids.size() == n && !ids.count(0), s.name + ": note ids unique and set (recount matches notes by id)");
    }
    int checked = 0, mismatches = 0;
    bool defectTried = false;
    std::map<std::string, int> plantedTotal;
    lvtest::forEachPlanting(songs, [&](const Song& s, const an::ConstructRequest& req, const an::PlantResult& res) {
        ++checked;
        const auto bad = recount(s.comp, res.output, res.label);
        plantedTotal[req.construct] += static_cast<int>(res.label["planted"].asInt());
        for (const auto& m : bad) {
            if (++mismatches <= 20) std::printf("FAIL %s/%s/L%d/%llu: %s\n", s.name.c_str(), req.construct.c_str(), req.level,
                                                static_cast<unsigned long long>(req.seed), m.c_str());
        }
        // Planted label defect: one more unit than built must be reported.
        if (!defectTried && res.label["planted"].asInt() > 0) {
            defectTried = true;
            mg::Json L = res.label;
            L["planted"] = static_cast<int>(L["planted"].asInt()) + 1;
            check(!recount(s.comp, res.output, L).empty(), "a label with planted + 1 is reported");
        }
    });
    check(mismatches == 0, "every label equals its recount (" + std::to_string(mismatches) + " mismatches)");
    check(checked == 3888 && defectTried, "3,888 labels recounted, defect planted");
    for (const auto& [c, n] : plantedTotal) std::printf("  %-20s planted units over the level set: %d\n", c.c_str(), n);

    // MG-287 degradation is the pitch_order level-5 preset and equals its former algorithm.
    int degradeCases = 0;
    for (const auto& ref : an::syntheticCalibrationSet())
        for (std::uint64_t seed : {5ull, 11ull, 20261203ull}) {
            ++degradeCases;
            const auto now = mg::validity::degrade(ref.composition, seed);
            check(an::compositionSha256(now) == an::compositionSha256(legacyDegrade(ref.composition, seed)), ref.id + ": degrade unchanged");
            auto preset = an::plantConstruct(ref.composition, {ref.id, "pitch_order", 5, seed});
            check(preset.ok() && an::compositionSha256(preset.value().output) == an::compositionSha256(now), ref.id + ": degrade = pitch_order level 5");
        }
    for (const auto& s : songs)
        check(an::compositionSha256(mg::validity::degrade(s.comp, 7)) == an::compositionSha256(legacyDegrade(s.comp, 7)), s.name + ": degrade unchanged");
    std::printf("labels recounted %d, degrade cases %d\n", checked, degradeCases);
    if (mrtest::failures) {
        std::printf("r6_construct_labels_check: %d failure(s)\n", mrtest::failures);
        return 1;
    }
    std::printf("r6_construct_labels_check: OK\n");
    return 0;
}
