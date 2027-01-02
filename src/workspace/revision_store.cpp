// MG-3632 (F23): the immutable revision store and the private pointer (see
// include/midigenesis/workspace/revision_store.h).
#include "midigenesis/workspace/revision_store.h"

#include <algorithm>
#include <chrono>
#include <set>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/workspace/experiment_io.h"

namespace mg::rev {

namespace fs = std::filesystem;
using exper::digestOf;
using exper::readJson;
using exper::writeJson;

namespace {
Json pairJson(const exper::DigestPair& p) {
    Json j = Json::object();
    j["source_sha256"] = p.source;
    j["midi_sha256"] = p.midi;
    return j;
}
exper::DigestPair pairFrom(const Json& j) { return {j["source_sha256"].asString(), j["midi_sha256"].asString()}; }

Json pointerJson(const Pointer& p) {
    Json j = Json::object();
    j["schema"] = "mg.revision.pointer/1";
    j["title"] = p.title;
    j["revision"] = p.revision;
    j["prior"] = p.prior;
    j["txn"] = p.txn;
    j["pair"] = pairJson(p.pair);
    j["generation"] = p.generation;
    j["verified"] = p.verified;
    j["available"] = p.available;
    j["error"] = p.error;
    return j;
}
Pointer pointerFrom(const Json& j) {
    Pointer p;
    p.title = j["title"].asString();
    p.revision = j["revision"].asString();
    p.prior = j["prior"].asString();
    p.txn = j["txn"].asString();
    p.pair = pairFrom(j["pair"]);
    p.generation = j["generation"].asInt();
    p.verified = j["verified"].asBool();
    p.available = j["available"].asBool(true);
    p.error = j["error"].asString();
    return p;
}
double steadyNow() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
Error crashed(const std::string& b) { return Error{"revision.crash_injected", "stopped at boundary " + b}; }
}  // namespace

Json revisionJson(const Revision& r) {
    Json j = Json::object();
    j["schema"] = "mg.revision/1";
    j["title"] = r.title;
    j["kind"] = r.kind;
    j["parent"] = r.parent;
    j["pair"] = pairJson(r.pair);
    Json rec = Json::array();
    for (const auto& x : r.receipts) rec.push(x);
    j["receipts"] = rec;
    j["alias"] = r.alias;
    j["status"] = r.status;
    j["failure"] = r.failure;
    return j;
}

Revision revisionFrom(const Json& j) {
    Revision r;
    r.title = j["title"].asString();
    r.kind = j["kind"].asString();
    r.parent = j["parent"].asString();
    r.pair = pairFrom(j["pair"]);
    for (const auto& x : j["receipts"].isArray() ? j["receipts"].asArray() : JsonArray{}) r.receipts.push_back(x.asString());
    r.alias = j["alias"].asString();
    r.status = j["status"].asString();
    r.failure = j["failure"].asString();
    return r;
}

RevisionStore::RevisionStore(fs::path root, StoreOptions options) : root_(std::move(root)), opt_(std::move(options)) {}

Result<std::string> RevisionStore::putArtifact(const std::string& bytes) {
    const std::string sha = sha256Hex(bytes);
    const fs::path f = root_ / "artifacts" / sha;
    std::error_code ec;
    fs::create_directories(f.parent_path(), ec);
    if (!fs::exists(f, ec)) {
        auto w = platform::saveAtomic(f, bytes);
        if (!w.ok()) return w.error();
    }
    if (exper::fileDigest(f) != sha) return Error{"revision.artifact", "artifact does not verify: " + sha};
    return sha;
}

bool RevisionStore::pairOnDisk(const exper::DigestPair& pair) const {
    return exper::fileDigest(root_ / "artifacts" / pair.source) == pair.source &&
           exper::fileDigest(root_ / "artifacts" / pair.midi) == pair.midi;
}

Result<Revision> RevisionStore::addRevision(Revision r) {
    static const std::set<std::string> kinds{"original", "step", "final", "sibling"};
    if (r.title.size() != 3 || !kinds.count(r.kind)) return Error{"revision.invalid", "a revision needs a three-digit title and a kind"};
    if (r.kind == "original" && !r.parent.empty()) return Error{"revision.invalid", "an original has no parent"};
    if (r.kind != "original" && r.parent.empty()) return Error{"revision.invalid", "a derived revision names its parent"};
    if (r.status == "verified") {
        if (!pairOnDisk(r.pair)) return Error{"revision.unverifiable", "an artifact of the pair is missing or changed"};
        if (r.kind != "original") {
            auto parent = revision(r.parent);
            if (!parent.ok() || parent.value().status != "verified" || parent.value().title != r.title)
                return Error{"revision.unverifiable", "the parent is not a verified revision of this title"};
        }
    }
    const Json body = revisionJson(r);
    r.id = digestOf(body);
    Json withId = body;
    withId["id"] = r.id;
    auto w = exper::writeJsonOnce(root_ / "revisions" / (r.id + ".json"), withId);
    if (!w.ok()) return w.error();
    return r;
}

Result<Revision> RevisionStore::revision(const std::string& id) const {
    std::error_code ec;
    const fs::path f = root_ / "revisions" / (id + ".json");
    if (!fs::exists(f, ec)) return Error{"revision.missing", "no revision " + id};
    auto j = readJson(f);
    if (!j.ok()) return Error{"revision.digest", "unreadable revision " + id};
    if (j.value()["id"].asString() != id || digestOf(exper::without(j.value(), "id")) != id)
        return Error{"revision.digest", "revision " + id + " does not verify"};
    Revision r = revisionFrom(j.value());
    r.id = id;
    return r;
}

std::vector<Scanned> RevisionStore::scan() const {
    std::vector<Scanned> out;
    std::error_code ec;
    if (!fs::exists(root_ / "revisions", ec)) return out;
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(root_ / "revisions", ec))
        if (e.path().extension() == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
        Scanned s;
        s.file = pathToUtf8(f.filename());
        const std::string id = pathToUtf8(f.stem());
        auto r = revision(id);
        if (!r.ok()) {
            s.revision.id = id;
            s.reason = r.error().code + ": " + r.error().message;
        } else {
            s.revision = r.value();
            if (r.value().status != "verified") s.reason = r.value().status + ": " + r.value().failure;
            else if (!pairOnDisk(r.value().pair)) s.reason = "artifact missing or changed";
            else s.verified = true;
        }
        out.push_back(std::move(s));
    }
    return out;
}

Status RevisionStore::setTrusted(const std::string& title, const std::string& originalId) {
    auto r = revision(originalId);
    if (!r.ok()) return r.error();
    if (r.value().kind != "original" || r.value().title != title || r.value().status != "verified")
        return Status::fail("revision.trusted", "the trusted pointer takes only a verified original of this title");
    std::error_code ec;
    const fs::path f = root_ / "trusted" / (title + ".json");
    Pointer p;
    p.title = title;
    p.revision = originalId;
    p.pair = r.value().pair;
    p.generation = 1;
    p.verified = true;
    return exper::writeJsonOnce(f, pointerJson(p));  // set once; installation changes are outside this store
}

Result<std::optional<Pointer>> RevisionStore::trusted(const std::string& title) const {
    std::error_code ec;
    const fs::path f = root_ / "trusted" / (title + ".json");
    if (!fs::exists(f, ec)) return std::optional<Pointer>{};
    auto j = readJson(f);
    if (!j.ok()) return j.error();
    return std::optional<Pointer>{pointerFrom(j.value())};
}

Result<std::optional<Pointer>> RevisionStore::pointer(const std::string& title) const {
    std::error_code ec;
    const fs::path f = root_ / "pointers" / (title + ".json");
    if (!fs::exists(f, ec)) return std::optional<Pointer>{};
    auto j = readJson(f);
    if (!j.ok()) return j.error();
    return std::optional<Pointer>{pointerFrom(j.value())};
}

namespace {
// Reads an append-only JSON Lines file; a line that was cut off is ignored. MG-4774: a last line that lacks only its line
// end counts, because the next append ends it.
Result<std::vector<Json>> readJsonLines(const fs::path& f) {
    std::vector<Json> out;
    auto lines = readRecordLines(f);
    if (!lines.ok()) return lines.error();
    for (const auto& line : lines.value())
        if (auto j = Json::parse(line.text); j.ok() && j.value().isObject()) out.push_back(j.value());
    return out;
}
bool lowerHex64(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char ch) { return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'); });
}
}  // namespace

Result<std::vector<Json>> RevisionStore::journal(const std::string& title) const {
    return readJsonLines(root_ / "journal" / (title + ".jsonl"));
}

Result<std::vector<Json>> RevisionStore::corrections(const std::string& title) const {
    return readJsonLines(root_ / "corrections" / (title + ".jsonl"));
}

Result<Json> RevisionStore::recordCorrection(const Correction& c) {
    if (c.title.size() != 3 || !lowerHex64(c.verdictSha256) || c.reason.empty())
        return Error{"revision.correction_invalid", "a correction needs a three-digit title, a verdict sha256 and a reason"};
    auto r = revision(c.revision);
    if (!r.ok() || r.value().title != c.title || r.value().status != "verified" || !pairOnDisk(r.value().pair))
        return Error{"revision.correction_unverified", "the restored result is not a verified revision of this title"};
    Json e = Json::object();
    e["schema"] = "mg.revision.correction/1";
    e["title"] = c.title;
    e["revision"] = c.revision;
    e["pair"] = pairJson(r.value().pair);
    e["verdict_sha256"] = c.verdictSha256;
    e["reason"] = c.reason;
    std::error_code ec;
    fs::create_directories(root_ / "corrections", ec);
    bool already = false;
    // One correction per title (FR-4). MG-4774: checked under the lock that also covers the line.
    auto a = appendRecordLine(root_ / "corrections" / (c.title + ".jsonl"), [&]() -> Result<std::string> {
        auto held = corrections(c.title);
        if (!held.ok()) return held.error();
        if (held.value().empty()) return e.dump();
        const Json first = held.value().front();
        if (first["revision"].asString() != c.revision || first["verdict_sha256"].asString() != c.verdictSha256)
            return Error{"revision.correction_held", "title " + c.title + " already has a correction for revision " +
                                                         first["revision"].asString()};
        already = true;
        e = first;
        return std::string();  // nothing to add
    });
    if (!a.ok()) return a.error();
    Json out = Json::object();
    out["already"] = already;
    out["correction"] = e;
    return out;
}

Status RevisionStore::appendJournal(const std::string& title, const Json& entry) {
    std::error_code ec;
    fs::create_directories(root_ / "journal", ec);
    RecordAppendOptions wait;
    if (opt_.journalUntil)
        wait.lockWait = std::max(std::chrono::milliseconds(0),
                                 std::chrono::duration_cast<std::chrono::milliseconds>(*opt_.journalUntil - std::chrono::steady_clock::now()));
    auto a = appendRecordLine(root_ / "journal" / (title + ".jsonl"), entry.dump(), wait);  // MG-4774
    return a.ok() ? okStatus() : Status(a.error());
}

Status RevisionStore::writePointer(const Pointer& p) { return writeJson(root_ / "pointers" / (p.title + ".json"), pointerJson(p)); }

Status RevisionStore::checkLease(const std::string& title, const std::string& holder) const {
    auto l = exper::readLease(root_, title);
    if (!l.ok()) return l.error();
    if (!l.value() || l.value()->holder != holder || l.value()->released ||
        steadyNow() - l.value()->renewed >= opt_.leaseTtlSeconds)
        return Status::fail("revision.lease", "only the current title owner under a live lease may select");
    return okStatus();
}

Result<Json> RevisionStore::promote(const Promotion& p) {
    auto lease = checkLease(p.title, p.holder);
    if (!lease.ok()) return lease.error();
    auto cur = pointer(p.title);
    if (!cur.ok()) return cur.error();
    auto tr = trusted(p.title);
    if (!tr.ok()) return tr.error();
    if (!tr.value()) return Error{"revision.trusted", "record the trusted original first"};
    const std::int64_t gen = cur.value() ? cur.value()->generation : 0;
    const std::string base = cur.value() ? cur.value()->revision : tr.value()->revision;
    // The transaction is named by what the caller asked for, so a retry finds it after the pointer moved.
    const std::string txn = sha256Hex(p.title + "|" + p.expectedParent + "|" + p.candidate + "|" + std::to_string(p.expectedGeneration));
    // A retry of an already verified transaction never promotes twice.
    auto jr = journal(p.title);
    if (!jr.ok()) return jr.error();
    // It counts as the same transaction only while the pointer still holds it; after a rollback the retry is stale.
    for (const auto& e : jr.value())
        if (e["txn"].asString() == txn && e["phase"].asString() == "verified" && cur.value() &&
            cur.value()->revision == p.candidate && cur.value()->generation == e["generation"].asInt()) {
            Json out = Json::object();
            out["already"] = true;
            out["txn"] = txn;
            return out;
        }
    if (cur.value() && !cur.value()->available) return Error{"revision.unavailable", "the pointer is unavailable: " + cur.value()->error};
    if (gen != p.expectedGeneration)
        return Error{"revision.stale_generation", "expected generation " + std::to_string(p.expectedGeneration) + ", found " + std::to_string(gen)};
    if (base != p.expectedParent) return Error{"revision.stale_parent", "the current revision is not the expected parent"};
    auto cand = revision(p.candidate);
    if (!cand.ok()) return cand.error();
    if (cand.value().status != "verified" || cand.value().title != p.title)
        return Error{"revision.unverifiable", "the candidate is not a verified revision of this title"};
    // Lineage: the candidate descends from the base (a private step may sit between them).
    std::string walk = cand.value().parent;
    bool descends = false;
    for (int guard = 0; guard < 1000 && !walk.empty(); ++guard) {
        if (walk == base) { descends = true; break; }
        auto up = revision(walk);
        if (!up.ok()) return Error{"revision.lineage", "a revision in the lineage does not verify: " + walk};
        walk = up.value().parent;
    }
    if (!descends) return Error{"revision.lineage", "the candidate does not descend from the current revision"};
    if (!pairOnDisk(cand.value().pair)) return Error{"revision.evidence_changed", "the candidate's files no longer match its pair"};
    if (crash("receipts")) return crashed("receipts");
    Json prep = Json::object();
    prep["txn"] = txn;
    prep["phase"] = "prepared";
    prep["prior"] = base;
    prep["prior_generation"] = gen;
    prep["proposed"] = p.candidate;
    auto a = appendJournal(p.title, prep);
    if (!a.ok()) return a.error();
    if (crash("journal")) return crashed("journal");
    Pointer np;
    np.title = p.title;
    np.revision = p.candidate;
    np.prior = base;
    np.txn = txn;
    np.pair = cand.value().pair;
    np.generation = gen + 1;
    np.verified = false;
    auto w = writePointer(np);
    if (!w.ok()) return w.error();
    if (crash("swap")) return crashed("swap");
    auto back = pointer(p.title);
    if (!back.ok() || !back.value() || back.value()->revision != p.candidate || !pairOnDisk(back.value()->pair))
        return Error{"revision.readback", "the selected pair did not read back"};
    if (crash("readback")) return crashed("readback");
    Json ver = Json::object();
    ver["txn"] = txn;
    ver["phase"] = "verified";
    ver["revision"] = p.candidate;
    ver["generation"] = np.generation;
    auto a2 = appendJournal(p.title, ver);
    if (!a2.ok()) return a2.error();
    np.verified = true;
    auto w2 = writePointer(np);
    if (!w2.ok()) return w2.error();
    if (crash("verified")) return crashed("verified");
    Json out = Json::object();
    out["already"] = false;
    out["txn"] = txn;
    out["revision"] = p.candidate;
    out["generation"] = np.generation;
    return out;
}

Result<Json> RevisionStore::rollback(const std::string& title, std::int64_t expectedGeneration, const std::string& holder) {
    auto lease = checkLease(title, holder);
    if (!lease.ok()) return lease.error();
    auto cur = pointer(title);
    if (!cur.ok()) return cur.error();
    if (!cur.value() || cur.value()->prior.empty()) return Error{"revision.no_prior", "nothing to roll back"};
    if (cur.value()->generation != expectedGeneration)
        return Error{"revision.stale_generation", "expected generation " + std::to_string(expectedGeneration)};
    auto prior = revision(cur.value()->prior);
    if (!prior.ok()) return prior.error();
    if (!pairOnDisk(prior.value().pair)) return Error{"revision.evidence_changed", "the prior pair no longer verifies"};
    const std::string txn = sha256Hex("rollback|" + title + "|" + cur.value()->revision + "|" + std::to_string(expectedGeneration));
    Json e = Json::object();
    e["txn"] = txn;
    e["phase"] = "rollback_prepared";
    e["prior"] = cur.value()->revision;
    e["proposed"] = prior.value().id;
    auto a = appendJournal(title, e);
    if (!a.ok()) return a.error();
    Pointer np;
    np.title = title;
    np.revision = prior.value().id;
    np.prior = prior.value().parent.empty() ? std::string() : prior.value().parent;
    // The trusted original as the restored revision has no prior private revision to return to.
    auto tr = trusted(title);
    if (tr.ok() && tr.value() && tr.value()->revision == prior.value().id) np.prior.clear();
    np.txn = txn;
    np.pair = prior.value().pair;
    np.generation = expectedGeneration + 1;
    np.verified = true;
    auto w = writePointer(np);
    if (!w.ok()) return w.error();
    auto back = pointer(title);
    if (!back.ok() || !back.value() || !(back.value()->pair == prior.value().pair))
        return Error{"revision.readback", "the restored pair did not read back"};
    if (crash("rollback_swap")) return crashed("rollback_swap");
    Json v = Json::object();
    v["txn"] = txn;
    v["phase"] = "verified";
    v["revision"] = prior.value().id;
    v["generation"] = np.generation;
    auto a2 = appendJournal(title, v);
    Json out = Json::object();
    if (!a2.ok()) out["journal_incomplete"] = true;  // MG-4916: the selection has changed, so this is no refusal; recover() ends the journal
    out["revision"] = prior.value().id;
    out["generation"] = np.generation;
    out["pair"] = pairJson(np.pair);
    return out;
}

Result<Json> RevisionStore::recover(const std::string& title) {
    auto jr = journal(title);
    if (!jr.ok()) return jr.error();
    auto cur = pointer(title);
    if (!cur.ok()) return cur.error();
    Json out = Json::object();
    if (jr.value().empty()) {
        out["state"] = "none";
        return out;
    }
    // The last transaction decides.
    const Json last = jr.value().back();
    const std::string txn = last["txn"].asString();
    const std::string phase = last["phase"].asString();
    auto trustedId = [&]() {
        auto tr = trusted(title);
        return tr.ok() && tr.value() ? tr.value()->revision : std::string();
    };
    // Restores `revIdIn` (empty: the trusted original, the base before any private selection) with a new generation,
    // so a stale writer is still detected after the pointer returns to earlier bytes.
    auto restore = [&](const std::string& revIdIn, std::int64_t generation, const std::string& state) -> Result<Json> {
        const std::string revId = revIdIn.empty() ? trustedId() : revIdIn;
        auto r = revision(revId);
        if (!r.ok() || !pairOnDisk(r.value().pair)) {
            Pointer un;
            un.title = title;
            un.available = false;
            un.generation = generation;
            un.error = "neither the selected nor the prior pair verifies";
            (void)writePointer(un);
            Json e = Json::object();
            e["txn"] = txn;
            e["phase"] = "unavailable";
            (void)appendJournal(title, e);
            return Error{"revision.unavailable", un.error};
        }
        Pointer np;
        np.title = title;
        np.revision = revId;
        np.pair = r.value().pair;
        np.generation = generation;
        np.verified = true;
        np.txn = txn;
        auto w = writePointer(np);
        if (!w.ok()) return w.error();
        Json e = Json::object();
        e["txn"] = txn;
        e["phase"] = state;
        e["revision"] = revId;
        (void)appendJournal(title, e);
        out["state"] = state;
        out["revision"] = revId;
        return out;
    };
    std::string prepPrior;
    std::int64_t prepGen = 0;
    for (const auto& e : jr.value())
        if (e["txn"].asString() == txn && (e["phase"].asString() == "prepared" || e["phase"].asString() == "rollback_prepared")) {
            prepPrior = e["prior"].asString();
            prepGen = e["prior_generation"].asInt();
        }
    if (phase == "prepared" || phase == "rollback_prepared") {
        const bool swapped = cur.value() && cur.value()->txn == txn;
        if (!swapped) {
            Json e = Json::object();
            e["txn"] = txn;
            e["phase"] = "aborted";
            auto a = appendJournal(title, e);
            if (!a.ok()) return a.error();
            out["state"] = "aborted";
            out["revision"] = cur.value() ? cur.value()->revision : std::string();
            return out;
        }
        // Swapped but never verified: roll back to the prior pair (generation moves on, so a stale writer still
        // fails). A rollback transaction keeps its restored target only when it reads back.
        const std::int64_t g = cur.value()->generation + 1;
        if (phase == "rollback_prepared") {
            auto target = revision(cur.value()->revision);
            if (target.ok() && pairOnDisk(target.value().pair)) return restore(cur.value()->revision, g, "rolled_back");
            return restore(prepPrior, g, "rolled_back");
        }
        (void)prepGen;
        return restore(prepPrior, g, "rolled_back");
    }
    if (phase == "verified" || phase == "rolled_back" || phase == "revalidated_restored" || phase == "kept") {
        if (cur.value() && cur.value()->available && pairOnDisk(cur.value()->pair)) {
            if (!cur.value()->verified) {
                Pointer np = *cur.value();
                np.verified = true;
                auto w = writePointer(np);
                if (!w.ok()) return w.error();
            }
            out["state"] = "kept";
            out["revision"] = cur.value()->revision;
            return out;
        }
        // The verified commit failed revalidation: restore its prior or report the pointer unavailable.
        const std::int64_t g = cur.value() ? cur.value()->generation + 1 : 1;
        return restore(cur.value() ? cur.value()->prior : prepPrior, g, "revalidated_restored");
    }
    out["state"] = phase;
    out["revision"] = cur.value() ? cur.value()->revision : std::string();
    return out;
}

}  // namespace mg::rev
