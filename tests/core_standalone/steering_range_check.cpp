// MG-4148: a steered Regenerate or Vary writes notes that the instrument can play. Offline engine only; nothing is sent.
//   pin          the notes of a lead part (10 choices x 5 seeds) and of unsteered violin, trumpet and clarinet parts (5 seeds)
//                are the notes of the program before MG-4148
//   instruments  violin, trumpet and clarinet, lower and higher, 5 seeds: never refused, all new notes in the range
//   tuned        a Drop C guitar goes below the usual lowest string
//   edges        lowest end of the instrument, no entry of its own, notes above the instrument, density only, drums
//   words        the sentence of a preview in which nothing changes, and the reason beside an alternative that changes
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>

#include "midigenesis/core/hash.h"
#include "midigenesis/generators/edit.h"
#include "tuned_answer_fixture.h"

namespace {

using namespace mg;
using namespace mg::orch;
using D = edit::SteerDensity;
using R = edit::SteerRegister;
using C = edit::SteerContour;

// From the program before MG-4148 (commit and command in specs/4148-*/tasks.md, T002).
constexpr const char* kLeadBefore = "0c4a180f828a028752bd115c1805db9233a1113716659e614dd3dd45fcffe450";
constexpr const char* kUnsteeredBefore = "7993ec38f7f7c733f04c5a430eb380477616dce0effcde3d6655ae3289f7bd8c";

struct Part {
    const char* name;
    TrackRole role;
    int program;
    std::vector<int> line;  // one bar of quarter notes, repeated over four bars
};
constexpr Tick kQuarter = mgtest::kModeBar / 4;
const Part kViolin{"Violin", TrackRole::Strings, 40, {62, 65, 69, 74}};
const Part kTrumpet{"Trumpet", TrackRole::Brass, 56, {60, 64, 67, 72}};
const Part kClarinet{"Clarinet", TrackRole::Winds, 71, {62, 65, 69, 72}};
const Part kLead{"Lead", TrackRole::Lead, 81, {60, 64, 67, 72}};

Composition songOf(const Part& p, const char* tuning = nullptr) {
    Composition c;
    c.title = "Range";
    c.sections = {{"verse", "verse", 0, 4, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = p.name;
    t.role = p.role;
    t.program = p.program;
    if (p.role == TrackRole::Drums) t.channel = 9;
    for (int i = 0; i < 16; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * kQuarter;
        n.duration = kQuarter;
        n.pitch = p.line[static_cast<std::size_t>(i) % p.line.size()];
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    for (int bar = 0; bar < 4; ++bar) {
        ChordEvent chord;
        chord.start = bar * mgtest::kModeBar;
        chord.duration = mgtest::kModeBar;
        chord.symbol = bar % 2 ? "G" : "C";
        chord.root = bar % 2 ? 7 : 0;
        chord.pitchClasses = bar % 2 ? std::vector<int>{7, 11, 2} : std::vector<int>{0, 4, 7};
        c.chords.push_back(chord);
    }
    if (tuning) (void)theory::setSongTuning(c, tuning);
    return c;
}

// A song in memory with the same action service as the dialog of the studio.
struct Desk {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<ws::DocumentBridge> person;
    std::optional<SessionService> sessions;
    std::optional<ContextActionService> actions;
    Composition base;
    explicit Desk(const Composition& first) {
        song.emplace(ws::WorkspaceService::create(store, "mg4148", ids).take());
        person.emplace(ws::DocumentBridge::attach(*song).take());
        (void)person->edit(first, "seed");
        base = song->snapshot("main").value().envelope.score;
        sessions.emplace(store, ids, mgtest::StepClock{});
        actions.emplace(*song, *sessions, ids, mgtest::StepClock{});
    }
    ContextActionRequest request(const edit::Steering& s, std::uint64_t seed, ContextActionKind kind = ContextActionKind::Regenerate) const {
        EditorContext all;
        all.fromBar = 1;
        all.toBar = 4;
        all.tracks = {base.tracks[0].id};
        ContextActionRequest r = contextActionRequest(all, kind, ContextTargetKind::Section, seed);
        r.steering = s;
        return r;
    }
};

std::vector<Note> freshNotes(const ContextAlternative& a) {
    std::vector<Note> out;
    for (const auto& add : a.patch.add) {
        Note n;
        n.start = add.start;
        n.duration = add.duration;
        n.pitch = add.pitch;
        out.push_back(n);
    }
    return out;
}

std::string notesText(const ContextAlternative& a) {
    std::string t = a.outcome + ":";
    for (const auto& n : freshNotes(a)) t += std::to_string(n.start) + "," + std::to_string(n.duration) + "," + std::to_string(n.pitch) + ";";
    return t + "\n";
}

std::string pinMode() {
    const edit::Steering choices[] = {{D::Sparser, R::Free, C::Free}, {D::Same, R::Free, C::Free},   {D::Denser, R::Free, C::Free}, {D::Free, R::Lower, C::Free},
                                      {D::Free, R::Same, C::Free},    {D::Free, R::Higher, C::Free}, {D::Free, R::Free, C::Rising}, {D::Free, R::Free, C::Falling},
                                      {D::Free, R::Free, C::Arch},    {D::Denser, R::Free, C::Same}};
    std::string lead, unsteered;
    Desk leadDesk(songOf(kLead));
    for (const auto& s : choices)
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            auto p = leadDesk.actions->preview("main", leadDesk.request(s, seed), false);
            T_CHECK(p.ok() && p.value().alternatives.size() == 1);
            lead += notesText(p.value().alternatives[0]);
        }
    for (const Part* part : {&kViolin, &kTrumpet, &kClarinet}) {
        Desk desk(songOf(*part));
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            auto p = desk.actions->preview("main", desk.request({}, seed), false);
            T_CHECK(p.ok() && p.value().alternatives.size() == 1);
            unsteered += notesText(p.value().alternatives[0]);
        }
    }
    const std::string leadNow = sha256Hex(lead), unsteeredNow = sha256Hex(unsteered);
    std::printf("lead %s\nunsteered %s\n", leadNow.c_str(), unsteeredNow.c_str());
    T_CHECK(leadNow == kLeadBefore);
    T_CHECK(unsteeredNow == kUnsteeredBefore);
    return "";
}

// One steered preview of five seeds (Vary): nothing is refused, every new note lies in low..high; `fresh` gets the notes.
std::string checkPlayable(Desk& desk, const edit::Steering& s, int low, int high, std::vector<Note>* fresh = nullptr, int* reached = nullptr) {
    auto req = desk.request(s, 1, ContextActionKind::Vary);
    req.count = 5;
    auto p = desk.actions->preview("main", req, false);
    if (!p.ok()) return "preview: " + p.error().message;
    if (p.value().alternatives.size() != 5) return "five alternatives expected";
    for (const auto& a : p.value().alternatives) {
        const std::string where = desk.base.tracks[0].name + ", " + s.text() + ", seed " + std::to_string(a.seed) + ": ";
        if (a.outcome == "refused") return where + a.code + " " + a.reason;
        if (a.outcome != "change" || a.steered.size() != 1) return where + "no change";
        for (const auto& n : freshNotes(a)) {
            if (n.pitch < low || n.pitch > high) return where + "pitch " + std::to_string(n.pitch) + " is outside " + std::to_string(low) + ".." + std::to_string(high);
            if (fresh) fresh->push_back(n);
        }
        const auto& got = a.steered.front();
        const bool said = p.value().text().find(got.text) != std::string::npos && (got.reached() || got.text.find("not reached") != std::string::npos);
        if (!said) return where + "the preview does not say whether it was reached: " + got.text;
        if (reached) *reached += got.reached() ? 1 : 0;
    }
    return "";
}

std::string instrumentsMode() {
    struct Row { const Part* part; int low, high; };
    for (const Row& row : {Row{&kViolin, 55, 103}, Row{&kTrumpet, 54, 82}, Row{&kClarinet, 60, 91}}) {
        Desk desk(songOf(*row.part));
        for (R reg : {R::Lower, R::Higher}) {
            int reached = 0;
            if (const std::string bad = checkPlayable(desk, {D::Free, reg, C::Free}, row.low, row.high, nullptr, &reached); !bad.empty()) return bad;
            std::printf("%s %s: 5 of 5 playable, %d of 5 reached\n", row.part->name, edit::steerRegisterName(reg), reached);
            if (row.part == &kViolin && reg == R::Higher) T_CHECK(reached == 5);  // the violin has two octaves of room above
        }
    }
    return "";
}

std::string tunedMode() {
    const Part guitar{"Guitar", TrackRole::Guitar, tuned::kGuitarProgram, {52, 55, 59, 52}};
    std::vector<Note> fresh;
    Desk dropC(songOf(guitar, "drop_c"));
    if (const std::string bad = checkPlayable(dropC, {D::Free, R::Lower, C::Free}, 36, 88, &fresh); !bad.empty()) return bad;
    T_CHECK(std::any_of(fresh.begin(), fresh.end(), [](const Note& n) { return n.pitch < 40; }));
    Desk standard(songOf(guitar));
    return checkPlayable(standard, {D::Free, R::Lower, C::Free}, 40, 88);
}

std::string edgesMode() {
    // At its lowest end the violin has no lower octave: a playable result that says so.
    int reached = 0;
    Desk low(songOf({"Violin", TrackRole::Strings, 40, {55, 57, 59, 60}}));
    if (const std::string bad = checkPlayable(low, {D::Free, R::Lower, C::Free}, 55, 103, nullptr, &reached); !bad.empty()) return bad;
    T_CHECK(reached == 0);
    // Program 44 (tremolo strings) has no entry of its own: the range of strings counts, as before.
    T_CHECK(!theory::noteRangeInSong(low.base, TrackRole::Strings, 44));
    Desk open(songOf({"Tremolo", TrackRole::Strings, 44, {62, 65, 69, 74}}));
    std::vector<Note> fresh;
    if (const std::string bad = checkPlayable(open, {D::Free, R::Lower, C::Free}, 28, 103, &fresh); !bad.empty()) return bad;
    T_CHECK(std::any_of(fresh.begin(), fresh.end(), [](const Note& n) { return n.pitch < 55; }));
    // Notes far above a trumpet (as in an opened song): the new ones are playable.
    Desk high(songOf({"Trumpet", TrackRole::Brass, 56, {100, 103, 105, 108}}));
    if (const std::string bad = checkPlayable(high, {D::Same, R::Free, C::Free}, 54, 82); !bad.empty()) return bad;
    // Density and contour alone keep to the range too, from a part at the lowest end.
    for (const edit::Steering& s : {edit::Steering{D::Denser, R::Free, C::Free}, edit::Steering{D::Free, R::Free, C::Falling}})
        if (const std::string bad = checkPlayable(low, s, 55, 103); !bad.empty()) return bad;
    // Drums have no register: no refusal, no word about a range.
    Desk drums(songOf({"Drums", TrackRole::Drums, 0, {36, 42, 38, 42}}));
    auto beat = drums.actions->preview("main", drums.request({D::Denser, R::Lower, C::Free}, 1), false);
    T_CHECK(beat.ok() && beat.value().alternatives[0].outcome == "change");
    return "";
}

std::string wordsMode() {
    ContextActionPreview p;
    p.request.route = ContextRoute::Offline;
    const auto alternative = [](int i, const char* outcome, const char* code = "", const char* reason = "") {
        ContextAlternative a;
        a.index = i;
        a.outcome = outcome;
        a.code = code;
        a.reason = reason;
        return a;
    };
    p.alternatives = {alternative(0, "no_change")};
    T_CHECK(p.nothingText() == "Nothing would change; there is nothing to create.");
    p.alternatives = {alternative(0, "refused", "a.b", "bar 1: too low"), alternative(1, "refused", "c.d", "other")};
    T_CHECK(p.nothingText() == "Refused: bar 1: too low.");
    p.alternatives = {alternative(0, "no_change"), alternative(1, "refused", "a.b"), alternative(2, "no_change")};
    T_CHECK(p.nothingText() == "No alternative changes the song; 1 of 3 were refused: a.b.");
    p.alternatives = {alternative(0, "change"), alternative(1, "refused", "a.b", "bar 1: too low")};
    T_CHECK(p.nothingText().empty());
    T_CHECK(tuned::has(p.text(), "refused (a.b): bar 1: too low"));
    p.request.route = ContextRoute::Provider;
    p.alternatives.clear();
    T_CHECK(p.nothingText().empty());

    // A real refusal: a violin moved down an octave by a typed edit.
    Desk desk(songOf(kViolin));
    auto r = desk.request({}, 1, ContextActionKind::Revise);
    r.edit = NativeCorrection{NativeCorrectionKind::Transpose, -12};
    auto refused = desk.actions->preview("main", r, false);
    T_CHECK(refused.ok() && refused.value().changing() == 0);
    const std::string text = refused.value().nothingText();
    std::printf("%s\n", text.c_str());
    T_CHECK(text.rfind("Refused: Violin, bar 1", 0) == 0 && tuned::has(text, "outside violin") && tuned::has(refused.value().text(), "outside violin"));
    return "";
}

}  // namespace

MG_TEST_MAIN_ARGS(steering_range_check, int argc, char** argv) {
    const std::map<std::string, std::function<std::string()>> modes = {
        {"pin", pinMode}, {"instruments", instrumentsMode}, {"tuned", tunedMode}, {"edges", edgesMode}, {"words", wordsMode}};
    const auto it = argc > 1 ? modes.find(argv[1]) : modes.end();
    if (it == modes.end()) return 2;
    const std::string bad = it->second();
    std::printf("steering_range_check %s: %s\n", argv[1], bad.empty() ? "OK" : bad.c_str());
    return bad.empty() ? 0 : 1;
}
