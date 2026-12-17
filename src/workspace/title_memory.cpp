// MG-3609: persistent per-title controller memory and the 9A rotation rule. Header:
// include/midigenesis/workspace/title_memory.h. Spec: specs/3609-mg-3609-title-memory/spec.md.
#include "midigenesis/workspace/title_memory.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/hash.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::memory {

namespace fs = std::filesystem;

namespace {

constexpr std::size_t kMaxJournalBytes = 256u * 1024u * 1024u;
constexpr std::size_t kMaxTsvBytes = 64u * 1024u * 1024u;
const std::set<std::string> kStepStatus = {"candidate", "valid", "strict_candidate", "invalid"};
const std::set<std::string> kOutcomes = {"gain", "zero_gain", "ceiling", "exhausted", "evidence_failure"};

Error err(const std::string& code, const std::string& message) { return Error{code, message}; }

Pair pairOf(const Json& e, const char* src, const char* mid) { return Pair{e[src].asString(), e[mid].asString()}; }

const Step* findStep(const Title& t, const Pair& p) {
    for (const auto& s : t.steps)
        if (s.digests == p) return &s;
    return nullptr;
}

// True when p is O or a step of t.
bool inLineage(const Title& t, const Pair& p) { return (t.original && *t.original == p) || findStep(t, p) != nullptr; }

// True when p equals anc, or p is a private step below anc (walking parent links by digests).
bool sameOrBelow(const Title& t, Pair p, const Pair& anc) {
    for (std::size_t guard = 0; guard <= t.steps.size() + 1; ++guard) {
        if (p == anc) return true;
        const Step* s = findStep(t, p);
        if (!s) return false;
        p = s->parent;
    }
    return false;
}

Route* findRoute(Title& t, const std::string& id) {
    for (auto& r : t.routes)
        if (r.id == id) return &r;
    return nullptr;
}

Json pairJson(const Pair& p) {
    Json j = Json::object();
    j["source_sha256"] = p.source;
    j["midi_sha256"] = p.midi;
    return j;
}

Json routeJson(const Route& r) {
    Json j = Json::object();
    j["id"] = r.id;
    j["question"] = r.question;
    j["question_key"] = r.questionKey;
    j["parent"] = pairJson(r.parent);
    j["follow_up"] = r.followUp;
    j["observation"] = r.observation;
    j["evidence_sha256"] = r.evidence;
    j["attempt"] = r.attempt;
    j["epoch"] = r.epoch;
    j["status"] = r.open ? "open" : "closed";
    j["outcome"] = r.outcome;
    j["reason"] = r.reason;
    j["completions"] = r.completions;
    j["utc"] = r.utc;
    j["closed_utc"] = r.closedUtc;
    return j;
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string lockName(const fs::path& root) {
    const std::string full = lower(pathToGenericUtf8(fullPathName(root)));
    char buf[17];
    std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(fnv1a64(full, kStdFnvBasis)));
    return std::string("mg-memory-") + buf;
}

// Tab-separated rows as Python's csv module writes them (quoted fields with doubled quotes).
std::vector<std::vector<std::string>> readTsv(const std::string& text) {
    std::vector<std::vector<std::string>> rows;
    std::vector<std::string> row;
    std::string cell;
    bool quoted = false, any = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (quoted) {
            if (c == '"' && i + 1 < text.size() && text[i + 1] == '"') { cell += '"'; ++i; }
            else if (c == '"') quoted = false;
            else cell += c;
            continue;
        }
        if (c == '"' && cell.empty()) { quoted = true; any = true; }
        else if (c == '\t') { row.push_back(cell); cell.clear(); any = true; }
        else if (c == '\r') {}
        else if (c == '\n') {
            if (any || !cell.empty()) { row.push_back(cell); rows.push_back(row); }
            row.clear(); cell.clear(); any = false;
        } else { cell += c; any = true; }
    }
    if (any || !cell.empty()) { row.push_back(cell); rows.push_back(row); }
    return rows;
}

std::vector<std::map<std::string, std::string>> readTable(const std::string& text) {
    std::vector<std::map<std::string, std::string>> out;
    const auto rows = readTsv(text);
    if (rows.empty()) return out;
    for (std::size_t i = 1; i < rows.size(); ++i) {
        std::map<std::string, std::string> m;
        for (std::size_t k = 0; k < rows[0].size(); ++k) m[rows[0][k]] = k < rows[i].size() ? rows[i][k] : "";
        out.push_back(std::move(m));
    }
    return out;
}

}  // namespace

std::string questionKey(const std::string& question) {
    std::string out;
    bool space = false;
    for (unsigned char c : question) {
        if (std::isspace(c)) { space = !out.empty(); continue; }
        if (space) out += ' ';
        space = false;
        out += static_cast<char>(std::tolower(c));
    }
    return out;
}

bool isDigest(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::string ownerOf(const State& s, const Pair& p) {
    for (const auto& [id, t] : s.titles)
        if (inLineage(t, p)) return id;
    return "";
}

// ---- replay ------------------------------------------------------------------------------------------------------

Status apply(State& s, const Json& e) {
    const std::string kind = e["kind"].asString();
    const std::string title = e["title"].asString();
    if (title.empty() || title.size() > 128) return err("memory.bad_title", "an event needs a title of 1..128 bytes");
    const std::string utc = e["utc"].asString();
    if (kind == "original") {
        const Pair o = pairOf(e, "source_sha256", "midi_sha256");
        if (!isDigest(o.source) || !isDigest(o.midi)) return err("memory.bad_digest", "O needs two SHA-256 digests");
        for (const auto& [id, t] : s.titles) {
            if (findStep(t, o)) return err("memory.step_not_original", "these digests are private step '" + findStep(t, o)->attempt + "' of title " + id + "; a private step never becomes the trusted original");
            if (id != title && t.original && *t.original == o) return err("memory.digest_owned", "these digests are the original of title " + id);
        }
        Title& t = s.titles[title];
        t.id = title;
        if (t.original && !(*t.original == o)) {
            if (e["supersede"].asString().empty()) return err("memory.original_exists", "title " + title + " already has a trusted original; changing it needs an explicit supersede reason");
            t.supersedes.push_back(e["supersede"].asString());
        }
        t.original = o;
        if (!e["label"].asString().empty()) t.originalLabel = e["label"].asString();
        return okStatus();
    }
    auto it = s.titles.find(title);
    if (it == s.titles.end() || !it->second.original) return err("memory.unknown_title", "title " + title + " has no trusted original yet");
    Title& t = it->second;
    if (kind == "step") {
        Step st;
        st.digests = pairOf(e, "source_sha256", "midi_sha256");
        st.parent = pairOf(e, "parent_source_sha256", "parent_midi_sha256");
        st.attempt = e["attempt"].asString();
        st.status = e["status"].asString();
        st.kind = e["step_kind"].asString();
        st.note = e["note"].asString();
        st.utc = utc;
        // Decision 146: only /2 events carry a rules stamp; a /1 record is read as unstamped and never rewritten.
        st.rules = e["schema"].asString() == "mg.memory.event/1" ? std::string() : e["rules_stamp"].asString();
        if (!isDigest(st.digests.source) || !isDigest(st.digests.midi) || !isDigest(st.parent.source) || !isDigest(st.parent.midi))
            return err("memory.bad_digest", "a step needs four SHA-256 digests");
        if (!kStepStatus.count(st.status))
            return err(st.status == "original" || st.status == "trusted" ? "memory.step_not_original" : "memory.bad_status",
                       "step status is candidate, valid, strict_candidate or invalid; a private step never becomes the trusted original");
        if (*t.original == st.digests) return err("memory.step_is_original", "these digests are the trusted original itself, not a step");
        const std::string owner = ownerOf(s, st.digests);
        if (owner == title) {
            // The same step judged again under another rules version: a new verdict, kept beside the old one.
            Step* known = nullptr;
            for (auto& x : t.steps)
                if (x.digests == st.digests) known = &x;
            const bool newStamp = known && !st.rules.empty() &&
                                  std::none_of(known->verdicts.begin(), known->verdicts.end(), [&](const Verdict& v) { return v.rules == st.rules; });
            if (!newStamp) return err("memory.step_exists", "these digests are already recorded under title " + owner + (st.rules.empty() ? "" : " with rules " + st.rules));
            if (!(known->parent == st.parent)) return err("memory.parent_mismatch", "a new verdict must name the step's recorded parent");
            known->verdicts.push_back(Verdict{st.rules, st.status, utc});
            known->status = st.status;
            return okStatus();
        }
        if (!owner.empty()) return err("memory.digest_owned", "these digests are already recorded under title " + owner);
        if (!inLineage(t, st.parent)) return err("memory.unknown_parent", "the parent digests are neither O nor a recorded step of title " + title);
        st.verdicts.push_back(Verdict{st.rules, st.status, utc});
        t.steps.push_back(std::move(st));
        return okStatus();
    }
    if (kind == "revoke") {
        const Pair p = pairOf(e, "source_sha256", "midi_sha256");
        for (auto& st : t.steps)
            if (st.digests == p) {
                if (st.revoked) return err("memory.revoked_already", "step already revoked");
                st.revoked = true;
                st.revokeReason = e["reason"].asString();
                return okStatus();
            }
        return err("memory.unknown_step", "no such step of title " + title);
    }
    if (kind == "route") {
        Route r;
        r.id = e["id"].asString();
        r.question = e["question"].asString();
        r.questionKey = questionKey(r.question);
        r.parent = pairOf(e, "parent_source_sha256", "parent_midi_sha256");
        r.followUp = e["follow_up"].asBool();
        r.observation = e["observation"].asString();
        r.evidence = e["evidence_sha256"].asString();
        r.attempt = e["attempt"].asString();
        r.epoch = static_cast<int>(e["epoch"].asInt());
        r.utc = utc;
        if (r.id.empty() || findRoute(t, r.id)) return err("memory.bad_route", "a route needs a new id");
        if (r.questionKey.empty()) return err("memory.bad_question", "a route needs a question");
        if (!inLineage(t, r.parent)) return err("memory.unknown_parent", "the parent digests are neither O nor a recorded step of title " + title);
        if (!r.evidence.empty()) {
            if (!isDigest(r.evidence)) return err("memory.bad_digest", "evidence must be a SHA-256 digest");
            if (r.epoch != t.epoch + 1) return err("memory.bad_epoch", "a reopening starts the next epoch");
            t.epoch = r.epoch;
            t.reopenings.push_back(Reopening{r.evidence, r.questionKey, r.id, r.epoch});
        } else if (r.epoch != t.epoch) {
            return err("memory.bad_epoch", "a route without new evidence stays in the current epoch");
        }
        t.routes.push_back(std::move(r));
        return okStatus();
    }
    if (kind == "complete" || kind == "close") {
        Route* r = findRoute(t, e["route"].asString());
        if (!r) return err("memory.unknown_route", "no route " + e["route"].asString() + " on title " + title);
        if (!r->open) return err("memory.route_closed", "route " + r->id + " is already closed (" + r->outcome + ")");
        if (kind == "complete") {
            ++r->completions;
            return okStatus();
        }
        if (!kOutcomes.count(e["outcome"].asString()))
            return err("memory.bad_outcome", "outcome is gain, zero_gain, ceiling, exhausted or evidence_failure (incomplete work stays open)");
        r->open = false;
        r->outcome = e["outcome"].asString();
        r->reason = e["reason"].asString();
        r->closedUtc = utc;
        return okStatus();
    }
    return err("memory.bad_event", "unknown event kind '" + kind + "'");
}

// ---- the 9A decision ---------------------------------------------------------------------------------------------

Decision check(const State& s, const CheckRequest& r) {
    Decision d;
    auto refuse = [&](const std::string& code, const std::string& msg) {
        d.decision = "refused";
        d.code = code;
        d.message = msg;
        return d;
    };
    if (!isDigest(r.parent.source) || !isDigest(r.parent.midi)) return refuse("memory.bad_digest", "the parent needs two SHA-256 digests");
    if (!r.evidence.empty() && !isDigest(r.evidence)) return refuse("memory.bad_digest", "evidence must be a SHA-256 digest");
    const std::string key = questionKey(r.question);
    if (key.empty()) return refuse("memory.bad_question", "give the question");
    const std::string owner = ownerOf(s, r.parent);
    if (owner.empty()) {
        d.title = r.title;
        if (!r.title.empty() && s.titles.count(r.title))
            return refuse("memory.unknown_parent", "the parent digests are neither O nor a recorded step of title " + r.title);
        return refuse("memory.unknown_title", "no title owns these parent digests; record its trusted original first");
    }
    if (!r.title.empty() && r.title != owner) {
        if (s.titles.count(r.title))
            return refuse("memory.digest_owned", "the parent digests belong to title " + owner + ", not " + r.title);
        d.renamedFrom = r.title;
    }
    d.title = owner;
    d.resolvedBy = (r.title.empty() || !d.renamedFrom.empty()) ? "digest" : "title";
    const Title& t = s.titles.at(owner);
    d.epoch = t.epoch;

    // The latest route of this question whose parent is the request's parent or lies above it (a private
    // intermediate never resets a question).
    const Route* same = nullptr;
    for (const auto& x : t.routes)
        if (x.questionKey == key && sameOrBelow(t, r.parent, x.parent)) same = &x;
    if (same && same->open) {
        d.decision = "resume";
        d.as = "resume";
        d.route = same->id;
        d.code = "memory.route_open";
        d.message = "this question is still open as " + same->id + "; finish it (completion work is not a new trial)";
        return d;
    }
    for (const auto& x : t.routes)
        if (x.open) {
            d.prior = routeJson(x);
            d.route = x.id;
            return refuse("memory.route_open", "title " + owner + " has open route " + x.id + " ('" + x.question + "'); close it first");
        }
    if (!r.evidence.empty()) {
        for (const auto& x : t.routes)
            if (x.evidence == r.evidence && x.questionKey == key) {
                d.prior = routeJson(x);
                d.route = x.id;
                return refuse("memory.evidence_seen", "evidence " + r.evidence.substr(0, 12) + " already reopened this question as " + x.id + "; declare new material evidence");
            }
        d.decision = "allowed";
        d.as = "reopen";
        d.epoch = t.epoch + 1;
        d.message = "new input digest: the title reopens in epoch " + std::to_string(d.epoch) + (same ? " (prior " + same->id + ")" : "");
        if (same) { d.prior = routeJson(*same); d.route = same->id; }
        return d;
    }
    if (same) {
        d.prior = routeJson(*same);
        d.route = same->id;
        return refuse("memory.repeat_closed", "question already closed as " + same->id + (same->attempt.empty() ? "" : " (attempt '" + same->attempt + "')") +
                      ": " + same->outcome + (same->reason.empty() ? "" : ", " + same->reason) + "; declare a new input digest to reopen it");
    }
    // A new distinct question: count no-gain closures in this epoch since its last gain.
    int noGain = 0;
    bool followUsed = false;
    const Route* last = nullptr;
    for (const auto& x : t.routes) {
        if (x.epoch != t.epoch) continue;
        if (!x.open && x.outcome == "gain") { noGain = 0; followUsed = false; continue; }
        if (x.followUp) followUsed = true;
        if (!x.open) { ++noGain; last = &x; }
    }
    if (noGain == 0) {
        d.decision = "allowed";
        d.as = "primary";
        d.message = "primary question of epoch " + std::to_string(t.epoch);
        return d;
    }
    if (last) { d.prior = routeJson(*last); d.route = last->id; }
    if (followUsed || noGain >= 2)
        return refuse("memory.rotate", "title " + owner + " spent its one follow-up in epoch " + std::to_string(t.epoch) +
                      "; rotate to another title (the title stays open; a new input digest reopens it)");
    if (!r.followUp || questionKey(r.observation).empty())
        return refuse("memory.follow_up_needs_observation", "after zero gain the next question is the one follow-up: mark it --follow-up and bind it to an observation from " + (last ? last->id : std::string("the first result")));
    d.decision = "allowed";
    d.as = "follow_up";
    d.message = "the one evidence-backed follow-up of epoch " + std::to_string(t.epoch);
    return d;
}

Json decisionJson(const Decision& d) {
    Json j = Json::object();
    j["schema"] = "mg.memory.check/1";
    j["decision"] = d.decision;
    j["code"] = d.code;
    j["message"] = d.message;
    j["title"] = d.title;
    j["resolved_by"] = d.resolvedBy;
    j["renamed_from"] = d.renamedFrom;
    j["as"] = d.as;
    j["route"] = d.route;
    j["epoch"] = d.epoch;
    j["prior"] = d.prior.isObject() ? d.prior : Json::object();  // always an object (empty when no route is named)
    return j;
}

Credit creditFor(const Step& step, const std::string& currentRules) {
    Credit c;
    if (currentRules.empty()) { c.reason = "no current rules given"; return c; }
    if (step.revoked) { c.reason = "revoked: " + step.revokeReason; return c; }
    std::string other;
    for (const auto& v : step.verdicts) {
        if (v.rules == currentRules) { c.creditable = true; c.status = v.status; c.reason.clear(); }
        else if (!v.rules.empty() && other.empty()) other = v.rules;
    }
    if (!c.creditable)
        c.reason = other.empty() ? "unstamped verdict: advisory only (decision 146)"
                                 : "stamped " + other + ", current rules " + currentRules + ": refused for credit, kept as history";
    return c;
}

Json titleJson(const Title& t, const std::string& currentRules) {
    Json j = Json::object();
    j["id"] = t.id;
    j["original"] = t.original ? pairJson(*t.original) : Json();
    j["original_label"] = t.originalLabel;
    Json sup = Json::array();
    for (const auto& x : t.supersedes) sup.push(x);
    j["supersedes"] = sup;
    j["epoch"] = t.epoch;
    j["state"] = "open";  // a closed route or a ceiling never retires a title
    Json steps = Json::array();
    for (const auto& s : t.steps) {
        Json x = pairJson(s.digests);
        x["parent"] = pairJson(s.parent);
        x["attempt"] = s.attempt;
        x["status"] = s.status;
        x["kind"] = s.kind;
        x["note"] = s.note;
        x["revoked"] = s.revoked;
        x["revoke_reason"] = s.revokeReason;
        Json vs = Json::array();
        for (const auto& v : s.verdicts) {
            Json o = Json::object();
            o["rules_stamp"] = v.rules;
            o["status"] = v.status;
            o["utc"] = v.utc;
            vs.push(o);
        }
        x["verdicts"] = vs;
        if (!currentRules.empty()) {
            const Credit c = creditFor(s, currentRules);
            x["credit"] = c.creditable ? c.status : std::string("none");
            x["credit_reason"] = c.reason;
        }
        x["utc"] = s.utc;
        steps.push(x);
    }
    j["steps"] = steps;
    Json routes = Json::array();
    int noGain = 0;
    bool followUsed = false, open = false;
    for (const auto& r : t.routes) {
        routes.push(routeJson(r));
        open = open || r.open;
        if (r.epoch != t.epoch) continue;
        if (!r.open && r.outcome == "gain") { noGain = 0; followUsed = false; continue; }
        followUsed = followUsed || r.followUp;
        if (!r.open) ++noGain;
    }
    j["routes"] = routes;
    j["follow_up_used"] = followUsed;
    j["rotation"] = open ? "route_open" : (followUsed || noGain >= 2) ? "rotate" : noGain == 1 ? "follow_up_available" : "ready";
    Json re = Json::array();
    for (const auto& x : t.reopenings) {
        Json o = Json::object();
        o["evidence_sha256"] = x.evidence;
        o["question_key"] = x.questionKey;
        o["route"] = x.route;
        o["epoch"] = x.epoch;
        re.push(o);
    }
    j["reopenings"] = re;
    return j;
}

Json indexJson(const State& s, const std::string& currentRules) {
    Json j = Json::object();
    j["schema"] = "mg.memory.index/2";
    j["events"] = static_cast<std::uint64_t>(s.events);
    j["torn"] = static_cast<std::uint64_t>(s.torn);
    j["rejected"] = static_cast<std::uint64_t>(s.rejected);
    j["journal_sha256"] = s.journalSha256;
    Json titles = Json::object();
    for (const auto& [id, t] : s.titles) titles[id] = titleJson(t, currentRules);
    j["titles"] = titles;
    return j;
}

// ---- the store ---------------------------------------------------------------------------------------------------

Store::Store(fs::path root, Options options) : root_(std::move(root)), options_(std::move(options)) {}

std::string Store::now() const { return options_.utc.empty() ? ws::formatUtc(ws::utcNow()) : options_.utc; }

Result<State> Store::load() const {
    State s;
    std::error_code ec;
    if (!fs::exists(journalPath(), ec)) {
        s.journalSha256 = sha256Hex(std::string());
        return s;
    }
    auto bytes = platform::readLimited(journalPath(), kMaxJournalBytes);
    if (!bytes.ok()) return bytes.error();
    const std::string& text = bytes.value();
    s.journalSha256 = sha256Hex(text);
    std::size_t from = 0;
    while (from < text.size()) {
        std::size_t to = text.find('\n', from);
        const bool tornTail = to == std::string::npos;
        const std::string line = text.substr(from, tornTail ? std::string::npos : to - from);
        from = tornTail ? text.size() : to + 1;
        if (line.empty()) continue;
        auto ev = Json::parse(line);
        if (!ev.ok() || !ev.value().isObject()) { ++s.torn; continue; }
        if (apply(s, ev.value()).ok()) ++s.events;
        else ++s.rejected;
    }
    return s;
}

namespace {

Status writeIndex(const fs::path& path, const State& s) { return platform::saveAtomic(path, indexJson(s).dump(1) + "\n"); }

// Appends one canonical line; a torn last line (no newline) is closed first so it stays a separate, skipped line.
Status appendLine(const fs::path& journal, const std::string& line) {
    std::string bytes = line + "\n";
    std::error_code ec;
    const auto size = fs::exists(journal, ec) ? fs::file_size(journal, ec) : 0;
    if (!ec && size > 0) {
        auto tail = platform::readLimited(journal, kMaxJournalBytes);
        if (tail.ok() && !tail.value().empty() && tail.value().back() != '\n') bytes = "\n" + bytes;
    }
    return platform::appendDurable(journal, bytes);
}

}  // namespace

Result<Json> Store::commit(State& s, Json event) {
    event["schema"] = "mg.memory.event/2";
    event["seq"] = static_cast<std::uint64_t>(s.events + s.rejected + s.torn + 1);
    if (!event.contains("utc")) event["utc"] = now();
    if (auto st = apply(s, event); !st.ok()) return st.error();
    if (auto st = appendLine(journalPath(), event.dump()); !st.ok()) return st.error();
    ++s.events;
    if (options_.skipIndexWrite) return event;
    auto bytes = platform::readLimited(journalPath(), kMaxJournalBytes);
    if (!bytes.ok()) return bytes.error();
    s.journalSha256 = sha256Hex(bytes.value());
    if (auto st = writeIndex(indexPath(), s); !st.ok()) return st.error();
    return event;
}

namespace {

// Holds the per-root process lock for one write.
struct RootLock {
    platform::NamedProcessLock lock;
    explicit RootLock(const fs::path& root) : lock(lockName(root)) {}
    bool take() { return lock.acquire(true); }
};

Status prepareRoot(const fs::path& root) {
    std::error_code ec;
    fs::create_directories(root, ec);
    if (ec || !fs::is_directory(root, ec)) return err("io.open", "cannot create the memory root " + pathToUtf8(root));
    return okStatus();
}

}  // namespace

#define MG_MEMORY_LOCKED()                                               \
    if (auto st = prepareRoot(root_); !st.ok()) return st.error();       \
    RootLock held(root_);                                                \
    if (!held.take()) return err("memory.lock", "cannot take the memory lock"); \
    auto loaded = load();                                                \
    if (!loaded.ok()) return loaded.error();                             \
    State& s = loaded.value()

Result<State> Store::rebuild() {
    MG_MEMORY_LOCKED();
    if (auto st = writeIndex(indexPath(), s); !st.ok()) return st.error();
    return s;
}

Result<Json> Store::setOriginal(const std::string& title, const Pair& o, const std::string& label, const std::string& supersede) {
    MG_MEMORY_LOCKED();
    auto it = s.titles.find(title);
    if (it != s.titles.end() && it->second.original && *it->second.original == o) {
        Json j = Json::object();
        j["unchanged"] = true;
        return j;
    }
    Json e = Json::object();
    e["kind"] = "original";
    e["title"] = title;
    e["source_sha256"] = o.source;
    e["midi_sha256"] = o.midi;
    e["label"] = label;
    e["supersede"] = supersede;
    return commit(s, e);
}

namespace {
Json stepEvent(const std::string& title, const Step& st) {
    Json e = Json::object();
    e["kind"] = "step";
    e["title"] = title;
    e["source_sha256"] = st.digests.source;
    e["midi_sha256"] = st.digests.midi;
    e["parent_source_sha256"] = st.parent.source;
    e["parent_midi_sha256"] = st.parent.midi;
    e["attempt"] = st.attempt;
    e["status"] = st.status;
    e["step_kind"] = st.kind;
    e["note"] = st.note;
    e["rules_stamp"] = st.rules;
    return e;
}
Json revokeEvent(const std::string& title, const Pair& p, const std::string& reason) {
    Json e = Json::object();
    e["kind"] = "revoke";
    e["title"] = title;
    e["source_sha256"] = p.source;
    e["midi_sha256"] = p.midi;
    e["reason"] = reason;
    return e;
}
}  // namespace

Result<Json> Store::addStep(const std::string& title, const Step& step) {
    MG_MEMORY_LOCKED();
    return commit(s, stepEvent(title, step));
}

Result<Json> Store::revokeStep(const std::string& title, const Pair& p, const std::string& reason) {
    MG_MEMORY_LOCKED();
    return commit(s, revokeEvent(title, p, reason));
}

Result<Decision> Store::openRoute(const CheckRequest& r) {
    MG_MEMORY_LOCKED();
    Decision d = check(s, r);
    if (d.decision != "allowed") return d;
    Json e = Json::object();
    e["kind"] = "route";
    e["title"] = d.title;
    e["id"] = "R" + std::to_string(s.events + s.rejected + s.torn + 1);
    e["question"] = r.question;
    e["parent_source_sha256"] = r.parent.source;
    e["parent_midi_sha256"] = r.parent.midi;
    e["follow_up"] = d.as == "follow_up";
    e["observation"] = r.observation;
    e["evidence_sha256"] = r.evidence;
    e["attempt"] = r.attempt;
    e["epoch"] = d.epoch;
    auto c = commit(s, e);
    if (!c.ok()) return c.error();
    d.route = e["id"].asString();
    return d;
}

Result<Json> Store::complete(const std::string& title, const std::string& route, const std::string& note) {
    MG_MEMORY_LOCKED();
    Json e = Json::object();
    e["kind"] = "complete";
    e["title"] = title;
    e["route"] = route;
    e["note"] = note;
    return commit(s, e);
}

Result<Json> Store::close(const std::string& title, const std::string& route, const std::string& outcome, const std::string& reason) {
    MG_MEMORY_LOCKED();
    Json e = Json::object();
    e["kind"] = "close";
    e["title"] = title;
    e["route"] = route;
    e["outcome"] = outcome;
    e["reason"] = reason;
    return commit(s, e);
}

Json Store::ImportCounts::json() const {
    Json j = Json::object();
    j["schema"] = "mg.memory.import/1";
    j["rows"] = static_cast<std::uint64_t>(rows);
    j["titles"] = static_cast<std::uint64_t>(titles);
    j["originals"] = static_cast<std::uint64_t>(originals);
    j["steps_added"] = static_cast<std::uint64_t>(stepsAdded);
    j["already_present"] = static_cast<std::uint64_t>(alreadyPresent);
    j["baseline_aliases"] = static_cast<std::uint64_t>(baselineAliases);
    j["revoked"] = static_cast<std::uint64_t>(revoked);
    j["revoked_already"] = static_cast<std::uint64_t>(revokedAlready);
    j["store_verified"] = static_cast<std::uint64_t>(storeVerified);
    j["store_mismatched"] = static_cast<std::uint64_t>(storeMismatched);
    j["store_missing"] = static_cast<std::uint64_t>(storeMissing);
    j["conflicts"] = static_cast<std::uint64_t>(conflicts);
    j["stamped"] = static_cast<std::uint64_t>(stamped);
    j["unstamped"] = static_cast<std::uint64_t>(unstamped);
    j["reverdicts"] = static_cast<std::uint64_t>(reverdicts);
    Json notes = Json::array();
    for (const auto& n : conflictNotes) notes.push(n);
    j["conflict_notes"] = notes;
    return j;
}

Result<Store::ImportCounts> Store::importSteps(const fs::path& dir) {
    auto stepsText = platform::readLimited(dir / "steps.tsv", kMaxTsvBytes);
    if (!stepsText.ok()) return stepsText.error();
    std::string revokedText;
    std::error_code ec;
    if (fs::exists(dir / "revoked.tsv", ec)) {
        auto r = platform::readLimited(dir / "revoked.tsv", kMaxTsvBytes);
        if (!r.ok()) return r.error();
        revokedText = r.value();
    }
    const auto rows = readTable(stepsText.value());
    for (const char* col : {"step", "id", "parent", "source_sha256", "midi_sha256", "parent_source_sha256", "parent_midi_sha256", "valid", "strict_candidate"})
        if (!rows.empty() && !rows[0].count(col)) return err("memory.import_format", std::string("steps.tsv has no column ") + col);

    ImportCounts c;
    c.rows = rows.size();
    // O per title from the rows whose parent is O.
    std::map<std::string, Pair> origin;
    std::set<std::string> titles;
    for (const auto& r : rows) {
        titles.insert(r.at("id"));
        if (r.at("parent") != "O") continue;
        const Pair o{r.at("parent_source_sha256"), r.at("parent_midi_sha256")};
        auto [it, fresh] = origin.emplace(r.at("id"), o);
        if (!fresh && !(it->second == o)) {
            ++c.conflicts;
            c.conflictNotes.push_back(r.at("step") + ": its O differs from an earlier row of title " + r.at("id"));
        }
    }
    c.titles = titles.size();
    // Store files, read only.
    for (const auto& r : rows) {
        const fs::path folder = dir / pathFromUtf8(r.count("store") ? r.at("store") : std::string());
        auto src = sha256File(pathToUtf8(folder / "source.txt"));
        auto mid = sha256File(pathToUtf8(folder / "song.mid"));
        if (!src.ok() || !mid.ok()) ++c.storeMissing;
        else if (src.value().first == r.at("source_sha256") && mid.value().first == r.at("midi_sha256")) ++c.storeVerified;
        else {
            ++c.storeMismatched;
            c.conflictNotes.push_back(r.at("step") + ": store files differ from the recorded digests");
        }
    }

    MG_MEMORY_LOCKED();
    std::set<std::string> skipTitles;
    for (const auto& [id, o] : origin) {
        auto it = s.titles.find(id);
        if (it != s.titles.end() && it->second.original) {
            if (!(*it->second.original == o)) {
                ++c.conflicts;
                c.conflictNotes.push_back(id + ": the imported O differs from the recorded trusted original (not superseded)");
                skipTitles.insert(id);
            }
            continue;
        }
        Json e = Json::object();
        e["kind"] = "original";
        e["title"] = id;
        e["source_sha256"] = o.source;
        e["midi_sha256"] = o.midi;
        e["label"] = "imported from stepreg";
        e["supersede"] = "";
        auto r = commit(s, e);
        if (!r.ok()) {
            ++c.conflicts;
            c.conflictNotes.push_back(id + ": " + r.error().message);
            skipTitles.insert(id);
        } else {
            ++c.originals;
        }
    }
    std::map<std::string, std::pair<std::string, Pair>> byStep;  // step name -> (title, digests)
    for (const auto& r : rows) {
        const std::string id = r.at("id");
        Step st;
        st.digests = Pair{r.at("source_sha256"), r.at("midi_sha256")};
        st.parent = Pair{r.at("parent_source_sha256"), r.at("parent_midi_sha256")};
        st.attempt = r.at("step");
        st.status = r.at("strict_candidate") == "True" ? "strict_candidate" : r.at("valid") == "True" ? "valid" : "invalid";
        st.kind = r.count("kind") ? r.at("kind") : "";
        st.note = r.count("note") ? r.at("note") : "";
        // The rules stamp comes only from the row's own step.json (read only); without one the row stays unstamped.
        if (auto sj = platform::readLimited(dir / pathFromUtf8(r.count("store") ? r.at("store") : std::string()) / "step.json", kMaxTsvBytes); sj.ok())
            if (auto j = Json::parse(sj.value()); j.ok() && j.value()["rules"].isString()) st.rules = j.value()["rules"].asString();
        byStep[st.attempt] = {id, st.digests};
        if (skipTitles.count(id)) continue;
        auto t = s.titles.find(id);
        if (t != s.titles.end() && t->second.original && *t->second.original == st.digests) { ++c.baselineAliases; continue; }
        bool reverdict = false;
        if (ownerOf(s, st.digests) == id) {
            const Step* known = findStep(t->second, st.digests);
            reverdict = known && !st.rules.empty() &&
                        std::none_of(known->verdicts.begin(), known->verdicts.end(), [&](const Verdict& v) { return v.rules == st.rules; });
            if (!reverdict) { ++c.alreadyPresent; continue; }
        }
        (st.rules.empty() ? c.unstamped : c.stamped) += 1;
        Json e = stepEvent(id, st);
        if (r.count("utc") && !r.at("utc").empty()) e["utc"] = r.at("utc");
        auto res = commit(s, e);
        if (!res.ok()) {
            ++c.conflicts;
            c.conflictNotes.push_back(st.attempt + ": " + res.error().message);
        } else {
            ++(reverdict ? c.reverdicts : c.stepsAdded);
        }
    }
    for (const auto& r : readTable(revokedText)) {
        auto it = byStep.find(r.count("step") ? r.at("step") : "");
        if (it == byStep.end()) {
            ++c.conflicts;
            c.conflictNotes.push_back((r.count("step") ? r.at("step") : std::string("?")) + ": revoked step not in steps.tsv");
            continue;
        }
        const auto& [id, p] = it->second;
        auto t = s.titles.find(id);
        const Step* st = t == s.titles.end() ? nullptr : findStep(t->second, p);
        if (!st) continue;  // a baseline alias or a skipped title
        if (st->revoked) { ++c.revokedAlready; continue; }
        Json e = revokeEvent(id, p, r.count("reason") ? r.at("reason") : "");
        if (r.count("utc") && !r.at("utc").empty()) e["utc"] = r.at("utc");
        auto res = commit(s, e);
        if (res.ok()) ++c.revoked;
        else { ++c.conflicts; c.conflictNotes.push_back(it->first + ": " + res.error().message); }
    }
    if (auto st = writeIndex(indexPath(), s); !st.ok()) return st.error();
    return c;
}

#undef MG_MEMORY_LOCKED

Result<fs::path> resolveRoot(const std::string& explicitRoot) {
    if (!explicitRoot.empty()) return pathFromUtf8(explicitRoot);
    if (auto env = platform::getEnv("MG_ROOT"); env && !env->empty()) return pathFromUtf8(*env);
    return err("memory.no_root", "give --root DIR or set MG_ROOT to the memory folder");
}

}  // namespace mg::memory
