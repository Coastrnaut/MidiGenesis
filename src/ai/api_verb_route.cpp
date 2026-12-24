// MG-3655: the Claude API route for the AI verbs. See include/midigenesis/ai/api_verb_route.h.
#include "midigenesis/ai/api_verb_route.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <random>
#include <set>
#include <sstream>

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/consent_withdrawals.h"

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
std::string wordingOf(const Options& o) { return sha256Hex(consentText(Preview{o.model, o.keyLabel, {}, 0, o.capMicros, {}}, {})); }

fs::path consentPlaceOf(const fs::path& folder, const fs::path& given) { return given.empty() ? folder.parent_path() / "consent-store.json" : given; }

// MG-4365: the note of a stored consent; none = given before every withdrawal. nullopt: it doesn't read, so the consent doesn't count.
std::optional<std::int64_t> afterOf(const Json& consent) {
    const Json& a = consent["after"];
    if (a.isNull()) return 0;
    return a.isInt() && a.asInt() >= 0 ? std::optional<std::int64_t>(a.asInt()) : std::nullopt;
}

std::optional<Json> readConsent(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) return std::nullopt;
    std::stringstream ss;
    ss << in.rdbuf();
    auto j = Json::parse(ss.str());
    if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kConsentSchema) return std::nullopt;
    return j.value();
}

constexpr const char* kAccountChanged = "route.api.account_changed";
constexpr const char* kAccountChangedText = "the Claude account changed; nothing was sent; prepare the change again";

// MG-4337: the account fields of a consent. The key hides the name in the sum, and a new salt with every yes keeps two songs from
// showing that the same account pays for them.
std::string newSalt() {
    std::random_device source;
    std::string out;
    while (out.size() < 32) {
        char part[9];
        std::snprintf(part, sizeof part, "%08x", static_cast<unsigned>(source()));
        out += part;
    }
    return out;
}
std::string accountSum(const std::string& salt, const PayingAccount& a) {
    std::string all;
    for (const std::string* part : {&salt, &a.name, &a.key}) all += std::to_string(part->size()) + ":" + *part;
    const std::string sum = sha256Hex(all);
    wipeString(all);
    return sum;
}
// A stand-in without a key has no account; for a real key both fields have to be there and fit.
bool accountFits(const Json& consent, const Payer& payer) {
    if (!payer) return consent["account_salt"].isNull() && consent["account_sha256"].isNull();
    const std::string salt = consent["account_salt"].asString();
    return salt.size() == 32 && consent["account_sha256"].asString() == accountSum(salt, *payer);
}

// Nothing took this consent back. `song`: the folder name of the song.
bool stillStands(const fs::path& consentStore, const Json& consent, const std::string& song) {
    const auto after = afterOf(consent);
    const auto view = ws::ConsentWithdrawals::at(consentStore)->read();
    return after && view.ok() &&
           view.value().standing(ws::ConsentSubject::claudeApi(consent["model"].asString(), song), *after, *after) == ws::ConsentStanding::Counts;
}

// The consent files of the songs below `folder`; false: the folder is there but can't be read.
bool consentFiles(const fs::path& folder, std::vector<fs::path>& out) {
    std::error_code ec;
    const fs::path projects = folder / "projects";
    if (!fs::exists(projects, ec)) return !ec;
    auto it = fs::directory_iterator(projects, ec);
    for (; !ec && it != fs::directory_iterator(); it.increment(ec))
        if (std::error_code e; fs::is_regular_file(it->path() / "consent.json", e)) out.push_back(it->path() / "consent.json");
    return !ec;
}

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
    return "Allow the Claude API for the song \"" + song + "\"?\n\nModel: " + p.model + "\nKey: " + (p.accountName.empty() ? p.keyLabel : p.accountName) + "\nCost limit: " + usd(p.capMicros) +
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
    o.consentStore = consentPlaceOf(o.folder, o.consentStore);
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

bool SendKey::hold(const std::string& key) {
    std::lock_guard<std::mutex> l(m_);
    if (!key_.empty()) return false;
    key_ = key;
    return true;
}
void SendKey::clear() {
    std::lock_guard<std::mutex> l(m_);
    wipeString(key_);
}
std::optional<std::string> SendKey::key() const {
    std::lock_guard<std::mutex> l(m_);
    return key_.empty() ? std::nullopt : std::optional<std::string>(key_);
}

Result<Payer> ApiVerbRoute::payerNow() const {
    if (!o_.account) return Payer{};
    PayingAccount a = o_.account();
    if (a.key.empty()) return bad("claude.credential_missing", "no Claude API key is available; nothing was sent");
    return Payer{std::move(a)};
}

std::optional<ProviderFailure> ApiVerbRoute::payerProblem(const Payer& payer) const {
    const auto now = payerNow();
    if (!now.ok()) return makeFailure(FailureKind::CredentialMissing, now.error().code, now.error().message);
    if (now.value() == payer) return std::nullopt;
    return makeFailure(FailureKind::ConsentRequired, kAccountChanged, kAccountChangedText);
}

bool ApiVerbRoute::consentCovers(const std::string& projectId) const {
    const auto now = payerNow();
    return now.ok() && consentCovers(projectId, now.value());
}

bool ApiVerbRoute::consentCovers(const std::string& projectId, const Payer& payer) const {
    const auto stored = readConsent(projectDir(projectId) / "consent.json");
    if (!stored) return false;
    const Json& c = *stored;
    return c["model"].asString() == o_.model && c["cap_micros"].asInt(-1) == o_.capMicros && c["key_label"].asString() == o_.keyLabel &&
           c["wording_sha256"].asString() == wordingOf(o_) && accountFits(c, payer) && stillStands(o_.consentStore, c, projectKey(projectId));
}

std::optional<int> countConsents(const fs::path& folder, const fs::path& consentStore, const std::string& model) {
    std::vector<fs::path> files;
    if (!consentFiles(folder, files)) return std::nullopt;
    int n = 0;
    for (const auto& f : files)
        if (const auto c = readConsent(f); c && (model.empty() || (*c)["model"].asString() == model) &&
                                           stillStands(consentPlaceOf(folder, consentStore), *c, f.parent_path().filename().string()))
            ++n;
    return n;
}

Status removeConsents(const fs::path& folder, const std::string& model) {
    std::vector<fs::path> files;
    if (!consentFiles(folder, files)) return bad("io.read", "the folder of the songs' consents can't be read");
    Status first = okStatus();
    for (const auto& f : files) {
        if (const auto c = readConsent(f); !model.empty() && (!c || (*c)["model"].asString() != model)) continue;
        std::error_code ec;
        fs::remove(f, ec);
        if (ec && first.ok()) first = bad("io.write", f.filename().string() + ": " + ec.message());
    }
    return first;
}

Status ApiVerbRoute::grantConsent(const std::string& projectId) {
    const auto now = payerNow();
    return now.ok() ? grantConsent(projectId, now.value()) : Status(now.error());
}

Status ApiVerbRoute::grantConsent(const std::string& projectId, const Payer& payer) {
    const fs::path file = projectDir(projectId) / "consent.json";
    const auto before = readConsent(file);
    const auto record = ws::ConsentWithdrawals::at(o_.consentStore);
    const auto note = record->noteForNewConsent(before ? afterOf(*before).value_or(0) : 0);  // MG-4365: directly before storing
    if (!note.ok()) return note.error();
    std::error_code ec;
    fs::create_directories(projectDir(projectId), ec);
    Json c = Json::object();
    c["schema"] = kConsentSchema;
    c["model"] = o_.model;
    c["cap_micros"] = Json(o_.capMicros);
    c["key_label"] = o_.keyLabel;
    c["wording_sha256"] = wordingOf(o_);
    if (payer) {  // MG-4337: how the same account is recognised; neither its name nor its key
        const std::string salt = newSalt();
        c["account_salt"] = salt;
        c["account_sha256"] = accountSum(salt, *payer);
    }
    c["at"] = Json(nowMs());
    if (note.value() > 0) c["after"] = Json(note.value());  // without a withdrawal the bytes stay as before
    auto s = writeTextAtomic(file.string(), c.dump() + "\n", false);
    if (s.ok()) record->rememberYes(ws::ConsentSubject::claudeApi(o_.model, projectKey(projectId)));
    return s;
}

std::int64_t ApiVerbRoute::nextCallNumber() const {
    std::int64_t n = 0;
    std::error_code ec;
    const fs::path projects = o_.folder / "projects";
    if (fs::is_directory(projects, ec))
        for (const auto& e : fs::directory_iterator(projects, ec))
            for (const auto& j : readLines(e.path() / "calls.jsonl")) n = std::max(n, j["call"].asInt());
    return n + 1;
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
    return sendFor(projectId, text, content, nullptr);
}
SendOutcome ApiVerbRoute::send(const std::string& projectId, const std::string& text, const SongContent& content, const Payer& asked) {
    return sendFor(projectId, text, content, &asked);
}

SendOutcome ApiVerbRoute::sendFor(const std::string& projectId, const std::string& text, const SongContent& content, const Payer* asked) {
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

    if (const auto no = privateRefusal(content)) return refuse(no->code, no->message);  // MG-4338
    if (const auto no = privateTextRefusal({text})) return refuse(no->code, no->message);
    // MG-4314: a text that is too long is refused before the consent, the reservation and the call record.
    if (const auto refusal = refusalBeforeSend(text)) return refuse(refusal->code, refusal->message);
    // MG-4337: read once. This account's consent is compared, and only its key goes to the provider.
    const auto payer = payerNow();
    if (!payer.ok()) return refuse(payer.error().code, payer.error().message);
    if (asked && payer.value() != *asked) return refuse(kAccountChanged, kAccountChangedText);
    if (!consentCovers(projectId, payer.value()))
        return refuse("route.api.consent_required", "the Claude API is not allowed for this song with model " + o_.model + " and this cap; nothing was sent");
    auto pv = preview(text);
    if (!pv.ok()) return refuse(pv.error().code, pv.error().message);
    if (const auto changed = payerProblem(payer.value())) return refuse(changed->code, changed->message);
    struct KeyOfThisSend {
        std::shared_ptr<SendKey> held;
        ~KeyOfThisSend() {
            if (held) held->clear();
        }
    } keyOfThisSend;
    if (payer.value() && o_.sendKey) {
        if (!o_.sendKey->hold(payer.value()->key)) return refuse("route.api.busy", "another send of the Claude API route is running; nothing was sent");
        keyOfThisSend.held = o_.sendKey;
    }

    // The budget reservation (MG-1079): header caps are wide; the current cap applies through potCapMicros.
    std::error_code ec;
    fs::create_directories(projectDir(projectId), ec);
    JournalHeader h;
    h.globalCapMicros = INT64_C(1000000000000000);
    h.pots[kPot] = INT64_C(1000000000000000);
    auto journal = BudgetJournal::openOrCreate(o_.folder / "budget-journal.jsonl", h);
    if (!journal.ok()) return refuse(journal.error().code, journal.error().message);
    BudgetJournal j = std::move(journal).take();
    PriceStamp stamp;
    stamp.tableDate = "studio";
    stamp.tableSha256 = sha256Hex(o_.model + "|" + o_.keyLabel);
    const std::int64_t call = nextCallNumber();
    const std::string id = "api-call-" + std::to_string(call);
    auto reservation = j.reserveAndDispatch(kPot, pv.value().worstMicros, stamp, o_.capMicros, id);
    if (!reservation.ok()) return refuse(reservation.error().code, reservation.error().message);

    // The open (uncertain) record, flushed before the send (FR-003, FR-009).
    const fs::path calls = projectDir(projectId) / "calls.jsonl";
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
