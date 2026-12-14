// See archive.h (phase 2 wave 0, owner decision 97).
#include "archive.h"

#include "clock.h"
#include "commands.h"
#include "mgid.h"
#include "output.h"
#include "process.h"
#include "pyfmt.h"
#include "validate.h"

#include <algorithm>
#include <cstdio>
#include <set>

namespace mgledger {

namespace {

constexpr int kMaxChain = 32;
constexpr long long kBaselineLast = 136;  // MG-001..MG-136 are guarded by the baseline digest (mg_ledger baseline check)
constexpr const char* kFreezeId = "MG-769";  // tools/evidence/build_record.cpp reads its predecessors field

const std::set<std::string> kStubKeys = {"id", "name", "kind", "state", "source_revision"};

bool isHex40(const std::string& s) {
    return s.size() == 40 &&
           std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::string strOf(const Value& o, const char* k) {
    const Value* v = o.isObject() ? o.find(k) : nullptr;
    return v && v->isString() ? v->text : std::string();
}

bool safeRelPath(const std::string& p) {
    if (p.empty() || p.front() == '/' || p.find('\\') != std::string::npos || p.find(':') != std::string::npos)
        return false;
    size_t a = 0;
    for (;;) {
        size_t b = p.find('/', a);
        std::string part = p.substr(a, b == std::string::npos ? std::string::npos : b - a);
        if (part.empty() || part == "." || part == "..") return false;
        if (b == std::string::npos) return true;
        a = b + 1;
    }
}

std::string trimNl(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

std::optional<std::string> resolveCommit(const fs::path& root, const std::string& rev) {
    if (rev.empty() || rev.front() == '-') return std::nullopt;
    ProcessResult r = runGit(root, {"rev-parse", "--verify", "--quiet", rev + "^{commit}"});
    std::string sha = trimNl(r.out);
    if (r.rc != 0 || !isHex40(sha)) return std::nullopt;
    return sha;
}

bool isAncestorOfHead(const fs::path& root, const std::string& commit) {
    return runGit(root, {"merge-base", "--is-ancestor", commit, "HEAD"}).rc == 0;
}

std::string canon(const Value& v) { return dumpIndent2(v); }

std::string head10(const std::string& s) { return s.substr(0, 10); }

}  // namespace

bool isArchivedRow(const Value& f) {
    const Value* k = f.isObject() ? f.find("kind") : nullptr;
    return k && k->isString() && k->text == kArchivedKind;
}

std::optional<ArchiveSource> archiveSource(const Value& doc, std::string* why) {
    const Value* a = doc.isObject() ? doc.find(kArchivedFromKey) : nullptr;
    if (!a) return std::nullopt;
    ArchiveSource s{strOf(*a, "commit"), strOf(*a, "path")};
    if (!a->isObject() || !isHex40(s.commit) || !safeRelPath(s.path) || a->obj.size() != 2) {
        if (why)
            *why = std::string(kArchivedFromKey) +
                   " must be {\"commit\": <40-character commit id>, \"path\": <repository-relative ledger path>}";
        return std::nullopt;
    }
    return s;
}

const Value* ArchiveResolver::ledgerAt(const ArchiveSource& src, std::string& why) {
    const std::string key = src.commit + ":" + src.path;
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        std::shared_ptr<Value> v;
        ProcessResult r = runGit(root_, {"show", key});
        if (r.rc == 0) {
            try {
                v = std::make_shared<Value>(parse(r.out));
                if (!v->isObject()) v.reset();
            } catch (const std::exception&) {
                v.reset();
            }
        }
        it = cache_.emplace(key, v).first;
    }
    if (!it->second) why = "no ledger at " + head10(src.commit) + ":" + src.path;
    return it->second.get();
}

std::optional<Value> ArchiveResolver::fullRow(const ArchiveSource& start, const std::string& id, std::string& why) {
    ArchiveSource src = start;
    for (int step = 0; step < kMaxChain; ++step) {
        const Value* led = ledgerAt(src, why);
        if (!led) return std::nullopt;
        const Value* feats = led->find("features");
        const Value* row = nullptr;
        int n = 0;
        if (feats && feats->isArray())
            for (const Value& f : feats->arr)
                if (strOf(f, "id") == id) {
                    ++n;
                    if (!row) row = &f;
                }
        if (n == 0) {
            why = id + " is not in the ledger at " + head10(src.commit);
            return std::nullopt;
        }
        if (n > 1) {
            why = id + " is used by " + std::to_string(n) + " rows in the ledger at " + head10(src.commit) +
                  " (an id is never reused)";
            return std::nullopt;
        }
        if (!isArchivedRow(*row)) return *row;
        std::string w;
        auto next = archiveSource(*led, &w);
        if (!next) {
            why = id + " is archived at " + head10(src.commit) + " without a usable " + kArchivedFromKey +
                  (w.empty() ? std::string() : " (" + w + ")");
            return std::nullopt;
        }
        src = *next;
    }
    why = id + ": more than " + std::to_string(kMaxChain) + " archived_from steps";
    return std::nullopt;
}

bool hasArchivedRows(const Value& doc) {
    const Value* feats = doc.isObject() ? doc.find("features") : nullptr;
    return feats && feats->isArray() &&
           std::any_of(feats->arr.begin(), feats->arr.end(), [](const Value& f) { return isArchivedRow(f); });
}

std::vector<Value> resolvedFeatures(const Value& doc, const fs::path& root) {
    std::vector<Value> out;
    const Value* feats = doc.isObject() ? doc.find("features") : nullptr;
    if (!feats || !feats->isArray()) return out;
    out = feats->arr;
    if (!hasArchivedRows(doc)) return out;
    auto src = archiveSource(doc);
    if (!src) return out;
    ArchiveResolver res(root);
    for (Value& f : out) {
        if (!isArchivedRow(f)) continue;
        std::string why;
        if (auto full = res.fullRow(*src, strOf(f, "id"), why)) f = *full;
    }
    return out;
}

Value makeArchivedStub(const Value& full) {
    Value s;
    s.kind = Value::Kind::Object;
    for (const char* k : {"id", "name"})
        if (const Value* v = full.find(k)) s.set(k, *v);
    s.set("kind", Value::str(kArchivedKind));
    s.set("state", Value::str("pass"));
    if (const Value* v = full.find("source_revision")) s.set("source_revision", *v);
    return s;
}

// The mismatch between a stub and the full row it stands for ("" when they agree).
static std::string stubMismatch(const Value& stub, const Value& full) {
    std::vector<std::string> bad;
    if (strOf(full, "state") != "pass") bad.push_back("state " + (strOf(full, "state").empty() ? std::string("?") : strOf(full, "state")) + " at the parent, not pass");
    if (strOf(full, "source_revision") != strOf(stub, "source_revision")) bad.push_back("source_revision differs");
    const Value* n1 = stub.find("name");
    const Value* n2 = full.find("name");
    if (!n1 || !n2 || canon(*n1) != canon(*n2)) bad.push_back("name differs");
    std::string s;
    for (const auto& b : bad) s += (s.empty() ? "" : ", ") + b;
    return s;
}

std::vector<std::string> archivedRowProblems(const Value& doc, const fs::path& root, bool haveGit) {
    std::vector<std::string> errs;
    const Value* feats = doc.isObject() ? doc.find("features") : nullptr;
    if (!feats || !feats->isArray()) return errs;
    std::map<std::string, int> uses;
    for (const Value& f : feats->arr) uses[strOf(f, "id")]++;
    std::vector<const Value*> stubs;
    for (const Value& f : feats->arr) {
        if (!f.isObject() || !f.find("kind")) continue;
        const std::string id = strOf(f, "id");
        if (!isArchivedRow(f)) {
            errs.push_back(id + ": unknown row kind " + pyStr(*f.find("kind")) + " (only \"archived\" is a row kind)");
            continue;
        }
        bool ok = true;
        for (const Member& m : f.obj)
            if (!kStubKeys.count(m.key)) {
                errs.push_back(id + ": archived row carries " + m.key +
                               " (a stub holds exactly id, name, kind, state and source_revision)");
                ok = false;
            }
        for (const char* k : {"id", "name", "source_revision"})
            if (!f.find(k) || !f.find(k)->isString()) {
                errs.push_back(id + ": archived row without a string " + k);
                ok = false;
            }
        if (strOf(f, "state") != "pass") {
            errs.push_back(id + ": archived row state must be pass (only a verified pass is archived)");
            ok = false;
        }
        if (!isHex40(strOf(f, "source_revision"))) {
            errs.push_back(id + ": archived row source_revision must be a 40-character commit id");
            ok = false;
        }
        if (uses[id] > 1) {
            errs.push_back(id + ": archived id is used by " + std::to_string(uses[id]) + " rows (an id is never reused)");
            ok = false;
        }
        if (ok) stubs.push_back(&f);
    }
    std::string why;
    auto src = archiveSource(doc, &why);
    if (!why.empty()) errs.push_back(why);
    const bool anyStub = std::any_of(feats->arr.begin(), feats->arr.end(), [](const Value& f) { return isArchivedRow(f); });
    if (!anyStub) return errs;
    if (!src) {
        if (why.empty()) errs.push_back("archived rows without archived_from (the pre-compaction ledger commit and path)");
        return errs;
    }
    if (!haveGit) {
        errs.push_back("archived rows cannot be verified without git (archived_from " + head10(src->commit) + ")");
        return errs;
    }
    if (!resolveCommit(root, src->commit)) {
        errs.push_back("archived_from commit " + src->commit + " does not exist");
        return errs;
    }
    if (!isAncestorOfHead(root, src->commit)) {
        errs.push_back("archived_from commit " + head10(src->commit) + " is not an ancestor of HEAD");
        return errs;
    }
    ArchiveResolver res(root);
    if (!res.ledgerAt(*src, why)) {
        errs.push_back("archived_from: " + why);
        return errs;
    }
    // Hardening (reader L1): a stub whose id is a full row that is not a pass in the committed ledger at HEAD (same path)
    // was reopened there; archiving it again would hide the open work. One extra `git show` when HEAD differs from the
    // pointer commit; skipped when HEAD has no ledger at that path.
    const Value* headLedger = nullptr;
    std::map<std::string, std::string> headState;  // id -> state of a full row at HEAD
    if (auto head = resolveCommit(root, "HEAD"); head && *head != src->commit) {
        std::string w;
        headLedger = res.ledgerAt(ArchiveSource{*head, src->path}, w);
        if (const Value* hf = headLedger ? headLedger->find("features") : nullptr; hf && hf->isArray())
            for (const Value& f : hf->arr)
                if (!isArchivedRow(f)) headState[strOf(f, "id")] = strOf(f, "state");
    }
    for (const Value* s : stubs) {
        const std::string id = strOf(*s, "id");
        if (auto it = headState.find(id); it != headState.end() && it->second != "pass") {
            errs.push_back(id + ": archived row, but the committed ledger at HEAD holds it as " +
                           (it->second.empty() ? std::string("?") : it->second) +
                           " (a reopened feature is never archived again)");
            continue;
        }
        std::string w;
        auto full = res.fullRow(*src, id, w);
        if (!full) {
            errs.push_back(id + ": archived row cannot be verified (" + w + "; fabricated stub)");
            continue;
        }
        std::string m = stubMismatch(*s, *full);
        if (!m.empty())
            errs.push_back(id + ": archived row does not match its full row at " + head10(src->commit) + " (" + m +
                           "; fabricated or mismatched stub)");
    }
    return errs;
}

std::string restoreArchivedRow(const fs::path& root, Value& doc, const std::string& id) {
    Value* feats = doc.isObject() ? doc.find("features") : nullptr;
    if (!feats || !feats->isArray()) return "the ledger has no features list";
    Value* row = nullptr;
    for (Value& f : feats->arr)
        if (strOf(f, "id") == id) row = &f;
    if (!row) return id + " is not in the ledger";
    if (!isArchivedRow(*row)) return id + " is not an archived row";
    std::string why;
    auto src = archiveSource(doc, &why);
    if (!src) return why.empty() ? std::string("the ledger has no archived_from") : why;
    ArchiveResolver res(root);
    auto full = res.fullRow(*src, id, why);
    if (!full) return why;
    std::string m = stubMismatch(*row, *full);
    if (!m.empty()) return id + ": the stub does not match its full row (" + m + ")";
    *row = *full;
    return {};
}

// ---- compact ----------------------------------------------------------------------------------------------------

namespace {

struct CompactOpts {
    std::string parent, path;
    std::set<std::string> keep;
    bool dryRun = false;
};

int compactUsage(const std::string& why) {
    std::fflush(stdout);
    std::fprintf(stderr,
                 "mg_ledger compact: %s\nusage: mg_ledger [--root DIR] compact --parent REV [--path P] [--keep ID]... "
                 "[--dry-run]\n",
                 why.c_str());
    return 2;
}

std::optional<std::string> ledgerRelPath(const Paths& P) {
    std::error_code ec;
    const fs::path r = fs::weakly_canonical(P.root, ec);
    const fs::path l = fs::weakly_canonical(fs::absolute(P.ledger, ec), ec);
    if (ec) return std::nullopt;
    std::string g;
    for (char c : pathToUtf8(l.lexically_relative(r))) g += (c == '\\') ? '/' : c;
    if (!safeRelPath(g)) return std::nullopt;
    return g;
}

// open predecessor sets and blocked states of the rows that are not pass, in order
std::vector<std::string> openView(const Value& doc) {
    std::vector<std::string> out;
    const Value* feats = doc.find("features");
    if (!feats || !feats->isArray()) return out;
    std::map<std::string, std::string> stateOf;
    for (const Value& f : feats->arr) stateOf[strOf(f, "id")] = strOf(f, "state");
    for (const Value& f : feats->arr) {
        if (strOf(f, "state") == "pass") continue;
        std::string line = strOf(f, "id") + " " + strOf(f, "state") + " blocker=" + strOf(f, "blocker") + " open=";
        if (const Value* p = f.find("predecessors"); p && p->isArray())
            for (const Value& x : p->arr) {
                const std::string id = x.isString() ? x.text : canon(x);
                auto it = stateOf.find(id);
                if (it == stateOf.end() || it->second != "pass") line += id + ",";
            }
        out.push_back(line);
    }
    return out;
}

std::set<std::string> edgeView(const Value& doc, const std::set<std::string>& skipFrom) {
    std::set<std::string> out;
    const Value* feats = doc.find("features");
    if (!feats) return out;
    for (const auto& e : laterIdEdges(*feats))
        if (!skipFrom.count(e.from)) out.insert(e.from + "->" + e.to + (e.enforced ? " enforced" : " not enforced"));
    return out;
}

std::vector<std::string> idView(const Value& doc) {
    std::vector<std::string> out;
    if (const Value* feats = doc.find("features"); feats && feats->isArray())
        for (const Value& f : feats->arr) out.push_back(strOf(f, "id"));
    return out;
}

}  // namespace

int cmdCompact(const Paths& P, const std::vector<std::string>& rest) {
    CompactOpts o;
    for (size_t i = 0; i < rest.size(); ++i) {
        const std::string& a = rest[i];
        if (a == "--dry-run") {
            o.dryRun = true;
        } else if (a == "--parent" || a == "--path" || a == "--keep") {
            if (i + 1 >= rest.size()) return compactUsage("argument " + a + ": expected one argument");
            const std::string& v = rest[++i];
            if (a == "--parent") o.parent = v;
            else if (a == "--path") o.path = v;
            else o.keep.insert(v);
        } else {
            return compactUsage("unrecognized argument " + a);
        }
    }
    if (o.parent.empty()) return compactUsage("--parent REV is required (the commit whose ledger holds the full rows)");
    if (o.path.empty()) {
        auto rel = ledgerRelPath(P);
        if (!rel) return compactUsage("the ledger is not inside the repository; give --path");
        o.path = *rel;
    }
    if (!safeRelPath(o.path)) return compactUsage("--path must be a repository-relative path without '..'");
    auto parent = resolveCommit(P.root, o.parent);
    if (!parent) return compactUsage("--parent " + o.parent + " does not resolve to a commit");
    if (!isAncestorOfHead(P.root, *parent))
        return compactUsage("--parent " + head10(*parent) + " is not HEAD or an ancestor of it");
    const ArchiveSource src{*parent, o.path};

    if (!o.dryRun) holdLedgerLock(P.ledger);
    LoadedLedger L = loadLedger(P.ledger);
    const Value before = L.doc;
    ArchiveResolver res(P.root);
    std::string why;
    const Value* parentLedger = res.ledgerAt(src, why);
    if (!parentLedger) return compactUsage(why);
    Value* feats = L.doc.find("features");
    if (!feats || !feats->isArray()) return compactUsage("the ledger has no features list");

    // protected rows stay full: the freeze record and its predecessors (evidence-build reader), the baseline-digest
    // records, and every --keep id
    {  // reader L5: every --keep id must be a ledger id (a typo would otherwise archive the row it meant to keep)
        std::set<std::string> ids;
        for (const Value& f : feats->arr) ids.insert(strOf(f, "id"));
        for (const std::string& k : o.keep)
            if (!ids.count(k)) return compactUsage("--keep " + k + " is not a ledger id");
    }
    std::set<std::string> keep = o.keep;
    for (const Value& f : feats->arr)
        if (strOf(f, "id") == kFreezeId) {
            keep.insert(kFreezeId);
            if (const Value* p = f.find("predecessors"); p && p->isArray())
                for (const Value& x : p->arr)
                    if (x.isString()) keep.insert(x.text);
        }

    // the stubs already present must resolve through the new parent
    std::vector<std::string> refusals;
    for (const Value& f : feats->arr) {
        if (!isArchivedRow(f)) continue;
        std::string w;
        auto full = res.fullRow(src, strOf(f, "id"), w);
        if (!full) refusals.push_back(strOf(f, "id") + ": existing stub does not resolve through " + head10(*parent) + " (" + w + ")");
        else if (std::string m = stubMismatch(f, *full); !m.empty())
            refusals.push_back(strOf(f, "id") + ": existing stub does not match its full row (" + m + ")");
    }

    std::map<std::string, Value> originals;
    long long nProtected = 0, nDiffers = 0, nAlready = 0;
    std::vector<std::string> keptLines;
    for (Value& f : feats->arr) {
        if (isArchivedRow(f)) {
            ++nAlready;
            continue;
        }
        if (strOf(f, "state") != "pass") continue;
        const std::string id = strOf(f, "id");
        const auto num = mgid::number(id);
        if (keep.count(id) || (num && *num <= kBaselineLast)) {
            ++nProtected;
            continue;
        }
        std::string reason;
        if (!isHex40(strOf(f, "source_revision"))) reason = "source_revision is not a 40-character commit id";
        else if (!f.find("name") || !f.find("name")->isString()) reason = "no string name";
        else if (f.find("kind")) reason = "carries a kind field";
        std::optional<Value> atParent;
        if (reason.empty()) {
            int n = 0;
            if (const Value* pf = parentLedger->find("features"); pf && pf->isArray())
                for (const Value& x : pf->arr)
                    if (strOf(x, "id") == id) {
                        ++n;
                        atParent = x;
                    }
            if (n == 0) reason = "not in the ledger at " + head10(*parent);
            else if (n > 1) reason = "used by " + std::to_string(n) + " rows at " + head10(*parent);
            else if (canon(*atParent) != canon(f)) reason = "differs from its row at " + head10(*parent);
        }
        if (!reason.empty()) {
            ++nDiffers;
            keptLines.push_back("kept full " + id + ": " + reason);
            continue;
        }
        originals.emplace(id, f);
        f = makeArchivedStub(f);
    }
    {
        Value a;
        a.kind = Value::Kind::Object;
        a.set("commit", Value::str(src.commit));
        a.set("path", Value::str(src.path));
        L.doc.set(kArchivedFromKey, std::move(a));
    }

    // before/after comparison
    std::vector<std::string> fails = refusals;
    const bool sameIds = idView(before) == idView(L.doc);
    if (!sameIds) fails.push_back("ids or their order changed");
    const bool sameOpen = openView(before) == openView(L.doc);
    if (!sameOpen) fails.push_back("open predecessor sets or blocked states changed");
    std::set<std::string> converted;
    for (const auto& kv : originals) converted.insert(kv.first);
    const bool sameEdges = edgeView(before, converted) == edgeView(L.doc, converted);
    if (!sameEdges) fails.push_back("later-id ordering edges of the remaining rows changed (keep the rows on their paths full)");
    long long lookups = 0;
    for (const auto& [id, full] : originals) {
        std::string w;
        auto got = res.fullRow(src, id, w);
        if (!got || canon(*got) != canon(full)) fails.push_back(id + ": evidence lookup through archived_from fails" + (w.empty() ? std::string() : " (" + w + ")"));
        else ++lookups;
    }
    const std::vector<std::string> errBefore = validateLedger(before, P);
    const std::vector<std::string> errAfter = validateLedger(L.doc, P);
    const std::set<std::string> eb(errBefore.begin(), errBefore.end());
    long long newErrs = 0;
    for (const auto& e : errAfter)
        if (!eb.count(e)) {
            ++newErrs;
            fails.push_back("new validator violation: " + e);
        }

    for (const auto& l : keptLines) printLine(l);
    printLine("compact: " + std::to_string(originals.size()) + " pass rows to archive, " + std::to_string(nAlready) +
              " already archived, " + std::to_string(nProtected) + " protected pass rows kept full, " +
              std::to_string(nDiffers) + " pass rows kept full (not verifiable at the parent), parent " +
              head10(src.commit) + ":" + src.path);
    printLine(std::string("compare: same ids and order: ") + (sameIds ? "yes" : "NO") + " (" +
              std::to_string(idView(L.doc).size()) + ")");
    printLine(std::string("compare: same open predecessor sets and blocked states: ") + (sameOpen ? "yes" : "NO") +
              " (" + std::to_string(openView(L.doc).size()) + " open rows)");
    printLine(std::string("compare: same later-id ordering of the remaining rows: ") + (sameEdges ? "yes" : "NO"));
    printLine("compare: evidence lookup through archived_from: " + std::to_string(lookups) + "/" +
              std::to_string(originals.size()));
    printLine("compare: validator violations before " + std::to_string(errBefore.size()) + ", after " +
              std::to_string(errAfter.size()) + ", new " + std::to_string(newErrs));
    if (!fails.empty()) {
        for (const auto& f : fails) printLine("REFUSED " + f);
        printLine("compact: refused (" + std::to_string(fails.size()) + " problems); nothing written");
        return 1;
    }
    if (o.dryRun) {
        printLine("compact: dry run OK; nothing written");
        return 0;
    }
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    printLine("compact: wrote " + std::to_string(originals.size()) + " archived rows");
    return 0;
}

int cmdRestore(const Paths& P, const std::vector<std::string>& rest) {
    if (rest.size() != 1 || rest[0].rfind("--", 0) == 0) {
        std::fflush(stdout);
        std::fprintf(stderr, "mg_ledger restore: expected one feature id\nusage: mg_ledger [--root DIR] restore ID\n");
        return 2;
    }
    holdLedgerLock(P.ledger);
    LoadedLedger L = loadLedger(P.ledger);
    const std::string why = restoreArchivedRow(P.root, L.doc, rest[0]);
    if (!why.empty()) {
        printLine("REFUSED " + rest[0] + ": " + why);
        return 1;
    }
    saveLedger(P.ledger, L.doc, L.crlf, nowIso());
    auto src = archiveSource(L.doc);
    printLine("restored " + rest[0] + " from " + (src ? head10(src->commit) + ":" + src->path : std::string("?")));
    return 0;
}

}  // namespace mgledger
