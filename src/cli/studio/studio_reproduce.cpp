// MG-670 (R6-009): `studio reproduce` (studio family mg.studio.cli/1). Re-realises a recorded MGL plan through the
// deterministic path of `midigenesis mgl compile --out` (mgl::replayPlan: load, compile with the seed, SMF version 3)
// and compares the replayed SMF with what was recorded: a recorded SMF file (per MTrk chunk) and/or its sha256. Without
// --mgl it replays the attached plan of the song's head (or --revision) with the seed stored with its compile and
// compares against the SMF of the stored music, labelling the recorded build against this one (R6-003 provenance).
// The verdict is result.outcome (reproduced | not_reproduced | not_compared, exit 0). Read only, offline, Qt-free.
// Contract: specs/670-mg-670-plan-replay-and-reproduce-for-mgl-songs/contracts/replay.md.
// MG-3832 adds, beside every existing entry: three separate answers (output identity, replay validity, invocation
// reproducibility), the differences of the build, the transform trace, the seed scope, the model request and the plan as
// two records, two labelled comparisons, the distribution over seeds and the lineage. Contract:
// specs/3832-mg-3832-reproduce-identities-and-trace/contracts/reproduce-report.md.
// MG-4748: "this build wrote the record" also needs an equal source commit, and the first difference names its bar and note.
// Contract: specs/4748-mg-4748-replay-compares-source-commit/contracts/replay-report.md.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/seed_scope.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/exit_codes.h"
#include "midigenesis/mgl/replay.h"
#include "midigenesis/mgl/replay_report.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/lineage_check.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/revision_provenance.h"

namespace mg::studio {

namespace {

constexpr std::size_t kMaxPlanFileBytes = 1024u * 1024u;          // 1 MiB, as `plan` commands
constexpr std::size_t kMaxRecordedBytes = 64u * 1024u * 1024u;   // a recorded SMF

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

// MG-4748: the source commit that the version stores. The build data has a check of its own, so a change elsewhere in the version's
// record (the lineage names it) doesn't hide it. Damaged or missing build data, or several records, name no commit.
std::string storedCommit(ws::WorkspaceService& service, const ws::RevisionRecord& version) {
    const std::string none(ws::kUnknownProvenance), id = version.id.str();
    auto reader = service.store().read();
    if (!reader.ok()) return none;
    const bool first = version.parents.empty();  // the first version may be written with the song itself
    std::string found;
    int records = 0;
    for (const bool created : {false, true}) {
        if (created && (!first || records > 0)) break;
        const auto events = reader.value()->eventsFor(created ? service.info().id.str() : id);
        if (!events.ok()) return none;
        for (const auto& e : events.value()) {
            if (e.kind != (created ? "workspace.created" : "revision.committed")) continue;
            const auto j = Json::parse(e.payload);
            if (!j.ok() || !j->isObject()) return none;
            if (created && j.value()["revision"].asString() != id) continue;
            const auto build = ws::recordedBuildFromJson(j.value()["build"], id);
            if (!build || j.value()["revision"].asString() != id) return none;
            found = build->sourceCommit;
            ++records;
        }
    }
    return records == 1 ? found : none;
}

std::string fileName(const std::string& path) { return pathToUtf8(pathFromUtf8(path).filename()); }

bool isSha256(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return false;
    return true;
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'F') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

const char* severityText(mgl::Severity s) {
    switch (s) {
        case mgl::Severity::Error: return "error";
        case mgl::Severity::Warning: return "warning";
        case mgl::Severity::Note: return "note";
    }
    return "error";
}

Json diagnosticsJson(const std::vector<mgl::Diagnostic>& ds) {
    Json a = Json::array();
    for (const auto& d : ds) {
        Json j = Json::object();
        j["code"] = d.code;
        j["severity"] = std::string(severityText(d.severity));
        j["line"] = Json(static_cast<std::int64_t>(d.location.line));
        j["column"] = Json(static_cast<std::int64_t>(d.location.column));
        j["path"] = d.path;
        j["message"] = d.message;
        j["hint"] = d.hint;
        a.push(j);
    }
    return a;
}

Json tracksJson(const std::vector<mgl::ReplayTrack>& ts) {
    Json a = Json::array();
    for (const auto& t : ts) {
        Json j = Json::object();
        j["index"] = Json(static_cast<std::uint64_t>(t.index));
        j["name"] = t.name;
        j["sha256"] = t.sha256;
        j["bytes"] = Json(static_cast<std::uint64_t>(t.bytes));
        a.push(j);
    }
    return a;
}

Json mismatchesJson(const std::vector<mgl::TrackMismatch>& ms) {
    Json a = Json::array();
    for (const auto& m : ms) {
        Json j = Json::object();
        j["index"] = Json(static_cast<std::uint64_t>(m.index));
        j["name"] = m.name;
        j["recorded"] = m.recorded;
        j["replayed"] = m.replayed;
        j["kind"] = m.kind;
        a.push(j);
    }
    return a;
}

Json buildJson(const std::string& compiler, const std::string& fpMode, const std::string& buildType, const std::string& engine) {
    Json j = Json::object();
    j["compiler"] = compiler;
    j["fpMode"] = fpMode;
    j["buildType"] = buildType;
    j["engineVersion"] = engine;
    return j;
}

// What the replay is compared with.
struct Recorded {
    std::optional<std::string> expectSha;       // --expect-sha256 (lower case)
    std::optional<std::vector<std::uint8_t>> smf;  // --recorded FILE.mid, or the stored music's SMF
    std::string recordedName;                    // file name of --recorded (empty for stored music)
};

// ---- MG-3832 ----
constexpr std::size_t kMaxOtherPlans = 16;

Result<int> seedCount(const Json& params) {
    if (!params["seeds"].isString()) return mgl::kDefaultSeedCount;
    const std::string text = params["seeds"].asString();
    for (int n = 1; n <= mgl::kMaxSeedCount; ++n)
        if (text == std::to_string(n)) return n;
    return Result<int>::fail("studio.usage.seeds", "--seeds must be a whole number from 1 to " + std::to_string(mgl::kMaxSeedCount));
}

// The temporary folder an archive is unpacked into; removed again on every way out.
struct UnpackedArchive {
    std::filesystem::path folder;
    ~UnpackedArchive() {
        std::error_code ec;
        if (!folder.empty()) std::filesystem::remove_all(folder, ec);
    }
};

// The history description that the archive carries (every hash of the archive is checked on the way).
Result<ws::HistoryManifest> archivedHistory(const Invocation& inv, const std::string& path) {
    using R = Result<ws::HistoryManifest>;
    if (!inv.host || !inv.host->storeOpener) return R::fail("studio.host.no_persistent_store", "this host cannot open an archive");
    std::error_code ec;
    const auto temp = std::filesystem::temp_directory_path(ec);
    if (ec) return R::fail("ws.archive.io", "no temporary folder to unpack the archive into");
    auto id = ws::processIdGenerator().next<ws::IdKind::Revision>();
    if (!id.ok()) return R(id.error());
    UnpackedArchive unpacked{temp / pathFromUtf8("mg-reproduce-" + id.value().str())};
    auto archive = ws::inspectArchive(path, pathToUtf8(unpacked.folder), inv.host->storeOpener);
    if (!archive.ok()) return R(archive.error());
    if (!archive->snapshot.snapshot.history) return R::fail("ws.archive.manifest", "the archive holds no description of its history");
    return *archive->snapshot.snapshot.history;
}

Result<ws::LineageReport> lineageOf(const Invocation& inv, const std::string& revision) {
    using R = Result<ws::LineageReport>;
    auto reader = inv.service.store().read();
    if (!reader.ok()) return R(reader.error());
    auto song = ws::buildHistoryManifest(*reader.value());
    if (!song.ok()) return R(song.error());
    if (!inv.params["archive"].isString()) return ws::checkLineage(song.value(), revision);
    auto archived = archivedHistory(inv, inv.params["archive"].asString());
    if (!archived.ok()) return R(archived.error());
    return ws::checkLineage(song.value(), revision, &archived.value());
}

// The checks of replay validity; the verdict is read from the list, never from the notes.
class ValidityChecks {
public:
    void add(const char* check, const char* state, const std::string& reason) {
        Json j = Json::object();
        j["check"] = check;
        j["state"] = state;
        j["reason"] = reason;
        list_.push(j);
        failed_ += std::string(state) == "failed" ? 1 : 0;
        unknown_ = unknown_ || std::string(state) == "unknown";
    }
    Json json() const {
        Json j = Json::object();
        j["state"] = failed_ > 0 ? "invalid" : unknown_ ? "limited" : "valid";
        j["checks"] = list_;
        return j;
    }

    int failures() const { return failed_; }

private:
    Json list_ = Json::array();
    int failed_ = 0;
    bool unknown_ = false;
};

// ---- MG-4748 ----
std::optional<TimeMap> timeMapOf(const std::vector<std::uint8_t>& smf) {
    const auto file = midi::readSmf(smf);
    if (!file.ok()) return std::nullopt;
    midi::ImportReport report;
    auto song = midi::smfToComposition(file.value(), report);
    if (!song.ok()) return std::nullopt;
    return song->timeMap;
}

// Where the replay first parts from the recording: part, bar, beat and the event on each side. Empty when no event differs.
std::optional<Json> firstDifferenceJson(const std::vector<std::uint8_t>& recorded, const std::vector<std::uint8_t>& replayed) {
    const auto found = mgl::firstEventDifference(recorded, replayed);
    if (!found) return std::nullopt;
    Json j = Json::object();
    std::string place = "the files count time in different units";
    if (found->track >= 0) {
        j["track"] = Json(static_cast<std::int64_t>(found->track));
        j["track_name"] = found->trackName;
        place = found->trackName.empty() ? "part " + std::to_string(found->track) : found->trackName;
        const Tick at = found->recorded && found->replayed ? std::min(found->recorded->tick, found->replayed->tick)
                                                           : (found->recorded ? found->recorded : found->replayed)->tick;
        auto times = timeMapOf(recorded);
        if (!times) times = timeMapOf(replayed);
        if (times) {
            const MusicalPosition position = times->positionAt(at);
            j["bar"] = Json(static_cast<std::int64_t>(position.bar + 1));
            j["beat"] = Json(static_cast<std::int64_t>(position.beat + 1));
            place += ", bar " + std::to_string(position.bar + 1) + ", beat " + std::to_string(position.beat + 1);
        }
    }
    const auto side = [&](const char* key, const std::optional<mgl::EventDifference::Side>& event) -> std::string {
        if (!event) return " has no more events";
        Json s = Json::object();
        s["tick"] = Json(static_cast<std::int64_t>(event->tick));
        s["event"] = event->text;
        std::string text = " has " + event->text;
        if (event->pitch) {
            const std::string note = roll::pitchName(*event->pitch);
            s["note"] = note;
            text += " (" + note + ")";
        }
        j[key] = s;
        return text;
    };
    const std::string was = side("recorded", found->recorded), is = side("replayed", found->replayed);
    j["text"] = place + ": the recording" + was + ", the replay" + is;
    return j;
}

Json buildDifferences(const ws::RevisionProvenance& recorded, const BuildProvenance& now, bool otherSound,
                      const std::string& otherCommit) {  // MG-4748: empty unless the version names another source commit
    Json a = Json::array();
    const auto differ = [&](const char* value, const std::string& was, const std::string& is) {
        if (was == is) return;
        Json j = Json::object();
        j["value"] = value;
        j["recorded"] = was;
        j["this_build"] = is;
        a.push(j);
    };
    differ("compiler", recorded.compiler, now.compiler);
    differ("fpMode", recorded.fpMode, now.fpMode);
    differ("buildType", recorded.buildType, now.buildType);
    differ("engineVersion", recorded.engineVersion, now.engineVersion);
    if (!otherCommit.empty()) differ("sourceCommit", otherCommit, now.sourceCommit);
    if (otherSound) differ("voicing", "not heard", "heard");
    return a;
}

Result<Json> cmdReproduce(Invocation& inv) {
    const Json& params = inv.params;
    Recorded rec;
    if (params["expect_sha256"].isString()) {
        const std::string h = params["expect_sha256"].asString();
        if (!isSha256(h)) return Result<Json>::fail("studio.usage.expect_sha256", "--expect-sha256 must be 64 hexadecimal characters");
        rec.expectSha = lower(h);
    }
    const auto seeds = seedCount(params);  // MG-3832
    if (!seeds.ok()) return Result<Json>(seeds.error());
    if (params["archive"].isString() && params["mgl"].isString())
        return Result<Json>::fail("studio.usage.archive", "--archive checks the versions of a song; it cannot be used with a plan file");
    std::vector<std::pair<std::string, std::string>> otherPlans;  // file name, text
    for (const auto& file : params["other_plan"].asArray()) {
        const std::string name = fileName(file.asString());
        if (otherPlans.size() == kMaxOtherPlans)
            return Result<Json>::fail("studio.usage.other_plan", "at most " + std::to_string(kMaxOtherPlans) + " other plans can be compared");
        auto t = readText(file.asString(), kMaxPlanFileBytes + 1);
        if (!t.ok()) return Result<Json>::fail("studio.io.other_plan", "cannot read the plan file " + name);
        if (t.value().size() > kMaxPlanFileBytes) return Result<Json>::fail("studio.usage.other_plan", "the plan file " + name + " is larger than 1 MiB");
        otherPlans.emplace_back(name, std::move(t).take());
    }

    gen::EngineMode engineMode = gen::EngineMode::Default;  // MG-760 (R6-200)
    bool followChords = false;                               // MG-1539: from the stored song (mgl.follow_chords)
    int drumFeelPercent = 0;                                 // MG-2072: from the stored song (mgl.drum_feel)
    bool songTheme = false;                                  // MG-1474: from the stored song (mgl.theme_stream)
    gen::PadBassGuard guard;                                 // MG-1544: from the stored song (pad_bass_guard)
    int soundRules = 2;                                      // MG-3487: a stored song without the mark was made under rules 1
    if (params["engine_mode"].isString()) {
        auto m = gen::engineModeFromName(params["engine_mode"].asString());
        if (!m) return Result<Json>::fail("studio.usage.engine_mode", std::string("--engine-mode must be one of ") + gen::kEngineModeValues);
        engineMode = *m;
    }
    std::optional<gen::EngineFamily> engineFamily;  // MG-897: only with --engine-family
    if (params["engine_family"].isString()) {
        engineFamily = gen::engineFamilyFromName(params["engine_family"].asString());
        if (!engineFamily)
            return Result<Json>::fail("studio.usage.engine_family", std::string("--engine-family must be one of ") + gen::kEngineFamilyValues);
    }

    Json out = Json::object();
    std::string source;
    std::uint64_t seed = inv.seed.value_or(1);
    std::string seedSource = inv.seed ? "given" : "default";  // MG-3832
    std::optional<std::uint64_t> storedSeed;
    std::string replacedSetting;  // a stored setting that an option replaced by another value
    Json modelRequest = Json::object();
    modelRequest["state"] = "not_recorded";
    Json planRecord = Json::object();
    std::optional<ws::LineageReport> lineage;
    const BuildProvenance& now = thisBuild();
    std::optional<ws::RevisionProvenance> recordedWith;  // of a stored song
    bool marked = true;                                  // MG-1518: the stored song says that its chords follow VOICING
    Json recordedBuild;
    std::string recordedCommit;                          // MG-4748: of a stored song; "unknown" when its version names none

    if (params["mgl"].isString()) {
        const std::string path = params["mgl"].asString();
        auto t = readText(path, kMaxPlanFileBytes + 1);
        if (!t.ok()) return Result<Json>::fail("studio.io.mgl", "cannot read the plan file " + fileName(path));  // name only (FR-010)
        if (t.value().size() > kMaxPlanFileBytes) return Result<Json>::fail("studio.usage.mgl", "the plan file is larger than 1 MiB");
        source = std::move(t).take();
        out["source"] = std::string("file");
        out["file"] = fileName(path);
    } else {
        auto snap = params["revision"].isString() ? inv.service.snapshotAt(params["revision"].asString()) : inv.service.snapshot(inv.branch());
        if (!snap.ok() && snap.error().code.rfind("ws.id.", 0) == 0)
            return Result<Json>::fail("ws.service.revision", "malformed version id: " + snap.error().message);
        if (!snap.ok()) return Result<Json>(snap.error());
        const ws::PlanView v = ws::planViewOf(snap->envelope);
        if (v.state != ws::PlanState::Attached || v.planText.empty())
            return Result<Json>::fail("studio.usage.plan", "nothing to replay: give --mgl FILE, or a song whose version holds an attached plan (plan state " +
                                                               std::string(ws::planStateName(v.state)) + ")");
        source = v.planText;
        {  // MG-1539 / MG-760: the compile switches stored with the song (an explicit --engine-mode wins)
            const auto& md = snap->envelope.score.metadata;
            guard = gen::padBassGuardOf(snap->envelope.score);
            if (auto it = md.find("mgl.follow_chords"); it != md.end()) followChords = it->second == "on";
            soundRules = mgl::soundRulesOfSong(md);  // MG-3833: the rules of its mark
            if (auto it = md.find("mgl.theme_stream"); it != md.end()) songTheme = it->second == "song";
            if (auto it = md.find("mgl.drum_feel"); it != md.end())
                for (int percent = 1; percent <= 100; ++percent)
                    if (it->second == std::to_string(percent)) drumFeelPercent = percent;
            if (auto it = md.find("mgl.engine_mode"); it != md.end() && !params["engine_mode"].isString())
                if (auto m = gen::engineModeFromName(it->second)) engineMode = *m;
            const auto storedMode = md.find("mgl.engine_mode");
            const std::string stored = storedMode == md.end() ? gen::engineModeName(gen::EngineMode::Default) : storedMode->second;
            if (stored != gen::engineModeName(engineMode)) replacedSetting = "engine mode";
            if (engineFamily && *engineFamily != gen::EngineFamily::Declared) replacedSetting = "engine family";
        }
        {
            const auto& md = snap->envelope.score.metadata;
            if (auto it = md.find("mgl.seed"); it != md.end()) {
                std::uint64_t s = 0;
                bool ok = !it->second.empty() && it->second.size() <= 20;
                for (char c : it->second) {
                    ok = ok && c >= '0' && c <= '9';
                    if (ok) s = s * 10 + static_cast<std::uint64_t>(c - '0');
                }
                if (ok) storedSeed = s;
                if (ok && !inv.seed) {
                    seed = s;
                    seedSource = "stored";
                }
            }
        }
        if (!params["recorded"].isString())
            rec.smf = midi::writeSmf(midi::compositionToSmf(snap->envelope.score, midi::SmfExportVersion::V3));
        const ws::RevisionProvenance p = ws::revisionProvenance(snap->revision);
        recordedBuild = buildJson(p.compiler, p.fpMode, p.buildType, p.engineVersion);
        recordedWith = p;
        recordedCommit = storedCommit(inv.service, snap->revision);
        marked = snap->envelope.score.metadata.count(mgl::kVoicingMetadataKey) > 0;
        out["source"] = std::string("workspace");
        out["revision"] = snap->revision.id.str();
        // MG-2635: the decision that saved the replayed plan.
        const ws::PlanSaver found = ws::planSavedBy(inv.service, snap->revision);
        const ws::RevisionRecord& saver = found.version;
        Json savedBy = Json::object();
        savedBy["revision"] = saver.id.str();
        savedBy["sequence"] = Json(static_cast<std::int64_t>(saver.sequence));
        savedBy["author"] = saver.author;
        savedBy["reason"] = saver.reason;
        auto meta = inv.service.revisionMetadata(saver.id.str());
        savedBy["operation"] = meta.ok() && !meta->operation.empty() ? meta->operation : std::string("unknown");
        savedBy["plan_hash"] = saver.planHash.value_or(std::string());
        savedBy["carried_forward"] = Json(saver.id.str() != snap->revision.id.str());
        savedBy["complete"] = Json(found.complete);
        out["plan_saved_by"] = savedBy;
        // MG-3832: the request to the model and the plan are two records, both of the version that saved the plan.
        if (const auto recorded = ws::recordedPlanOf(inv.service, snap.value()); recorded && !recorded->model.empty()) {
            modelRequest["state"] = "recorded";
            modelRequest["model"] = recorded->model;
            if (recorded->auditId) modelRequest["audit_id"] = Json(*recorded->auditId);
            modelRequest["revision"] = saver.id.str();
        }
        planRecord["revision"] = snap->revision.id.str();
        planRecord["saved_by"] = saver.id.str();
        auto checked = lineageOf(inv, snap->revision.id.str());
        if (!checked.ok()) return Result<Json>(checked.error());
        lineage = std::move(checked).take();
    }

    if (params["recorded"].isString()) {
        const std::string path = params["recorded"].asString();
        auto t = readText(path, kMaxRecordedBytes + 1);
        if (!t.ok()) return Result<Json>::fail("studio.io.recorded", "cannot read the recorded SMF " + fileName(path));
        if (t.value().size() > kMaxRecordedBytes) return Result<Json>::fail("studio.io.recorded", "the recorded SMF is larger than 64 MiB");
        std::vector<std::uint8_t> bytes(t.value().begin(), t.value().end());
        if (mgl::smfTrackHashes(bytes).empty())
            return Result<Json>::fail("studio.parse.recorded", "the recorded file " + fileName(path) + " is not a Standard MIDI File");
        rec.smf = std::move(bytes);
        rec.recordedName = fileName(path);
    }

    mgl::ReplaySettings settings{seed, engineMode, engineFamily.value_or(gen::EngineFamily::Declared), followChords, drumFeelPercent, songTheme, guard, soundRules};
    const auto replay = [&](int rules) {
        mgl::ReplaySettings s = settings;
        s.soundRules = rules;
        return mgl::replayPlan(source, s);
    };
    mgl::Replay r = replay(soundRules);
    // MG-3487: a plan file carries no mark, so when rules 2 changed notes and miss the recording, rules 1 are tried.
    bool earlierRules = false;
    const auto matches = [&](const mgl::Replay& x) {
        return (!rec.expectSha || *rec.expectSha == x.smfSha256) && (!rec.smf || sha256Hex(*rec.smf) == x.smfSha256);
    };
    if (r.ok() && soundRules == 2 && r.soundRules2 && !recordedWith && (rec.expectSha || rec.smf)) {
        if (!matches(r))
            if (mgl::Replay earlier = replay(1); earlier.ok() && matches(earlier)) {
                r = std::move(earlier);
                earlierRules = true;
                settings.soundRules = 1;  // every other replay of this report follows the same rules
            }
    } else if (r.ok() && soundRules == 1) {
        earlierRules = replay(2).soundRules2;  // named only when the rules matter for this song
    }
    // MG-1544 amendment 005: a plan file does not say either that its song was made with the pad and bass guard, so a
    // recording that is still missed is tried with it.
    if (r.ok() && !recordedWith && !guard.on && !matches(r))
        for (const int rules : {2, 1}) {
            settings.guard.on = true;
            mgl::Replay guarded = replay(rules);
            settings.guard.on = guarded.ok() && matches(guarded);
            if (!settings.guard.on) continue;
            r = std::move(guarded);
            guard.on = true;
            earlierRules = rules == 1;
            settings.soundRules = rules;
            break;
        }
    if (!r.ok()) {
        Json report = Json::object();
        report["plan_sha256"] = r.planSha256;
        report["seed"] = Json(seed);
        report["diagnostics"] = diagnosticsJson(r.diagnostics);
        inv.errorResult = report;
        const bool parse = mgl::cliExitCode(r.diagnostics) == mgl::CliExit::Parse;
        return Result<Json>::fail(parse ? "studio.parse.mgl" : "studio.validation.mgl",
                                  std::string("the plan ") + (parse ? "does not parse" : "did not compile") + " (see result.diagnostics)");
    }

    out["plan_sha256"] = r.planSha256;
    out["seed"] = Json(seed);
    out["smf_sha256"] = r.smfSha256;
    out["engine_mode"] = gen::engineModeName(engineMode);
    if (followChords) out["follow_chords"] = true;  // MG-1539: named only when the stored song asks for it
    if (drumFeelPercent > 0) out["drum_feel"] = drumFeelPercent;  // MG-2072: the same
    if (earlierRules) {  // MG-3487
        out["sound_rules"] = 1;
        inv.warnings.push_back("replayed with sound rules 1, as the song was made; a new compile uses sound rules 2 and gives other notes "
                               "(see mgl.compile.sound_rules)");
    }
    if (songTheme) out["theme_stream"] = "song";  // MG-1474: the same
    if (guard.on) out["guard_pad_bass"] = true;   // MG-1544: the same
    if (engineFamily) {  // MG-897: named, with its cell counts, only when the option is given (otherwise unchanged)
        Json f = Json::object();
        f["name"] = gen::engineFamilyName(*engineFamily);
        f["engine_cells"] = Json(static_cast<std::uint64_t>(r.familyCounts.engineCells));
        f["substituted"] = Json(static_cast<std::uint64_t>(r.familyCounts.substituted));
        f["kept_declared"] = Json(static_cast<std::uint64_t>(r.familyCounts.keptDeclared));
        f["fallback"] = Json(static_cast<std::uint64_t>(r.familyCounts.fallback));
        f["authored_cells"] = Json(static_cast<std::uint64_t>(r.familyCounts.authoredCells));
        out["engine_family"] = f;
    }
    out["tracks"] = tracksJson(r.tracks);
    out["build"] = buildJson(now.compiler, now.fpMode, now.buildType, now.engineVersion);
    if (!recordedBuild.isNull()) out["recorded_build"] = recordedBuild;
    const bool otherSound = recordedWith && r.voicingHeard && !marked;  // MG-1518
    // MG-4748: equal compiler, settings and version number do not make it the same program; the source commit decides.
    std::string match = "unknown";
    SourceCommitMatch sourceMatch;
    bool commitDecides = false;
    if (recordedWith) {
        match = mgl::buildMatch(recordedWith->compiler, recordedWith->fpMode, recordedWith->buildType, recordedWith->engineVersion, now, otherSound);
        sourceMatch = compareSourceCommit(recordedCommit, now.sourceCommit);
        commitDecides = match == "same";
        if (commitDecides) match = sourceMatch.state;
        Json commit = Json::object();
        commit["state"] = sourceMatch.state;
        commit["recorded"] = recordedCommit;
        commit["this_build"] = now.sourceCommit;
        commit["reason"] = sourceMatch.reason;
        out["source_commit"] = commit;
    }
    out["build_match"] = match;
    if (otherSound) inv.warnings.push_back(std::string(mgl::kVoicingHeardText) + ". This song was made before it.");
    else if (r.voicingHeard && !recordedWith) inv.warnings.push_back(mgl::kVoicingHeardText);

    Json expected = Json::object();
    bool compared = false, reproduced = true;
    std::vector<mgl::TrackMismatch> mismatches;
    if (rec.expectSha) {
        expected["sha256"] = *rec.expectSha;
        compared = true;
        reproduced = reproduced && *rec.expectSha == r.smfSha256;
    }
    if (rec.smf) {
        const std::string recSha = sha256Hex(*rec.smf);
        expected["recorded_sha256"] = recSha;
        expected["recorded"] = rec.recordedName.empty() ? std::string("stored music") : rec.recordedName;
        compared = true;
        reproduced = reproduced && recSha == r.smfSha256;
        mismatches = mgl::compareTracks(mgl::smfTrackHashes(*rec.smf), r.tracks);
    }
    out["expected"] = expected;
    out["outcome"] = std::string(!compared ? "not_compared" : reproduced ? "reproduced" : "not_reproduced");
    out["mismatches"] = mismatchesJson(mismatches);
    if (rec.smf && *rec.smf != r.smf)  // MG-4748
        if (auto first = firstDifferenceJson(*rec.smf, r.smf)) out["first_difference"] = *first;

    // MG-3832: the three answers. Each is read from its own evidence.
    const std::string outputState = !compared ? "not_compared" : reproduced ? "identical" : "different";
    Json output = Json::object();
    output["state"] = outputState;
    if (rec.expectSha) output["recorded_sha256"] = *rec.expectSha;
    else if (rec.smf) output["recorded_sha256"] = sha256Hex(*rec.smf);
    output["replayed_sha256"] = r.smfSha256;

    const std::string noSong = "a plan file has no song that records it";
    const bool otherCommit = match == "different" && sourceMatch.state == "different";
    const Json differences = match == "different" ? buildDifferences(*recordedWith, now, otherSound, otherCommit ? recordedCommit : std::string()) : Json::array();
    ValidityChecks checks;
    if (recordedWith) checks.add("plan", "met", "the plan is the one stored with the song's version");
    else checks.add("plan", "unknown", noSong);
    if (!storedSeed) checks.add("seed", "unknown", recordedWith ? "the song stores no seed" : noSong);
    else if (*storedSeed == seed) checks.add("seed", "met", "the seed is the stored one");
    else checks.add("seed", "failed", "seed " + std::to_string(seed) + " was used, the song stores " + std::to_string(*storedSeed));
    if (!recordedWith) checks.add("settings", "unknown", noSong);
    else if (replacedSetting.empty()) checks.add("settings", "met", "the stored settings are used");
    else checks.add("settings", "failed", "the stored " + replacedSetting + " was replaced");
    if (match == "same") checks.add("build", "met", "this build wrote the record");
    else if (match == "unknown") checks.add("build", "unknown", commitDecides ? sourceMatch.reason : recordedWith ? "the version does not name its build" : noSong);
    else {
        std::string names;
        for (const auto& d : differences.asArray()) names += (names.empty() ? "" : ", ") + d["value"].asString();
        checks.add("build", "failed", "build mismatch: " + names + (otherCommit ? " (" + sourceMatch.reason + ")" : ""));
    }
    if (!lineage) checks.add("lineage", "unknown", noSong);
    else checks.add("lineage", lineage->state == ws::LineageState::Verified ? "met" : "failed", ws::lineageReason(*lineage));

    // MG-4748: "invalid" alone reads like other music. Warnings are printed before the report, this one first of all.
    if (match == "different" && outputState == "identical" && checks.failures() == 1)
        inv.warnings.insert(inv.warnings.begin(), "The notes are the same; the song was saved by another build");

    const mgl::Replay again = mgl::replayPlan(source, settings);
    Json invocation = Json::object();
    invocation["state"] = again.smf == r.smf ? "repeated" : "not_repeated";
    invocation["runs"] = 2;
    invocation["sha256"] = textList({r.smfSha256, again.smfSha256});
    invocation["note"] = "This program on this machine only.";

    Json identities = Json::object();
    identities["output"] = output;
    identities["replay"] = checks.json();
    identities["invocation"] = invocation;
    out["identities"] = identities;
    out["build_differences"] = differences;
    out["transform_trace"] = mgl::transformTraceJson(r.trace);

    Json scope = Json::object();
    scope["seed"] = Json(seed);
    scope["source"] = seedSource;
    scope["governs"] = textList(seedGoverns());
    scope["does_not_govern"] = textList(seedDoesNotGovern());
    out["seed_scope"] = scope;
    planRecord["sha256"] = r.planSha256;
    out["model_request"] = modelRequest;
    out["plan_record"] = planRecord;

    std::vector<mgl::ComparedPlan> plans{mgl::comparedPlan("the replayed plan", r)};
    for (const auto& [name, text] : otherPlans) plans.push_back(mgl::comparedPlan(name, mgl::replayPlan(text, settings)));
    out["recorded_plan_reproduction"] = mgl::recordedPlanReproductionJson(outputState);
    out["hosted_variability"] = mgl::hostedVariabilityJson(plans);
    out["seed_distribution"] = mgl::seedDistributionJson(mgl::seedDistribution(source, settings, seeds.value()));
    if (lineage) out["lineage"] = ws::lineageReportJson(*lineage);
    return out;
}

}  // namespace

void addReproduceCommand(Registry& r) {
    const std::string params = R"js({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main"},
        "revision": {"type": "string", "minLength": 1, "maxLength": 256, "description": "revision id whose attached plan is replayed"},
        "mgl": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the recorded MGL plan file (MGL text or MGL JSON, at most 1 MiB)"},
        "recorded": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the recorded SMF to compare with, per track"},
        "expect_sha256": {"type": "string", "minLength": 1, "maxLength": 128, "description": "the recorded SMF sha256 (64 hex)"},
        "engine_mode": {"type": "string", "minLength": 1, "maxLength": 64, "description": "default (the default) or boundary-aware (MG-760)"},
        "engine_family": {"type": "string", "minLength": 1, "maxLength": 64, "description": "declared (the plan's engines), primary, alternate or contrast (MG-897)"},
        "seeds": {"type": "string", "minLength": 1, "maxLength": 8, "description": "MG-3832: number of seeds of the seed distribution, 1 to 64, default 8 (--seeds N)"},
        "other_plan": {"type": "array", "maxItems": 64, "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "MG-3832: another recorded plan for the same request, compared under the same seed, settings and build (--other-plan FILE, at most 16)"},
        "archive": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "MG-3832: the archive of this song; every archived version is checked against the song (--archive FILE.mgarchive)"}}})js";
    const std::string build = R"js({"type": "object", "required": ["compiler", "fpMode", "buildType", "engineVersion"], "properties": {
        "compiler": {"type": "string"}, "fpMode": {"type": "string"}, "buildType": {"type": "string"}, "engineVersion": {"type": "string"}}})js";
    const std::string output = std::string(R"js({"type": "object", "required": ["source", "plan_sha256", "seed", "smf_sha256", "engine_mode", "tracks", "build",
        "build_match", "expected", "outcome", "mismatches", "identities", "build_differences", "transform_trace", "seed_scope", "model_request", "plan_record", "recorded_plan_reproduction", "hosted_variability", "seed_distribution"], "properties": {"source": {"type": "string", "enum": ["file", "workspace"]},
        "file": {"type": "string"}, "revision": {"type": "string"}, "plan_saved_by": {"type": "object", "description": "MG-2635 (workspace source): the version that saved the replayed plan", "required": ["revision", "sequence", "author", "reason", "operation", "plan_hash", "carried_forward", "complete"], "properties": {"revision": {"type": "string"}, "sequence": {"type": "integer"}, "author": {"type": "string"}, "reason": {"type": "string"}, "operation": {"type": "string"}, "plan_hash": {"type": "string"}, "carried_forward": {"type": "boolean"}, "complete": {"type": "boolean"}}}, "plan_sha256": {"type": "string"}, "seed": {"type": "integer"},
        "smf_sha256": {"type": "string"}, "engine_mode": {"type": "string", "enum": ["default", "boundary-aware"]},
        "sound_rules": {"type": "integer", "enum": [1], "description": "MG-3487: 1 when the song was replayed with the sound rules of earlier builds; absent otherwise"},
        "engine_family": {"type": "object", "required": ["name", "engine_cells", "substituted", "kept_declared", "fallback", "authored_cells"], "properties": {"name": {"type": "string", "enum": ["declared", "primary", "alternate", "contrast"]}, "engine_cells": {"type": "integer", "minimum": 0}, "substituted": {"type": "integer", "minimum": 0}, "kept_declared": {"type": "integer", "minimum": 0}, "fallback": {"type": "integer", "minimum": 0}, "authored_cells": {"type": "integer", "minimum": 0}}}, "tracks": {"type": "array", "items": {"type": "object", "required": ["index", "name", "sha256", "bytes"],
        "properties": {"index": {"type": "integer"}, "name": {"type": "string"}, "sha256": {"type": "string"}, "bytes": {"type": "integer"}}}},
        "build": )js") + build + R"js(, "recorded_build": )js" + build +
                               R"js(, "build_match": {"type": "string", "enum": ["same", "different", "unknown"]},
        "expected": {"type": "object", "properties": {"sha256": {"type": "string"}, "recorded_sha256": {"type": "string"}, "recorded": {"type": "string"}}},
        "outcome": {"type": "string", "enum": ["reproduced", "not_reproduced", "not_compared"]},
        "mismatches": {"type": "array", "items": {"type": "object", "required": ["index", "name", "recorded", "replayed", "kind"],
        "properties": {"index": {"type": "integer"}, "name": {"type": "string"}, "recorded": {"type": "string"}, "replayed": {"type": "string"},
        "kind": {"type": "string", "enum": ["differs", "missing", "extra"]}}}},
        )js" + std::string(R"js("source_commit": {"type": "object", "description": "MG-4748 (workspace source): the source commit of the build that saved the version beside this program's; build_match is same only when both are known, equal and without changes", "required": ["state", "recorded", "this_build", "reason"], "properties": {"state": {"type": "string", "enum": ["same", "different", "unknown"]}, "recorded": {"type": "string"}, "this_build": {"type": "string"}, "reason": {"type": "string"}}},
        "first_difference": {"type": "object", "description": "MG-4748: where the replay first parts from the recorded music (the first event of the first part that differs); absent when every event is equal or no music was given", "required": ["text"], "properties": {"track": {"type": "integer"}, "track_name": {"type": "string"}, "bar": {"type": "integer", "minimum": 1}, "beat": {"type": "integer", "minimum": 1}, "recorded": {"type": "object", "required": ["tick", "event"], "properties": {"tick": {"type": "integer"}, "event": {"type": "string"}, "note": {"type": "string"}}}, "replayed": {"type": "object", "required": ["tick", "event"], "properties": {"tick": {"type": "integer"}, "event": {"type": "string"}, "note": {"type": "string"}}}, "text": {"type": "string"}}},
        )js") + std::string(R"js("identities": {"type": "object", "description": "MG-3832: three separate answers", "required": ["output", "replay", "invocation"], "properties": {
            "output": {"type": "object", "required": ["state", "replayed_sha256"], "properties": {"state": {"type": "string", "enum": ["identical", "different", "not_compared"]}, "recorded_sha256": {"type": "string"}, "replayed_sha256": {"type": "string"}}},
            "replay": {"type": "object", "required": ["state", "checks"], "properties": {"state": {"type": "string", "enum": ["valid", "limited", "invalid"]}, "checks": {"type": "array", "items": {"type": "object", "required": ["check", "state", "reason"], "properties": {"check": {"type": "string", "enum": ["plan", "seed", "settings", "build", "lineage"]}, "state": {"type": "string", "enum": ["met", "failed", "unknown"]}, "reason": {"type": "string"}}}}}},
            "invocation": {"type": "object", "required": ["state", "runs", "sha256", "note"], "properties": {"state": {"type": "string", "enum": ["repeated", "not_repeated"]}, "runs": {"type": "integer"}, "sha256": {"type": "array", "items": {"type": "string"}}, "note": {"type": "string"}}}}},
        "build_differences": {"type": "array", "description": "MG-3832: each value in which the recorded build differs from this one", "items": {"type": "object", "required": ["value", "recorded", "this_build"], "properties": {"value": {"type": "string"}, "recorded": {"type": "string"}, "this_build": {"type": "string"}}}},
        "transform_trace": {"type": "object", "description": "MG-3832: where the notes of each part and section come from and what was done to them", "required": ["steps", "notes"], "properties": {"notes": {"type": "integer"}, "steps": {"type": "array", "items": {"type": "object", "required": ["track", "section", "bar", "origin", "operation", "notes"], "properties": {"track": {"type": "string"}, "section": {"type": "string"}, "bar": {"type": "integer"}, "origin": {"type": "string"}, "operation": {"type": "string"}, "notes": {"type": "integer"}, "statements": {"type": "array", "items": {"type": "object"}}, "fallback": {"type": "object"}, "repairs": {"type": "array", "items": {"type": "string"}}}}}}},
        )js") + R"js("seed_scope": {"type": "object", "description": "MG-3832: what the seed covers and what it does not", "required": ["seed", "source", "governs", "does_not_govern"], "properties": {"seed": {"type": "integer"}, "source": {"type": "string", "enum": ["stored", "given", "default"]}, "governs": {"type": "array", "items": {"type": "string"}}, "does_not_govern": {"type": "array", "items": {"type": "string"}}}},
        "model_request": {"type": "object", "description": "MG-3832: the request to the model that wrote the plan, apart from the plan", "required": ["state"], "properties": {"state": {"type": "string", "enum": ["recorded", "not_recorded"]}, "model": {"type": "string"}, "audit_id": {"type": "integer"}, "revision": {"type": "string"}}},
        "plan_record": {"type": "object", "required": ["sha256"], "properties": {"sha256": {"type": "string"}, "revision": {"type": "string"}, "saved_by": {"type": "string"}}},
        "recorded_plan_reproduction": {"type": "object", "description": "MG-3832: one plan, replayed", "required": ["label", "held_equal", "varies", "output"], "properties": {"label": {"type": "string"}, "held_equal": {"type": "array", "items": {"type": "string"}}, "varies": {"type": "array", "items": {"type": "string"}}, "output": {"type": "string"}}},
        "hosted_variability": {"type": "object", "description": "MG-3832: other recorded plans beside the replayed one, under the same seed, settings and build", "required": ["label", "state", "held_equal", "varies", "plans", "note"], "properties": {"label": {"type": "string"}, "state": {"type": "string", "enum": ["measured", "not_measured"]}, "held_equal": {"type": "array", "items": {"type": "string"}}, "varies": {"type": "array", "items": {"type": "string"}}, "plans": {"type": "array", "items": {"type": "object", "required": ["source", "plan_sha256", "comparable"], "properties": {"source": {"type": "string"}, "plan_sha256": {"type": "string"}, "comparable": {"type": "boolean"}, "smf_sha256": {"type": "string"}, "reason": {"type": "string"}}}}, "note": {"type": "string"}}},
        "seed_distribution": {"type": "object", "description": "MG-3832: how far the notes of this one plan vary with the seed; it does not estimate the sampling spread of a model", "required": ["conditioned_on_plan_sha256", "seeds", "failed", "distinct_results", "notes_min", "notes_max", "tracks", "sampling_spread", "note"], "properties": {"conditioned_on_plan_sha256": {"type": "string"}, "seeds": {"type": "array", "items": {"type": "integer"}}, "failed": {"type": "array", "items": {"type": "integer"}}, "distinct_results": {"type": "integer"}, "notes_min": {"type": "integer"}, "notes_max": {"type": "integer"}, "tracks": {"type": "array", "items": {"type": "object", "required": ["name", "distinct_results"], "properties": {"name": {"type": "string"}, "distinct_results": {"type": "integer"}}}}, "sampling_spread": {"type": "string", "enum": ["not estimated"]}, "note": {"type": "string"}}},
        "lineage": {"type": "object", "description": "MG-3832 (workspace source): the chain of versions and, with --archive, every archived version", "required": ["state", "reason", "chain", "archive", "difference_count", "differences", "builds"], "properties": {"state": {"type": "string", "enum": ["verified", "changed"]}, "reason": {"type": "string"}, "chain": {"type": "object"}, "archive": {"type": "object", "required": ["state"], "properties": {"state": {"type": "string", "enum": ["not_checked", "verified", "changed"]}, "versions": {"type": "integer"}, "added_since": {"type": "integer"}, "removed_since": {"type": "integer"}}}, "difference_count": {"type": "integer"}, "differences": {"type": "array", "items": {"type": "object"}}, "builds": {"type": "array", "items": {"type": "object"}}}}}})js";

    CatalogInfo c;
    c.params = schemaOf(params);
    c.output = schemaOf(output);
    c.outcomes = {"reproduced", "not_reproduced", "not_compared"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "reproduce", "--mgl", "{song}", "--seed", "20261203", "--json"}, 0,
                   "re-realise a plan file with its seed and print the SMF and per-track sha256 (outcome not_compared)"},
                  {{"studio", "reproduce", "--mgl", "{song}", "--expect-sha256", "zz", "--json"}, 2,
                   "an expected sha256 that is not 64 hex characters is a usage error"},
                  {{"studio", "reproduce", "--mgl", "{song}", "--seed", "20261203", "--engine-family", "primary", "--json"}, 0,
                   "re-realise the plan with the primary engine family (MG-897) and print its cell counts"},
                  {{"studio", "reproduce", "--mgl", "{song}", "--engine-family", "nope", "--json"}, 2,
                   "an unknown engine family is a usage error (studio.usage.engine_family)"},
                  {{"studio", "reproduce", "--mgl", "{song}", "--other-plan", "{song}", "--seeds", "2", "--json"}, 0,
                   "compare another recorded plan under the same seed and give the distribution over two seeds (MG-3832)"},
                  {{"studio", "reproduce", "--mgl", "{song}", "--seeds", "65", "--json"}, 2,
                   "a number of seeds outside 1 to 64 is a usage error (studio.usage.seeds)"}};
    CommandRow row{"reproduce",
                   "re-realise a recorded MGL plan (--mgl FILE --seed, or the song's attached plan) and compare the SMF with --recorded FILE.mid "
                   "and/or --expect-sha256 per track; names what the seed covers, what was done to the material and, with --archive, whether the "
                   "history is the archived one",
                   nullptr, false, {0, 1, 2, 3, 4, 5}, cmdReproduce};
    row.catalog = std::move(c);
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
