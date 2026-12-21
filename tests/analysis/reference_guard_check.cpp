// MG-2153 (backlog.cap_0521.ac01 / ac02): the reference guard on planted synthetic references only. Mode ac01: Q9 9a
// (empty initial state rebuilt from the brief) and 9b (reference bytes, ids, 16-note runs, titles and facts in any
// content; replay-confirmed tool results reported as coincidences). Mode ac02: the per-run verdict with the overlap
// alarm. Reports never use the words "original" or "clearance". Contract:
// specs/2153-mg-2153-originality-screen-system-guard/contracts/reference-guard.md.
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/reference_guard.h"
#include "midigenesis/core/project.h"

namespace {

#define RG_CHECK(x) do { if (!(x)) { std::printf("reference_guard_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

Track track(const std::string& name, TrackRole role, int channel = 0) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

void addSections(Composition& c, std::vector<std::pair<std::string, int>> secs) {
    int bar = 0;
    for (const auto& [label, bars] : secs) {
        Section s;
        s.label = label;
        s.startBar = bar;
        s.bars = bars;
        bar += bars;
        c.sections.push_back(s);
    }
}

// A planted synthetic line: 24 notes, a fixed pitch formula, one eighth apart (ticks at PPQ 480).
std::vector<Note> line(int base, int step, int count) {
    std::vector<Note> n;
    for (int i = 0; i < count; ++i) {
        Note x;
        x.start = i * 240 + (i % 3 == 0 ? 0 : 120);
        x.duration = 200;
        x.pitch = base + (i * step) % 12 + ((i / 5) % 2) * 12;
        n.push_back(x);
    }
    return n;
}

GuardReference refA() {
    GuardReference r;
    r.label = "planted-alpha";
    r.title = "Planted Alpha Study";
    r.facts = {"written in seven-eight for the guard test"};
    for (int i = 0; i < 300; ++i) r.fileBytes += static_cast<char>((i * 37 + 11) % 251);
    addSections(r.score, {{"alpha-a", 3}, {"alpha-b", 3}});
    Track lead = track("alpha lead", TrackRole::Lead);
    lead.notes = line(60, 7, 24);
    r.score.tracks.push_back(lead);
    Track drums = track("alpha drums", TrackRole::Drums, kPercussionChannel);
    drums.notes = line(36, 1, 20);
    r.score.tracks.push_back(drums);
    return r;
}

GuardReference refB() {
    GuardReference r;
    r.label = "planted-beta";
    r.title = "Bx";  // too short to search; reported as not searched
    addSections(r.score, {{"beta", 4}});
    Track pad = track("beta pad", TrackRole::Pad);
    pad.notes = line(52, 5, 20);
    r.score.tracks.push_back(pad);
    return r;
}

BriefShape brief() {
    BriefShape b;
    b.bars = 8;
    b.sections = {"intro", "main"};
    b.roles = {roleName(TrackRole::Lead), roleName(TrackRole::Bass)};
    return b;
}

Composition emptyInitial() {
    Composition c;
    addSections(c, {{"intro", 4}, {"main", 4}});
    c.tracks.push_back(track("lead", TrackRole::Lead));
    c.tracks.push_back(track("bass", TrackRole::Bass));
    return c;
}

std::string noteJson(const std::vector<Note>& notes, std::size_t from, std::size_t count, long long shift = 0) {
    std::string s = "{\"result\": {\"notes\": [";
    for (std::size_t i = from; i < from + count; ++i)
        s += std::string(i == from ? "" : ",") + "{\"pitch\": " + std::to_string(notes[i].pitch) + ", \"start\": " +
             std::to_string(notes[i].start + shift) + ", \"duration\": 200}";
    return s + "]}}";
}

int count(const Json& report, const std::string& reason) {
    int n = 0;
    for (const auto& f : report["findings"].asArray())
        if (f["reason"].asString() == reason) ++n;
    return n;
}

bool wordingClean(const Json& j) {
    std::string s = j.dump();
    for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s.find("original") == std::string::npos && s.find("clearance") == std::string::npos;
}

std::vector<GuardContent> cleanContents() {
    std::vector<GuardContent> c;
    c.push_back({"system_text", "request 1 system", "You write songs as MGL. Use the tools to read the score.", std::nullopt, false});
    c.push_back({"user_turn", "request 1 user 1", "Write a calm piece in D minor with a lead and a bass.", std::nullopt, false});
    c.push_back({"tool_description", "tool score.notes", "Returns the notes of one track as JSON.", std::nullopt, false});
    c.push_back({"tool_result", "request 2 tool 1", noteJson(line(48, 1, 20), 0, 20), std::nullopt, false});
    return c;
}

int ac01() {
    const std::vector<GuardReference> refs = {refA(), refB()};
    const GuardReference& a = refs[0];

    // 9a
    auto ok = initialStateCheck(emptyInitial(), brief(), refs);
    RG_CHECK(ok.ok() && ok.value()["pass"].asBool() && ok.value()["findings"].asArray().empty());
    RG_CHECK(wordingClean(ok.value()));
    Composition leftover = emptyInitial();
    leftover.tracks[0].notes = line(60, 2, 1);
    auto r = initialStateCheck(leftover, brief(), refs);
    RG_CHECK(r.ok() && !r.value()["pass"].asBool() && count(r.value(), "leftover_note") == 1);
    Composition hidden = emptyInitial();
    ChordEvent ch;
    ch.symbol = "Dm";
    hidden.chords.push_back(ch);
    r = initialStateCheck(hidden, brief(), refs);
    RG_CHECK(r.ok() && !r.value()["pass"].asBool() && count(r.value(), "hidden_snapshot") == 1);
    Composition tempo = emptyInitial();
    tempo.timeMap.setTempo(0, 90.0);
    r = initialStateCheck(tempo, brief(), refs);
    RG_CHECK(r.ok() && count(r.value(), "structure_mismatch") == 1 &&
             r.value()["findings"].asArray()[0]["place"].asString() == "tempo");
    Composition fromRef;  // the structure of planted-alpha, no notes
    addSections(fromRef, {{"alpha-a", 3}, {"alpha-b", 3}});
    fromRef.tracks.push_back(track("x", TrackRole::Lead));
    fromRef.tracks.push_back(track("y", TrackRole::Drums, kPercussionChannel));
    r = initialStateCheck(fromRef, brief(), refs);
    RG_CHECK(r.ok() && !r.value()["pass"].asBool() && count(r.value(), "structure_from_reference") >= 3 &&
             r.value()["findings"].asArray()[0]["reference"].asString() == "planted-alpha");
    // One field taken from a reference (the bar count of planted-beta) is traced on its own.
    Composition oneField = emptyInitial();
    oneField.sections[0].bars = 2;
    oneField.sections[1].bars = 2;
    r = initialStateCheck(oneField, brief(), refs);
    RG_CHECK(r.ok() && r.value()["findings"].asArray().size() == 1 && count(r.value(), "structure_from_reference") == 1 &&
             r.value()["findings"].asArray()[0]["reference"].asString() == "planted-beta");
    RG_CHECK(!initialStateCheck(emptyInitial(), brief(), {}).ok());
    RG_CHECK(initialStateCheck(emptyInitial(), brief(), {}).error().code == "guard.references");

    // 9b: clean content passes; the short title is reported as not searched.
    auto clean = injectionScan(cleanContents(), refs);
    RG_CHECK(clean.ok() && clean.value()["pass"].asBool());
    RG_CHECK(clean.value()["not_searched"].asArray().size() == 1);
    RG_CHECK(wordingClean(clean.value()));

    const std::string fileSha = sha256Hex(a.fileBytes);
    struct Case {
        GuardContent content;
        const char* reason;
    };
    const auto& lead = a.score.tracks[0].notes;
    Composition snap;
    Track t = track("copied", TrackRole::Lead);
    t.notes.assign(lead.begin() + 2, lead.begin() + 18);  // 16 notes
    for (auto& n : t.notes) n.start += 9600;              // shifted in time, same relative onsets
    snap.tracks.push_back(t);
    std::vector<Case> cases = {
        {{"user_turn", "u1", "here: " + a.fileBytes, std::nullopt, false}, "reference_bytes"},
        {{"song_facts", "f1", "data:" , std::nullopt, false}, "reference_bytes"},  // base64, filled below
        {{"tool_description", "d1", "x" + a.fileBytes.substr(50, 100) + "y", std::nullopt, false}, "reference_bytes"},
        {{"system_text", "s1", "reference " + fileSha, std::nullopt, false}, "reference_hash"},
        {{"system_text", "s2", "id " + fileSha.substr(0, 16) + " (truncated)", std::nullopt, false}, "reference_hash"},
        {{"tool_result", "t1", noteJson(lead, 4, 16, 4800), std::nullopt, false}, "reference_run"},
        {{"snapshot", "snap1", "", snap, false}, "reference_run"},
        {{"user_turn", "u2", "make it like planted alpha study please", std::nullopt, false}, "reference_title"},
        {{"song_facts", "f2", "Facts: Written in Seven-Eight for the guard test.", std::nullopt, false}, "reference_fact"},
    };
    {
        std::string b64;
        static const char* tb = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        const std::string& in = a.fileBytes;
        for (std::size_t i = 0; i < in.size(); i += 3) {
            unsigned v = static_cast<unsigned char>(in[i]) << 16;
            if (i + 1 < in.size()) v |= static_cast<unsigned char>(in[i + 1]) << 8;
            if (i + 2 < in.size()) v |= static_cast<unsigned char>(in[i + 2]);
            b64 += tb[(v >> 18) & 63];
            b64 += tb[(v >> 12) & 63];
            b64 += i + 1 < in.size() ? tb[(v >> 6) & 63] : '=';
            b64 += i + 2 < in.size() ? tb[v & 63] : '=';
        }
        cases[1].content.text += b64;
    }
    for (const auto& c : cases) {
        auto s = injectionScan({c.content}, refs);
        if (!s.ok() || s.value()["pass"].asBool() || count(s.value(), c.reason) < 1) {
            std::printf("reference_guard_check: FAIL case %s %s: %s\n", c.content.place.c_str(), c.reason,
                        s.ok() ? s.value().dump().c_str() : s.error().code.c_str());
            return 1;
        }
        const Json& f = s.value()["findings"].asArray()[0];
        RG_CHECK(f["check"].asString() == "9b" && f["kind"].asString() == c.content.kind &&
                 f["place"].asString() == c.content.place && f["reference"].asString() == "planted-alpha");
        RG_CHECK(wordingClean(s.value()));
    }
    // A note-block id of a track (not the file).
    {
        std::string block;
        std::vector<Note> sorted = lead;
        for (const auto& n : sorted) block += std::to_string(n.pitch) + " " + std::to_string(n.start) + " " + std::to_string(n.duration) + "\n";
        auto s = injectionScan({{"tool_result", "t2", "{\"block\": \"" + sha256Hex(block) + "\"}", std::nullopt, false}}, refs);
        RG_CHECK(s.ok() && count(s.value(), "reference_hash") == 1);
    }
    // 15 consecutive notes do not make a run; 16 do (SC-003). Drum notes never make a run.
    auto s15 = injectionScan({{"tool_result", "t3", noteJson(lead, 4, 15), std::nullopt, false}}, refs);
    RG_CHECK(s15.ok() && s15.value()["pass"].asBool());
    auto drums = injectionScan({{"tool_result", "t4", noteJson(a.score.tracks[1].notes, 0, 20), std::nullopt, false}}, refs);
    RG_CHECK(drums.ok() && drums.value()["pass"].asBool());
    // A replay-confirmed tool result is a coincidence: reported, not failing.
    auto replay = injectionScan({{"tool_result", "t5", noteJson(lead, 0, 20), std::nullopt, true}}, refs);
    RG_CHECK(replay.ok() && replay.value()["pass"].asBool() && replay.value()["coincidences"].asArray().size() == 1 &&
             replay.value()["coincidences"].asArray()[0]["reason"].asString() == "gen_replay_coincidence");
    // The same content not replay-confirmed fails.
    auto noReplay = injectionScan({{"tool_result", "t5", noteJson(lead, 0, 20), std::nullopt, false}}, refs);
    RG_CHECK(noReplay.ok() && !noReplay.value()["pass"].asBool());
    auto badKind = injectionScan({{"email", "e1", "x", std::nullopt, false}}, refs);
    RG_CHECK(!badKind.ok() && badKind.error().code == "guard.kind");
    std::printf("reference_guard_check ac01: OK\n");
    return 0;
}

int ac02() {
    const std::vector<GuardReference> refs = {refA(), refB()};
    GuardRun run;
    run.brief = brief();
    run.initial = emptyInitial();
    run.contents = cleanContents();
    run.finalSong = emptyInitial();
    run.finalSong.tracks[0].notes = line(48, 1, 32);
    run.finalSong.tracks[1].notes = line(36, 11, 16);
    auto clean = runGuard(run, refs);
    if (!clean.ok() || !clean.value()["pass"].asBool()) {
        std::printf("reference_guard_check: FAIL clean run: %s\n", clean.ok() ? clean.value().dump().c_str() : clean.error().code.c_str());
        return 1;
    }
    RG_CHECK(!clean.value()["overlap"]["fired"].asBool() && clean.value()["references"].asArray().size() == 2);
    RG_CHECK(wordingClean(clean.value()));

    GuardRun titled = run;
    titled.contents.push_back({"user_turn", "request 3 user 1", "Do it in the manner of Planted Alpha Study.", std::nullopt, false});
    auto t = runGuard(titled, refs);
    RG_CHECK(t.ok() && !t.value()["pass"].asBool() && count(t.value()["injection"], "reference_title") == 1);

    GuardRun copied = run;
    copied.finalSong.tracks[0].notes = refs[0].score.tracks[0].notes;
    auto c = runGuard(copied, refs);
    RG_CHECK(c.ok() && !c.value()["pass"].asBool() && c.value()["overlap"]["fired"].asBool());
    const auto& of = c.value()["overlap"]["findings"].asArray();
    RG_CHECK(!of.empty() && of[0]["check"].asString() == "overlap" && of[0]["reference"].asString() == "planted-alpha" &&
             of[0]["place"].asString() == "lead" && of[0]["kind"].asString() == "final_song");
    RG_CHECK(clean.value()["overlap"]["findings"].asArray().empty());
    RG_CHECK(c.value()["initial_state"]["pass"].asBool() && c.value()["injection"]["pass"].asBool());
    RG_CHECK(wordingClean(c.value()));

    GuardRun dirty = run;
    dirty.initial.tracks[1].notes = line(40, 3, 2);
    auto d = runGuard(dirty, refs);
    RG_CHECK(d.ok() && !d.value()["pass"].asBool() && !d.value()["initial_state"]["pass"].asBool());

    RG_CHECK(!runGuard(run, {}).ok());
    std::printf("reference_guard_check ac02: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(reference_guard_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") return ac01();
    if (mode == "ac02") return ac02();
    std::printf("reference_guard_check: give ac01 or ac02\n");
    return 2;
}
