// MG-3655: the Claude API route for the AI verbs. See include/midigenesis/ai/api_verb_route.h.
#include "midigenesis/ai/api_verb_route.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <random>
#include <set>
#include <sstream>

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/guard_file.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::ai::apiroute {
namespace fs = std::filesystem;

namespace {

Error bad(const std::string& code, const std::string& message) { return Error{code, message}; }

std::int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

std::int64_t ceilMicros(double usd) {
    if (!(usd >= 0) || !std::isfinite(usd)) return -1;
    return static_cast<std::int64_t>(std::ceil(usd * 1e6 - 1e-6));
}

std::vector<Json> readLines(const fs::path& file) {
    std::vector<Json> out;
    std::ifstream in(file, std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto j = Json::parse(line);
        if (j.ok() && j.value().isObject()) out.push_back(j.value());  // a torn last line is skipped, never repaired
    }
    return out;
}

// MG-4833: how many lines of a calls.jsonl don't count: damaged, torn, or written by a newer version; -1 when the file is there but
// can't be read at all.
int unreadableCalls(const fs::path& file) {
    const guard::Look l = guard::look(file, std::size_t{256} << 20);
    if (!l.usable()) return -1;
    int n = 0;
    std::istringstream in(l.text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto j = Json::parse(line);
        if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kCallSchema || j.value()["event"].asString().empty()) ++n;
    }
    return n;
}

// The largest n of an "api-call-n" anywhere in the text, damaged lines included: a call number is never used twice.
std::int64_t largestCallName(const fs::path& file) {
    const guard::Look l = guard::look(file, std::size_t{256} << 20);
    static const std::string kName = "api-call-";
    std::int64_t n = 0;
    for (auto at = l.text.find(kName); at != std::string::npos; at = l.text.find(kName, at + 1)) {
        std::int64_t v = 0;
        for (std::size_t i = at + kName.size(), k = 0; i < l.text.size() && k < 15 && l.text[i] >= '0' && l.text[i] <= '9'; ++i, ++k) v = v * 10 + (l.text[i] - '0');
        n = std::max(n, v);
    }
    return n;
}

fs::path journalFile(const Options& o) { return o.folder / "budget-journal.jsonl"; }

// The calls.jsonl of every song; `listed` is false when the folder is there but can't be listed.
std::vector<fs::path> callFiles(const fs::path& folder, bool& listed) {
    std::vector<fs::path> out;
    std::error_code ec;
    listed = true;
    fs::directory_iterator it(folder / "projects", ec), end;
    if (ec) {
        listed = ec == std::errc::no_such_file_or_directory;
        return out;
    }
    for (; !ec && it != end; it.increment(ec)) {
        std::error_code there;
        if (fs::exists(it->path() / "calls.jsonl", there) || there) out.push_back(it->path() / "calls.jsonl");
    }
    listed = !ec;
    return out;
}

// Other records that show that there was a cost record: a call of any song, or an earlier decision about it.
bool costRecordWasThere(const Options& o) {
    bool listed = true;
    for (const auto& f : callFiles(o.folder, listed)) {
        std::error_code ec;
        if (fs::file_size(f, ec) > 0 || ec) return true;
    }
    std::error_code ec;
    return !listed || fs::exists(guard::decisionsFile(journalFile(o)), ec) || ec;
}

guard::Look lookAtCostRecord(const Options& o) {
    return guard::look(journalFile(o), std::size_t{256} << 20, [&o] { return costRecordWasThere(o); },
                       [](const std::string& text) { return lookAtJournal(text).problem; });
}

// The earlier calls of every song, each once: its cost when it is known, else its worst case.
std::int64_t earlierCallsMicros(const Options& o) {
    std::int64_t sum = 0;
    bool listed = true;
    for (const auto& f : callFiles(o.folder, listed)) {
        std::map<std::string, std::int64_t> calls;
        for (const auto& j : readLines(f)) {
            const std::string id = j["id"].asString(), event = j["event"].asString();
            if (event == "open") calls[id] = std::max<std::int64_t>(0, j["worst_micros"].asInt());
            else if (event == "close" && j["cost_micros"].isInt()) calls[id] = std::max<std::int64_t>(0, j["cost_micros"].asInt());
        }
        for (const auto& [id, micros] : calls) sum += std::min(micros, INT64_C(1000000000000));
    }
    return sum;
}

JournalHeader journalHeader() {
    JournalHeader h;
    h.globalCapMicros = INT64_C(1000000000000000);
    h.pots[kPot] = INT64_C(1000000000000000);
    return h;
}

StructuredRequest requestFor(const Options& o, const std::string& text, const SongContent& content) {
    StructuredRequest req;  // the CLI route's shape: one user turn, no system text, no tools
    req.model = o.model;
    req.content = content;
    req.maxTokens = o.maxOutputTokens;
    req.role = "ai_verb";
    req.turns.push_back(ChatTurn{"user", text, {}, {}, {}});
    return req;
}

std::string usd(std::int64_t micros) {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::fixed << std::setprecision(4) << static_cast<double>(micros) / 1e6 << " USD";
    return s.str();
}

// MG-4437: the fingerprint of the question for this model, key and cost limit.
std::string wordingOf(const Options& o) { return sha256Hex(consentText(Preview{o.model, o.keyLabel, {}, 0, o.capMicros}, {})); }

// What the journal books for a failed answer (MG-1079 settle outcomes).
SettleOutcome settleFor(const ProviderFailure& f) {
    switch (f.kind) {
        case FailureKind::SpendLimit: return SettleOutcome::SpendRefused;
        case FailureKind::RateLimited: return SettleOutcome::RateLimited;
        case FailureKind::Offline:
        case FailureKind::PolicyRefused:
        case FailureKind::ConsentRequired:
        case FailureKind::CredentialMissing:
        case FailureKind::RemoteFallbackRefused:
        case FailureKind::LimitExceeded:
        case FailureKind::Unsupported: return f.httpStatus == 0 ? SettleOutcome::NotSent : SettleOutcome::Uncertain;
        case FailureKind::InvalidRequest:
        case FailureKind::Authentication:
        case FailureKind::Permission:
        case FailureKind::NotFound: return f.httpStatus >= 400 || f.httpStatus == 0 ? SettleOutcome::NotSent : SettleOutcome::Uncertain;
        default: return SettleOutcome::Uncertain;
    }
}

}  // namespace

std::string armLabel(const std::string& route, const std::string& sheet, const std::string& model) {
    return route + "/" + sheet + "/" + model;
}

Status checkArmsNotPooled(const std::vector<Json>& records) {
    std::set<std::string> labels;
    for (const auto& r : records) {
        std::string label = r["arm"].asString();
        if (label.empty()) label = r["route"].asString();
        if (label.empty() && r["schema"].asString().rfind("mg.studio_cli", 0) == 0) label = "cli";
        if (label.empty()) label = "unknown";
        labels.insert(label);
    }
    if (labels.size() <= 1) return okStatus();
    std::string names;
    for (const auto& l : labels) names += (names.empty() ? "" : ", ") + l;
    return bad("gen.arms_mixed", "records from different arms are never read as one set (" + names + ")");
}

std::string consentText(const Preview& p, const std::string& song) {
    return "Allow the Claude API for the song \"" + song + "\"?\n\nModel: " + p.model + "\nKey: " + p.keyLabel + "\nCost limit: " + usd(p.capMicros) +
           "\nWorst case of this request: " + usd(p.worstMicros) +
           "\n\nEach request is shown before it is sent. Nothing is sent again by itself. A song with a part marked private is never sent.";
}

std::string projectKey(const std::string& projectId) { return sha256Hex(projectId).substr(0, 16); }

std::vector<OpenCall> openCalls(const fs::path& folder) {
    std::vector<OpenCall> out;
    std::error_code ec;
    const fs::path projects = folder / "projects";
    if (!fs::is_directory(projects, ec)) return out;
    std::vector<fs::path> dirs;
    for (const auto& e : fs::directory_iterator(projects, ec)) if (e.is_directory()) dirs.push_back(e.path());
    std::sort(dirs.begin(), dirs.end());
    for (const auto& d : dirs) {
        std::map<std::int64_t, Json> open;
        for (const auto& j : readLines(d / "calls.jsonl")) {
            if (j["schema"].asString() != kCallSchema) continue;
            const std::int64_t n = j["call"].asInt();
            if (j["event"].asString() == "open") open[n] = j;
            else if (j["event"].asString() == "close") open.erase(n);
        }
        for (const auto& [n, j] : open)
            out.push_back(OpenCall{j["id"].asString(), n, j["project"].asString(), j["model"].asString(), j["key_label"].asString(), j["at"].asInt()});
    }
    std::stable_sort(out.begin(), out.end(), [](const OpenCall& a, const OpenCall& b) { return a.at < b.at || (a.at == b.at && a.call < b.call); });
    return out;
}

Result<std::shared_ptr<ApiVerbRoute>> ApiVerbRoute::create(std::shared_ptr<ModelProvider> provider, Options o) {
    if (!provider) return bad("route.api.no_provider", "no Claude API provider is connected");
    if (std::find(o.chainLayers.begin(), o.chainLayers.end(), "key_ring") != o.chainLayers.end())
        return bad("route.api.key_ring", "the provider chain holds a multi-key ring that can roll over to another key; the API route needs one pinned key");
    if (o.model.empty()) return bad("route.api.no_model", "no Claude model is selected");
    if (o.capMicros <= 0) return bad("route.api.no_cap", "no cost limit is set; set one in the Provider Studio before sending through the Claude API");
    if (o.keyLabel.empty()) o.keyLabel = "studio";
    if (o.sheet.empty()) o.sheet = kDefaultSheet;
    return std::shared_ptr<ApiVerbRoute>(new ApiVerbRoute(std::move(provider), std::move(o)));
}

std::string ApiVerbRoute::armLabel() const { return apiroute::armLabel("api", o_.sheet, o_.model); }

std::optional<ProviderFailure> ApiVerbRoute::refusalBeforeSend(const std::string& text) const {
    return provider_->refusalBeforeSend(requestFor(o_, text, {}));  // only measured here, never sent
}

Result<Preview> ApiVerbRoute::preview(const std::string& text) const {
    if (const auto refusal = refusalBeforeSend(text)) return bad(refusal->code, refusal->message);  // MG-4314
    const StructuredRequest req = requestFor(o_, text, {});  // only measured here, never sent
    TokenUsage worst;
    worst.inputTokens = estimateInputTokensUpperBound(req);
    worst.outputTokens = o_.maxOutputTokens;
    worst.reported = true;
    const CostEstimate c = estimateCost(worst, o_.prices, o_.model);
    const std::int64_t micros = c.known ? ceilMicros(c.amount) : -1;
    if (micros < 0) return bad("route.api.unpriced", "the model " + o_.model + " has no complete price, so the worst case cannot be reserved; nothing was sent");
    return Preview{o_.model, o_.keyLabel, armLabel(), micros, o_.capMicros};
}

fs::path ApiVerbRoute::projectDir(const std::string& projectId) const { return o_.folder / "projects" / projectKey(projectId); }

bool ApiVerbRoute::consentCovers(const std::string& projectId) const {
    std::ifstream in(projectDir(projectId) / "consent.json", std::ios::binary);
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    auto j = Json::parse(ss.str());
    if (!j.ok() || !j.value().isObject()) return false;
    const Json& c = j.value();
    return c["schema"].asString() == kConsentSchema && c["model"].asString() == o_.model && c["cap_micros"].asInt(-1) == o_.capMicros &&
           c["key_label"].asString() == o_.keyLabel && c["wording_sha256"].asString() == wordingOf(o_);
}

Status ApiVerbRoute::grantConsent(const std::string& projectId) {
    std::error_code ec;
    fs::create_directories(projectDir(projectId), ec);
    Json c = Json::object();
    c["schema"] = kConsentSchema;
    c["model"] = o_.model;
    c["cap_micros"] = Json(o_.capMicros);
    c["key_label"] = o_.keyLabel;
    c["wording_sha256"] = wordingOf(o_);
    c["at"] = Json(nowMs());
    return writeTextAtomic((projectDir(projectId) / "consent.json").string(), c.dump() + "\n", false);
}

std::int64_t ApiVerbRoute::nextCallNumber() const {
    std::int64_t n = 0;
    std::error_code ec;
    const fs::path projects = o_.folder / "projects";
    if (fs::is_directory(projects, ec))
        for (const auto& e : fs::directory_iterator(projects, ec))
            for (const auto& j : readLines(e.path() / "calls.jsonl")) n = std::max(n, j["call"].asInt());
    bool listed = true;
    for (const auto& f : callFiles(o_.folder, listed)) n = std::max(n, largestCallName(f));
    return std::max(n, largestCallName(journalFile(o_))) + 1;
}

std::optional<Error> ApiVerbRoute::costRecordProblem() const {
    const guard::Look l = lookAtCostRecord(o_);
    if (l.usable()) return std::nullopt;
    return Error{"route.api.cost_record", "The Claude API is not used: " + guard::sentence(l, journalFile(o_), "its cost record") +
                                              ", so it is not known how much of the cost limit is left. Nothing was sent. Put the file back if you have a "
                                              "copy, or start a new cost record: the earlier calls that are still known, " +
                                              usd(knownSpendMicros()) + ", then count against the limit."};
}

std::int64_t ApiVerbRoute::knownSpendMicros() const {
    const guard::Look l = guard::look(journalFile(o_), std::size_t{256} << 20);
    const std::int64_t booked = l.state == guard::State::Readable ? lookAtJournal(l.text).bookedMicros : 0;
    return std::max(booked, earlierCallsMicros(o_));
}

Status ApiVerbRoute::startNewCostRecord() {
    const fs::path file = journalFile(o_);
    // One decision at a time: the second program looks again and finds the new record.
    std::error_code ec;
    fs::path canon = fs::weakly_canonical(file, ec);
    if (ec) canon = file;
    platform::NamedProcessLock lock("mgcostrecord-" + sha256Hex(pathToUtf8(canon)).substr(0, 32));
    if (!lock.acquire(true) && !lock.createFailed())
        return Status::fail("route.api.cost_record", "another program is starting a new cost record; try again");
    const guard::Look l = lookAtCostRecord(o_);
    if (l.usable()) return okStatus();  // it was put back meanwhile: it counts
    const std::int64_t booked = knownSpendMicros();
    const bool there = l.state != guard::State::Gone;
    if (auto s = guard::recordDecision(file, "start_new_cost_record",
                                       Json(JsonObject{{"file_was", there ? "unreadable" : "missing"}, {"reason", l.reason}, {"booked_micros", booked}}), nowMs());
        !s.ok())
        return s;
    if (there)
        if (auto kept = guard::keepAside(file); !kept.ok()) return kept.error();
    auto made = BudgetJournal::create(file, journalHeader(), {{kPot, booked}});
    if (!made.ok() && made.error().code != "journal.exists") return made.error();  // exists: a second program was faster
    return okStatus();
}

bool ApiVerbRoute::stopped() const {
    std::lock_guard<std::mutex> l(m_);
    return stopped_;
}
std::string ApiVerbRoute::stopReason() const {
    std::lock_guard<std::mutex> l(m_);
    return stopReason_;
}

void ApiVerbRoute::cancel() {
    cancelled_ = true;
    provider_->cancel();
}

void ApiVerbRoute::retire(std::string why) {
    {
        std::lock_guard<std::mutex> l(m_);
        if (retiredWhy_.empty()) retiredWhy_ = std::move(why);
        retiredStop_ = true;  // merge note "Meaning" 1: only retire() stops the running call; refuseNewSends() doesn't
    }
    refuseNewSends();
    cancel();
}

void ApiVerbRoute::refuseNewSends() {
    std::lock_guard<std::mutex> l(m_);
    retired_ = true;
}

bool ApiVerbRoute::retired() const {
    std::lock_guard<std::mutex> l(m_);
    return retired_;
}

SendOutcome ApiVerbRoute::send(const std::string& projectId, const std::string& text, const SongContent& content) {
    return sendImpl(projectId, text, content, nullptr);
}

SendOutcome ApiVerbRoute::resend(const std::string& projectId, const std::string& callId, const std::string& resendKey,
                                 const std::string& text, const SongContent& content) {
    const Resend r{callId, resendKey};
    return sendImpl(projectId, text, content, &r);
}

namespace {
// MG-1364: a fresh resend key; it only links a person's resend to the open line, it is never sent to a provider.
std::string newResendKey() {
    std::random_device rd;
    std::string seed = std::to_string(nowMs());
    for (int i = 0; i < 8; ++i) seed += "|" + std::to_string(rd());
    return sha256Hex(seed).substr(0, 32);
}
// MG-1364: the refusal of a resend of callId with key, read from the song's calls.jsonl; nothing when it may go.
std::optional<std::pair<std::string, std::string>> resendRefusal(const fs::path& calls, const std::string& callId, const std::string& key) {
    // MG-4833: a line that can't be read may be the one that says that the call was answered or already resent.
    if (const int bad = unreadableCalls(calls); bad != 0) {
        fs::path shown = calls;
        return std::make_pair(std::string("route.api.calls_unreadable"),
                              "the list of this song's Claude API calls " + pathToUtf8(shown.make_preferred()) + " can't be read (" +
                                  (bad < 0 ? std::string("it can't be opened") : bad == 1 ? std::string("1 line is damaged") : std::to_string(bad) + " lines are damaged") +
                                  "), so " + callId + " may have been answered or resent already. Nothing was sent. Put back a copy of the file, or "
                                  "prepare the change again as a new request");
    }
    std::optional<Json> open;
    bool closed = false, used = false;
    for (const auto& j : readLines(calls)) {
        if (j["schema"].asString() != kCallSchema) continue;
        const std::string ev = j["event"].asString();
        if (ev == "open" && j["id"].asString() == callId) open = j;
        else if (ev == "close" && j["id"].asString() == callId) closed = true;
        else if (ev == "resend" && j["resend_of"].asString() == callId) used = true;
    }
    if (!open || closed)
        return std::make_pair(std::string("route.api.resend_not_uncertain"),
                              "call " + callId + " is not an uncertain call of this song (no open record, or it was answered); nothing was sent");
    const Json& o = *open;
    if (key.empty() || !o["resend_key"].isString() || o["resend_key"].asString() != key)
        return std::make_pair(std::string("route.api.resend_no_key"),
                              "a resend of " + callId + " needs the resend key saved with its record; nothing was sent");
    if (used)
        return std::make_pair(std::string("route.api.resend_used"), "call " + callId + " was already resent once with its key; nothing was sent");
    return std::nullopt;
}
}  // namespace

SendOutcome ApiVerbRoute::sendImpl(const std::string& projectId, const std::string& text, const SongContent& content, const Resend* resend) {
    SendOutcome out;
    out.outcome = "refused";
    auto refuse = [&](const std::string& code, const std::string& message) {
        out.failureCode = code;
        out.failureText = message;
        return out;
    };
    {
        std::lock_guard<std::mutex> l(m_);
        if (retired_)
            return refuse("route.api.retired",
                          "the AI settings changed after this Claude API route was made; nothing was sent; prepare the change again");
        if (stopped_) return refuse("route.api.stopped", "the Claude API route stopped after a spend refusal (" + stopReason_ + "); nothing was sent");
        if (busy_) return refuse("route.api.busy", "another send of the Claude API route is running; nothing was sent");
        busy_ = true;
    }
    struct Release {
        ApiVerbRoute* r;
        ~Release() {
            std::lock_guard<std::mutex> l(r->m_);
            r->busy_ = false;
        }
    } release{this};
    cancelled_ = false;
    provider_->resetCancel();
    // MG-4105: retired between the check above and the reset (its cancel was just cleared): still nothing was sent.
    if (retired())
        return refuse("route.api.retired",
                      "the AI settings changed after this Claude API route was made; nothing was sent; prepare the change again");
    // MG-1364: the resend checks read the record while this route is busy, so two resends of one key cannot both pass.
    const fs::path calls = projectDir(projectId) / "calls.jsonl";
    if (resend)
        if (const auto no = resendRefusal(calls, resend->callId, resend->key)) return refuse(no->first, no->second);

    if (const auto no = privateRefusal(content)) return refuse(no->code, no->message);  // MG-4338
    if (const auto no = privateTextRefusal({text})) return refuse(no->code, no->message);
    // MG-4314: a text that is too long is refused before the consent, the reservation and the call record.
    if (const auto refusal = refusalBeforeSend(text)) return refuse(refusal->code, refusal->message);
    if (!consentCovers(projectId))
        return refuse("route.api.consent_required", "the Claude API is not allowed for this song with model " + o_.model + " and this cap; nothing was sent");
    auto pv = preview(text);
    if (!pv.ok()) return refuse(pv.error().code, pv.error().message);

    if (const auto no = costRecordProblem()) return refuse(no->code, no->message);  // MG-4833

    // The budget reservation (MG-1079): header caps are wide; the current cap applies through potCapMicros.
    std::error_code ec;
    fs::create_directories(projectDir(projectId), ec);
    // MG-4833: made only while nothing shows an earlier one; when another program takes it away after the look, this is refused.
    auto journal = costRecordWasThere(o_) ? BudgetJournal::open(journalFile(o_)) : BudgetJournal::openOrCreate(journalFile(o_), journalHeader());
    if (!journal.ok()) return refuse(journal.error().code, journal.error().message);
    BudgetJournal j = std::move(journal).take();
    PriceStamp stamp;
    stamp.tableDate = "studio";
    stamp.tableSha256 = sha256Hex(o_.model + "|" + o_.keyLabel);
    const std::int64_t call = nextCallNumber();
    const std::string id = "api-call-" + std::to_string(call);
    auto reservation = j.reserveAndDispatch(kPot, pv.value().worstMicros, stamp, o_.capMicros, id);
    if (!reservation.ok()) return refuse(reservation.error().code, reservation.error().message);

    // MG-1364: the resend line is durable before the new call's open line; a second resend of the key is refused from it.
    if (resend) {
        Json rl = Json::object();
        rl["schema"] = kCallSchema;
        rl["event"] = "resend";
        rl["resend_of"] = resend->callId;
        rl["call"] = Json(call);
        rl["id"] = id;
        rl["at"] = Json(nowMs());
        if (auto s = platform::appendDurable(calls, rl.dump() + "\n"); !s.ok()) {
            (void)j.settle(reservation.value(), SettleOutcome::NotSent);
            return refuse("route.api.record_unwritable", "the resend record could not be written (" + s.error().code + "); nothing was sent");
        }
    }
    // The open (uncertain) record, flushed before the send (FR-003, FR-009).
    Json open = Json::object();
    open["schema"] = kCallSchema;
    open["event"] = "open";
    open["call"] = Json(call);
    open["id"] = id;
    open["route"] = "api";
    open["arm"] = armLabel();
    open["sheet"] = o_.sheet;
    open["model"] = o_.model;
    open["key_label"] = o_.keyLabel;
    open["mock"] = provider_->isMock();
    open["project"] = projectKey(projectId);
    open["request_sha256"] = sha256Hex(text);
    open["resend_key"] = newResendKey();  // MG-1364
    if (resend) open["resend_of"] = resend->callId;
    open["reservation"] = reservation.value();
    open["worst_micros"] = Json(pv.value().worstMicros);
    open["at"] = Json(nowMs());
    if (auto s = platform::appendDurable(calls, open.dump() + "\n"); !s.ok()) {
        (void)j.settle(reservation.value(), SettleOutcome::NotSent);
        return refuse("route.api.record_unwritable", "the call record could not be written (" + s.error().code + "); nothing was sent");
    }

    out.callRecordId = id;
    out.providerCalled = true;
    const StructuredResponse r = provider_->send(requestFor(o_, text, content));  // exactly one call; never repeated here
    out.recordedExchange = r.recordedExchange;
    out.usage = r.usage;
    // MG-4260: also what came with a failure, before a cancel, or in a reply that the chain refused. Shown, never recorded.
    out.reply = r.text.empty() ? r.refusedText : r.text;
    SettleOutcome settle = SettleOutcome::Uncertain;
    std::int64_t charge = 0;
    if (r.usage.reported) {
        const CostEstimate c = estimateCost(r.usage, o_.prices, o_.model);
        if (c.known && ceilMicros(c.amount) >= 0) out.costMicros = ceilMicros(c.amount);
    }
    // MG-4227: the studio retires this route when the settings change (Offline, for example), and that cancels the call too. An
    // answer that was complete all the same is paid for and kept, and a stop by the network mode keeps its own words. The person's
    // own Cancel, and any other cancelled call, ends as cancelled.
    // Merge with MG-4260: refuseNewSends() (a changed cap, say) marks the route retired too, but lets the call go on; the
    // person's Cancel after it is still a Cancel, so only a stop by retire() is asked here.
    bool stoppedBySettings = false;
    {
        std::lock_guard<std::mutex> l(m_);
        stoppedBySettings = retiredStop_;
    }
    const bool endsCancelled = cancelled_ && (!stoppedBySettings || (!r.ok && r.failure.kind == FailureKind::Cancelled));
    if (endsCancelled) {
        out.cancelled = true;
        out.outcome = "cancelled";
        out.failureCode = "route.api.cancelled";
        {
            std::lock_guard<std::mutex> l(m_);
            if (!retiredWhy_.empty()) {  // MG-4260: stopped by a setting, not by the person
                out.failureCode = "route.api.stopped_by_settings";
                out.failureText = retiredWhy_;
            }
        }
        settle = SettleOutcome::Uncertain;  // it may have reached the provider: held, never resent
    } else if (r.ok && r.stopReason == StopReason::MaxTokens) {
        // MG-4048 x MG-4131: a reply cut at the output limit was received and paid for, but it is not used (the words of
        // MG-4205); the call record keeps its code, usage and served model, and nothing is sent again.
        out.outcome = "failed";
        out.failureCode = "route.api.reply_cut_off";
        out.failureText = "the AI reply was cut at the output limit and was not used; nothing was sent again";
        if (out.costMicros) {
            settle = SettleOutcome::Charged;
            charge = *out.costMicros;
        }
    } else if (r.ok) {
        out.ok = true;
        out.outcome = "ok";
        if (out.costMicros) {
            settle = SettleOutcome::Charged;
            charge = *out.costMicros;
        }
    } else {
        out.failureCode = r.failure.code.empty() ? std::string("ai.provider.failed") : r.failure.code;
        out.failureText = r.failure.message;
        settle = settleFor(r.failure);
        // MG-4131: a reply the chain refused after it arrived (response.*, provider.malformed) was paid for: booked as
        // charged when its cost is known, not as uncertain.
        if ((out.failureCode.rfind("response.", 0) == 0 || out.failureCode == "provider.malformed") && out.costMicros) {
            settle = SettleOutcome::Charged;
            charge = *out.costMicros;
        }
        // MG-4260 FR-032 (converge T065): a setting retired the route with its reason (Offline, Local only, a host taken off
        // the list), and the call then ended as a failure of its own, for example MG-4227's watch aborting it
        // (net.uncertain_delivery): the window names the setting, with the transport's words after it. Booked as before.
        std::string why;
        if (stoppedBySettings && settle != SettleOutcome::SpendRefused) {
            std::lock_guard<std::mutex> l(m_);
            why = retiredWhy_;
        }
        if (!why.empty()) {
            out.cancelled = true;
            out.outcome = "cancelled";
            out.failureText = r.failure.message.empty() ? why : why + " (" + out.failureCode + ": " + r.failure.message + ")";
            out.failureCode = "route.api.stopped_by_settings";
        } else if (settle == SettleOutcome::SpendRefused) {
            out.outcome = "spend_refused";
            std::lock_guard<std::mutex> l(m_);
            stopped_ = true;
            stopReason_ = out.failureCode + " on " + id;
        } else {
            out.outcome = "failed";
        }
    }
    (void)j.settle(reservation.value(), settle, charge);

    Json close = Json::object();
    close["schema"] = kCallSchema;
    close["event"] = "close";
    close["call"] = Json(call);
    close["id"] = id;
    close["outcome"] = out.outcome;
    close["code"] = out.failureCode;
    close["model_served"] = r.model;  // MG-3798: empty when the provider named none
    close["model_pinned"] = o_.model;
    close["usage_reported"] = r.usage.reported;
    close["input_tokens"] = Json(r.usage.inputTokens);
    close["output_tokens"] = Json(r.usage.outputTokens);
    close["cost_micros"] = out.costMicros ? Json(*out.costMicros) : Json();
    close["request_id"] = r.requestId;
    close["at"] = Json(nowMs());
    platform::AppendOptions ao;
    if (failNextClose_) {
        ao.failAt = platform::AppendFault::Open;
        failNextClose_ = false;
    }
    (void)platform::appendDurable(calls, close.dump() + "\n", ao);  // a failed close stays open: reported as uncertain
    return out;
}

}  // namespace mg::ai::apiroute
