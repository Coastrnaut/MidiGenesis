// MG-3362 backlog.mg3362.<case>: the sweep of the wizard's controls (specs/3362-mg-3362-full-review-group-draft-05b/spec.md).
// `full_design` makes the 5 x 8 x 3 songs of both controls once and reads everything from that one result; the rules of the
// verdicts are checked on written numbers and with planted controls on small designs. Usage: control_sweep_check <case>;
// prints "control_sweep_check: OK <case>".
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <string>

#include "midigenesis/orchestration/control_sweep.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;
using Names = std::vector<std::string>;

// The verdicts of the full design, "control/preset" -> verdict, each with the reason read from the preset's engines and the notes per
// part and section of its songs (seed 20261203), not from the printed verdict (tasks.md T005). A new or changed entry needs such a
// reason too. A verdict other than responsive goes to research with the report; the design, the presets and the 0.8 are not changed to
// improve it. Complexity moves every section's energy by (setting - 0.5) * 0.6, so it works through the same steps as energy.
const std::map<std::string, std::string> kFound{
    // Drums and bass rest below energy 0.3, the arpeggio below 0.5, the lead below 0.6, so more sections fill up; the drums add
    // sixteenth hats above 0.8. Only from 0 to 0.25 it falls: the drops (0.65, 0.80) get the theme, which has fewer notes than the lead.
    {"complexity/techno", "responsive"},
    // Bass rests below energy 0.3, drums below 0.4, the arpeggio below 0.45, lead and chords below 0.5: verses, then bridge, intro and
    // outro fill up from setting to setting.
    {"complexity/synthwave", "responsive"},
    // No part of the preset rests at any energy (all minimum energies are 0), and bass, piano and lead engines don't read it. Only two
    // steps are left: a crash per section above 0.5 (+1 note), and section b takes the theme from 0.75 (64 lead notes become 44).
    {"complexity/jazz", "weak"},
    // Only the pad plays at 0 and 0.25; at 0.5 drums, bass and arpeggio enter, at 0.75 the lead and at 1 the sixteenth hats.
    {"energy/techno", "responsive"},
    // Only the pad plays at 0 and 0.25; at 0.5 all six parts play, at 0.75 the kicks above 0.6 and the theme add some, at 1 nothing more.
    {"energy/synthwave", "responsive"},
    // As for complexity: the crashes add 4 notes and the theme in section b takes 20 away, both between 0.5 and 0.75.
    {"energy/jazz", "reversed"}};

// One cell with these notes per bar; NAN = no song at that setting.
SweepCell cell(const std::string& preset, std::uint64_t seed, const std::vector<double>& notesPerBar) {
    SweepCell c;
    c.preset = preset;
    c.seed = seed;
    for (const double v : notesPerBar) {
        if (std::isnan(v)) {
            c.songs.push_back(std::nullopt);
            continue;
        }
        SweepSong s;
        s.notesPerBar = v;
        c.songs.push_back(s);
    }
    return c;
}
const std::vector<double> kUp{1, 2, 3, 4, 5}, kDown{5, 4, 3, 2, 1}, kFlat{3, 3, 3, 3, 3}, kFailed{1, 2, NAN, 4, 5}, kMostly{2, 1, 3, 4, 5}, kHalf{3, 1, 5, 2, 4};

std::string verdict(const std::vector<std::vector<double>>& cells, int sign = 1) {
    std::vector<SweepCell> all;
    for (const auto& v : cells) all.push_back(cell("p", 1, v));
    return judgeSweep("x", sign, sweepDesign(5, 1, {"p"}), all).verdict;
}

int verdict_rules() {  // research 2026-12-25
    CHECK(verdict({kUp, kUp, kUp}) == "responsive");
    CHECK(verdict({kMostly}) == "responsive");  // rho 0.9
    CHECK(verdict({kHalf}) == "weak");
    CHECK(verdict({kDown, kDown, kDown}) == "reversed");
    CHECK(verdict({kDown, kDown, kDown}, -1) == "responsive" && verdict({kUp}, -1) == "reversed");
    CHECK(verdict({kFlat, kFlat, kFlat}) == "inert");
    // A cell that never moves counts as rho 0: two such cells of three make the median 0. Left out, the median would be 1.
    CHECK(verdict({kUp, kFlat, kFlat}) == "weak");
    CHECK(verdict({kUp, kUp, kFlat}) == "responsive");
    // A failed compose enters no median; fewer than half available is undetermined, exactly half is not.
    CHECK(verdict({kUp, kFailed}) == "responsive");
    CHECK(verdict({kUp, kFailed, kFailed}) == "undetermined");
    CHECK(verdict({kFlat, kFailed, kFailed}) == "undetermined");  // undetermined comes before inert
    CHECK(verdict({kFlat, kFailed}) == "inert");
    CHECK(verdict({kFailed}) == "undetermined");
    // The edge: ranks 1 3 2 5 4 give rho 0.8 exactly.
    CHECK(verdict({{1, 3, 2, 5, 4}}) == "responsive");
    CHECK(verdict({{5, 3, 4, 1, 2}}) == "reversed");
    CHECK(verdict({{1, 4, 2, 3, 5}}) == "weak");  // 0.7
    const auto judged = judgeSweep("x", 1, sweepDesign(5, 1, {"p"}), {cell("p", 1, kFlat), cell("p", 2, kFailed)});
    CHECK(judged.cells[0].rho == 0.0 && judged.cells[0].available && !judged.cells[1].rho && !judged.cells[1].available);
    CHECK(judged.presets[0].cells == 2 && judged.presets[0].available == 1);
    return 0;
}

int verdict_per_preset() {  // the control takes the first verdict in the order that any preset has, and names the preset
    const auto design = sweepDesign(5, 1, {"a", "b", "c"});
    auto v = judgeSweep("x", 1, design, {cell("a", 1, kUp), cell("b", 1, kUp), cell("c", 1, kUp)});
    CHECK(v.verdict == "responsive" && v.namedPresets.empty());
    v = judgeSweep("x", 1, design, {cell("a", 1, kUp), cell("b", 1, kHalf), cell("c", 1, kUp)});  // one preset in three is enough
    CHECK(v.verdict == "weak" && v.namedPresets == Names{"b"});
    v = judgeSweep("x", 1, design, {cell("a", 1, kHalf), cell("b", 1, kDown), cell("c", 1, kFlat)});
    CHECK(v.verdict == "inert" && v.namedPresets == Names{"c"} && v.presets[0].verdict == "weak" && v.presets[1].verdict == "reversed");
    auto leak = cell("a", 1, kFlat);
    leak.songs[3]->tempo = "0/1=400000;";
    v = judgeSweep("x", 1, design, {leak, cell("b", 1, kFailed), cell("c", 1, kUp)});
    CHECK(v.verdict == "off_target" && v.namedPresets == Names{"a"} && v.presets[1].verdict == "undetermined");
    CHECK(v.moved.size() == 1 && v.moved[0].field == "tempo" && v.moved[0].preset == "a" && v.moved[0].settings == std::vector<double>{0.75});
    // A song that leaks is named also when another song of its cell could not be made.
    auto broken = cell("a", 1, kFailed);
    broken.songs[4]->sections = "1;A=0+4;";
    CHECK(judgeSweep("x", 1, sweepDesign(5, 1, {"a"}), {broken}).verdict == "off_target");
    return 0;
}

int target_and_loudness() {
    Composition c;
    c.sections = {{"A", "", 0, 4}};
    const auto part = [](const std::string& name, const std::vector<int>& velocities) {
        Track t;
        t.name = name;
        for (std::size_t i = 0; i < velocities.size(); ++i) {
            Note n;
            n.start = static_cast<Tick>(i) * 480;
            n.duration = 480;
            n.velocity = velocities[i];
            t.notes.push_back(n);
        }
        return t;
    };
    c.tracks = {part("Bass", {60, 80}), part("Lead", {100, 100, 100, 100, 100, 100}), part("Pad", {})};
    const auto s = readSweepSong(c);
    CHECK(s.notesPerBar == 2.0);  // all 8 notes in 4 bars
    CHECK(s.partVelocity.size() == 2 && s.partVelocity[0].second == 70.0 && s.partVelocity[1].second == 100.0);
    c.tracks.clear();
    CHECK(readSweepSong(c).notesPerBar == 0.0 && readSweepSong(c).partVelocity.empty());
    // Loudness takes the parts that play at every setting: the lead that enters later has no part in it, and its many loud
    // notes do not weigh more than the bass (85 = (70 + 100) / 2, not the mean of all notes).
    SweepCell cell;
    cell.preset = "p";
    SweepSong quiet, both;
    quiet.partVelocity = {{"Bass#1", 70}};
    both.partVelocity = {{"Bass#1", 90}, {"Lead#1", 120}};
    cell.songs = {quiet, both, both};
    const auto design = sweepDesign(3, 1, {"p"});
    CHECK(judgeSweep("x", 1, design, {cell}).cells[0].loudness == (std::vector<std::optional<double>>{70.0, 90.0, 90.0}));
    cell.songs = {both, both, both};
    CHECK(judgeSweep("x", 1, design, {cell}).cells[0].loudness[0] == 105.0);
    cell.songs = {SweepSong{}, both, both};
    const auto none = judgeSweep("x", 1, design, {cell});
    CHECK(!none.cells[0].loudness[1]);  // null, never 0
    SweepReport r;
    r.design = design;
    r.controls = {none};
    CHECK(toJson(r)["controls"].asArray()[0]["cells"].asArray()[0]["loudness"].asArray()[1].isNull());
    return 0;
}

ControlVerdict small(std::function<void(gen::ComposeRequest&, double)> apply) {
    return sweepControls({{"planted", std::move(apply), 1}}, sweepDesign(3, 1, {"techno"})).controls[0];
}
void busier(gen::ComposeRequest& r, double s) {
    for (auto& section : r.sections) section.energy = s;
}

int planted_inert() {  // P-E-0158, RR19-0025
    const auto v = small([](gen::ComposeRequest&, double) {});
    CHECK(v.verdict == "inert" && v.namedPresets == Names{"techno"} && v.moved.empty());
    CHECK(v.cells[0].songs[0] && v.cells[0].songs[0]->notesPerBar > 0);  // songs were made; they are the same
    SweepReport r;
    r.controls = {v};
    CHECK(!r.pass());
    return 0;
}

int planted_off_target() {  // compared over the whole song
    // An accelerando that starts at the same tempo: tick 0 stays, every later bar moves.
    auto v = small([](gen::ComposeRequest& r, double s) {
        busier(r, s);
        r.tempoEnd = *r.tempo + 20 * s;
    });
    CHECK(v.verdict == "off_target" && v.moved.size() == 1 && v.moved[0].field == "tempo" && v.moved[0].settings.size() == 2);
    const std::string &first = v.cells[0].songs[0]->tempo, &last = v.cells[0].songs[2]->tempo;
    CHECK(first.substr(0, first.find(';')) == last.substr(0, last.find(';')));  // the tempo at the start is the same
    v = small([](gen::ComposeRequest& r, double s) {
        if (s > 0.5) r.sections[1].label = "OTHER";  // the number of sections stays
    });
    CHECK(v.verdict == "off_target" && v.moved.size() == 1 && v.moved[0].field == "sections");
    v = small([](gen::ComposeRequest& r, double s) {
        if (s < 0.6) return;
        r.sections[0].bars -= 4;  // the number, the labels and the length of the song stay
        r.sections[1].bars += 4;
    });
    CHECK(v.verdict == "off_target" && v.moved.size() == 1 && v.moved[0].field == "sections");
    v = small([](gen::ComposeRequest& r, double s) {
        if (s > 0.5) r.key = KeySignature{3, "minor"};
    });
    CHECK(v.verdict == "off_target" && v.moved[0].field == "key");
    return 0;
}

int planted_unavailable() {  // tempo 10 is refused, so no song is made; this is not "no change"
    const auto v = small([](gen::ComposeRequest& r, double) { r.tempo = 10; });
    CHECK(v.verdict == "undetermined" && !v.cells[0].available && !v.cells[0].rho && !v.presets[0].medianRho);
    CHECK(v.cells[0].failure.find("song.bad_tempo") != std::string::npos);
    return 0;
}

int full_design() {  // AC-1 (P-E-0158) and AC-2 (RR19-0025): both controls, 5 settings x 8 seeds x 3 presets, made once
    const auto r = sweepControls(shippedSweepControls(), sweepDesign());
    CHECK(r.controls.size() == 2 && r.controls[0].id == "complexity" && r.controls[1].id == "energy");
    std::map<std::string, std::string> found;
    for (const auto& c : r.controls) {
        CHECK(c.presets.size() == 3 && c.cells.size() == 24);
        CHECK(c.moved.empty());  // key, tempo, metre and sections stay the same over every song
        for (const auto& p : c.presets) {
            CHECK(p.cells == 8 && p.available == 8);
            found[c.id + "/" + p.preset] = p.verdict;
            std::printf("%s/%s: %s, median rho %.6f\n", c.id.c_str(), p.preset.c_str(), p.verdict.c_str(), p.medianRho.value_or(NAN));
        }
        // The same songs scored against the wrong settings (setting i against the song of setting i + 2) reach no 0.8.
        auto cells = c.cells;
        for (auto& cell : cells) std::rotate(cell.songs.begin(), cell.songs.begin() + 2, cell.songs.end());
        const auto shuffled = judgeSweep(c.id, 1, r.design, cells);
        for (const auto& p : shuffled.presets) CHECK(p.verdict != "responsive");
    }
    const Json j = toJson(r);
    CHECK(j["not_swept"].asArray()[0]["reason"].asString() == "not swept: it acts as steps");
    const std::string text = j["text"].asString();
    CHECK(text.find("complex ") == std::string::npos && text.find("better") == std::string::npos);
    CHECK(found == kFound);
    return 0;
}

int repeat() {
    const auto design = sweepDesign(3, 2, {"techno"});
    CHECK(toJson(sweepControls(shippedSweepControls(), design)).dump() == toJson(sweepControls(shippedSweepControls(), design)).dump());
    return 0;
}

const std::map<std::string, std::function<int()>> kCases{
    {"full_design", full_design}, {"planted_inert", planted_inert}, {"planted_off_target", planted_off_target}, {"planted_unavailable", planted_unavailable},
    {"repeat", repeat}, {"target_and_loudness", target_and_loudness}, {"verdict_per_preset", verdict_per_preset}, {"verdict_rules", verdict_rules}};
}  // namespace

MG_TEST_MAIN_ARGS(control_sweep_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    const auto it = kCases.find(name);
    if (it == kCases.end()) {
        std::fprintf(stderr, "unknown case '%s'\n", name.c_str());
        return 2;
    }
    if (const int rc = it->second()) return rc;
    std::printf("control_sweep_check: OK %s\n", name.c_str());
    return 0;
}
