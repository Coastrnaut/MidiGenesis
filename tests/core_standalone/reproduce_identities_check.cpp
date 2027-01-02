// MG-3832 (extends MG-670) backlog.r8_362.ac02, ac03, ac04, ac05, ac07, ac08: the report of `studio reproduce` beyond
// "same notes". Every case runs the studio command itself on an in-memory song whose plan was compiled with seed 5. The
// model that wrote a plan is a mock in this program; nothing is sent. Usage: reproduce_identities_check <case>.
//   ac02  output identity, replay validity and invocation reproducibility change one without the other; nothing is written
//   ac03  the trace of what was done to the material survives the compile and the replay
//   ac04  a replayed plan and other recorded plans carry two labels, on equal seed, settings and build
//   ac05  report and export manifest name what the seed covers and keep the model request and the plan apart; `studio plan
//         apply --plan-audit-id` records the exchange that wrote a plan (MG-1236)
//   ac07  the spread over seeds belongs to the stored plan; replay is not called sampling spread
//   ac08  a version recorded by a planted other build is a build mismatch, also with equal notes
// ac06 (lineage with real archives) is tests/cli/studio/reproduce/test_mg3832_lineage.cpp.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mgl/replay_report.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/lineage_check.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/revision_provenance.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;
namespace st = mg::studio;

const std::string kHead = "MGL 1\nCOMPOSITION \"Replay\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n";
// A theme as written in A and moved step by step in B, and a line that an engine draws from the seed.
const std::string kPlan = kHead +
                          "SECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
                          "THEME HOOK { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                          "THEME CLIMB { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4; DEVELOPMENT SEQUENTIAL }\n"
                          "TRACK LEAD { ROLE lead; REGISTER C4..C7; THEME HOOK; IN B { THEME CLIMB } }\n"
                          "TRACK PLUCK { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
// Every note is written: no engine draws anything.
const std::string kWrittenPlan = kHead +
                                 "SECTION A 4 BARS\nHARMONY { C | Am | F | G }\nTHEME HOOK { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                                 "TRACK LEAD { ROLE lead; REGISTER C4..C7; THEME HOOK }\n";

// A mock of a model that answers with kPlan.
class MockModel : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:model"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = kPlan;
        r.providerName = name();
        r.isMock = true;
        r.model = "mock-composer";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
};

struct Song {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    ws::WorkspaceService service() { return ws::WorkspaceService::open(*store).value(); }
    std::string revision;
    std::int64_t auditId = 0;

    explicit Song(const std::string& plan, bool writtenByModel = false) {
        auto svc = ws::WorkspaceService::create(*store, "replay").take();
        auto bridge = ws::DocumentBridge::attach(svc).take();
        ws::CompileRequest request{plan, 5, bridge.token(), "compile"};
        if (writtenByModel) {
            MockModel model;
            ai::StructuredRequest ask;
            ask.model = "mock-composer";
            ask.system = "write an MGL plan";
            ask.turns.push_back(ai::ChatTurn{"user", "a secret wish of the person", {}, {}});
            ask.maxTokens = 512;
            ws::ProviderAuditLog log(*store);
            const auto answer = model.send(ask);
            auditId = log.append(ws::auditEntryFromExchange(ws::AuditBinding{"song", "composer", "prof_mock"}, model, ask, answer, std::nullopt, ws::utcNow())).value();
            request.planAuditId = auditId;
        }
        auto compiled = ws::compilePlan(bridge, request);
        if (!compiled.ok()) std::fprintf(stderr, "the test plan did not compile: %s\n", compiled.error().message.c_str());
        else revision = compiled->revision.str();
    }

    // The same music and plan as a new version that another build wrote ("unknown": a version that names no build).
    std::string addVersionOfBuild(const std::string& compiler, const std::string& engine) {
        ws::RevisionRecord other = service().snapshot("main").value().revision;
        const ws::RevisionId parent = other.id;
        other.id = ws::processIdGenerator().next<ws::IdKind::Revision>().value();
        other.parents = {parent};
        other.sequence += 1;
        other.buildCompiler = compiler;
        if (compiler == ws::kUnknownProvenance) {
            other.buildFpMode = other.buildType = compiler;
            other.engineVersion.reset();
        } else {
            other.engineVersion = engine;
        }
        auto tx = store->write();
        if (!tx.ok() || !tx.value()->insertRevision(other).ok() || !tx.value()->setBranchHead(other.branch, other.id).ok() || !tx.value()->commit().ok())
            return {};
        return other.id.str();
    }

    std::string history() { return ws::buildHistoryManifest(*store->read().value()).value().digest; }
};

struct Answer {
    int code = -1;
    std::string text;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string error() const { return env["error"]["code"].asString(); }
    std::string check(const char* name) const {
        for (const auto& c : result()["identities"]["replay"]["checks"].asArray())
            if (c["check"].asString() == name) return c["state"].asString();
        return "missing";
    }
    std::string state(const char* answer) const { return result()["identities"][answer]["state"].asString(); }
};

Answer studioOn(Song* song, std::vector<std::string> args) {
    st::Host host;
    host.program = "reproduce_identities_check";
    if (song)
        host.openProject = [song](const std::string&, bool, bool) -> Result<st::ProjectAccess> {
            st::ProjectAccess access;
            access.store = song->store;
            return access;
        };
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    if (song) args.insert(args.end(), {"--project", "p"});
    std::ostringstream out, err;
    std::istringstream in;
    Answer a;
    a.code = st::run(args, host, out, err, in);
    a.text = out.str() + err.str();
    if (auto j = Json::parse(out.str()); j.ok()) a.env = j.value();
    return a;
}

Answer reproduce(Song* song, std::vector<std::string> options) {
    options.insert(options.begin(), "reproduce");
    return studioOn(song, std::move(options));
}

struct Folder {
    fs::path path;
    explicit Folder(const std::string& name)
        : path(fs::temp_directory_path() / ("mg3832-" + name + "-" + ws::processIdGenerator().next<ws::IdKind::Revision>().value().str())) {
        fs::create_directories(path);
    }
    ~Folder() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
    std::string file(const std::string& name, const std::string& text) const {
        std::ofstream(path / name, std::ios::binary) << text;
        return pathToUtf8(path / name);
    }
};

std::string replaced(std::string text, const std::string& what, const std::string& with) {
    const auto at = text.find(what);
    return at == std::string::npos ? std::string() : text.replace(at, what.size(), with);
}

// MG-4748: a build with uncommitted changes, or without a commit, cannot say that it wrote the record. The checks below that
// need "the same build" expect that answer from such a build; every other one is the same.
const bool kCommitted = compareSourceCommit(thisBuild().sourceCommit, thisBuild().sourceCommit).state == "same";
const std::string kSameBuild = kCommitted ? "same" : "unknown", kBuildMet = kCommitted ? "met" : "unknown", kFairReplay = kCommitted ? "valid" : "limited";

int threeAnswers() {
    Song song(kPlan);
    CHECK(!song.revision.empty());
    const std::string before = song.history();

    const Answer own = reproduce(&song, {});
    if (own.code != 0) std::fprintf(stderr, "%s\n", own.text.substr(0, 1500).c_str());
    CHECK(own.code == 0);
    CHECK(own.state("output") == "identical" && own.state("replay") == kFairReplay && own.state("invocation") == "repeated");
    for (const char* check : {"plan", "seed", "settings", "lineage"}) CHECK(own.check(check) == "met");
    CHECK(own.check("build") == kBuildMet);
    CHECK(own.result()["outcome"].asString() == "reproduced" && own.result()["build_match"].asString() == kSameBuild);  // unchanged entries

    // Another seed: other notes and no fair replay, but still a repeatable program.
    const Answer seed = reproduce(&song, {"--seed", "6"});
    CHECK(seed.code == 0);
    CHECK(seed.state("output") == "different" && seed.state("replay") == "invalid" && seed.state("invocation") == "repeated");
    CHECK(seed.check("seed") == "failed" && seed.check("build") == kBuildMet && seed.check("settings") == "met");
    // The stored seed given by hand is a fair replay.
    CHECK(reproduce(&song, {"--seed", "5"}).state("replay") == kFairReplay);

    // A replaced setting makes the replay unfair, whatever the notes are.
    const Answer mode = reproduce(&song, {"--engine-mode", "boundary-aware"});
    CHECK(mode.check("settings") == "failed" && mode.state("replay") == "invalid");
    CHECK(reproduce(&song, {"--engine-mode", "default"}).check("settings") == "met");

    // Equal notes from a plan in which the seed draws nothing: identical, and still no fair replay.
    Song written(kWrittenPlan);
    const Answer same = reproduce(&written, {"--seed", "6"});
    CHECK(same.state("output") == "identical" && same.state("replay") == "invalid" && same.check("seed") == "failed");

    // A plan file has no record to compare with.
    Folder folder("ac02");
    const Answer file = reproduce(nullptr, {"--mgl", folder.file("plan.mgl", kPlan), "--seed", "5"});
    CHECK(file.code == 0 && file.state("output") == "not_compared" && file.state("replay") == "limited" && file.state("invocation") == "repeated");
    CHECK(file.check("plan") == "unknown" && file.check("lineage") == "unknown" && !file.result().contains("lineage"));

    CHECK(song.history() == before);  // read only
    return 0;
}

int transformTrace() {
    Song song(kPlan);
    const Answer a = reproduce(&song, {});
    CHECK(a.code == 0);
    const Json trace = a.result()["transform_trace"];
    CHECK(trace["steps"].size() == 4);
    std::int64_t sum = 0, songNotes = 0;
    for (const auto& s : trace["steps"].asArray()) sum += s["notes"].asInt();
    const auto head = song.service().snapshot("main").value();
    for (const auto& t : head.envelope.score.tracks) songNotes += static_cast<std::int64_t>(t.notes.size());
    CHECK(sum == songNotes && trace["notes"].asInt() == songNotes);

    const auto step = [&](const std::string& track, const std::string& section) {
        for (const auto& s : trace["steps"].asArray())
            if (s["track"].asString() == track && s["section"].asString() == section) return s;
        return Json();
    };
    const Json plain = step("LEAD", "A"), moved = step("LEAD", "B"), drawn = step("PLUCK", "B");
    CHECK(plain["origin"].asString() == "theme:HOOK" && plain["operation"].asString() == "as written" && plain["bar"].asInt() == 1);
    CHECK(plain["statements"].size() == 4);
    CHECK(moved["origin"].asString() == "theme:CLIMB" && moved["bar"].asInt() == 5);
    CHECK(moved["operation"].asString().find("sequential") != std::string::npos);
    CHECK(drawn["origin"].asString() == "engine:contour_arch" && drawn["operation"].asString() == "written by the engine");
    CHECK(reproduce(&song, {}).result()["transform_trace"].dump() == trace.dump());

    // A section that another engine had to write names both engines and the reason.
    const std::string refused = "MGL 1\nKEY D_MINOR\nTEMPO 120\nSECTION INTRO 1 BARS\nSECTION VERSE 8 BARS\nHARMONY { i | VI | III | VII }\n"
                                "TRACK LEAD { ENGINE ra_reversible_palindrome; ROLE lead }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
    const mgl::Replay fell = mgl::replayPlan(refused, mgl::ReplaySettings{});
    CHECK(fell.ok());
    bool named = false;
    for (const auto& s : fell.trace.steps)
        if (s.fallback) named = s.fallback->requested == "ra_reversible_palindrome" && !s.fallback->used.empty() && !s.fallback->code.empty();
    CHECK(named);

    // Notes changed by the pad and bass guard name the repair.
    const std::string stuck = "MGL 1\nKEY D_MINOR\nTEMPO 120\nMETER 4/4\nSECTION A 8 BARS\nHARMONY { Dm }\nTRACK BASS { ENGINE clave_son; ROLE bass }\n";
    mgl::ReplaySettings guard;
    guard.guard.on = true;
    const mgl::Replay repaired = mgl::replayPlan(stuck, guard), left = mgl::replayPlan(stuck, mgl::ReplaySettings{});
    CHECK(repaired.ok() && left.ok() && repaired.trace.steps.size() == 1 && left.trace.steps.size() == 1);
    CHECK(!repaired.trace.steps.front().repairs.empty() && repaired.trace.steps.front().operation.find("repair") != std::string::npos);
    CHECK(left.trace.steps.front().repairs.empty() && left.trace.steps.front().operation == "written by the engine");
    return 0;
}

int twoLabels() {
    Song song(kPlan);
    Folder folder("ac04");
    const std::string other = folder.file("second.mgl", replaced(kPlan, "MOTIF C5 E5 G5 E5", "MOTIF G5 E5 C5 E5"));
    const std::string equal = folder.file("third.mgl", kPlan + "\n");  // another text, the same music
    const std::string broken = folder.file("broken.mgl", "MGL 1\nTRACK {{{");

    const Answer alone = reproduce(&song, {});
    CHECK(alone.result()["recorded_plan_reproduction"]["label"].asString() == "recorded plan reproduction");
    CHECK(alone.result()["hosted_variability"]["state"].asString() == "not_measured" && alone.result()["hosted_variability"]["distinct_plans"].isNull());

    const Answer a = reproduce(&song, {"--other-plan", other, "--other-plan", equal, "--other-plan", broken});
    if (a.code != 0) std::fprintf(stderr, "%s\n", a.text.substr(0, 1500).c_str());
    CHECK(a.code == 0);
    const Json replay = a.result()["recorded_plan_reproduction"], hosted = a.result()["hosted_variability"];
    CHECK(replay["label"].asString() != hosted["label"].asString());
    CHECK(hosted["label"].asString() == "hosted variability" && hosted["state"].asString() == "measured");
    CHECK(replay["held_equal"].dump().find("plan") != std::string::npos && hosted["varies"].dump().find("plan") != std::string::npos);
    for (const char* equalValue : {"seed", "settings", "build"}) CHECK(hosted["held_equal"].dump().find(equalValue) != std::string::npos);
    CHECK(hosted["plans"].size() == 4);
    CHECK(hosted["distinct_plans"].asInt() == 3 && hosted["distinct_results"].asInt() == 2);
    CHECK(!hosted["plans"].asArray()[3]["comparable"].asBool() && !hosted["plans"].asArray()[3]["reason"].asString().empty());
    CHECK(hosted["note"].asString().find("cannot check") != std::string::npos);
    CHECK(a.result()["identities"].dump() == alone.result()["identities"].dump());  // the replay's own answers do not move
    CHECK(a.text.find(pathToUtf8(folder.path)) == std::string::npos);

    const Answer missing = reproduce(&song, {"--other-plan", pathToUtf8(folder.path / "none.mgl")});
    CHECK(missing.code == 3 && missing.error() == "studio.io.other_plan" && missing.text.find(pathToUtf8(folder.path)) == std::string::npos);
    const Answer large = reproduce(&song, {"--other-plan", folder.file("large.mgl", std::string(1024u * 1024u + 1, ' '))});
    CHECK(large.code == 2 && large.error() == "studio.usage.other_plan");
    std::vector<std::string> many;
    for (int i = 0; i < 17; ++i) many.insert(many.end(), {"--other-plan", other});
    CHECK(reproduce(&song, many).error() == "studio.usage.other_plan");
    return 0;
}

bool namesTheScope(const Json& scope, const char* doesNot) {
    return scope["governs"].size() > 0 && scope[doesNot].size() > 0 && scope[doesNot].dump().find("model") != std::string::npos;
}

Json manifestOf(Song& song) {
    auto svc = song.service();
    const auto head = svc.snapshot("main").value();
    const auto recorded = ws::recordedPlanOf(svc, head);
    return exporter::reproducibilityManifest(head.envelope.score, nullptr, {}, recorded ? &*recorded : nullptr);
}

int seedScope() {
    Song asked(kPlan, true), typed(kPlan);
    const Answer a = reproduce(&asked, {}), t = reproduce(&typed, {});
    CHECK(a.code == 0 && t.code == 0);
    CHECK(a.result()["seed_scope"]["seed"].asInt() == 5 && a.result()["seed_scope"]["source"].asString() == "stored");
    CHECK(namesTheScope(a.result()["seed_scope"], "does_not_govern"));
    CHECK(reproduce(&asked, {"--seed", "6"}).result()["seed_scope"]["source"].asString() == "given");
    const Json request = a.result()["model_request"], plan = a.result()["plan_record"];
    CHECK(request["state"].asString() == "recorded" && request["model"].asString() == "mock-composer" && request["audit_id"].asInt() == asked.auditId);
    CHECK(plan["sha256"].asString() == a.result()["plan_sha256"].asString() && plan["saved_by"].asString() == asked.revision && !plan.contains("model"));
    CHECK(t.result()["model_request"]["state"].asString() == "not_recorded" && !t.result()["model_request"].contains("model"));
    CHECK(t.result()["plan_record"]["saved_by"].asString() == typed.revision);
    CHECK(a.text.find("secret wish") == std::string::npos);  // no prompt text

    // A plan file: the seed is given or the default.
    Folder folder("ac05");
    const std::string file = folder.file("plan.mgl", kPlan);
    const Answer plain = reproduce(nullptr, {"--mgl", file});
    CHECK(plain.result()["seed_scope"]["source"].asString() == "default" && plain.text.find(pathToUtf8(folder.path)) == std::string::npos);

    // The manifest of an exported package.
    const Json m = manifestOf(asked), n = manifestOf(typed);
    CHECK(namesTheScope(m["seedScope"], "doesNotGovern") && m["seedScope"]["seed"].asString() == "5");
    CHECK(m["modelRequest"]["state"].asString() == "recorded" && m["modelRequest"]["models"].dump().find("mock-composer") != std::string::npos);
    CHECK(m["modelRequest"]["auditId"].asInt() == asked.auditId);
    CHECK(m["plan"]["state"].asString() == "recorded" && m["plan"]["sha256"].asString() == a.result()["plan_sha256"].asString());
    CHECK(n["modelRequest"]["state"].asString() == "not_recorded" && n["plan"]["state"].asString() == "recorded");
    Composition song;
    song.metadata["planProvenance"] = "llm:some-model";
    CHECK(exporter::reproducibilityManifest(song, nullptr)["modelRequest"]["state"].asString() == "recorded");
    CHECK(exporter::reproducibilityManifest(Composition{}, nullptr)["plan"]["state"].asString() == "none");

    // MG-1236 FR-006, FR-007: the same exchange named by hand for another plan. The new version and its details carry the model
    // and the number; a version made without it does not take them over, and a wrong number writes nothing.
    const std::string next = folder.file("next.mgl", kWrittenPlan), back = folder.file("back.mgl", kPlan);
    const auto apply = [&](std::vector<std::string> more, const std::string& file) {
        std::vector<std::string> args = {"plan", "apply", "--mgl", file, "--replace", "--base-revision", asked.service().snapshot("main").value().revision.id.str()};
        args.insert(args.end(), more.begin(), more.end());
        return studioOn(&asked, args);
    };
    const std::string before = asked.history();
    for (const char* wrong : {"0", "7x", "01"}) {
        const Answer r = apply({"--plan-audit-id", wrong}, next);
        CHECK(r.code == 2 && r.error() == "studio.usage.plan_audit_id");
    }
    const Answer unknown = apply({"--plan-audit-id", std::to_string(asked.auditId + 1000)}, next);
    CHECK(unknown.code != 0 && unknown.error() == "ws.plan.audit");
    CHECK(asked.history() == before);
    const Answer named = apply({"--plan-audit-id", std::to_string(asked.auditId)}, next);
    if (named.code != 0) std::fprintf(stderr, "%s\n", named.text.substr(0, 1500).c_str());
    CHECK(named.code == 0 && named.result()["plan_audit_id"].asInt() == asked.auditId);
    const Answer shown = studioOn(&asked, {"revision", "show", "--revision", named.result()["revision"].asString()});
    CHECK(shown.code == 0 && shown.result()["plan_model"].asString() == "mock-composer" && shown.result()["plan_audit_id"].asInt() == asked.auditId);
    const Answer plainApply = apply({}, back);  // another plan: the same one again is refused as "nothing changed"
    if (plainApply.code != 0) std::fprintf(stderr, "%s\n", plainApply.text.substr(0, 1500).c_str());
    CHECK(plainApply.code == 0 && !plainApply.result().contains("plan_audit_id"));
    const Answer after = studioOn(&asked, {"revision", "show"});
    CHECK(after.code == 0 && after.result()["revision"].asString() == plainApply.result()["revision"].asString());
    CHECK(!after.result().contains("plan_model") && !after.result().contains("plan_audit_id"));
    return 0;
}

int seedSpread() {
    Song drawn(kPlan), written(kWrittenPlan);
    const Answer a = reproduce(&drawn, {});
    const Json d = a.result()["seed_distribution"];
    CHECK(d["conditioned_on_plan_sha256"].asString() == a.result()["plan_sha256"].asString());
    CHECK(d["seeds"].size() == 8 && d["failed"].size() == 0 && d["distinct_results"].asInt() > 1);
    CHECK(d["notes_min"].asInt() > 0 && d["notes_min"].asInt() <= d["notes_max"].asInt());
    std::int64_t lead = 0, pluck = 0;
    for (const auto& t : d["tracks"].asArray()) {
        if (t["name"].asString() == "LEAD") lead = t["distinct_results"].asInt();
        if (t["name"].asString() == "PLUCK") pluck = t["distinct_results"].asInt();
    }
    CHECK(lead == 1 && pluck > 1);

    const Json w = reproduce(&written, {"--seeds", "3"}).result()["seed_distribution"];
    CHECK(w["seeds"].size() == 3 && w["distinct_results"].asInt() == 1 && w["notes_min"].asInt() == w["notes_max"].asInt());
    for (const Json& x : {d, w}) {
        CHECK(x["sampling_spread"].asString() == "not estimated");
        CHECK(x["note"].asString().find("does not estimate the sampling spread") != std::string::npos);
    }
    CHECK(reproduce(&drawn, {"--seeds", "1"}).result()["seed_distribution"]["distinct_results"].asInt() == 1);
    CHECK(reproduce(&drawn, {"--seeds", "64"}).result()["seed_distribution"]["seeds"].size() == 64);
    for (const char* bad : {"0", "65", "-1", "two"}) {
        const Answer refused = reproduce(&drawn, {"--seeds", bad});
        CHECK(refused.code == 2 && refused.error() == "studio.usage.seeds");
    }
    return 0;
}

int plantedBuild() {
    Song song(kPlan);
    const std::string planted = song.addVersionOfBuild("MSVC 19.00.00000.0", "midigenesis 0.9.0");
    CHECK(!planted.empty());
    const Answer a = reproduce(&song, {});
    CHECK(a.code == 0 && a.result()["revision"].asString() == planted);
    CHECK(a.result()["outcome"].asString() == "reproduced" && a.state("output") == "identical");  // equal notes
    CHECK(a.result()["build_match"].asString() == "different");
    CHECK(a.check("build") == "failed" && a.state("replay") == "invalid" && a.state("invocation") == "repeated");
    const Json differences = a.result()["build_differences"];
    CHECK(differences.size() == 2);
    CHECK(differences.asArray()[0]["value"].asString() == "compiler" && differences.asArray()[0]["recorded"].asString() == "MSVC 19.00.00000.0");
    CHECK(differences.asArray()[1]["value"].asString() == "engineVersion" && differences.asArray()[1]["recorded"].asString() == "midigenesis 0.9.0");
    CHECK(differences.asArray()[0]["this_build"].asString() != differences.asArray()[0]["recorded"].asString());
    CHECK(a.result()["lineage"]["builds"].size() == 2);  // the chain names both builds
    // The older version of the same song was written by this build.
    CHECK(reproduce(&song, {"--revision", song.revision}).result()["build_match"].asString() == kSameBuild);
    // A version that names no build is unknown, not same and not different.
    Song old(kPlan);
    CHECK(!old.addVersionOfBuild(std::string(ws::kUnknownProvenance), "").empty());
    const Answer u = reproduce(&old, {});
    CHECK(u.result()["build_match"].asString() == "unknown" && u.check("build") == "unknown" && u.state("replay") == "limited");
    CHECK(u.result()["build_differences"].size() == 0);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(reproduce_identities_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (name == "ac02") failed = threeAnswers();
    else if (name == "ac03") failed = transformTrace();
    else if (name == "ac04") failed = twoLabels();
    else if (name == "ac05") failed = seedScope();
    else if (name == "ac07") failed = seedSpread();
    else if (name == "ac08") failed = plantedBuild();
    if (failed == 0) std::printf("reproduce_identities_check %s: OK\n", name.c_str());
    return failed;
}
