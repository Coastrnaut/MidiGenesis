// MG-2644 (backlog.r8_371.ac01..ac04). Modes:
//   rates FIXTURES TRANSFORMS [--write]  the report of both detectors equals detector-rates.json; "always" and "never" detectors
//   labels FIXTURES TRANSFORMS           every planted-copy and seeded-fault label names exactly the changed events
//   voices                               a passage in the top, middle and lowest voice; findings judged from the notes
//   reorder                              tempo, metre and key move with their section
// Offline, no provider, 0 USD. Prints "planted_rates_check: OK <mode>".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include "midigenesis/analysis/fault_suite.h"
#include "midigenesis/analysis/metamorphic_relations.h"
#include "midigenesis/analysis/planted_rates.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/evolution/campaign_guards.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

int failures = 0;
#define EXPECT(cond, what)                                                                                \
    do {                                                                                                  \
        if (!(cond)) {                                                                                    \
            ++failures;                                                                                   \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__);              \
        }                                                                                                 \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    std::string s = ss.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

std::vector<PlantedSongSet> plantedSongs(const fs::path& fixtures, const fs::path& transforms) {
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(transforms / "labels-v2"))
        if (e.path().extension() == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    std::vector<PlantedSongSet> out;
    for (const auto& f : files) {
        PlantedSongSet s;
        s.id = f.stem().string();
        s.labels = Json::parse(readFile(f)).value();
        const auto plan = mgl::parseAny(readFile(fixtures / "r6" / "main" / "songs" / (s.id + ".mgl")));
        mgl::CompileOptions o;
        o.seed = static_cast<std::uint64_t>(s.labels["compile_seed"].asInt());
        const auto made = plan.ok() ? mgl::compile(*plan.document, o) : mgl::CompileResult{};
        EXPECT(made.ok() && compositionSha256(*made.composition) == s.labels["input_sha256"].asString(), s.id + " is the song of its labels");
        if (!made.ok()) continue;
        s.song = *made.composition;
        out.push_back(std::move(s));
    }
    EXPECT(out.size() == 24, "24 songs");
    return out;
}

// ---- ac01 ----
void rates(const fs::path& fixtures, const fs::path& transforms, bool write) {
    const auto songs = plantedSongs(fixtures, transforms);
    const Json report = plantedRates(songs, {{"top_voice", topVoiceDetector()}, {"all_voices", allVoicesDetector()}});
    EXPECT(!report.contains("problems"), "every planted song is the one of its label");
    const std::string text = report.dump(1) + "\n";
    const fs::path kept = transforms / "detector-rates.json";
    if (write) std::ofstream(kept, std::ios::binary) << text;
    EXPECT(readFile(kept) == text, "detector-rates.json is the fresh report; make it again with --write after an intended change");
    for (const Json& d : report["detectors"].asArray()) {
        std::int64_t cases = 0;
        for (const Json& t : d["transforms"].asArray()) {
            cases += t["planted"].asInt() + t["refused"].asInt();
            const Json& r = t["recall"];
            EXPECT(r["n"].asInt() == t["planted"].asInt() && r["low"].asDouble() <= r["rate"].asDouble() && r["rate"].asDouble() <= r["high"].asDouble(), "a rate lies in its interval");
            std::printf("%-10s %-12s recall %.3f [%.3f, %.3f] false %.3f other passage %.3f coincident %lld\n", d["name"].asString().c_str(), t["transform"].asString().c_str(), r["rate"].asDouble(),
                        r["low"].asDouble(), r["high"].asDouble(), t["false_positive_untouched"]["rate"].asDouble(), t["false_positive_other_passage"]["rate"].asDouble(), static_cast<long long>(t["coincident"].asInt()));
        }
        EXPECT(d["transforms"].size() == 7 && cases == 24 * 7 * 4, "7 transforms, 672 cases");
    }
    // A detector that always and one that never finds something, on two songs.
    const std::vector<PlantedSongSet> two(songs.begin(), songs.begin() + 2);
    const MotifDetector always = [](const Composition& c, const std::vector<Note>&) {
        std::vector<MotifFinding> out;
        for (const Track& t : c.tracks)
            for (Tick at = 0; at < 400 * 480; at += 120)
                for (const std::string& kind : developmentTypes()) {
                    MotifFinding f;
                    f.at.type = kind;
                    f.at.trackId = static_cast<std::int64_t>(t.id);
                    f.at.startTick = at;
                    f.secondReading = true;
                    out.push_back(f);
                }
        return out;
    };
    const Json planted = plantedRates(two, {{"always", always}, {"never", [](const Composition&, const std::vector<Note>&) { return std::vector<MotifFinding>{}; }}});
    for (const Json& t : planted["detectors"].asArray()[0]["transforms"].asArray())
        EXPECT(t["recall"]["rate"].asDouble() == 1 && t["false_positive_untouched"]["rate"].asDouble() == 1 && t["false_positive_other_passage"]["rate"].asDouble() == 1, "always: " + t.dump());
    for (const Json& t : planted["detectors"].asArray()[1]["transforms"].asArray())
        EXPECT(t["recall"]["rate"].asDouble() == 0 && t["recall"]["high"].asDouble() > 0 && t["false_positive_untouched"]["hits"].asInt() == 0, "never: " + t.dump());
    EXPECT(planted["detectors"].asArray()[1]["findings"].asArray()[0]["holds"]["rate"].isNull(), "a rate without cases is empty");
    EXPECT(report["not_established"].size() >= 4, "the report says what it does not show");
}

// ---- ac02 ----
void labels(const fs::path& fixtures, const fs::path& transforms) {
    const auto songs = plantedSongs(fixtures, transforms);
    int checked = 0, faults = 0, planted = 0;
    const auto none = [&](const Composition& a, const Composition& b, const Json& label, const std::string& tag) {
        const auto p = labelEventProblems(a, b, label);
        EXPECT(p.empty(), tag + ": " + (p.empty() ? std::string() : p.front()));
    };
    // Each planted label error must be named.
    const auto errors = [&](const Composition& a, const Composition& b, const Json& label, const std::string& tag) {
        for (const char* list : {"removed_notes", "moved_notes", "added_notes"}) {
            if (label["changes"][list].asArray().empty()) continue;
            for (const char* what : {"start", "velocity", "track_id", "twice", "left out"}) {
                Json bad = label;
                auto& all = bad["changes"][list].mutArray();
                if (std::string(what) == "twice") all.push_back(all.front());
                else if (std::string(what) == "left out") all.erase(all.begin());
                else all.front()[what] = all.front()[what].asInt() + 1;
                EXPECT(!labelEventProblems(a, b, bad).empty(), tag + ": a wrong label (" + list + ", " + what + ") is accepted");
                ++planted;
            }
        }
        for (const char* what : {"start", "pitch"}) {
            if (label["occurrences"].asArray().empty()) break;
            Json bad = label;
            Json& n = bad["occurrences"].mutArray()[0]["notes"].mutArray()[0];
            n[what] = n[what].asInt() + 1;
            EXPECT(!labelEventProblems(a, b, bad).empty(), tag + ": a wrong planted note (" + what + ") is accepted");
            ++planted;
        }
        for (const char* list : {"chords_replaced", "tempo_set", "section_changes"}) {
            if (label["changes"][list].asArray().empty()) continue;
            Json bad = label;
            bad["changes"][list].mutArray().erase(bad["changes"][list].mutArray().begin());
            EXPECT(!labelEventProblems(a, b, bad).empty(), tag + ": a left out " + list + " is accepted");
            ++planted;
        }
    };
    int number = 0;
    for (const auto& s : songs) {
        ++number;
        std::string last;
        for (const Json& l : s.labels["plantings"].asArray()) {
            if (l.contains("status")) continue;
            const auto made = plantTransform(s.song, {s.id, l["transform"].asString(), static_cast<int>(l["level"].asInt()), static_cast<std::uint64_t>(l["seed"].asInt())});
            const std::string tag = s.id + " " + l["transform"].asString() + " " + std::to_string(l["level"].asInt());
            EXPECT(made.ok(), tag);
            if (!made.ok()) continue;
            none(s.song, made->output, l, tag);
            ++checked;
            if (number <= 4 && last != l["transform"].asString()) errors(s.song, made->output, l, tag);
            last = l["transform"].asString();
        }
        std::uint64_t seed = 6810000 + 100 * static_cast<std::uint64_t>(number);  // seeds and acceptance of the fault set (MG-681)
        for (const std::string& cls : faultClasses()) {
            FaultRequest request{s.id, cls, seed++, {}};
            if (cls == "recurrence_over_ceiling")
                request.accept = [](const Composition& in, const Composition& out) {
                    const auto was = evo::exactRecurrence(in), is = evo::exactRecurrence(out);
                    return was.known && is.known && is.value > was.value;
                };
            const auto made = plantFault(s.song, request);
            if (!made.ok()) continue;  // a named refusal; MG-681 counts them
            none(s.song, made->output, made->label, s.id + " " + cls);
            errors(s.song, made->output, made->label, s.id + " " + cls);
            ++faults;
        }
    }
    std::printf("labels checked: %d planted copies, %d seeded faults; %d planted label errors\n", checked, faults, planted);
    EXPECT(checked > 600 && faults > 90 && planted > 500, "enough labels were checked");
}

// ---- ac03 ----
constexpr Tick kBar = 1920;
Note note(Tick start, Tick length, int pitch) {
    Note n;
    n.start = start;
    n.duration = length;
    n.pitch = pitch;
    n.velocity = 90;
    return n;
}
std::vector<Note> passage() { return {note(0, 480, 72), note(480, 240, 76), note(720, 240, 79), note(960, 480, 77)}; }

// A lead with the passage at bar 1 and a pad of three voices; at bar 5 the pad plays it in the given voice (0 = top).
Composition padded(int voice) {
    Composition c;
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setTempo(0, 120);
    const auto add = [&](const char* name, TrackRole role, int channel) -> Track& {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = channel;
        c.tracks.push_back(t);
        return c.tracks.back();
    };
    Track& lead = add("LEAD", TrackRole::Lead, 0);
    lead.notes = passage();
    lead.notes.push_back(note(6 * kBar, kBar, 74));
    Track& pad = add("PAD", TrackRole::Pad, 1);
    const int shift = std::vector<int>{0, -12, -24}[static_cast<std::size_t>(voice)];
    for (const Note& n : passage()) {
        for (int v = 0; v < 3; ++v)
            if (v != voice) pad.notes.push_back(note(4 * kBar + n.start, n.duration, std::vector<int>{84, 59, 47}[static_cast<std::size_t>(v)]));
        pad.notes.push_back(note(4 * kBar + n.start, n.duration, n.pitch + shift));
    }
    for (Track& t : c.tracks) {
        for (Note& n : t.notes) n.id = c.allocateId();
        t.sortEvents();
    }
    return c;
}

void voices() {
    const auto padFinding = [](const std::vector<MotifFinding>& all, const Composition& c) -> const MotifFinding* {
        for (const auto& f : all)
            if (!f.secondReading && f.at.trackId == static_cast<std::int64_t>(c.tracks[1].id) && f.at.startTick == 4 * kBar && f.at.matchedNotes == 4) return &f;
        return nullptr;
    };
    for (int voice = 0; voice < 3; ++voice) {
        Composition c = padded(voice);
        const auto all = allVoicesDetector()(c, passage());
        const auto* f = padFinding(all, c);
        EXPECT(f, "all voices: found in voice " + std::to_string(voice));
        EXPECT(!padFinding(topVoiceDetector()(c, passage()), c), "the top voice of the song is the lead, not the pad");
        if (!f) continue;
        EXPECT(findingHolds(c, passage(), f->at), "the finding holds: " + f->at.type);
        for (const int wrong : {1, -1, 12}) {
            DevelopmentOccurrence bad = f->at;
            bad.semitones += wrong;
            EXPECT(!findingHolds(c, passage(), bad), "a finding with another transposition holds");
        }
        for (const std::string& kind : developmentTypes()) {
            if (kind == f->at.type) continue;
            DevelopmentOccurrence bad = f->at;
            bad.type = kind;
            EXPECT(!findingHolds(c, passage(), bad), "a finding of the kind " + f->at.type + " also holds as " + kind);
        }
        // Without the lead, the top-voice detector reads the pad and finds the passage in its top voice only.
        c.tracks[0].notes.clear();
        EXPECT((padFinding(topVoiceDetector()(c, passage()), c) != nullptr) == (voice == 0), "top voice only: voice " + std::to_string(voice));
    }
}

// ---- ac04 ----
constexpr const char* kReorderPlan = R"(MGL 1
COMPOSITION "Reorder"
KEY C_MAJOR
TEMPO 100
METER 4/4
TEMPO 140 AT BAR 5
TEMPO 150 AT BAR 7 BEAT 2
METER 3/4 AT BAR 5
TEMPO 100 AT BAR 9
METER 4/4 AT BAR 9
SECTION A 4 BARS { HARMONY one }
SECTION B 4 BARS { HARMONY two }
SECTION C 4 BARS { HARMONY one }
SECTION D 2 BARS { HARMONY one }
HARMONY one { I | IV | V | I }
HARMONY two { I | IV | V | I ; MODULATE A_MINOR AT BAR 3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
)";

// Tempo, metre and key at every bar of a section, by its name.
std::map<std::string, std::string> stateOfSections(const Composition& c) {
    std::map<std::string, std::string> out;
    for (const Section& s : c.sections) {
        std::string text;
        for (int b = s.startBar; b < s.startBar + s.bars; ++b) {
            const Tick at = c.timeMap.barToTick(b), next = c.timeMap.barToTick(b + 1);
            KeySignature key = c.key;
            for (const auto& k : c.keyChanges)
                if (k.bar <= b) key = k.key;
            text += std::to_string(c.timeMap.microsAt(at)) + "/" + std::to_string(c.timeMap.microsAt(next - 1)) + "/" + std::to_string(next - at) + "/" + std::to_string(key.tonic) + key.scale + " ";
        }
        out[s.label] = text;
    }
    return out;
}

void reorder() {
    const auto parsed = mgl::parseText(kReorderPlan);
    for (const auto& d : parsed.diagnostics) std::printf("  plan: %s %s\n", d.code.c_str(), d.message.c_str());
    EXPECT(parsed.ok(), "the plan of the test is valid");
    if (!parsed.ok()) return;
    const mgl::Document& plan = *parsed.document;
    const auto compiled = [](const mgl::Document& d) {
        const auto r = mgl::compile(d);
        for (const auto& x : r.diagnostics)
            if (x.severity == mgl::Severity::Error) std::printf("  compile: %s %s\n", x.code.c_str(), x.message.c_str());
        EXPECT(r.ok(), "the plan compiles");
        return r.ok() ? *r.composition : Composition{};
    };
    const auto before = stateOfSections(compiled(plan));
    EXPECT(before.size() == 4 && before.at("B") != before.at("C"), "the sections differ before the change");
    std::vector<int> order{0, 1, 2, 3};
    int plans = 0;
    while (std::next_permutation(order.begin() + 1, order.end())) {
        ++plans;
        const auto moved = mr::reorderSections(plan, order);
        EXPECT(moved.ok(), "the order is accepted");
        if (!moved.ok()) continue;
        const Composition song = compiled(moved->value);
        const auto after = stateOfSections(song);
        for (const auto& [name, state] : before) EXPECT(after.count(name) && after.at(name) == state, "section " + name + " was " + state + ", is " + (after.count(name) ? after.at(name) : "gone"));
        EXPECT(song.sections[1].label == plan.sections[static_cast<std::size_t>(order[1])].name, "the sections are in the new order");
        std::vector<int> back(4);
        for (std::size_t i = 0; i < 4; ++i) back[static_cast<std::size_t>(order[i])] = static_cast<int>(i);
        const auto undone = mr::reorderSections(moved->value, back);
        EXPECT(undone.ok() && mgl::sameAst(undone->value, plan), "undoing gives back the plan");
        mr::RelationParams params;
        params.permutation = order;
        EXPECT(mr::checkDeclaredDocument("section_reorder", params, plan, moved->value).empty(), "the declared change is accepted");
        mgl::Document old = plan;  // planted fault: the tempo and metre changes stay at their old bars
        for (std::size_t i = 0; i < 4; ++i) old.sections[i] = plan.sections[static_cast<std::size_t>(order[i])];
        const bool sameByChance = stateOfSections(compiled(old)) == before;
        EXPECT(sameByChance == mr::checkDeclaredDocument("section_reorder", params, plan, old).empty(), "changes that did not move are reported");
    }
    EXPECT(plans == 5, "five other orders");
    // Without later changes: only the sections move.
    mgl::Document steady = plan;
    steady.tempos.resize(1);
    steady.meters.resize(1);
    const auto moved = mr::reorderSections(steady, {0, 2, 1, 3});
    mgl::Document want = steady;
    std::swap(want.sections[1], want.sections[2]);
    EXPECT(moved.ok() && mgl::sameAst(moved->value, want), "a plan without later changes is reordered as before");
}

}  // namespace

MG_TEST_MAIN_ARGS(planted_rates_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "rates" && argc >= 4) rates(argv[2], argv[3], argc > 4 && std::string(argv[4]) == "--write");
    else if (mode == "labels" && argc == 4) labels(argv[2], argv[3]);
    else if (mode == "voices") voices();
    else if (mode == "reorder") reorder();
    else {
        std::printf("usage: planted_rates_check rates FIXTURES TRANSFORMS [--write] | labels FIXTURES TRANSFORMS | voices | reorder\n");
        return 2;
    }
    if (failures) return 1;
    std::printf("planted_rates_check: OK %s\n", mode.c_str());
    return 0;
}
