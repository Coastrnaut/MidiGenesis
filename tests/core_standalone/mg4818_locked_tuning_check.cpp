// MG-4818: a plan never retunes locked music. The song is synthetic: a lead, chords, a bass and drums in 19 equal steps (EDO19).
//   rule               which locks protect the tuning, what counts as another tuning, and the words of the refusal
//   songs              the ways into a song folder: plan apply, change.commit, an assistant's change, a merge
//   mcp                mgl.compile_candidate over a song and over an opened project
//   commands EXE DIR   mgl compile --base and studio-free files: nothing is written when refused, and the exported MIDI of a locked
//                      lead sounds as before when the plan has no TUNING
// What a note sounds at is read from the MIDI bytes: note number, pitch bend with its range, and key-tuning messages (MG-3916).
// Planted faults: the lock check without the tuning, and a compile that loses it; the checks below find both.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/tuning_table.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "subprocess.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
int g_failed = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failed;
    std::printf("FAIL %s\n", what.c_str());
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

constexpr Tick kBar = 1920;
const std::string kEdo19 = "TUNING EDO19 0 189.474 378.947 505.263 694.737 884.211 1073.684\n";
const std::string kJust = "TUNING JUST 0 203.91 386.314 498.045 701.955 884.359 1088.269\n";

std::string plan(const std::string& tuning, const std::string& key = "D_MAJOR") {
    return "MGL 1\nCOMPOSITION \"Steps\"\nPPQ 480\nTEMPO 96\nKEY " + key + "\n" + tuning +
           "SECTION A 4 BARS\nHARMONY main { D | G | A | D }\n"
           "THEME TUNE { MOTIF D5 E5 F#5 A5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
           "TRACK LEAD { ROLE LEAD; THEME TUNE; CHANNEL 1 }\n"
           "TRACK CHORDS { ENGINE comp_block; ROLE CHORDS; REGISTER C4..C5; CHANNEL 2 }\n"
           "TRACK LOW { ENGINE bass_octave; ROLE BASS; CHANNEL 3 }\n"
           "TRACK KIT { ENGINE drums_rock; ROLE DRUMS }\n";
}

mgl::CompileResult compiled(const std::string& text, const Composition* base = nullptr) {
    const auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return {};
    mgl::CompileOptions o;
    o.seed = 5;
    o.base = base;
    return mgl::compile(*parsed.document, o);
}

// ---- what a player hears, from the bytes: start -> cents, for every note of one track ----
using Heard = std::vector<std::pair<Tick, double>>;
Heard heard(const std::vector<std::uint8_t>& file, const std::string& trackName) {
    const auto smf = midi::readSmf(file);
    if (!smf.ok()) return {};
    Heard out;
    for (const auto& track : smf->tracks) {
        const bool wanted = std::any_of(track.events.begin(), track.events.end(), [&](const midi::RawEvent& e) {
            return e.isMeta() && e.metaType == 0x03 && std::string(e.data.begin(), e.data.end()) == trackName;
        });
        if (!wanted) continue;
        struct Channel { int high = 127, low = 127; double range = 200; int bend = 0; bool byKey = false; };
        std::map<int, Channel> channels;
        std::map<int, double> keys;  // key -> cents, tuning program 0
        for (const auto& e : track.events) {
            if (e.isSysEx()) {
                if (e.data.size() >= 10 && e.data[2] == 0x08 && e.data[3] == 0x02 && e.data[4] == 0 && e.data[5] == 1)
                    keys[e.data[6]] = 100.0 * (e.data[7] + (e.data[8] * 128 + e.data[9]) / 16384.0);
                continue;
            }
            if (e.isMeta() || e.data.empty()) continue;
            Channel& c = channels[e.channel()];
            const int a = e.data[0], b = e.data.size() > 1 ? e.data[1] : 0;
            if (e.kind() == 0xB0) {
                if (a == 101) c.high = b;
                if (a == 100) c.low = b;
                if (a == 6 && c.high == 0 && c.low == 0) c.range = 100.0 * b;
                if (a == 6 && c.high == 0 && c.low == 3) c.byKey = true;
            }
            if (e.kind() == 0xE0) c.bend = a + 128 * b - 8192;
            if (e.kind() == 0x90 && b > 0) {
                const auto tuned = keys.find(a);
                out.push_back({e.tick, (c.byKey && tuned != keys.end() ? tuned->second : 100.0 * a) + c.bend / 8192.0 * c.range});
            }
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}
std::vector<std::uint8_t> exported(const Composition& c) { return midi::writeSmf(midi::compositionToSmf(c, midi::SmfExportVersion::V3)); }
bool soundsTheSame(const Heard& a, const Heard& b) {
    if (a.empty() || a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].first != b[i].first || std::abs(a[i].second - b[i].second) > 0.1) return false;
    return true;
}

using Edit = std::function<void(Composition&)>;
Composition with(Composition c, const Edit& e) {
    e(c);
    return c;
}
Track& named(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return t;
    return c.tracks.front();
}
Edit region(std::uint8_t kinds, const char* aspect, const char* track) {
    return [=](Composition& c) {
        RegionLock l;
        l.id = "rl1";
        l.start = kBar;
        l.end = 2 * kBar;
        l.kinds = kinds;
        l.aspect = aspect;
        l.reason = "approved";
        l.tracks = {named(c, track).id};
        (void)setRegionLocks(c, {l});
    };
}
struct LockKind {
    const char* name;
    Edit lock;
    bool pitched;       // protects a sounding pitch
    const char* words;  // in the refusal
};
std::vector<LockKind> lockKinds() {
    return {{"track", [](Composition& c) { named(c, "LEAD").locked = true; }, true, "track 'LEAD' is locked"},
            {"note", [](Composition& c) { named(c, "LEAD").notes[2].locked = true; }, true, "a note of track 'LEAD' is locked"},
            {"section", [](Composition& c) { c.sections[0].locked = true; }, true, "section 'A' is locked"},
            {"region", region(kRegionAllKinds, "all", "LEAD"), true, "region lock rl1 is locked"},
            {"edit region", region(kRegionNotes, "edit", "LEAD"), true, "region lock rl1 is locked"},
            {"unreadable regions", [](Composition& c) { c.metadata[kRegionLocksKey] = "not a list"; }, true, "the whole song"},
            {"chord", [](Composition& c) { c.chords[1].locked = true; }, false, ""},
            {"drums", [](Composition& c) { named(c, "KIT").locked = true; }, false, ""},
            {"drum note", [](Composition& c) { named(c, "KIT").notes[0].locked = true; }, false, ""},
            {"time region", region(kRegionNotes, "time", "LEAD"), false, ""},
            {"controller region", region(kRegionControls, "all", "LEAD"), false, ""},
            {"drum region", region(kRegionAllKinds, "all", "KIT"), false, ""}};
}

void setTuning(Composition& c, const std::string& text) {
    if (text.empty()) c.metadata.erase(midi::kTuningMetadata);
    else c.metadata[midi::kTuningMetadata] = text;
}

int rule() {
    const auto made = compiled(plan(kEdo19));
    check(made.ok(), "the song compiles");
    if (!made.ok()) return 1;
    const Composition song = *made.composition;
    const std::string just = compiled(plan(kJust)).composition->metadata.at(midi::kTuningMetadata);

    // Every lock: refused exactly when it protects a pitch. The check that the tuning is what refuses: the same step without it.
    for (const auto& k : lockKinds()) {
        const Composition locked = with(song, k.lock);
        for (const std::string& other : {just, std::string()}) {
            const Composition after = with(locked, [&](Composition& c) { setTuning(c, other); });
            const auto keys = orch::lockViolations(locked, after);
            const bool found = std::find(keys.begin(), keys.end(), orch::kTuningLockKey) != keys.end();
            check(found == k.pitched, std::string(k.name) + ": another tuning is " + (k.pitched ? "refused" : "allowed"));
            const auto st = orch::checkLocksBeforeSaving(locked, after);
            if (k.pitched) {
                const std::string to = other.empty() ? "12 equal semitones" : "just";
                check(!st.ok() && has(st.error().message, "the song's tuning would change from edo19 to " + to + ", and ") && has(st.error().message, k.words),
                      std::string(k.name) + ": the words: " + (st.ok() ? "allowed" : st.error().message));
            }
            if (std::string(k.name) != "unreadable regions")
                check(ws::checkPersonEdit(locked, after).ok() == !k.pitched, std::string(k.name) + ": a person's step gets the same answer");
        }
    }
    check(orch::lockViolations(song, with(song, [&](Composition& c) { setTuning(c, just); })).empty(), "without a lock the tuning may change");

    // What is another tuning.
    const Composition locked = with(song, lockKinds()[0].lock);
    const std::string edo = song.metadata.at(midi::kTuningMetadata);
    const auto step = [&](const std::string& from, const std::string& to) {
        return orch::lockViolations(with(locked, [&](Composition& c) { setTuning(c, from); }), with(locked, [&](Composition& c) { setTuning(c, to); })).empty();
    };
    check(step(edo, "OTHER" + edo.substr(edo.find(' '))), "another name for the same pitches is the same tuning");
    check(step("", "EQUAL 0 0 0 0 0 0 0 0 0 0 0 0") && step("EQUAL 0 0 0 0 0 0 0 0 0 0 0 0", ""), "no tuning equals 12 equal semitones");
    check(!step("broken text", "other broken text") && step("broken text", "broken text"), "a tuning that cannot be read is compared as text");

    // Unlock and retune in one step.
    const Composition both = with(song, [&](Composition& c) { setTuning(c, just); });
    const auto st = ws::checkPersonEdit(locked, both);
    check(!st.ok() && st.error().code == "ws.service.lock_change_content" && has(st.error().message, "from edo19 to just"), "unlocking and retuning in one step is refused");

    // Another KEY moves the tuning (ruling 295); without a tuning it moves no note.
    const Composition otherKey = *compiled(plan(kEdo19, "E_MAJOR"), &locked).composition;
    const auto key = orch::checkLocksBeforeSaving(locked, otherKey, orch::ControllerSource::PlanOnly);
    check(!key.ok() && has(key.error().message, "from D major to E major") && has(key.error().message, "edo19") && has(key.error().message, "track 'LEAD' is locked"),
          "another key in a tuned song is refused and names both: " + (key.ok() ? std::string("allowed") : key.error().message));
    const Composition plain = with(*compiled(plan("")).composition, lockKinds()[0].lock);
    check(orch::checkLocksBeforeSaving(plain, *compiled(plan("", "E_MAJOR"), &plain).composition, orch::ControllerSource::PlanOnly).ok(), "another key without a tuning is allowed");
    check(has(orch::tuningChangeText(plain, locked), "from 12 equal semitones to edo19"), "the usual semitones have a name");

    // A plan without TUNING keeps it, says so, and the locked lead sounds as before; also with another KEY.
    for (const char* k : {"D_MAJOR", "E_MAJOR"}) {
        const auto kept = compiled(plan("", k), &locked);
        check(kept.ok() && kept.composition->metadata.at(midi::kTuningMetadata) == edo, std::string("the tuning is kept exactly, KEY ") + k);
        check(mgl::tuningKeptText(kept.diagnostics) == "the plan has no TUNING, so the song keeps its tuning edo19", "the note names the tuning");
        if (kept.ok()) check(soundsTheSame(heard(exported(locked), "LEAD"), heard(exported(*kept.composition), "LEAD")), std::string("the locked lead sounds as before, KEY ") + k);
    }
    check(mgl::tuningKeptText(compiled(plan(kEdo19), &locked).diagnostics).empty() && mgl::tuningKeptText(compiled(plan(""), &plain).diagnostics).empty() &&
              mgl::tuningKeptText(compiled(plan("")).diagnostics).empty(), "no note when nothing is kept");
    check(compiled(plan("")).composition->metadata.count(midi::kTuningMetadata) == 0, "a new song without TUNING has none");

    // The listener hears what it should: key-tuning messages too. Planted: the tuning lost sounds different.
    check(!soundsTheSame(heard(exported(locked), "LEAD"), heard(exported(with(locked, [](Composition& c) { setTuning(c, ""); })), "LEAD")), "planted: a lost tuning is heard");
    Composition full = locked;
    for (int i = 0; i < 8; ++i) {
        Track t = named(full, "CHORDS");
        t.id = full.allocateId();
        for (auto& n : t.notes) n.id = full.allocateId();
        // MG-3916 T010 and MG-5363: a key is tuned by message only when no other part sounds on it, so one copy plays two octaves up.
        if (i == 7)
            for (auto& n : t.notes) n.pitch = std::min(127, n.pitch + 24);
        t.name = "P" + std::to_string(i);
        t.channel = 3 + i + (3 + i >= 9 ? 1 : 0);
        full.tracks.push_back(t);
    }
    const auto many = exported(full);
    const auto smf = midi::readSmf(many);
    bool byKey = false;
    if (smf.ok())
        for (const auto& t : smf->tracks)
            for (const auto& e : t.events) byKey = byKey || e.isSysEx();
    check(byKey, "a crowded song is partly tuned by messages");
    const auto tooMany = compiled(plan(""), &full);
    check(!tooMany.ok() || tooMany.composition->metadata.count(midi::kTuningMetadata) == 1, "a kept tuning is refused or kept, never lost");
    return 0;
}

// ---- song folders ----
struct Folder {
    ws::MemoryWorkspaceStore store;
    ws::WorkspaceService svc;
    ws::DocumentBridge main;
    bool ready = false;
    explicit Folder(const Edit& lock = {})
        : svc(ws::WorkspaceService::create(store, "tuning").take()), main(ws::DocumentBridge::attach(svc).take()) {
        if (!ws::compilePlan(main, {plan(kEdo19), 5, main.token(), "first plan"}).ok()) return;
        ready = !lock || main.edit(with(main.score(), lock), "lock").ok();
    }
};

void refusedAs(const std::string& what, const std::string& answer, const std::string& code, const std::string& to) {
    check(has(answer, code) && has(answer, "from edo19 to " + to), what + " is refused and names the tunings: " + answer);
}
template <class R> std::string answerOf(const R& r) { return r.ok() ? "ok" : r.error().code + " " + r.error().message; }

int songs() {
    for (const auto& k : lockKinds()) {
        if (!k.pitched || std::string(k.name) == "unreadable regions") continue;
        const std::string name = k.name;
        Folder f(k.lock);
        check(f.ready, name + ": the song folder is ready");
        if (!f.ready) continue;
        const std::string token = f.main.token();
        const Heard before = heard(exported(f.main.score()), "LEAD");
        const Composition other = with(f.main.score(), [](Composition& c) { setTuning(c, ""); });

        refusedAs(name + ": plan apply", answerOf(ws::compilePlan(f.main, {plan(kJust), 5, token, "other tuning"})), "ws.service.locked", "just");
        // change.commit, as `studio do change.commit` sends it
        Json p = Json::object();
        p["branch"] = Json("main");
        p["base"] = Json(token);
        p["kind"] = Json("manual_edit");
        p["reason"] = Json("whole song");
        p["score"] = toJson(other);
        const Json said = ws::executeCommand(f.svc, ws::makeCommand("change.commit", p), ws::Actor::user());
        check(!said["ok"].asBool(true), name + ": change.commit is refused");
        refusedAs(name + ": change.commit", said["error"].dump(), "ws.service.locked", "12 equal semitones");
        // an assistant's change, before a person could approve it
        const auto head = f.svc.snapshot("main");
        auto proposed = ws::envelopeWithScore(head->envelope, other, "assistant change");
        check(proposed.ok(), name + ": the proposal is built");
        if (proposed.ok())
            refusedAs(name + ": an assistant's change", answerOf(ws::saveCandidate(f.svc, head.value(), "assistant/t", proposed.value(), "assistant", "retune")), "ws.service.locked",
                      "12 equal semitones");
        f.main = ws::DocumentBridge::attach(f.svc).take();
        check(f.main.token() == token, name + ": nothing was written");

        std::string kept;
        ws::CompileRequest r{plan(""), 5, f.main.token(), "no tuning"};
        r.tuningKept = &kept;
        const auto done = ws::compilePlan(f.main, r);
        check(done.ok(), name + ": a plan without TUNING is accepted: " + answerOf(done));
        check(has(kept, "keeps its tuning edo19"), name + ": and says that the tuning stays");
        check(soundsTheSame(before, heard(exported(f.main.score()), "LEAD")), name + ": the lead sounds as before");
        // MG-4841 stays closed: the unchanged plan over a song with any lock
        const auto same = ws::compilePlan(f.main, {plan(kEdo19), 5, f.main.token(), "same plan"});
        check(same.ok(), name + ": the unchanged plan is accepted: " + answerOf(same));
    }
    // A merge leaves the draft's tuning out while the lead is locked, and takes it otherwise.
    for (const bool locked : {true, false}) {
        Folder f;
        check(f.ready, "the song folder is ready");
        check(f.svc.createBranch("draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok(), "a draft");
        auto draft = ws::DocumentBridge::attach(f.svc, "draft").take();
        check(draft.edit(with(draft.score(), [](Composition& c) { setTuning(c, ""); }), "usual semitones").ok(), "the draft is retuned");
        if (locked) check(f.main.edit(with(f.main.score(), lockKinds()[0].lock), "lock").ok(), "the lead is locked on main");
        const auto staged = ws::stageMerge(f.svc, "main", "draft", {});
        check(staged.ok(), "the merge is staged: " + answerOf(staged));
        if (!staged.ok()) continue;
        check(staged->proposed.score.metadata.count(midi::kTuningMetadata) == (locked ? 1u : 0u), locked ? "the tuning stays" : "the tuning comes over");
        const bool named = std::any_of(staged->leftOut.begin(), staged->leftOut.end(), [](const ws::MergeLeftOut& l) { return has(l.part, midi::kTuningMetadata) && l.reason == "locked"; });
        check(named == locked, "the merge names the tuning as left out because of a lock");
    }
    return 0;
}

// ---- MCP ----
struct Mcp {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    int id = 1;
    explicit Mcp(const fs::path& root) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ToolRegistry r = mcp::builtinRegistry();
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        o.workspace = sessions.get();
        (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(std::move(r), std::move(o));
    }
    Json call(const char* tool, Json arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = std::move(arguments);
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json("tools/call");
        msg["params"] = std::move(params);
        return (*server->handle(msg))["result"];
    }
};

int mcpRoutes(const std::string& work) {
    const fs::path root = pathFromUtf8(work) / "mcp";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    const std::string source = plan(kEdo19);
    check(midi::writeFileAtomic(pathToUtf8(root / "song.mgl"), std::vector<std::uint8_t>(source.begin(), source.end())).ok(), "the plan is written");
    Mcp m(root);
    check(ws::compilePlan(*m.person, {plan(kEdo19), 5, m.person->token(), "plan"}).ok(), "the song is compiled");
    check(m.person->edit(with(m.person->score(), lockKinds()[0].lock), "lock").ok(), "the lead is locked");

    Json song = Json::object(), session = Json::object();
    song["base_revision"] = Json(m.person->token());
    const Json opened = m.call("workspace.open_session", Json::object());
    session["session_id"] = opened["structuredContent"]["session_id"];
    const Json projects = m.call("workspace.list_projects", session);
    session["project_id"] = projects["structuredContent"]["projects"].asArray().empty() ? Json("") : projects["structuredContent"]["projects"].asArray()[0]["project_id"];
    const Json project = m.call("workspace.open_project", session);
    check(!project["isError"].asBool(false), "the project is opened: " + project.dump());
    // A plan file holds no locked track, so the lock is set on the opened project itself.
    mcp::Session* opens = m.sessions->session(session["session_id"].asString());
    check(opens && opens->open.size() == 1, "one project is open");
    if (opens)
        for (auto& [id, p] : opens->open) p.project.score = with(p.project.score, lockKinds()[0].lock);

    for (const auto& [name, target] : {std::pair<std::string, Json>{"song", song}, {"session", session}}) {
        for (const auto& [text, part] : {std::pair<std::string, std::string>{plan(kJust), "from edo19 to just"}, {plan(kEdo19, "E_MAJOR"), "from D major to E major"}}) {
            Json a = target;
            a["source"] = Json(text);
            a["seed"] = Json(5);
            const Json r = m.call("mgl.compile_candidate", a);
            check(r["isError"].asBool(false) && has(r.dump(), "mcp.compile.locked") && has(r.dump(), part), name + ": refused, naming " + part + ": " + r.dump().substr(0, 600));
        }
        Json a = target;
        a["source"] = Json(plan(""));
        a["seed"] = Json(5);
        const Json r = m.call("mgl.compile_candidate", a);
        check(!r["isError"].asBool(false) && has(r["structuredContent"]["heard"].dump(), "keeps its tuning edo19"), name + ": kept and said: " + r.dump().substr(0, 600));
    }
    fs::remove_all(root, ec);
    return 0;
}

// ---- the command line ----
int commands(const std::string& exe, const std::string& work) {
    const fs::path dir = pathFromUtf8(work);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    const auto file = [&](const char* name) { return pathToUtf8(dir / name); };
    const auto write = [&](const char* name, const std::string& text) {
        check(midi::writeFileAtomic(file(name), std::vector<std::uint8_t>(text.begin(), text.end())).ok(), std::string("write ") + name);
    };
    const auto run = [&](std::vector<std::string> args) {
        mgh::RunSpec s;
        s.program = exe;
        s.args = std::move(args);
        return mgh::run(s);
    };
    const Composition locked = with(*compiled(plan(kEdo19)).composition, lockKinds()[0].lock);
    check(saveProject(file("song.mgproj"), locked).ok(), "the project is written");
    write("just.mgl", plan(kJust));
    write("key.mgl", plan(kEdo19, "E_MAJOR"));
    write("none.mgl", plan(""));
    for (const auto& [name, part] : {std::pair<std::string, std::string>{"just", "from edo19 to just"}, {"key", "from D major to E major"}}) {
        const auto r = run({"mgl", "compile", file((name + ".mgl").c_str()), "--base", file("song.mgproj"), "--seed", "5", "--out", file((name + ".mid").c_str()), "--project",
                            file((name + ".mgproj").c_str())});
        check(r.exitCode == 5 && has(r.err, "locks.refused") && has(r.err, part) && has(r.err, "track 'LEAD' is locked"), name + ".mgl is refused: exit " + std::to_string(r.exitCode) + " " + r.err);
        check(!fs::exists(dir / (name + ".mid")) && !fs::exists(dir / (name + ".mgproj")), name + ".mgl: no file is written");
    }
    const auto r = run({"mgl", "compile", file("none.mgl"), "--base", file("song.mgproj"), "--seed", "5", "--out", file("none.mid"), "--project", file("none.mgproj")});
    check(r.exitCode == 0 && has(r.err, "mgl.compile.tuning_kept") && has(r.err, "keeps its tuning edo19"), "none.mgl keeps the tuning and says so: exit " + std::to_string(r.exitCode) + " " + r.err);
    const auto midi = midi::readFileBytes(file("none.mid"));
    check(midi.ok() && soundsTheSame(heard(exported(locked), "LEAD"), heard(midi.value(), "LEAD")), "the locked lead of the written MIDI sounds as before");
    const auto saved = loadProject(file("none.mgproj"));
    check(saved.ok() && saved->metadata.count(midi::kTuningMetadata) == 1, "the written project has the tuning");
    fs::remove_all(dir, ec);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4818_locked_tuning_check, int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "";
    if (what == "rule") (void)rule();
    else if (what == "songs") (void)songs();
    else if (what == "mcp" && argc > 2) (void)mcpRoutes(argv[2]);
    else if (what == "commands" && argc > 3) (void)commands(argv[2], argv[3]);
    else {
        std::fprintf(stderr, "usage: mg4818_locked_tuning_check rule | songs | mcp DIR | commands EXE DIR\n");
        return 2;
    }
    if (g_failed) return 1;
    std::printf("mg4818_locked_tuning_check %s: OK\n", what.c_str());
    return 0;
}
