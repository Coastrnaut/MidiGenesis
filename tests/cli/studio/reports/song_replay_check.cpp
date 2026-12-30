// MG-2609: the build of every version and audit row, and the replay of a song's kept plans.
// replay, difference, sound_rules (MG-5322), toolchain, creation DIR, changed_file DIR, two_builds, audit.
#include "mg_test_main.h"

#include <algorithm>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/replay.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/history_replay.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/revision_provenance.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

mgl::Project madeFrom(const std::string& plan, std::uint64_t seed, int soundRules) {
    const auto parsed = mgl::parseText(plan);
    mgl::Project p;
    EXPECT(parsed.ok(), "the plan of the test is valid");
    if (!parsed.ok()) return p;
    p.plan = *parsed.document;
    mgl::CompileOptions options;
    options.seed = seed;
    options.soundRules = soundRules;
    const auto compiled = mgl::compile(p.plan, options);
    EXPECT(compiled.ok(), "the plan of the test compiles");
    if (compiled.ok()) p.score = *compiled.composition;
    return p;
}

std::string bandPlan(int tempo, const std::string& verse) {
    return "MGL 1\nCOMPOSITION \"Replay\"\nKEY C_MAJOR\nTEMPO " + std::to_string(tempo) + "\nMETER 4/4\nSECTION VERSE 4 BARS { TYPE VERSE; " + verse + R"( }
HARMONY main { C | G | Am | F }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }
)";
}

mgl::Project planned(int tempo, std::uint64_t seed) { return madeFrom(bandPlan(tempo, "ENERGY 0.5"), seed, mgl::CompileOptions{}.soundRules); }

// MG-5322: a section with an ENERGY and a TENSION, in which sound rules 2 and 3 give other loudness.
mgl::Project tense(int tempo, int soundRules) { return madeFrom(bandPlan(tempo, "ENERGY 0.6; TENSION 0.9"), 7, soundRules); }

std::string saveCompiled(Song& song, const mgl::Project& p, std::optional<ws::PlanOrigin> origin = std::nullopt) {
    auto svc = song.service();
    ws::ChangeRequest req{"main", svc.snapshot("main").value().token.str(), ws::envelopeFromProject(p).value(), ws::ChangeKind::MglCompile, "compiled", "song", {}};
    req.planOrigin = std::move(origin);
    const auto done = svc.commit(req, ws::Actor::user());
    EXPECT(done.ok(), "the compiled plan is stored" + (done.ok() ? std::string() : ": " + done.error().message));
    return done.ok() ? done->revision.str() : std::string();
}

Composition oneBass() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    play(c, 0, 1, 2, 4, 36);
    return c;
}

const Json& versionOf(const Json& result, const std::string& revision) {
    for (const Json& v : result["versions"].asArray())
        if (v["revision"].asString() == revision) return v;
    static const Json none;
    return none;
}

// Every kept plan makes its version again; edited and planless versions say why they are not replayed.
void replay() {
    Song song(oneBass());
    Answer empty = song.studio({"song", "replay"});
    EXPECT(empty.code == 0 && empty.result()["outcome"].asString() == "nothing_to_replay", "a song without a plan has nothing to replay: " + empty.text());
    const std::string first = saveCompiled(song, planned(120, 7), ws::PlanOrigin{"model-a", 1});
    const std::string second = saveCompiled(song, planned(90, 8));
    const std::size_t versions = song.versions(), events = song.events();
    const Answer r = song.studio({"song", "replay"});
    EXPECT(r.code == 0 && r.result()["schema"].asString() == "mg.studio.song_replay/1" && r.result()["outcome"].asString() == "reproduced", "both plans replay: " + r.text());
    EXPECT(r.result()["counts"]["reproduced"].asInt() == 2 && r.result()["counts"]["not_replayable"].asInt() == 2 && r.result()["first_difference"].isNull(), "the counts per state: " + r.text());
    EXPECT(versionOf(r.result(), first)["model"].asString() == "model-a" && versionOf(r.result(), second)["model"].isNull(), "the model of a version is the one recorded with it");
    EXPECT(versionOf(r.result(), first)["author"].asString() == "user" && versionOf(r.result(), first)["author_type"].asString() == "user", "the author of a version: " + versionOf(r.result(), first).dump());
    EXPECT(r.result()["versions"].asArray().front()["reason"].asString() == "initial", "the empty first version has no plan");
    EXPECT(r.result()["not_established"].size() >= 3, "the report says what it does not show");
    EXPECT(song.studio({"song", "replay"}).out == r.out, "the same song gives the same report");
    EXPECT(song.versions() == versions && song.events() == events, "the replay stores nothing");
    auto svc = song.service();
    const auto limited = ws::replayHistory(svc, "main", 3);
    EXPECT(!limited.ok() && limited.error().code == "studio.replay.limit", "a history above the limit is refused");
    EXPECT(song.studio({"song", "replay", "--branch", "nowhere"}).code != 0, "an unknown branch is refused");
}

// A version without a plan, one edited by hand after its plan, and one whose kept plan gives no music any more.
void otherStates() {
    Song song(oneBass());
    mgl::Project p = planned(120, 7);
    const std::string kept = saveCompiled(song, p);
    auto edited = ws::envelopeFromProject(p).value();
    edited.score.tracks[0].notes[0].velocity += 1;
    edited.planState = ws::PlanState::Detached;
    edited.detachReason = "a note was changed";
    std::string byHand;
    {
        auto svc = song.service();
        const auto done = svc.commit({"main", svc.snapshot("main").value().token.str(), edited, ws::ChangeKind::ManualEdit, "edit", "song", {}}, ws::Actor::user());
        EXPECT(done.ok(), "the edit is stored" + (done.ok() ? std::string() : ": " + done.error().message));
        if (done.ok()) byHand = done->revision.str();
    }
    p.plan.tracks[0].engine = "no_such_engine";
    const std::string broken = saveCompiled(song, p);
    const Answer r = song.studio({"song", "replay"});
    EXPECT(r.result()["versions"].asArray()[1]["reason"].asString() == "no_plan", "the song given at the start has no plan: " + r.text());
    EXPECT(versionOf(r.result(), kept)["state"].asString() == "reproduced", "the planned version is made again");
    EXPECT(versionOf(r.result(), byHand)["state"].asString() == "not_replayable" && versionOf(r.result(), byHand)["reason"].asString() == "edited", "the edit is no difference: " + versionOf(r.result(), byHand).dump());
    const Json& f = versionOf(r.result(), broken);
    EXPECT(f["state"].asString() == "failed" && f["reason"].asString().find("no_such_engine") != std::string::npos, "the first message is the reason: " + f.dump());
    const Json& d = r.result()["first_difference"];
    EXPECT(r.result()["outcome"].asString() == "differs" && d["revision"].asString() == broken && d["state"].asString() == "failed", "the failed version is named: " + d.dump());
}

// One changed note in the second of three planned versions: that version, part and event are named, and nothing later.
void difference() {
    Song song(oneBass());
    saveCompiled(song, planned(120, 7));
    mgl::Project p = planned(100, 7);
    Note& n = p.score.tracks[1].notes[2];
    n.pitch += 1;
    const std::string changed = saveCompiled(song, p);
    saveCompiled(song, planned(90, 7));
    const Answer r = song.studio({"song", "replay"});
    const Json& d = r.result()["first_difference"];
    EXPECT(r.code == 0 && r.result()["outcome"].asString() == "differs" && r.result()["counts"]["differs"].asInt() == 1, "one version differs: " + r.text());
    EXPECT(d["revision"].asString() == changed && d["state"].asString() == "differs" && d["track_name"].asString() == p.score.tracks[1].name, "the version and part are named: " + d.dump());
    EXPECT(d["kept"].isObject() && d["replayed"].isObject() && d["kept"]["event"].asString() != d["replayed"]["event"].asString(), "both events are shown: " + d.dump());
    EXPECT(d["kept"]["event"].asString().find("note") == 0 && d["kept"]["tick"].asInt() <= n.end(), "the event is a note at its place: " + d.dump());
    EXPECT(versionOf(r.result(), changed)["music_sha256"].asString() != versionOf(r.result(), changed)["replay_sha256"].asString(), "the two hashes differ");

    // The event that is missing on one side, and a difference in the ticks per beat.
    const auto a = midi::writeSmf(midi::compositionToSmf(p.score, midi::SmfExportVersion::V3));
    Composition shorter = p.score;
    shorter.tracks.pop_back();
    const auto gone = mgl::firstEventDifference(a, midi::writeSmf(midi::compositionToSmf(shorter, midi::SmfExportVersion::V3)));
    EXPECT(gone && gone->recorded && !gone->replayed, "a part that ended has no event on that side");
    EXPECT(!mgl::firstEventDifference(a, a), "equal files have no difference");
    auto b = a;
    b[13] = static_cast<std::uint8_t>(b[13] ^ 1);
    const auto beat = mgl::firstEventDifference(a, b);
    EXPECT(beat && beat->track == -1 && beat->recorded->text != beat->replayed->text, "different ticks per beat are named");
}

std::string markOf(const mgl::Project& p) {
    const auto it = p.score.metadata.find(mgl::kSoundRulesMetadata);
    return it == p.score.metadata.end() ? std::string("none") : it->second;
}

std::string fileHash(const mgl::Project& p) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(p.score, midi::SmfExportVersion::V3))); }

// MG-5322: every version is made again under the sound rules of its own mark, and a real change is still named.
void soundRuleMarks() {
    for (const auto& [mark, rules] : {std::pair{"2", 2}, std::pair{"3", 3}, std::pair{"4", 2}, std::pair{"", 2}})
        EXPECT(mgl::storedCompile({{mgl::kSoundRulesMetadata, mark}}).soundRules == rules, std::string("the rules of the mark '") + mark + "'");
    EXPECT(mgl::storedCompile({}).soundRules == 1, "a song without the mark is from sound rules 1");

    // The songs of this test differ from rule to rule; otherwise the replays below would show nothing.
    const std::string arp = "MGL 1\nCOMPOSITION \"Arp\"\nKEY A_MINOR\nSECTION A 4 BARS\nTRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER C4..C6 }\n";
    const mgl::Project one = madeFrom(arp, 7, 1), two = madeFrom(arp, 7, 2), three = tense(120, 3);
    EXPECT(markOf(one) == "none" && markOf(two) == "2" && markOf(three) == "3", "the marks: " + markOf(one) + ", " + markOf(two) + ", " + markOf(three));
    EXPECT(fileHash(one) != fileHash(two), "rules 1 and 2 give other notes for the arpeggio");
    EXPECT(fileHash(three) != fileHash(tense(120, 2)), "rules 2 and 3 give other loudness for the tense verse");

    {  // one version of each rule in one history
        Song song(oneBass());
        const std::vector<std::string> made{saveCompiled(song, one), saveCompiled(song, two), saveCompiled(song, three)};
        const Answer r = song.studio({"song", "replay"});
        EXPECT(r.code == 0 && r.result()["outcome"].asString() == "reproduced" && r.result()["first_difference"].isNull(), "nothing changed, so nothing differs: " + r.text());
        EXPECT(r.result()["counts"]["reproduced"].asInt() == 3 && r.result()["counts"]["differs"].asInt() == 0, "three versions are the same: " + r.result()["counts"].dump());
        for (const std::string& revision : made)
            EXPECT(versionOf(r.result(), revision)["state"].asString() == "reproduced", "each rule: " + versionOf(r.result(), revision).dump());
        const Answer newest = song.studio({"reproduce"});  // reads the mark in the same way
        EXPECT(newest.code == 0 && newest.result()["smf_sha256"].asString() == fileHash(three), "studio reproduce gives the same file: " + newest.text());
    }
    {  // three versions of rules 3; one note of the second is a semitone higher than its plan makes it
        Song song(oneBass());
        const std::string before = saveCompiled(song, tense(120, 3));
        mgl::Project p = tense(100, 3);
        p.score.tracks[1].notes[2].pitch += 1;
        const std::string changed = saveCompiled(song, p);
        const std::string after = saveCompiled(song, tense(90, 3));
        const Answer r = song.studio({"song", "replay"});
        const Json& d = r.result()["first_difference"];
        EXPECT(r.code == 0 && r.result()["outcome"].asString() == "differs" && r.result()["counts"]["differs"].asInt() == 1, "one version differs: " + r.text());
        EXPECT(d["revision"].asString() == changed && d["state"].asString() == "differs" && d["track_name"].asString() == p.score.tracks[1].name, "the changed version and part are named: " + d.dump());
        EXPECT(d["kept"].isObject() && d["replayed"].isObject() && d["kept"]["event"].asString() != d["replayed"]["event"].asString(), "both events are shown: " + d.dump());
        for (const std::string& revision : {before, after})
            EXPECT(versionOf(r.result(), revision)["state"].asString() == "reproduced", "the versions around it are the same: " + versionOf(r.result(), revision).dump());
    }
}

void toolchain() {
    const Toolchain& t = thisToolchain();
    const Json j = t.toJson();
    EXPECT(t.valid() && j.asObject().size() == 9, "nine values: " + j.dump());
    EXPECT(t.cmake.find('.') != std::string::npos, "the CMake version is exact: " + t.cmake);
    EXPECT(t.compiler == thisBuild().compiler && t.sourceCommit == thisBuild().sourceCommit, "the values of the build are the same in both records");
    Toolchain back;
    EXPECT(toolchainFromJson(j, back) && back == t, "the record reads back");
    for (const char* bad : {"", "C:\\Qt\\6.11", "/usr/bin/python", "a@b", "x:y"}) {
        Json k = j;
        k["qt"] = bad;
        EXPECT(!toolchainFromJson(k, back), std::string("refused: ") + bad);
    }
    Json k = j;
    k["qt"] = std::string(65, '6');
    EXPECT(!toolchainFromJson(k, back), "a value of 65 bytes is refused");
    k = j;
    k["python"] = "not_used";
    EXPECT(!toolchainFromJson(k, back), "only Qt and the platform kit can be unused");
    k = j;
    k["extra"] = "1";
    EXPECT(!toolchainFromJson(k, back), "another key is refused");
    k = j;
    k.mutObject().erase("cmake");
    EXPECT(!toolchainFromJson(k, back), "a missing key is refused");
    Toolchain none;
    EXPECT(none.missing().size() == 9 && toolchainReport(none)["missing"].size() == 9, "unknown values are listed");
    EXPECT(Json::parse(thisBuild().versionJsonLine()).value().asObject().size() == 6, "--version --json keeps its six fields");

    Song song(oneBass());
    auto svc = song.service();
    const auto graph = svc.graph();
    for (const auto& r : graph->records()) {
        const auto m = svc.revisionMetadata(r.id.str());
        EXPECT(m.ok() && m->build == t, "version " + std::to_string(r.sequence) + " names the whole build");
    }
    // Every changed character of a stored build is noticed.
    const Json stored = ws::recordedBuildJson(t, "rev");
    EXPECT(ws::recordedBuildFromJson(stored, "rev") == t && !ws::recordedBuildFromJson(stored, "other"), "a build belongs to its version");
    const std::string text = stored.dump();
    std::size_t silent = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        std::string damaged = text;
        damaged[i] = static_cast<char>(damaged[i] ^ 0x01);
        const auto parsed = Json::parse(damaged);
        if (parsed.ok() && ws::recordedBuildFromJson(parsed.value(), "rev")) ++silent;
    }
    EXPECT(silent == 0, std::to_string(silent) + " changed characters went unnoticed");
}

fs::path exportBundle(Song& song, const std::string& folder) {
    const fs::path dir = freshFolder(fs::path(folder));
    const Answer r = song.studio({"export", "--format", "package", "--out", dir.generic_string()});
    EXPECT(r.code == 0, "the export: " + r.text());
    for (const auto& e : fs::recursive_directory_iterator(dir))
        if (e.path().filename() == "generation_settings.json") return e.path().parent_path();
    EXPECT(false, "the export has settings");
    return {};
}

void creation(const std::string& folder) {
    Song song(oneBass());
    saveCompiled(song, planned(120, 41), ws::PlanOrigin{"model-a", 1});
    song.edit("louder", [](Composition& c) { c.tracks[0].notes[0].velocity = 101; });
    const auto shown = song.head();
    fs::path bundle = exportBundle(song, folder);
    const Json j = Json::parse(readFile(bundle / "generation_settings.json")).value();
    const Json& made = j["creation"];
    EXPECT(j["environment"]["toolchain"]["cmake"].asString() == thisToolchain().cmake && j["environment"]["toolchain"]["missing"].isArray(), "the whole toolchain is in the settings");
    EXPECT(made["seed"].asString() == "41", "the seed of the song: " + made.dump());
    EXPECT(made["planSha256"].asString() == shown.envelope.score.metadata.at("mgl.source_sha256"), "the hash of the plan: " + made.dump());
    EXPECT(made["parameters"]["compiler"].isString(), "the parameters: " + made.dump());
    EXPECT(readFile(bundle / "generation_settings.json").find("COMPOSITION") == std::string::npos, "the text of the plan is not in the settings");
    const Json build = Json::parse(readFile(bundle / "manifest.json")).value();
    EXPECT(build.dump().find("generation_settings.json:environment.toolchain") != std::string::npos, "the toolchain is listed as dependent on the build");

    Song planned_(oneBass());
    saveCompiled(planned_, planned(120, 41), ws::PlanOrigin{"model-a", 1});
    bundle = exportBundle(planned_, folder);
    EXPECT(Json::parse(readFile(bundle / "generation_settings.json")).value()["creation"]["servedModel"].asString() == "model-a", "the served model is named");
    Song plain(oneBass());
    bundle = exportBundle(plain, folder);
    const Json none = Json::parse(readFile(bundle / "generation_settings.json")).value()["creation"];
    EXPECT(none.contains("servedModel") && none["servedModel"].isNull() && none["seed"].isNull() && none["planSha256"].isNull() && none["parameters"].isNull(), "unrecorded values are null, not guessed: " + none.dump());
}

void changedFile(const std::string& folder) {
    Song song(oneBass());
    saveCompiled(song, planned(120, 5));
    const fs::path bundle = exportBundle(song, folder);
    const auto code = [&] {
        const auto s = exporter::checkBundleFiles(bundle.string());
        return s.ok() ? std::string("ok") : s.error().code + " " + s.error().message;
    };
    const auto put = [](const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary) << text; };
    EXPECT(code() == "ok", "an unchanged bundle passes: " + code());
    const Json files = Json::parse(readFile(bundle / "manifest.json")).value()["files"];
    EXPECT(files.asObject().size() > 3, "the bundle lists its files");
    for (const auto& [name, hash] : files.asObject()) {
        const std::string kept = readFile(bundle / name);
        std::string changed = kept;
        if (changed.empty()) continue;
        changed[changed.size() / 2] = static_cast<char>(changed[changed.size() / 2] ^ 1);
        put(bundle / name, changed);
        EXPECT(code() == "bundle.changed " + name + ": the file was changed after the export", name + ": " + code());
        fs::remove(bundle / name);
        EXPECT(code() == "bundle.changed " + name + ": the file is missing", name + ": " + code());
        put(bundle / name, kept);
    }
    const std::string list = readFile(bundle / "manifest.json");
    for (const char* outside : {"../secret", "a/../../secret", "C:/secret", "/secret", "a\\\\b"}) {
        Json m = Json::parse(list).value();
        m["files"][outside] = std::string(64, '0');
        put(bundle / "manifest.json", m.dump());
        EXPECT(code() == "bundle.changed manifest.json: it lists a file outside the folder", std::string(outside) + ": " + code());
    }
    put(bundle / "manifest.json", "{");
    EXPECT(code().find("bundle.changed manifest.json") == 0, "a damaged list is refused: " + code());
    fs::remove(bundle / "manifest.json");
    EXPECT(code() == "ok", "settings without a bundle are still replayed");
}

// A version of another build, one saved before builds were kept, and one whose record was damaged.
void twoBuilds() {
    Song song(oneBass());
    const std::string mine = saveCompiled(song, planned(120, 7));
    auto svc = song.service();
    const auto head = svc.snapshot("main").value();
    Toolchain old = thisToolchain();
    old.compiler = "MSVC 19.00.00000.0";
    old.qt = "6.2.0";
    old.sourceCommit = "0123456789ab-dirty";
    const auto add = [&](const Json* build, bool damaged) {  // a copy of the head as the next version, with its own commit record
        auto rd = song.store->read();
        const auto top = song.head();
        Json p;
        const auto events = rd.value()->eventsFor(mine).value();
        for (const auto& e : events)
            if (e.kind == "revision.committed") p = Json::parse(e.payload).value();
        rd.value().reset();
        ws::RevisionRecord r = head.revision;
        r.id = ws::processIdGenerator().next<ws::IdKind::Revision>().value();
        r.sequence = top.revision.sequence + 1;
        r.parents = {top.revision.id};
        if (build) r.buildCompiler = old.compiler;
        else {
            r.buildCompiler = r.buildFpMode = r.buildType = std::string(ws::kUnknownProvenance);
            r.engineVersion.reset();
        }
        p["revision"] = r.id.str();
        p["sequence"] = Json(r.sequence);
        p["base_revision"] = top.revision.id.str();
        p["base_hash"] = top.revision.envelopeHash;
        p["history"]["push"]["value"] = r.id.str();
        p.mutObject().erase("build");
        if (build) p["build"] = ws::recordedBuildJson(old, damaged ? std::string("another") : r.id.str());
        auto tx = song.store->write();
        EXPECT(tx.value()->insertRevision(r).ok(), "the copied version is stored");
        EXPECT(tx.value()->appendEvent({ws::processIdGenerator().next<ws::IdKind::Event>().value(), "revision.committed", r.id.str(), p.dump(), r.createdAt}).ok(), "with its record");
        EXPECT(tx.value()->setBranchHead(top.branch.id, r.id).ok() && tx.value()->commit().ok(), "as the head");
        return r.id.str();
    };
    const Json given = old.toJson();
    const std::string other = add(&given, false), before = add(nullptr, false);
    const Answer r = song.studio({"song", "replay"});
    const Json& builds = r.result()["builds"];
    EXPECT(r.code == 0 && builds.size() == 3, "three builds: " + r.text());
    if (builds.size() != 3) return;
    const auto buildOf = [&](const std::string& id) { return builds.asArray()[static_cast<std::size_t>(versionOf(r.result(), id)["build"].asInt())]; };
    EXPECT(buildOf(mine)["differs_from_running"].size() == 0 && buildOf(mine)["toolchain"] == thisToolchain().toJson(), "this build: " + buildOf(mine).dump());
    EXPECT(buildOf(other)["differs_from_running"].dump() == R"(["compiler","qt","sourceCommit"])", "the differing values are named: " + buildOf(other).dump());
    EXPECT(buildOf(before)["missing"].size() == 9, "nothing is guessed for an older version: " + buildOf(before).dump());
    EXPECT(r.result()["not_established"].dump().find("-dirty") != std::string::npos, "a build with uncommitted changes is named");
    add(&given, true);
    const Answer bad = song.studio({"song", "replay"});
    EXPECT(bad.code != 0 && bad.error() == "ws.service.metadata", "a damaged build record stops the replay: " + bad.text());
}

void audit() {
    Song song(oneBass());
    ws::ProviderAuditLog log(*song.store);
    ws::ProviderAuditRecord e;
    e.sessionLabel = "song";
    e.role = "melody";
    e.providerProfile = "prof_test";
    e.providerName = "mock:fixed";
    e.providerKind = "mock";
    e.mock = true;
    e.model = "model-under-test";
    e.schemaHash = e.requestHash = std::string(64, 'a');
    e.outcome = ws::AuditOutcome::Refused;
    e.failureKind = "budget";
    e.failureCode = "budget.cap";
    e.createdAt = ws::utcNow();
    const auto row = log.append(e);
    EXPECT(row.ok(), "the audit row is stored" + (row.ok() ? std::string() : ": " + row.error().code + " " + row.error().message));
    if (!row.ok()) return;
    auto found = ws::auditBuilds(*song.store->read().value());
    EXPECT(found.ok() && found->damaged == 0 && found->byRow.size() == 1 && found->byRow.at(row.value()) == thisToolchain(), "the row names its build");
    EXPECT(ws::verifyAuditChain(log.entries(10).value()).status == "intact", "the hash chain is as before");
    const auto info = song.store->read().value()->workspace().value();
    auto tx = song.store->write();
    Json p = Json::object();
    p["audit_id"] = Json(row.value() + 1);
    p["build"] = ws::recordedBuildJson(thisToolchain(), "another row");
    EXPECT(tx.value()->appendEvent({ws::processIdGenerator().next<ws::IdKind::Event>().value(), std::string(ws::kAuditBuildEvent), info->id.str(), p.dump(), ws::utcNow()}).ok() && tx.value()->commit().ok(), "a planted record");
    found = ws::auditBuilds(*song.store->read().value());
    EXPECT(found.ok() && found->damaged == 1 && found->byRow.size() == 1, "a record of another row is damage, not a build");
}

}  // namespace

MG_TEST_MAIN_ARGS(song_replay_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "replay") {
            replay();
            otherStates();
        }
        else if (mode == "difference") difference();
        else if (mode == "sound_rules") soundRuleMarks();
        else if (mode == "toolchain") toolchain();
        else if (mode == "creation" && argc == 3) creation(argv[2]);
        else if (mode == "changed_file" && argc == 3) changedFile(argv[2]);
        else if (mode == "two_builds") twoBuilds();
        else if (mode == "audit") audit();
        else {
            std::printf("usage: song_replay_check replay|difference|sound_rules|toolchain|creation DIR|changed_file DIR|two_builds|audit\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("song_replay_check", mode);
}
