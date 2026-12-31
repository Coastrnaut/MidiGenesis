// MG-3771: factory record from-cell. See include/midigenesis/orchestration/factory_from_cell.h.
#include "midigenesis/orchestration/factory_from_cell.h"

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <set>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_cells.h"
#include "midigenesis/orchestration/factory_prompt.h"
#include "midigenesis/orchestration/factory_record.h"

namespace mg::factory {

namespace fs = std::filesystem;

namespace {

using R = Result<FromCellResult>;

constexpr std::size_t kMaxFile = std::size_t{16} << 20;

R refused(const std::string& why) { return R::fail("factory.from_cell_refused", why + "; nothing was written"); }

bool isHex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

Result<std::string> readText(const fs::path& p) {
    auto t = platform::readLimited(p, kMaxFile);
    if (!t.ok()) return Result<std::string>::fail("cli.io", "cannot read " + pathToUtf8(p) + ": " + t.error().message);
    return t;
}

Result<Json> readJsonFile(const fs::path& p) {
    auto t = readText(p);
    if (!t.ok()) return Result<Json>(t.error());
    auto j = Json::parse(t.value());
    if (!j) return Result<Json>::fail("cli.parse", pathToUtf8(p) + ": " + j.error().message);
    return j.value();
}

std::string isoOfEpoch(std::int64_t secs) {
    const std::tm tm = platform::utcCalendar(static_cast<std::time_t>(secs));
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

bool nonEmpty(const Json& v) {
    if (v.isNull()) return false;
    if (v.isBool()) return v.asBool();
    if (v.isString()) return !v.asString().empty();
    if (v.isArray()) return v.size() > 0;
    if (v.isObject()) return v.size() > 0;
    return true;  // a number
}

int latestAttempt(const fs::path& run, int cell) {
    int k = 0;
    std::error_code ec;
    while (fs::exists(ai::factory::attemptFolder(run, cell, k + 1) / "record.json", ec)) ++k;
    return k;
}

}  // namespace

Result<FromCellResult> recordFromCell(const FromCellInput& in) {
    const fs::path run = pathFromUtf8(in.runDir);
    fs::path song = pathFromUtf8(in.songDir);
    if (!song.has_filename()) song = song.parent_path();  // "songs/001/" names the folder songs/001
    FromCellResult res;
    auto fallback = [&](const std::string& field, const std::string& source) { res.fallbacks.emplace_back(field, source); };
    const std::string now = in.nowUtc ? *in.nowUtc : utcNow();

    // ---- the plan ----
    auto pinR = readJsonFile(run / "run.json");
    if (!pinR.ok()) return R(pinR.error());
    const Json& pin = pinR.value();
    const Json* row = nullptr;
    for (const auto& c : pin["cells"].asArray())
        if (c["number"].asInt() == in.cell) row = &c;
    if (!row) return refused("cell " + std::to_string(in.cell) + " is not in this run's plan");
    const Json& arm = pin["arm"];
    if (arm["route"].asString() != "cli")
        return R::fail("factory.from_cell_route", "the arm route is " + arm["route"].asString() + "; from-cell builds route cli records only; nothing was written");

    // ---- the latest attempt (FR-004) ----
    const int k = latestAttempt(run, in.cell);
    if (k == 0) return refused("cell " + std::to_string(in.cell) + " has no attempt");
    res.attempt = k;
    const fs::path attDir = ai::factory::attemptFolder(run, in.cell, k);
    const fs::path cellDir = attDir.parent_path();
    auto attBytes = readText(attDir / "record.json");
    if (!attBytes.ok()) return R(attBytes.error());
    auto attParsed = Json::parse(attBytes.value());
    if (!attParsed) return R::fail("cli.parse", pathToUtf8(attDir / "record.json") + ": " + attParsed.error().message);
    const Json a = ai::factory::withAcceptedJoin(attDir, attParsed.value());  // MG-3912: a join that a person accepted
    const Json& sid = a["send_identity"]["cell"];
    const Json& stream = sid["stream"];
    if (a["joined"].isObject() && !a["joined"]["resolved"].asBool(false))  // MG-3912: with its own code, before the state rule
        return R::fail("factory.joined_unresolved", "the replies of cell " + std::to_string(in.cell) + " could not be joined; read the seam with factory accept-join; nothing was written");
    std::vector<std::string> why;
    const std::string unfinished = ai::factory::unfinishedAnswer(a);  // MG-4119: "" also for a second try that a person accepted
    if (!unfinished.empty()) why.push_back(unfinished);
    // the bench part keeps the state of the moment of the answer: an accepted second try was held then
    if (a["bench"]["state"].asString() != "done" && !(unfinished.empty() && a["class"].asString() == "safety_retried")) why.push_back("bench.state " + a["bench"]["state"].asString());
    if (!a["bench"]["reached_model"].asBool(false)) why.push_back("the model was not reached");
    if (!a["mock"].isBool() || a["mock"].asBool(true)) why.push_back("a mock attempt");
    if (sid["void"].asBool(false) || nonEmpty(stream["void_rule"])) why.push_back("void (" + stream["void_rule"].dump() + ")");
    if (nonEmpty(stream["plugins"])) why.push_back("plugins loaded " + stream["plugins"].dump());
    if (a["cell"].asInt() != in.cell) why.push_back("the attempt is cell " + std::to_string(a["cell"].asInt()));
    if (!sid.isObject() || !sid["isolation"]["flags"].isArray() || sid["cli_version"].asString().empty() ||
        !isHex64(sid["argv_sha256"].asString()) || sid["auth_mode"].asString().empty())
        why.push_back("the attempt records no complete send identity (cli version, flags, argv sha256, auth mode)");
    if (!why.empty()) {
        std::string w = "cell " + std::to_string(in.cell) + " attempt " + std::to_string(k) + " is refused: ";
        for (std::size_t i = 0; i < why.size(); ++i) w += (i ? "; " : "") + why[i];
        return R::fail("factory.from_cell_refused", w + "; nothing was written" + ai::factory::storedAnswerHint(attDir));
    }

    // ---- the texts (FR-005) ----
    auto request = readText(cellDir / "request.txt");
    if (!request.ok()) return R(request.error());
    if (sha256Hex(request.value()) != (*row)["request_sha256"].asString())
        return refused("request.txt does not hash to the plan's request_sha256");
    std::error_code ec;
    const bool hasSystem = fs::exists(cellDir / "system.txt", ec);
    std::string systemSha = kAbsent;
    if (hasSystem) {
        auto sys = readText(cellDir / "system.txt");
        if (!sys.ok()) return R(sys.error());
        systemSha = sha256Hex(sys.value());
    }
    const std::string planSystem = row->contains("system_sha256") ? (*row)["system_sha256"].asString() : std::string(kAbsent);
    if (systemSha != planSystem) return refused("system.txt does not match the plan's system_sha256");
    auto reply = ai::factory::songText(attDir, a);  // MG-3912: the text the runner chose, never a part of the song
    if (!reply.ok()) {
        const Error& e = reply.error();
        return e.code == "factory.reply_mismatch" ? refused(e.message) : R::fail(e.code, e.message + "; nothing was written");
    }
    const ai::factory::SongText& chosen = reply.value();

    // ---- the pool brief and the re-assembled prompt (FR-005) ----
    const fs::path poolPath = in.poolPath.empty() ? run.parent_path() / "pool.json" : pathFromUtf8(in.poolPath);
    auto pool = readJsonFile(poolPath);
    if (!pool.ok()) return R::fail("factory.from_cell_pool", "the pool cannot be read: " + pool.error().message + "; nothing was written");
    if (pool.value()["schema"].asString() != kPoolSchema)
        return R::fail("factory.from_cell_pool", pathToUtf8(poolPath) + " is not a mg.factory.pool/1 pool; nothing was written");
    const std::string planList = arm["sent_briefs"].asString();
    if (!planList.empty()) {  // MG-4228 FR-014: the request holds only the stored text, so it doesn't prove the pool; the plan's hash does
        auto bytes = readText(poolPath);
        if (!bytes.ok()) return R(bytes.error());
        if (const std::string have = sha256Hex(bytes.value()), want = pin["pool_sha256"].asString(); have != want)
            return R::fail("factory.from_cell_pool", "cell " + std::to_string(in.cell) + ": the pool " + pathToUtf8(poolPath) + " has sha256 " + have + ", not the plan's " + want +
                                                         "; name the pool that the plan was made with (--pool FILE); nothing was written");
    }
    const Json* bj = nullptr;
    for (const auto& b : pool.value()["briefs"].asArray())
        if (b["number"].asInt() == in.cell) bj = &b;
    if (!bj) return R::fail("factory.from_cell_pool", "the pool has no brief " + std::to_string(in.cell) + "; nothing was written");
    auto brief = briefFromJson(*bj);
    if (!brief.ok() || brief.value().sha256 != briefHash(brief.value()))
        return R::fail("factory.from_cell_pool", "brief " + std::to_string(in.cell) + " is malformed or its sha256 does not match; nothing was written");
    const std::string sheetName = arm["sheet"].asString();
    Result<PromptSheet> sheet = findSheet(sheetName);
    if (!sheet.ok()) {
        auto sj = readJsonFile(run.parent_path() / pathFromUtf8(sheetName));
        if (!sj.ok()) return R::fail("factory.from_cell_prompt", "sheet " + sheetName + " is neither a built-in sheet nor a readable sheet file; nothing was written");
        sheet = sheetFromJson(sj.value());
        if (!sheet.ok()) return R::fail("factory.from_cell_prompt", "sheet " + sheetName + ": " + sheet.error().message + "; nothing was written");
    }
    if (arm.contains("sheet_sha256") && sheetHash(sheet.value()) != arm["sheet_sha256"].asString())
        return R::fail("factory.from_cell_prompt", "sheet " + sheetName + " does not hash to the arm's sheet_sha256; nothing was written");
    // MG-4228: a plan with stored briefs sent this cell's stored text, never the pool's; it is proved by the plan's hash of the list.
    const std::string cellName = "cell " + std::to_string(in.cell);
    const auto badBrief = [](const std::string& m) { return R::fail("factory.from_cell_brief", m + "; nothing was written"); };
    std::optional<StoredBrief> stored;
    if (planList.empty() && !in.sentBriefsPath.empty())
        return badBrief("--sent-briefs names a list, but the plan of " + cellName + " has no stored briefs; leave the option out");
    if (!planList.empty()) {
        const fs::path list = in.sentBriefsPath.empty() ? run.parent_path() / "sent-briefs.json" : pathFromUtf8(in.sentBriefsPath);
        auto bytes = readText(list);
        if (!bytes.ok())
            return badBrief(cellName + " was sent with a stored brief of the plan, but the plan's list was not found (" + bytes.error().message +
                            "); name it with --sent-briefs FILE");
        if (const std::string have = sha256Hex(bytes.value()); have != planList)
            return badBrief(cellName + ": the list of stored briefs " + pathToUtf8(list) + " has sha256 " + have + ", not the plan's " + planList);
        auto briefs = readStoredBriefs(list, in.cell);
        if (!briefs.ok()) return badBrief(cellName + ": " + briefs.error().message);
        const auto own = briefs.value().find(in.cell);
        if (own == briefs.value().end()) return badBrief("the plan's list of stored briefs has no entry for " + cellName + ": use the run folder and the list as they were planned");
        stored = own->second;
    }
    Result<AssembledPrompt> prompt = Result<AssembledPrompt>::fail("factory.from_cell_prompt", "");
    if (stored) {  // the same assembly as in the plan (readArmCells)
        ContinuityBrief sent;
        sent.text = stored->text;
        sent.sent = true;
        sent.recordedSha256 = stored->sha256;
        sent.twist = stored->twist;
        prompt = assembleContinuity(sheet.value(), brief.value(), sent);
    } else {
        prompt = assemblePrompt(sheet.value(), brief.value());
    }
    if (!prompt.ok()) return R::fail("factory.from_cell_prompt", prompt.error().message + "; nothing was written");
    const Json& m = prompt.value().manifest;
    const std::string mSystem = prompt.value().system.empty() ? std::string(kAbsent) : m["system"]["sha256"].asString();
    std::vector<std::string> bad;
    if (m["user"]["sha256"].asString() != (*row)["request_sha256"].asString() || (stored && stored->promptSha256 != (*row)["request_sha256"].asString()))
        bad.push_back("user");
    if (mSystem != planSystem) bad.push_back("system");
    if (m["brief_sha256"].asString() != brief.value().sha256) bad.push_back("brief");
    if (!bad.empty()) {
        std::string w;
        for (const auto& b : bad) w += (w.empty() ? "" : ",") + b;
        return R::fail("factory.from_cell_prompt", "the re-assembled prompt differs from the plan (" + w + "); nothing was written");
    }

    // ---- run id and build (FR-002, FR-007) ----
    std::string runId = a["run_id"].asString();
    if (runId.empty()) {
        runId = pin["label"].asString();
        fallback("run_id", "run.json label");
    }
    Json build = Json::object();
    const Json& ab = a["build"];
    if (ab.isObject() && !ab["version"].asString().empty() && !ab["commit"].asString().empty() && isHex64(ab["binary_sha256"].asString())) {
        build["version"] = ab["version"].asString();
        build["commit"] = ab["commit"].asString();
        build["binary_sha256"] = ab["binary_sha256"].asString();
    } else {
        auto env = readJsonFile(run / "envelope.json");
        const std::string id = env.ok() ? env.value()["builds"]["made"]["id"].asString() : std::string();
        const auto at = id.find('@');
        const auto sp = id.rfind(' ', at);
        const std::string binSha = a["bench"]["settings"]["binary_sha256"].asString();
        if (at == std::string::npos || at + 1 >= id.size() || !isHex64(binSha))
            return R::fail("factory.from_cell_build", "the attempt records no build and the run envelope names none (or the bench names no binary "
                                                      "sha256); the build that made the song cannot be named; nothing was written");
        build["version"] = id.substr(sp == std::string::npos ? 0 : sp + 1, at - (sp == std::string::npos ? 0 : sp + 1));
        build["commit"] = id.substr(at + 1);
        build["binary_sha256"] = binSha;
        fallback("build.version", "envelope.json builds.made.id");
        fallback("build.commit", "envelope.json builds.made.id");
        fallback("build.binary_sha256", "bench.settings.binary_sha256");
    }
    if (ab.isObject() && ab["gated"].asBool(false) && !ab["gate_ref"].asString().empty()) {
        build["gated"] = true;
        build["gate_ref"] = ab["gate_ref"].asString();
    } else if (!in.gateRef.empty()) {
        build["gated"] = true;
        build["gate_ref"] = in.gateRef;
        fallback("build.gate_ref", "--gate-ref");
    } else {
        build["gated"] = false;
        if (!(ab.isObject() && ab["gated"].isBool())) fallback("build.gated", "not recorded");
    }

    // ---- times (FR-006, FR-007) ----
    auto timeOf = [&](const char* utcKey, const char* epochKey, const std::string& field) {
        const std::string u = a[utcKey].asString();
        if (!estOf(u).empty()) return u;
        if (a[epochKey].isInt()) {
            fallback(field, epochKey);
            return isoOfEpoch(a[epochKey].asInt());
        }
        fallback(field, "now");
        return now;
    };
    const std::string sendUtc = timeOf("started_at_utc", "started_at", "time.send");
    const std::string replyUtc = timeOf("ended_at_utc", "ended_at", "time.result");

    // ---- the header (FR-002, FR-003) ----
    Json h = Json::object();
    h["schema"] = kSongSchemaV2;
    h["run_id"] = runId;
    h["cell"] = static_cast<std::int64_t>(in.cell);
    h["purpose"] = a["purpose"].asString(pin["purpose"].asString());
    h["mock"] = false;
    h["build"] = build;
    Json b = Json::object();
    b["sha256"] = stored ? stored->sha256 : brief.value().sha256;
    b["seed"] = std::to_string(brief.value().seed);
    h["brief"] = b;
    Json p = Json::object();
    p["schema"] = "mg.factory.prompt/1";
    p["sha256"] = m["sha256"].asString();
    h["prompt"] = p;
    Json armH = Json::object();
    armH["label"] = pin["label"].asString();
    armH["route"] = "cli";
    armH["model"] = arm["model"].asString();
    armH["effort"] = arm["effort"].asString();
    armH["tools"] = "none";
    h["arm"] = armH;
    Json cli = Json::object();
    cli["version"] = sid["cli_version"].asString();
    cli["flags"] = sid["isolation"]["flags"];
    cli["argv_sha256"] = sid["argv_sha256"].asString();
    cli["auth_mode"] = sid["auth_mode"].asString();
    h["cli"] = cli;
    h["consent"] = a["consent_receipt_id"].asString();
    h["protocol_sha256"] = isHex64(pin["study"]["protocol_sha256"].asString()) ? Json(pin["study"]["protocol_sha256"].asString()) : Json();
    if (a.contains("order")) h["order"] = a["order"];
    Json created = Json::object();
    created["utc"] = sendUtc;
    created["est"] = estOf(sendUtc);
    h["created"] = created;
    Json fc = Json::object();
    fc["schema"] = kFromCellSchema;
    fc["attempt"] = static_cast<std::int64_t>(k);
    Json fl = Json::array();
    for (const auto& [field, source] : res.fallbacks) {
        Json f = Json::object();
        f["field"] = field;
        f["source"] = source;
        fl.push(f);
    }
    fc["fallbacks"] = fl;
    if (stored) {  // MG-4228; a record without this block has the pool's brief
        Json sb = Json::object();
        sb["source"] = "plan";
        sb["file"] = "brief.txt";
        sb["sent_briefs_sha256"] = planList;
        sb["pool_brief_sha256"] = brief.value().sha256;
        if (stored->twist != 0) sb["twist"] = static_cast<std::int64_t>(stored->twist);
        fc["brief"] = sb;
    }
    if (chosen.severalReplies) {  // MG-3912: `factory post` reads the mark here; other songs have no new field
        Json t = Json::object();
        t["file"] = chosen.file;
        t["sha256"] = chosen.sha256;
        t["last_reply_sha256"] = chosen.lastReplySha256;
        t["rule"] = chosen.rule.empty() ? Json() : Json(chosen.rule);
        t["pieces"] = a["continuation"]["pieces"].isInt() ? a["continuation"]["pieces"] : a["turns"];
        t["num_turns"] = a["continuation"]["num_turns"];
        if (a["joined"]["accepted_by"].isString()) t["accepted_by"] = a["joined"]["accepted_by"];
        if (const auto v = a["joined"]["bar_rule_version"].asInt(); v > 0) t["bar_rule_version"] = v;  // MG-4250 FR-016: also of a held song that a person accepted
        if (!chosen.warnings.empty()) {
            Json w = Json::array();
            for (const auto& x : chosen.warnings) w.push(x);
            t["warnings"] = w;
        }
        res.warnings = chosen.warnings;
        fc["text"] = t;
        fc["joined_reply"] = true;
    }
    if (const Json mark = ai::factory::safetyMark(a); !mark.isNull()) fc["safety_stop"] = mark;  // MG-4119
    h["from_cell"] = fc;
    if (auto st = validateHeader(h); !st) return R(st.error());

    // ---- the song folder must be absent or empty ----
    const bool existed = fs::exists(song, ec);
    if (existed && !fs::is_empty(song, ec))
        return R::fail("factory.record_exists", pathToUtf8(song) + " holds files; a record is written once; nothing was written");

    // ---- write (FR-001, FR-011) ----
    // MG-4758: after a failure only the files that this call created, and that still have its bytes, are removed; the folder
    // goes only when this call made it and nothing is in it.
    const auto step = [&in](const char* name) {
        if (in.stepForTest) in.stepForTest(name);
    };
    step("folder_checked");
    const std::string songDir = pathToUtf8(song);
    if (song.has_parent_path()) fs::create_directories(song.parent_path(), ec);
    const bool madeFolder = fs::create_directory(song, ec);
    std::vector<OwnRecordFile> own;
    std::string ownLog;
    bool unfinishedLeft = false;
    auto undo = [&](const Error& e) -> R {
        std::string message = e.message;
        if (unfinishedLeft) {
            message += "; nothing was removed from " + songDir + ", because this program's own unfinished entry is still in its event log";
        } else if (!own.empty()) {
            const OwnFilesRemoved gone = removeOwnRecordFiles(songDir, own);
            if (gone.kept == OwnFilesRemoved::Kept::Busy) {
                message += "; nothing was removed from " + songDir + ", because another program is writing this record";
            } else if (gone.kept == OwnFilesRemoved::Kept::ForeignEntry) {
                message += "; nothing was removed from " + songDir + ", because another program added to this record";
            } else if (!gone.left.empty()) {
                std::string names;
                for (const auto& n : gone.left) names += (names.empty() ? "" : ", ") + n;
                message += "; these files of the unfinished record are still in " + songDir + ": " + names;
            }
        }
        std::error_code ec2;
        if (madeFolder) fs::remove(song, ec2);  // fails, as wanted, when anything is in it
        return R::fail(e.code, message);
    };
    auto create = [&](const char* name, const std::string& text) -> Status {
        if (auto st = platform::saveNew(song / name, text); !st.ok()) {
            if (st.error().code != "io.exists") return st;
            return Status::fail("factory.record_exists",
                                std::string(name) + " appeared in the song folder in the meantime and was not changed; the record was not made");
        }
        own.push_back({name, sha256Hex(text)});
        return okStatus();
    };
    auto copy = [&](const fs::path& from, const char* name) -> Status {
        auto t = readText(from);
        if (!t.ok()) return Status(t.error());
        return create(name, t.value());
    };
    auto append = [&](const EventInput& event) -> Status {
        std::error_code logEc;
        if (ownLog.empty() && fs::exists(song / kEventsFile, logEc))
            return Status::fail("factory.record_exists",
                                std::string(kEventsFile) + " appeared in the song folder in the meantime and was not changed; the record was not made");
        RecordAppendOptions options = in.appendForTest;
        options.unfinishedLeft = &unfinishedLeft;
        auto e = appendEvent(songDir, event, options);
        if (!e.ok()) return Status(e.error());
        if (ownLog.empty()) own.push_back({kEventsFile, ""});
        ownLog += e.value().dump() + "\n";
        for (auto& f : own)
            if (f.name == kEventsFile) f.sha256 = sha256Hex(ownLog);
        return okStatus();
    };
    std::string headerText;
    auto hs = writeHeader(songDir, h, {}, &headerText);
    if (!hs.ok()) return undo(hs.error());
    own.push_back({kRecordFile, sha256Hex(headerText)});  // at once: from here on it is ours to remove
    const Json headerOnDisk = Json::parse(headerText).value();
    step("header_written");
    if (auto st = copy(cellDir / "request.txt", "request.txt"); !st.ok()) return undo(st.error());
    std::vector<std::string> sendFiles{"request.txt"};
    if (hasSystem) {
        if (auto st = copy(cellDir / "system.txt", "system.txt"); !st.ok()) return undo(st.error());
        sendFiles.push_back("system.txt");
    }
    if (stored) {
        if (auto st = create("brief.txt", stored->text); !st.ok()) return undo(st.error());
        sendFiles.push_back("brief.txt");
    }
    EventInput send;
    send.kind = "send";
    send.authorKind = "tool";
    send.author = "midigenesis-factory";
    send.authorVersion = build["version"].asString();
    send.reason = "runner_send_attempt_" + std::to_string(k);
    send.files = sendFiles;
    send.data = Json::object();
    send.data["attempt"] = "first";
    send.data["user_sha256"] = (*row)["request_sha256"].asString();
    send.data["system_sha256"] = planSystem;
    send.utc = sendUtc;
    if (auto st = append(send); !st.ok()) return undo(st.error());
    step("send_recorded");
    if (auto st = create("reply.txt", chosen.text); !st.ok()) return undo(st.error());
    std::vector<std::string> replyFiles{"reply.txt"};
    if (chosen.sha256 != chosen.lastReplySha256) {  // the raw last reply, kept beside the whole song when it is readable
        if (auto last = readText(attDir / "reply.txt"); last.ok()) {
            if (auto st = create("reply-last.txt", last.value()); !st.ok()) return undo(st.error());
            replyFiles.push_back("reply-last.txt");
        }
    }
    auto d = resultFromAttempt(headerOnDisk, a, {{"reply.txt", chosen.sha256}}, sha256Hex(attBytes.value()));
    if (!d.ok()) return undo(d.error());
    EventInput result = send;
    result.kind = "result";
    result.reason = "runner_attempt_" + std::to_string(k);
    result.files = replyFiles;
    result.data = d.value();
    result.utc = replyUtc;
    if (auto st = append(result); !st.ok()) return undo(st.error());
    res.header = headerOnDisk;
    res.headerSha256 = hs.value();
    return res;
}

}  // namespace mg::factory
