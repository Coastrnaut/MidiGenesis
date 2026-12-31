// MG-3526: the bench part of a factory attempt record and the cells reader (see midigenesis/ai/factory.h and
// specs/3526-mg-3526-cell-charge-settings). Qt-free; reads records only, never request, reply or system text.
#include <algorithm>
#include <map>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

std::string cellFolderName(int n) {
    std::string s = std::to_string(n);
    return std::string(s.size() < 3 ? 3 - s.size() : 0, '0') + s;
}
fs::path attemptDir(const fs::path& run, int n, int k) { return run / "cells" / cellFolderName(n) / ("attempt-" + std::to_string(k)); }
int lastAttempt(const fs::path& run, int n) { return lastStartedAttempt(run, n); }
Result<Json> loadJsonFile(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return Result<Json>(t.error());
    return Json::parse(t.value());
}

// The field rules of mg.bench_cell/1: "" when the bench part is complete, else the first missing or mistyped field.
std::string benchProblem(const Json& b) {
    if (!b.isObject()) return "bench";
    if (b["schema"].asString() != kBenchCellSchema) return "schema";
    static const std::map<std::string, int> kStates{{"done", 0}, {"stopped", 1}, {"refused", 2}, {"not_run", 3}};
    if (!b["state"].isString() || !kStates.count(b["state"].asString())) return "state";
    const Json& c = b["charge"];
    if (!c.isObject()) return "charge";
    if (!c.contains("billed_usd") || !(c["billed_usd"].isNull() || c["billed_usd"].isNumber())) return "charge.billed_usd";
    if (!c["source"].isString() || c["source"].asString().empty()) return "charge.source";
    if (!b.contains("estimate_usd") || !(b["estimate_usd"].isNull() || b["estimate_usd"].isNumber())) return "estimate_usd";
    const Json& s = b["settings"];
    if (!s.isObject()) return "settings";
    for (const char* k : {"route", "model", "effort", "cli_version", "sheet", "sheet_sha256", "binary_sha256"})
        if (!s[k].isString()) return std::string("settings.") + k;
    for (const char* k : {"max_tokens", "wall_limit_s"})
        if (!s[k].isInt()) return std::string("settings.") + k;
    if (!b["reached_model"].isBool()) return "reached_model";
    return "";
}

// The line of the joined text after which the texts were joined, from 1; 0 when it is not certain. `quoted` is the start of that line
// (at most 60 bytes, from the seam's note). The raw last reply ends the joined text when it came after this seam; else only a line
// that stands in the text once is certain.
int lineEndSeam(const std::string& text, const std::string& quoted, std::string lastReply) {
    lastReply.erase(0, std::min(lastReply.find_first_not_of("\r\n"), lastReply.size()));
    const std::size_t split = !lastReply.empty() && text.size() > lastReply.size() && text.compare(text.size() - lastReply.size(), std::string::npos, lastReply) == 0
                                  ? text.size() - lastReply.size() : 0;
    int found = 0, times = 0, number = 0;
    for (std::size_t start = 0; start < text.size();) {
        std::size_t end = std::min(text.find('\n', start), text.size());
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        ++number;
        if (line.substr(0, 60) == quoted) {
            if (end + 1 == split && !quoted.empty()) return number;
            found = number;
            ++times;
        }
        start = end + 1;
    }
    return times == 1 && !quoted.empty() ? found : 0;
}

}  // namespace

bool severalReplies(const Json& r) {
    return r["joined"].isObject() || r["continuation"].isObject() || r["turns"].asInt() > 1;
}

namespace {
constexpr const char* kAcceptanceSchema = "mg.factory.join_acceptance/1";

// The seams of a text that the runner joined itself, each with its line and the mark, as a person reads them before they accept.
// A repeat keeps the lines that were taken out, so they stay in every later warning.
std::vector<Seam> runnerSeams(const std::string& text, const Json& seams) {
    std::vector<std::string> lines;
    for (std::size_t from = 0; from <= text.size();) {
        const std::size_t end = std::min(text.find('\n', from), text.size());
        lines.push_back(text.substr(from, end - from));
        if (!lines.back().empty() && lines.back().back() == '\r') lines.back().pop_back();
        from = end + 1;
    }
    std::vector<Seam> shown;
    for (const auto& s : seams.asArray()) {
        const auto line = static_cast<std::size_t>(std::max<std::int64_t>(0, s["line"].asInt(0)));  // 0: an older record without the line
        Seam out{s["kind"].asString() == "repeat" ? "repeat" : "accepted", s["note"].asString(), static_cast<int>(line)};
        out.removed = s["removed"].asString();
        const std::string before = s["before"].asString(), after = s["after"].asString();  // up to 60 characters each, inside a line
        if (s["reading"].asString() == "as_sent") out.note += ": " + before.substr(before.rfind('\n') + 1) + " <<SEAM>> " + after.substr(0, after.find('\n'));
        else if (line > 1 && line <= lines.size()) out.note += ": " + lines[line - 2] + " <<SEAM>> " + lines[line - 1];
        if (!out.removed.empty()) out.note += "; taken out: " + out.removed;
        shown.push_back(std::move(out));
    }
    return shown;
}

Json withRecoveredReply(const fs::path& dir, Json record);  // MG-1373, below

struct Offered {
    fs::path dir;
    JoinOffer offer;
};
Result<Offered> offered(const fs::path& run, int cell) {
    using R = Result<Offered>;
    const auto no = [&](const std::string& why) { return R::fail("factory.accept_join", "cell " + std::to_string(cell) + ": " + why); };
    const int k = lastAttempt(run, cell);
    if (k == 0) return no("it has no attempt");
    Offered o;
    o.dir = attemptDir(run, cell, k);
    auto rec = loadJsonFile(o.dir / "record.json");
    if (!rec.ok()) return R(rec.error());
    const Json r = withRecoveredReply(o.dir, rec.value());  // MG-1373: a held join that a recovery kept waits for a person too
    const bool byRunner = r["joined"]["resolved"].asBool(false);  // the runner joined it itself; a person can still accept each seam (FR-023)
    if (r["class"].asString() != "ok" || !r["joined"].isObject() || (byRunner && r["joined"]["seams"].size() == 0))
        return no("its last attempt has no join that waits for a person");
    auto stream = platform::readLimited(o.dir / "stream.jsonl", std::size_t{64} << 20);
    if (!stream.ok()) return no("stream.jsonl cannot be read: " + stream.error().message);
    const StreamFacts facts = streamFacts(stream.value());
    const Json& known = r["continuation"]["replies"];
    if (known.isArray())  // the stream must still hold the replies that the record names
        for (std::size_t i = 0; i < known.asArray().size(); ++i) {
            const std::string want = known.asArray()[i]["text_sha256"].asString();
            if (!want.empty() && (i >= facts.replies.size() || sha256Hex(facts.replies[i].text) != want))
                return no("stream.jsonl does not hold reply " + std::to_string(i + 1) + " of the record");
        }
    if (const Json& held = r["joined"]["held_text"]; held.isObject()) {  // MG-4251: the runner's own text, held by a join check
        auto whole = platform::readLimited(o.dir / "joined-held.txt", std::size_t{16} << 20);
        if (!whole.ok() || sha256Hex(whole.value()) != held["sha256"].asString()) return no("joined-held.txt is missing or is not the text that the runner joined");
        o.offer = JoinOffer{whole.value(), held["sha256"].asString(), runnerSeams(whole.value(), held["seams"]), r["joined"]["note"].asString()};
        return o;
    }
    const Join j = joinExactly(facts.replies);
    if (!j.joined) return no("stream.jsonl holds fewer than two texts");
    if (byRunner && sha256Hex(j.text) != r["joined"]["sha256"].asString()) {
        // The runner took repeated lines out or added a line break: its own text is the song that is offered.
        for (const auto& s : r["joined"]["seams"].asArray())
            if (s["kind"].asString() == "repeat" && s["removed"].asString().empty()) return no("the record of an earlier version does not hold the lines that were taken out");
        auto whole = platform::readLimited(o.dir / "joined.txt", std::size_t{16} << 20);
        if (!whole.ok() || sha256Hex(whole.value()) != r["joined"]["sha256"].asString()) return no("joined.txt is missing or is not the text that the runner joined");
        o.offer = JoinOffer{whole.value(), r["joined"]["sha256"].asString(), runnerSeams(whole.value(), r["joined"]["seams"])};
        return o;
    }
    o.offer = JoinOffer{j.text, sha256Hex(j.text), j.seams};
    return o;
}
}  // namespace

Result<JoinOffer> offerJoin(const fs::path& run, int cell) {
    auto o = offered(run, cell);
    if (!o.ok()) return Result<JoinOffer>(o.error());
    return o.value().offer;
}

Status acceptJoin(const fs::path& run, int cell, const std::string& joinedSha256, const std::string& author, std::int64_t now) {
    if (author.empty() || author.size() > 120) return Status::fail("factory.accept_join", "--author NAME (1..120 characters) is required");
    auto o = offered(run, cell);
    if (!o.ok()) return Status(o.error());
    const JoinOffer& offer = o.value().offer;
    const fs::path& dir = o.value().dir;
    if (offer.sha256 != joinedSha256) return Status::fail("factory.accept_join", "--joined-sha256 is not the sha256 of the text that was shown; nothing was written");
    if (fs::exists(dir / "acceptance.json")) return Status::fail("factory.accept_join", "the join is already accepted");
    if (auto s = platform::saveAtomic(dir / "joined.txt", offer.text); !s.ok()) return s;
    JsonArray seams;
    for (const auto& s : offer.seams) {
        Json seam(JsonObject{{"kind", Json(s.kind)}, {"note", Json(s.note)}, {"line", Json(s.line)}});
        if (!s.removed.empty()) seam["removed"] = Json(s.removed);
        seams.push_back(std::move(seam));
    }
    return platform::saveAtomic(dir / "acceptance.json", Json(JsonObject{{"schema", Json(kAcceptanceSchema)}, {"cell", Json(cell)}, {"author", Json(author)},
                                                                    {"accepted_at", Json(now)}, {"joined_sha256", Json(offer.sha256)},
                                                                    {"seams", Json(seams)}}).dump() + "\n");
}

Status acceptRetry(const fs::path& run, int cell, const std::string& replySha256, const std::string& author, std::int64_t now) {
    const auto no = [](const std::string& why) { return Status::fail("factory.accept_retry", why + "; nothing was written"); };
    if (author.empty() || author.size() > 120) return no("--author NAME (1..120 characters) is required");
    const int k = lastAttempt(run, cell);
    if (k == 0) return no("cell " + std::to_string(cell) + " has no attempt");
    const fs::path dir = attemptDir(run, cell, k);
    auto rec = loadJsonFile(dir / "record.json");
    if (!rec.ok() || rec.value()["class"].asString() != "safety_retried")
        return no("the last attempt of cell " + std::to_string(cell) + " is no answer from Claude Code's own second try");
    auto text = platform::readLimited(dir / "reply.txt", std::size_t{16} << 20);
    if (!text.ok() || sha256Hex(text.value()) != rec.value()["reply_sha256"].asString()) return no("reply.txt is missing or changed");
    if (sha256Hex(text.value()) != replySha256) return no("--reply-sha256 is not the sha256 of reply.txt");
    if (rec.value()["safety_stop"]["also_continued"].asBool(false))
        return no("the answer was also continued past the output limit, so reply.txt is only its last part; read stream.jsonl by hand");
    if (fs::exists(dir / "acceptance.json")) return no("the answer is already accepted");
    return platform::saveAtomic(dir / "acceptance.json", Json(JsonObject{{"schema", Json(kRetryAcceptanceSchema)}, {"cell", Json(cell)},
                                                                    {"author", Json(author)}, {"accepted_at", Json(now)},
                                                                    {"reply_sha256", Json(replySha256)}}).dump() + "\n");
}

std::string safetyStopOf(const fs::path& run, int cell) {
    const auto known = knownSafetyStop(run, cell);
    return known.ok() ? known.value() : std::string();
}

Result<std::string> knownSafetyStop(const fs::path& run, int cell) {
    const int k = lastAttempt(run, cell);
    if (k == 0) return std::string();
    const fs::path dir = attemptDir(run, cell, k);
    const auto unknown = [&](const fs::path& file) {
        fs::path native = file;
        return Result<std::string>::fail("factory.safety_stop_unknown",
                                         "cell " + std::to_string(cell) + ": " + pathToUtf8(native.make_preferred()) +
                                             " is missing or can't be read, so it is not known whether Claude's safety check stopped this song. It is not "
                                             "sent again in this plan. Put back a copy of the file, or check the account for this song and then make a new "
                                             "plan for it, with the brief written differently; nothing was sent");
    };
    auto rec = loadJsonFile(dir / "record.json");
    if (!rec.ok() || !rec.value().isObject()) return unknown(dir / "record.json");
    const std::string code = rec.value()["code"].asString();
    if (rec.value()["safety_stop"].isObject()) return code.empty() ? std::string("answered_after_safety_stop") : code;  // our own block
    if (code == "cli.safety_stop" || code == "factory.safety_retried") return code;
    if (code != "cli.model_swap" && code != "cli.error_result" && code != "factory.cli_continued") return std::string();
    auto stream = platform::readLimited(dir / "stream.jsonl", std::size_t{64} << 20);
    std::error_code ec;
    if (!stream.ok()) {  // only Claude Code writes the stream; another route has none, unless it is there and does not read
        if (rec.value()["route_actual"].asString() == "cli" || fs::exists(dir / "stream.jsonl", ec) || ec) return unknown(dir / "stream.jsonl");
        return std::string();
    }
    const StreamFacts f = streamFacts(stream.value());
    return (f.safetyStop || f.refusalEvent || f.refusalRetries > 0) && !f.otherModel ? code : std::string();
}

std::string unfinishedAnswer(const Json& r) {
    const std::string cls = r["class"].asString(), state = r["state"].asString();
    // Only these two are finished answers. A new class is refused until it is added here.
    if (cls == "ok" && state == "replied") return "";
    if (cls == "safety_retried" && state == "replied" && !r["safety_stop"]["accepted_by"].asString().empty()) return "";
    static const std::map<std::string, const char*> kWhy = {
        {"truncated", "the reply was cut off at the output limit"},
        {"continued", "Claude Code continued the reply past the output limit, and this arm does not allow it"},
        {"limit_reached", "the output limit was reached before the song was finished"},
        {"safety_stop", "Claude's safety check stopped the request; text that came before the stop is not a song"},
        {"safety_retry_limit_reached", "Claude's safety check stopped the first answer and the second try reached the output limit"},
        {"safety_retried", "the answer came from Claude Code's own second try after Claude's safety check stopped the first, and nobody has "
                           "accepted it (factory accept-retry)"},
        {"refused_by_model", "the model declined the request"},
        {"timeout", "the call passed its wall limit"},
        {"offline_stopped", "the network mode was changed to Offline or Local only while the call ran, so it was stopped before its whole answer came"},
        {"offline", "the network mode was Offline or Local only, so nothing was sent"},
        {"malformed", "no usable answer came"}};
    if (cls == "ok") return "class ok, state " + state + (state == "held" ? ": the answer waits for a person (" + r["code"].asString() + ")" : ": no finished reply");
    if (cls.empty()) return "no class (state " + (state.empty() ? "unknown" : state) + "): the attempt did not end";
    const auto why = kWhy.find(cls);
    return "class " + cls + ": " + (why != kWhy.end() ? why->second : "it is not a finished answer");
}

Json safetyMark(const Json& r) {
    const Json& s = r["safety_stop"];
    if (!s.isObject()) return Json();
    Json mark(JsonObject{{"stops", s["safety_stops"]}, {"retries", s["retries"]}, {"category", s["category"]}});
    if (s["accepted_by"].isString()) mark["accepted_by"] = s["accepted_by"];
    return mark;
}

std::string safetyGroupOf(const fs::path& run, int cell, const std::string& route) {  // MG-4164
    const int k = lastAttempt(run, cell);
    if (k == 0) return "";
    const fs::path dir = attemptDir(run, cell, k);
    auto rec = loadJsonFile(dir / "record.json");
    if (!rec.ok() || !rec.value().isObject()) return "";
    const Json& r = rec.value();
    std::string state = r["state"].asString(), cls = r["class"].asString();
    if (state == "sending")  // MG-3675: as readRunCells reads a record that never ended
        if (auto v = loadJsonFile(dir / "recovery.json"); v.ok()) {
            state = v.value()["state"].asString("uncertain");
            cls = v.value()["class"].asString("uncertain");
        }
    bool answer = benchState(state, cls) == "done";
    if (cls == "safety_retried") {  // an answer only once a person accepted it (MG-4119 FR-016, as withAcceptedJoin reads it)
        auto a = loadJsonFile(dir / "acceptance.json");
        answer = a.ok() && a.value()["schema"].asString() == kRetryAcceptanceSchema &&
                 a.value()["reply_sha256"].asString() == r["reply_sha256"].asString() && !r["reply_sha256"].asString().empty();
    }
    if (!answer) return "";
    if (r["safety_stop"].isObject() || r["bench"]["safety_stop"].asBool(false)) return kGroupAnsweredAfterSafetyStop;
    if (route != "cli") return "";  // only Claude Code writes the stream that can show a stop
    auto stream = platform::readLimited(dir / "stream.jsonl", std::size_t{64} << 20);
    if (!stream.ok() || stream.value().find_first_not_of(" \t\r\n") == std::string::npos) return kGroupSafetyStopUnknown;
    const StreamFacts f = streamFacts(stream.value());
    return (f.safetyStop || f.refusalEvent || f.refusalRetries > 0) && !f.otherModel ? kGroupAnsweredAfterSafetyStop : "";
}

namespace {
constexpr const char* kRecoveredJoinNote =
    "the runner ended before its record, and the seams of the joined text are not on disk as the receipt names them";
// MG-1373 amendment 001: a record that never ended (state sending) whose recovery note kept the stored reply is read as the note says:
// its state, class and reply sha256 and, from the checked receipt, what the record would have held. Nothing is written and nothing is
// sent; reply.txt and joined.txt are still checked against these hashes by every reader (songText, the import's named files).
Json withRecoveredReply(const fs::path& dir, Json record) {
    const Json& r = record;  // read only: [] on a changeable object would add the key
    if (r["state"].asString() != "sending") return record;
    const auto note = loadJsonFile(dir / "recovery.json");
    if (!note.ok() || !note.value().isObject()) return record;
    const Json& v = note.value();
    const std::string state = v["state"].asString(), sha = v["reply_sha256"].asString();
    if (v["schema"].asString() != kRecoverySchema || v["code"].asString() != "factory.recovered_from_disk" || v["class"].asString() != "ok" ||
        (state != "replied" && state != "held") || sha.size() != 64)
        return record;
    record["state"] = Json(state);
    record["class"] = Json("ok");
    record["code"] = v["code"];
    record["reply_sha256"] = Json(sha);
    record["recovery"] = Json(JsonObject{{"code", v["code"]}, {"recovered_at", v["recovered_at"]}, {"spend", v["spend"]}});
    const auto receipt = loadJsonFile(dir / kReplyReceiptFile);
    if (!receipt.ok() || !receipt.value().isObject()) return record;
    const Json& rc = receipt.value();
    if (rc["schema"].asString() != kReplyReceiptSchema || rc["reply_sha256"].asString() != sha) return record;
    if (!rc["model_served"].asString().empty()) record["model_served"] = rc["model_served"];
    // The joined part as the record would hold it, when its file still hashes to the receipt's sha256. A receipt that names a joined
    // text without a readable part gives an unresolved join: the song is read by hand, never built from its last part.
    const std::string partSha = rc["joined_part_sha256"].asString();
    if (!partSha.empty() || rc["joined_sha256"].isString()) {
        Json joined(JsonObject{{"resolved", Json(false)}, {"note", Json(kRecoveredJoinNote)}});
        if (const auto part = platform::readLimited(dir / kJoinedPartFile, std::size_t{16} << 20); !partSha.empty() && part.ok() && sha256Hex(part.value()) == partSha)
            if (auto parsed = Json::parse(part.value()); parsed.ok() && parsed.value().isObject()) joined = std::move(parsed).take();
        record["joined"] = std::move(joined);
    }
    if (!r.contains("ended_at") && rc["written_at"].isInt()) {  // the reply was saved then: the attempt's end, as the receipt names it
        record["ended_at"] = rc["written_at"];
        record["ended_at_utc"] = rc["written_at_utc"];
    }
    for (const char* key : kReceiptParts)
        if (!rc[key].isNull()) record[key] = rc[key];
    return record;
}
}  // namespace

namespace {
// MG-4885: the owner-pending defaults of MG-4725 ("Visible wording"); the owner's words replace them here, in one place.
constexpr const char* kUncertainCommon =
    "The request may have been sent, but how it ended is not known. It may have been charged or counted against your plan. "
    "It was not sent again.";
constexpr const char* kKeptIncomplete = "This answer may be incomplete.";
// MG-4885 FR-007: a receipt on disk that MG-1373 refuses; not in MG-4725 (new words, owner-pending).
constexpr const char* kKeptUnmatched = "It could not be matched to this request, so it is not used.";
constexpr const char* kRerunCost = ". Sending this song again is a new request and uses allowance again.";  // MG-4745's sentence
bool readable(const fs::path& file) {
    std::error_code none;
    if (!fs::is_regular_file(file, none)) return false;
    return platform::readLimited(file, std::size_t{64} << 20).ok();
}
}  // namespace

std::vector<std::string> keptReplyFiles(const fs::path& dir) {
    std::vector<std::string> kept;
    if (readable(dir / "reply.txt")) kept.push_back("reply.txt");
    std::vector<std::pair<long long, std::string>> numbered;
    std::error_code none;
    for (fs::directory_iterator it(dir, none), end; !none && it != end; it.increment(none)) {
        const std::string name = it->path().filename().string();
        if (name.size() < 11 || name.rfind("reply-", 0) != 0 || name.substr(name.size() - 4) != ".txt") continue;
        const std::string digits = name.substr(6, name.size() - 10);
        if (digits.empty() || digits.size() > 9 || digits[0] == '0' ||
            !std::all_of(digits.begin(), digits.end(), [](char ch) { return ch >= '0' && ch <= '9'; }))
            continue;
        if (readable(it->path())) numbered.emplace_back(std::stoll(digits), name);
    }
    std::sort(numbered.begin(), numbered.end());
    for (auto& n : numbered) kept.push_back(n.second);
    return kept;
}

std::string keptFilesSentence(const std::vector<std::string>& kept, bool unmatched) {
    if (kept.empty()) return "";
    std::string out = " Kept: ";
    for (std::size_t i = 0; i < kept.size(); ++i) out += (i ? ", " : "") + kept[i];
    out += ". ";
    return out + (unmatched ? kKeptUnmatched : kKeptIncomplete);
}

std::string uncertainNextAction(int cell, const std::vector<std::string>& kept, bool unmatched) {
    std::string out = kUncertainCommon + keptFilesSentence(kept, unmatched);
    out += " Check your account first, then: factory rerun --cell " + std::to_string(cell) + kRerunCost;
    return out;
}

Json withAcceptedJoin(const fs::path& dir, Json r) {
    r = withRecoveredReply(dir, std::move(r));
    if (r["class"].asString() == "safety_retried") {  // MG-4119: an answer of Claude Code's own second try, accepted by a person
        auto a = loadJsonFile(dir / "acceptance.json");
        if (a.ok() && a.value()["schema"].asString() == kRetryAcceptanceSchema && a.value()["reply_sha256"].asString() == r["reply_sha256"].asString() &&
            r["state"].asString() == "held") {
            r["state"] = Json("replied");
            r["safety_stop"]["accepted_by"] = a.value()["author"];
        }
        return r;
    }
    auto a = loadJsonFile(dir / "acceptance.json");
    if (!a.ok() || a.value()["schema"].asString() != kAcceptanceSchema || !r["joined"].isObject() || r["class"].asString() != "ok") return r;
    const Json& before = r;  // read only: [] on a changeable object would add the key
    const Json checks = before["joined"]["checks"];
    const auto barRule = before["joined"]["bar_rule_version"].asInt();
    r["joined"] = Json(JsonObject{{"resolved", Json(true)}, {"sha256", a.value()["joined_sha256"]}, {"parent_sha256", r["reply_sha256"]},
                                  {"seams", a.value()["seams"]}, {"accepted_by", a.value()["author"]}});
    if (barRule > 0) r["joined"]["bar_rule_version"] = Json(barRule);  // MG-4250 FR-016: the version that held the song
    if (checks.isObject()) r["joined"]["checks"] = checks;  // MG-4251: the signs stay beside the person's name
    if (r["state"].asString() == "held") r["state"] = Json("replied");
    return r;
}

Result<SongText> songText(const fs::path& dir, const Json& record) {
    using R = Result<SongText>;
    const Json r = withAcceptedJoin(dir, record);
    SongText s;
    s.lastReplySha256 = r["reply_sha256"].asString();
    s.rule = r["continuation"]["rule"].asString();
    s.severalReplies = severalReplies(r);
    const Json& joined = r["joined"];
    s.file = joined.isObject() ? "joined.txt" : "reply.txt";
    if (joined.isObject() && !joined["resolved"].asBool(false))
        return R::fail("factory.joined_unresolved", "the replies of this song could not be joined (" + joined["note"].asString() + "); read them by hand");
    auto text = platform::readLimited(dir / s.file, std::size_t{16} << 20);
    if (!text.ok() && joined.isObject())
        return R::fail("factory.joined_missing", "the record says that the song is in joined.txt, but it cannot be read: " + text.error().message);
    if (!text.ok()) return R::fail("cli.io", "cannot read " + pathToUtf8(dir / s.file) + ": " + text.error().message);
    s.text = text.value();
    s.sha256 = sha256Hex(s.text);
    if (s.sha256 != (joined.isObject() ? joined["sha256"].asString() : s.lastReplySha256))
        return joined.isObject() ? R::fail("factory.joined_mismatch", "joined.txt does not hash to the sha256 in the attempt's record")
                                 : R::fail("factory.reply_mismatch", "reply.txt does not hash to the attempt's reply_sha256");
    if (joined.isObject()) {
        const std::string person = joined["accepted_by"].asString();
        const auto version = joined["bar_rule_version"].asInt();  // MG-4250; not in older records
        const std::string who = " of joined.txt, " + (!person.empty() ? "accepted by " + person
                                                      : joined["bar_rule"].asBool(false) ? "accepted by the BAR rule, " + (version > 0 ? "version " + std::to_string(version) + ", " : std::string()) + "not by a person"
                                                                                         : std::string("not yet accepted by a person"));
        for (const auto& seam : joined["seams"].asArray()) {
            const std::string note = seam["note"].asString();
            const auto known = seam["line"].asInt();  // the line on which the next text begins; not in older records
            if (seam["kind"].asString() == "accepted") s.warnings.push_back("joined at line " + std::to_string(known) + who);
            if (seam["kind"].asString() == "repeat") {
                std::string gone = seam["removed"].asString();
                for (std::size_t at = 0; (at = gone.find('\n', at)) != std::string::npos; at += 3) gone.replace(at, 1, " / ");
                if (gone.size() > 200) gone = gone.substr(0, 200) + "...";
                s.warnings.push_back(gone.empty() ? note + " by an older rule, a bar can be missing" + who  // older records do not hold the lines
                                                  : "repeated lines taken out before line " + std::to_string(known) + who + ": " + gone);
            }
            if (seam["kind"].asString() == "inside_line")  // MG-4182: decided by the two readings, not by a person
                s.warnings.push_back("joined inside line " + std::to_string(known) + " (" +
                                     (seam["reading"].asString() == "with_break" ? std::string("with a line break") : std::string("as sent")) +
                                     "): " + seam["reason"].asString() + who);
            if (seam["kind"].asString() == "line_end") {  // a line that is lost here shows in no count
                std::string quoted = note.substr(std::min(note.find(": "), note.size()));
                quoted.erase(0, 2);
                if (!quoted.empty() && quoted.back() == '\r') quoted.pop_back();
                const auto raw = platform::readLimited(dir / "reply.txt", std::size_t{16} << 20);
                const auto line = known > 1 ? known - 1
                                            : lineEndSeam(s.text, quoted, raw.ok() && sha256Hex(raw.value()) == s.lastReplySha256 ? raw.value() : std::string());
                s.warnings.push_back("joined at a line end after " + (line > 0 ? "line " + std::to_string(line) : "the line \"" + quoted + "\"") + who);
            }
            if (seam["kind"].asString() != "cut_line") continue;
            const auto colon = note.find(": ");  // the note ends with the text around the seam
            const auto at = colon == std::string::npos ? std::string::npos : s.text.find(note.substr(colon + 2));
            const std::string where = at == std::string::npos ? "" : " " + std::to_string(1 + std::count(s.text.begin(), s.text.begin() + static_cast<std::ptrdiff_t>(at), '\n'));
            s.warnings.push_back("joined inside line" + where + who);
        }
        if (joined["checks"]["signs"].isArray())  // MG-4251
            for (const auto& sign : joined["checks"]["signs"].asArray())
                s.warnings.push_back("join check " + sign["check"].asString() + ", line " + std::to_string(sign["line"].asInt()) + who + ": " + sign["note"].asString());
    }
    return s;
}

std::string benchState(const std::string& recordState, const std::string& cls) {
    if (recordState == "replied" || recordState == "delivered") return "done";
    if (recordState == "held")  // MG-4119: a safety stop is refused; a song of Claude Code's own second try waits for a person
        return cls == "refused_by_model" || cls == "safety_stop" ? "refused"
               : cls == "truncated" || cls == "continued" || cls == "safety_retried" || cls == "safety_retry_limit_reached" ? "stopped" : "done";
    if (recordState == "refused") return "refused";
    return "stopped";  // failed, sending, uncertain and anything unknown: started and not finished
}

CliCellFacts cliCellFacts(const Json& cell) {
    CliCellFacts f;
    if (!cell.isObject()) return f;
    const Json& stream = cell["stream"];
    // MG-3656 amendment 002: the stream's total_cost_usd (an estimate on a subscription, never booked) is the send's cost
    if (cell["cost_estimate_usd"].isNumber()) f.costUsdEq = cell["cost_estimate_usd"].asDouble();
    else if (stream["cost_estimate_usd"].isNumber()) f.costUsdEq = stream["cost_estimate_usd"].asDouble();
    if (stream["limit"].isObject()) f.limit = stream["limit"];  // MG-4047
    f.errorKey = stream["error_key"].asString();
    return f;
}

Json benchPart(const Arm& arm, const std::string& routeName, const std::string& cliVersion, const std::string& binarySha256,
               const std::string& recordState, const std::string& cls, const Json& sendIdentity, bool reachedModel) {
    Json charge = Json::object();
    if (routeName == "mock") {
        charge["billed_usd"] = Json(0.0);
        charge["source"] = Json("mock: no charge");
    } else if (routeName == "cli") {
        charge["billed_usd"] = Json();
        charge["source"] = Json("subscription: not billed per call");
    } else {
        charge["billed_usd"] = Json();
        charge["source"] = Json("not reported by the route");
    }
    const Json& est = sendIdentity["cell"]["cost_estimate_usd"];  // the one call's estimate (MG-1205 cell record)
    Json settings = Json::object();
    settings["route"] = Json(arm.route);
    settings["model"] = Json(arm.model);
    settings["effort"] = Json(arm.effort);
    settings["max_tokens"] = Json(static_cast<std::int64_t>(arm.maxTokens));
    settings["wall_limit_s"] = Json(static_cast<std::int64_t>(arm.wallLimitS));
    settings["cli_version"] = Json(cliVersion);
    settings["sheet"] = Json(arm.sheet);
    settings["sheet_sha256"] = Json(arm.sheetSha256);
    settings["binary_sha256"] = Json(binarySha256);
    Json b = Json::object();
    b["schema"] = Json(kBenchCellSchema);
    b["state"] = Json(benchState(recordState, cls));
    b["charge"] = charge;
    b["estimate_usd"] = est.isNumber() ? est : Json();
    b["settings"] = settings;
    b["reached_model"] = Json(reachedModel);
    return b;
}

Result<std::vector<Json>> readRunCells(const fs::path& runDir) {
    using R = Result<std::vector<Json>>;
    auto pin = loadJsonFile(runDir / "run.json");
    if (!pin.ok()) return R::fail("factory.run", "not a factory run folder");
    std::vector<Json> out;
    const std::string route = pin.value()["arm"]["route"].asString();  // MG-4164: the run's arm, also for old lines
    for (const auto& c : pin.value()["cells"].asArray()) {
        const int n = static_cast<int>(c["number"].asInt());
        const int k = lastAttempt(runDir, n);
        Json line = Json::object();
        line["cell"] = Json(n);
        line["title"] = c["title"];
        line["attempt"] = Json(k);
        if (k == 0) {
            line["old"] = Json(false);
            line["bench"] = Json(JsonObject{{"schema", Json(kBenchCellSchema)}, {"state", Json("not_run")}});
            out.push_back(line);
            continue;
        }
        auto rec = loadJsonFile(attemptDir(runDir, n, k) / "record.json");
        if (!rec.ok() || !rec.value().isObject())
            return R::fail("factory.cell_unreadable", "cell " + std::to_string(n) + ": the attempt record cannot be read");
        const Json& r = rec.value();
        std::string state = r["state"].asString();
        std::string cls = r["class"].asString();
        if (state == "sending")  // MG-3675: a recovery is the outcome of a record that never ended
            if (auto v = loadJsonFile(attemptDir(runDir, n, k) / "recovery.json"); v.ok()) {
                state = v.value()["state"].asString("uncertain");
                cls = v.value()["class"].asString("uncertain");
            }
        if (r.contains("bench")) {
            Json b = r["bench"];
            if (const std::string p = benchProblem(b); !p.empty())
                return R::fail("factory.cell_incomplete", "cell " + std::to_string(n) + ": the bench part lacks a valid " + p);
            if (r["state"].asString() == "sending") b["state"] = Json(benchState(state, cls));
            line["old"] = Json(false);
            line["bench"] = b;
        } else {
            line["old"] = Json(true);
            line["bench"] = Json(JsonObject{{"state", Json(benchState(state, cls))}});
        }
        if (const std::string g = safetyGroupOf(runDir, n, route); !g.empty()) line["group"] = Json(g);  // MG-4164
        out.push_back(line);
    }
    return out;
}

Result<Json> checkBenchCellsJsonl(std::string_view text, bool withCells) {
    using R = Result<Json>;
    if (text.empty()) return R::fail("factory.cell_cut_line", "line 1: the file is empty (no complete line)");
    std::map<std::string, std::int64_t> states{{"done", 0}, {"stopped", 0}, {"refused", 0}, {"not_run", 0}};
    std::map<std::string, std::int64_t> plainStates = states;  // MG-4164: the lines in neither group
    std::int64_t lines = 0, old = 0, plainLines = 0, plainOld = 0;
    JsonArray answeredCells, unknownCells;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t nl = text.find('\n', pos);
        ++lines;
        const std::string where = "line " + std::to_string(lines);
        if (nl == std::string_view::npos) return R::fail("factory.cell_cut_line", where + ": the last line has no final newline (cut)");
        std::string_view raw = text.substr(pos, nl - pos);
        if (!raw.empty() && raw.back() == '\r') raw.remove_suffix(1);
        pos = nl + 1;
        auto j = Json::parse(raw);
        if (!j.ok() || !j.value().isObject()) return R::fail("factory.cell_cut_line", where + ": not a complete JSON object");
        const Json& line = j.value();
        if (!line["cell"].isInt()) return R::fail("factory.cell_incomplete", where + ": cell");
        const Json& b = line["bench"];
        std::string group;  // MG-4164
        if (line.contains("group")) {
            group = line["group"].isString() ? line["group"].asString() : std::string();
            if (group != kGroupAnsweredAfterSafetyStop && group != kGroupSafetyStopUnknown)
                return R::fail("factory.cell_incomplete", where + ": group (answered_after_safety_stop or safety_stop_unknown)");
            (group == kGroupAnsweredAfterSafetyStop ? answeredCells : unknownCells).push_back(line["cell"]);
        }
        const bool isOld = line["old"].isBool() && line["old"].asBool();
        std::string counted;  // the state this line counts under, "" when none
        if (isOld || !b.contains("schema")) {  // an old line: read and counted, never filled in
            ++old;
            if (group.empty()) ++plainOld;
            if (b["state"].isString() && states.count(b["state"].asString())) counted = b["state"].asString();
        } else if (b["state"].asString() == "not_run" && b["schema"].asString() == kBenchCellSchema) {  // a planned cell, no attempt
            counted = "not_run";
        } else {
            if (const std::string p = benchProblem(b); !p.empty()) return R::fail("factory.cell_incomplete", where + ": " + p);
            counted = b["state"].asString();
        }
        if (!counted.empty()) ++states[counted];
        if (group.empty()) {
            ++plainLines;
            if (!counted.empty()) ++plainStates[counted];
        }
    }
    JsonObject st;
    for (const auto& [k, v] : states) st[k] = Json(v);
    Json summary(JsonObject{{"lines", Json(lines)}, {"old", Json(old)}, {"states", Json(st)}});
    if (answeredCells.empty() && unknownCells.empty()) return summary;  // FR-006: today's bytes
    JsonObject plain;
    for (const auto& [k, v] : plainStates) plain[k] = Json(v);
    Json groups(JsonObject{{kGroupAnsweredAfterSafetyStop, Json(static_cast<std::int64_t>(answeredCells.size()))},
                           {kGroupSafetyStopUnknown, Json(static_cast<std::int64_t>(unknownCells.size()))}});
    if (withCells) {  // FR-013: the cell numbers of each group, in file order
        groups[std::string(kGroupAnsweredAfterSafetyStop) + "_cells"] = Json(std::move(answeredCells));
        groups[std::string(kGroupSafetyStopUnknown) + "_cells"] = Json(std::move(unknownCells));
    }
    summary["groups"] = groups;
    summary["without_groups"] = Json(JsonObject{{"lines", Json(plainLines)}, {"old", Json(plainOld)}, {"states", Json(plain)}});
    return summary;
}

}  // namespace mg::ai::factory
