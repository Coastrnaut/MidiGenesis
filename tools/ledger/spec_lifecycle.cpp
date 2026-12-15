// See spec_lifecycle.h (MG-1086).
#include "spec_lifecycle.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>
#include <set>

#include "archive.h"
#include "json.h"
#include "output.h"
#include "process.h"
#include "pyfmt.h"
#include "sha256.h"
#include "spec_history.h"
#include "text.h"

namespace mgledger {
namespace {

constexpr const char* kPlanSchema = "mg.r8.spec_deletion_plan/1";
constexpr const char* kAuthSchema = "mg.r8.spec_retirement_authorization/1";
constexpr const char* kLedgerRel = ".autonomy/ledger.json";

ProcessResult lgit(const fs::path& repo, std::vector<std::string> args) {
    // no transport of any kind; pathspecs are literal (no glob, no magic) for every command
    args.insert(args.begin(), {"-c", "protocol.allow=never", "--literal-pathspecs"});
    return runGit(repo, args);
}

std::string trimEnd(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

std::vector<std::string> splitOn(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else if (!(sep == '\n' && c == '\r')) {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool isHex(const std::string& s, size_t n) {
    return s.size() == n && std::all_of(s.begin(), s.end(), [](char c) {
               return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
           });
}

std::string folderOf(std::string p) {
    while (!p.empty() && p.back() == '/') p.pop_back();
    return p;
}

int usageErr(const std::string& why) {
    std::fflush(stdout);
    std::fprintf(stderr, "mg_ledger spec-lifecycle: %s\n", why.c_str());
    return 2;
}

int unauthorized(const std::string& why) {
    printLine("SPEC_DELETE_UNAUTHORIZED " + why);
    printLine("spec lifecycle apply: refused, nothing changed (deletion needs a committed owner authorization record "
              "naming this exact plan)");
    return 3;
}

struct Opts {
    std::vector<std::string> pos;
    std::map<std::string, std::vector<std::string>> val;
    std::string one(const std::string& k) const {
        auto it = val.find(k);
        return it == val.end() || it->second.empty() ? std::string() : it->second.back();
    }
    bool has(const std::string& k) const { return val.count(k) != 0; }
};

std::optional<Opts> parseOpts(const std::vector<std::string>& rest, const std::set<std::string>& names,
                              const std::set<std::string>& repeatable, std::string& why) {
    Opts o;
    for (size_t i = 1; i < rest.size(); ++i) {
        const std::string& a = rest[i];
        if (a.rfind("--", 0) != 0) {
            o.pos.push_back(a);
            continue;
        }
        std::string name = a, v;
        const size_t eq = a.find('=');
        if (eq != std::string::npos) {
            name = a.substr(0, eq);
            v = a.substr(eq + 1);
        } else if (i + 1 < rest.size()) {
            v = rest[++i];
        } else {
            why = "argument " + a + ": expected one argument";
            return std::nullopt;
        }
        if (!names.count(name)) {
            why = "unrecognized argument " + name;
            return std::nullopt;
        }
        if (o.val.count(name) && !repeatable.count(name)) {
            why = "argument " + name + " given twice";
            return std::nullopt;
        }
        o.val[name].push_back(v);
    }
    if (!o.pos.empty()) {
        why = "unexpected argument " + o.pos[0];
        return std::nullopt;
    }
    return o;
}

std::optional<std::string> resolveCommit(const fs::path& repo, const std::string& rev) {
    ProcessResult r = lgit(repo, {"rev-parse", "--verify", "--quiet", rev + "^{commit}"});
    std::string sha = trimEnd(r.out);
    if (r.rc != 0 || !isHex(sha, 40)) return std::nullopt;
    return sha;
}

// Repository-relative '/' path of `file` when it lies inside `repo`, else nullopt.
std::optional<std::string> relInside(const fs::path& repo, const std::string& file) {
    std::error_code ec;
    const fs::path r = fs::weakly_canonical(repo, ec);
    if (ec) return std::nullopt;
    const fs::path f = fs::weakly_canonical(fs::absolute(pathFromUtf8(file), ec), ec);
    if (ec) return std::nullopt;
    const fs::path rel = f.lexically_relative(r);
    if (rel.empty()) return std::nullopt;
    std::string g;
    for (char c : pathToUtf8(rel)) g +=(c == '\\') ? '/' : c;
    if (g.empty() || g == "." || g.rfind("..", 0) == 0) return std::nullopt;
    return g;
}

std::optional<SpecCitationFile> loadCitations(const std::string& file, std::string& why) {
    auto bytes = readFileBytes(pathFromUtf8(file));
    if (!bytes) {
        why = "cannot read citation file " + file;
        return std::nullopt;
    }
    SpecCitationFile f;
    if (!parseSpecCitations(*bytes, f, why)) return std::nullopt;
    return f;
}

const SpecCitation* citationFor(const SpecCitationFile& f, const std::string& id) {
    const SpecCitation* found = nullptr;
    for (const SpecCitation& c : f.citations)
        if (c.id == id) found = &c;  // the last one wins, as a reader of the file sees it
    return found;
}

// path -> blob id of every file under `folder` in commit `rev`
std::map<std::string, std::string> treeFiles(const fs::path& repo, const std::string& rev, const std::string& folder) {
    std::map<std::string, std::string> out;
    ProcessResult ls = lgit(repo, {"ls-tree", "-r", "-z", "--full-tree", rev, "--", folder + "/"});
    if (ls.rc != 0) return out;
    for (const std::string& entry : splitOn(ls.out, '\0')) {
        const size_t tab = entry.find('\t');
        if (tab == std::string::npos) continue;
        const std::vector<std::string> head = splitOn(entry.substr(0, tab), ' ');
        const std::string path = entry.substr(tab + 1);
        if (head.size() != 3 || path.rfind(folder + "/", 0) != 0) continue;
        out[path] = head[1] == "blob" ? head[2] : std::string();  // a submodule or link is never a record
    }
    return out;
}

std::optional<std::string> blobSha(const fs::path& repo, const std::string& blob) {
    if (blob.empty()) return std::nullopt;
    ProcessResult r = lgit(repo, {"cat-file", "blob", blob});
    if (r.rc != 0) return std::nullopt;
    return sha256Hex(r.out);
}

// MG-1003 verification of one citation at `head`: commit present, ancestor, every record present with its digest.
bool citationVerifies(const fs::path& repo, const SpecCitation& c, const std::string& head) {
    if (lgit(repo, {"cat-file", "-e", c.commit + "^{commit}"}).rc != 0) return false;
    if (lgit(repo, {"merge-base", "--is-ancestor", c.commit, head}).rc != 0) return false;
    for (const SpecRecordRef& r : c.records) {
        ProcessResult b = lgit(repo, {"cat-file", "blob", c.commit + ":" + c.path + "/" + r.file});
        if (b.rc != 0 || sha256Hex(b.out) != r.sha256) return false;
    }
    return true;
}

struct LedgerFeature {
    std::string id;
    std::string folder;
};

std::vector<LedgerFeature> ledgerFeatures(const Paths& P) {
    LoadedLedger L = loadLedger(P.ledger);
    std::vector<LedgerFeature> out;
    const Value* feats = L.doc.find("features");
    if (!feats || !feats->isArray()) throw PythonError("TypeError: features is not a list");
    // owner decision 97: an archived row is read as its full row at archived_from, so its folder keeps its lifecycle
    for (const Value& f : resolvedFeatures(L.doc, P.root)) {
        const Value* id = f.find("id");
        const Value* sp = f.find("spec_path");
        if (!id || !id->isString() || !sp || !sp->isString() || sp->text.empty()) continue;
        out.push_back({id->text, folderOf(sp->text)});
    }
    return out;
}

// ---- status ---------------------------------------------------------------------------------------------------------

int doStatus(const Paths& P, const Opts& o) {
    const fs::path repo = P.root;
    if (!o.has("--citations")) return usageErr("status: --citations FILE is required");
    std::string why;
    auto cf = loadCitations(o.one("--citations"), why);
    if (!cf) return usageErr(why);
    const std::string rev = o.has("--rev") ? o.one("--rev") : "HEAD";
    auto head = resolveCommit(repo, rev);
    if (!head) return usageErr("revision '" + rev + "' does not resolve to a commit");
    long long n[4] = {0, 0, 0, 0};
    static const char* const kNames[4] = {"active", "cited", "retired", "blocked"};
    for (const LedgerFeature& lf : ledgerFeatures(P)) {
        const SpecCitation* c = citationFor(*cf, lf.id);
        const bool verifies = c && c->path == lf.folder && citationVerifies(repo, *c, *head);
        const auto files = treeFiles(repo, *head, lf.folder);
        int state;
        if (!files.empty()) {
            bool same = verifies && files.size() == c->records.size();
            if (same) {
                for (const SpecRecordRef& r : c->records) {
                    auto it = files.find(lf.folder + "/" + r.file);
                    if (it == files.end() || blobSha(repo, it->second) != std::optional<std::string>(r.sha256)) {
                        same = false;
                        break;
                    }
                }
            }
            state = same ? 1 : 0;
        } else {
            state = verifies ? 2 : 3;
        }
        ++n[state];
        printLine(std::string(kNames[state]) + " " + lf.id + " " + lf.folder);
    }
    printLine("spec lifecycle: " + std::to_string(n[0]) + " active, " + std::to_string(n[1]) + " cited, " +
              std::to_string(n[2]) + " retired, " + std::to_string(n[3]) + " blocked");
    return n[3] > 0 ? 1 : 0;
}

// ---- plan -----------------------------------------------------------------------------------------------------------

struct PlanFile {
    std::string id, path, sha256;
};
struct Plan {
    std::string head;
    std::vector<std::string> features;
    std::vector<PlanFile> files;
};

std::string formatPlan(const Plan& p) {
    Value doc;
    doc.kind = Value::Kind::Object;
    doc.set("schema", Value::str(kPlanSchema));
    doc.set("head", Value::str(p.head));
    Value feats;
    feats.kind = Value::Kind::Array;
    for (const std::string& f : p.features) feats.arr.push_back(Value::str(f));
    doc.set("features", std::move(feats));
    Value files;
    files.kind = Value::Kind::Array;
    for (const PlanFile& f : p.files) {
        Value o;
        o.kind = Value::Kind::Object;
        o.set("id", Value::str(f.id));
        o.set("path", Value::str(f.path));
        o.set("sha256", Value::str(f.sha256));
        files.arr.push_back(std::move(o));
    }
    doc.set("files", std::move(files));
    return dumpIndent2(doc) + "\n";
}

bool safePlanPath(const std::string& p) {
    if (p.rfind("specs/", 0) != 0 || p.back() == '/' || p.find('\\') != std::string::npos) return false;
    for (const std::string& part : splitOn(p, '/'))
        if (part == ".." || part == ".") return false;
    return p.find("//") == std::string::npos && splitOn(p, '/').size() >= 3;  // specs/<folder>/<file>
}

bool parsePlan(const std::string& text, Plan& out, std::string& why) {
    Value doc;
    try {
        doc = parse(text);
    } catch (const std::exception& e) {
        why = std::string("plan file is not JSON: ") + e.what();
        return false;
    }
    auto str = [](const Value* v) -> std::optional<std::string> {
        if (!v || !v->isString()) return std::nullopt;
        return v->text;
    };
    if (!doc.isObject() || str(doc.find("schema")) != std::optional<std::string>(kPlanSchema)) {
        why = std::string("plan file schema must be ") + kPlanSchema;
        return false;
    }
    auto head = str(doc.find("head"));
    if (!head || !isHex(*head, 40)) {
        why = "plan head must be a full commit id";
        return false;
    }
    out.head = *head;
    const Value* feats = doc.find("features");
    if (!feats || !feats->isArray() || feats->arr.empty()) {
        why = "plan needs a non-empty features array";
        return false;
    }
    for (const Value& f : feats->arr) {
        if (!f.isString() || f.text.empty()) {
            why = "plan features must be non-empty strings";
            return false;
        }
        out.features.push_back(f.text);
    }
    if (!std::is_sorted(out.features.begin(), out.features.end()) ||
        std::adjacent_find(out.features.begin(), out.features.end()) != out.features.end()) {
        why = "plan features must be sorted and unique";
        return false;
    }
    const std::set<std::string> featSet(out.features.begin(), out.features.end());
    const Value* files = doc.find("files");
    if (!files || !files->isArray() || files->arr.empty()) {
        why = "plan needs a non-empty files array";
        return false;
    }
    for (size_t i = 0; i < files->arr.size(); ++i) {
        const Value& v = files->arr[i];
        auto id = str(v.find("id"));
        auto path = str(v.find("path"));
        auto sha = str(v.find("sha256"));
        if (!id || !featSet.count(*id) || !path || !safePlanPath(*path) || !sha || !isHex(*sha, 64)) {
            why = "plan files[" + std::to_string(i) +
                  "] needs a planned feature id, a path specs/<folder>/<file> without '..' and a 64-hex sha256";
            return false;
        }
        if (!out.files.empty() && !(out.files.back().path < *path)) {
            why = "plan files must be sorted by path and unique";
            return false;
        }
        out.files.push_back({*id, *path, *sha});
    }
    return true;
}

struct Staging {
    std::vector<std::string> blocks;
    std::vector<PlanFile> files;
};

// The FR-002/FR-003 evaluation of `features` at `head`; `exempt` are repository-relative files excluded from the
// reader search besides specs/ and the ledger (the given citation and plan files).
Staging stage(const fs::path& repo, const SpecCitationFile& cf, const std::string& head,
              const std::vector<std::string>& features, const std::vector<std::string>& exempt) {
    Staging s;
    for (const std::string& id : features) {
        const SpecCitation* c = citationFor(cf, id);
        if (!c) {
            s.blocks.push_back("SPEC_NOT_ELIGIBLE " + id + " no citation in the citation file");
            continue;
        }
        if (!citationVerifies(repo, *c, head)) {
            s.blocks.push_back("SPEC_NOT_ELIGIBLE " + id + " citation " + c->commit + " does not verify at " + head);
            continue;
        }
        const auto files = treeFiles(repo, head, c->path);
        if (files.empty()) {
            s.blocks.push_back("SPEC_NOT_ELIGIBLE " + id + " " + c->path + " is not in " + head);
            continue;
        }
        std::map<std::string, std::string> cited;
        for (const SpecRecordRef& r : c->records) cited[c->path + "/" + r.file] = r.sha256;
        bool ok = true;
        for (const auto& [path, blob] : files) {
            if (!cited.count(path)) {
                s.blocks.push_back("SPEC_UNKNOWN " + id + " " + path);
                ok = false;
            }
        }
        for (const auto& [path, sha] : cited) {
            auto it = files.find(path);
            if (it == files.end() || blobSha(repo, it->second) != std::optional<std::string>(sha)) {
                s.blocks.push_back("SPEC_DRIFT " + id + " " + path);
                ok = false;
            }
        }
        ProcessResult st = lgit(repo, {"status", "--porcelain", "-z", "--untracked-files=all", "--", c->path + "/"});
        for (const std::string& e : splitOn(st.out, '\0')) {
            if (e.size() > 3 && e[2] == ' ') {
                s.blocks.push_back("SPEC_DIRTY " + id + " " + e.substr(3));
                ok = false;
            }
        }
        // the exclusions are pathspec magic, so they are passed through `:(exclude)` with literal pathspecs off for
        // this one call (lgit turns them on); the folder text itself is a fixed string (-F)
        std::vector<std::string> args = {"-c", "protocol.allow=never", "grep", "-l", "-z", "-F", "-e", c->path, head,
                                         "--", ".", ":(exclude,top)specs/", std::string(":(exclude,top,literal)") + kLedgerRel};
        for (const std::string& x : exempt) args.push_back(":(exclude,top,literal)" + x);
        ProcessResult g = runGit(repo, args);
        for (const std::string& hit : splitOn(g.out, '\0')) {
            const std::string file = hit.rfind(head + ":", 0) == 0 ? hit.substr(head.size() + 1) : hit;
            s.blocks.push_back("SPEC_READER " + id + " " + file);
            ok = false;
        }
        if (!ok) continue;
        for (const auto& [path, sha] : cited) s.files.push_back({id, path, sha});
    }
    std::sort(s.files.begin(), s.files.end(), [](const PlanFile& a, const PlanFile& b) { return a.path < b.path; });
    return s;
}

std::vector<std::string> exemptFiles(const fs::path& repo, const std::vector<std::string>& given) {
    std::vector<std::string> out;
    for (const std::string& g : given)
        if (auto r = relInside(repo, g)) out.push_back(*r);
    return out;
}

int doPlan(const Paths& P, const Opts& o) {
    const fs::path repo = P.root;
    if (!o.has("--citations") || !o.has("--feature") || !o.has("--out"))
        return usageErr("plan: --citations FILE, at least one --feature ID and --out FILE are required");
    std::string why;
    auto cf = loadCitations(o.one("--citations"), why);
    if (!cf) return usageErr(why);
    auto head = resolveCommit(repo, "HEAD");
    if (!head) return usageErr("HEAD does not resolve to a commit");
    std::vector<std::string> feats = o.val.at("--feature");
    std::sort(feats.begin(), feats.end());
    feats.erase(std::unique(feats.begin(), feats.end()), feats.end());
    const Staging s = stage(repo, *cf, *head, feats, exemptFiles(repo, {o.one("--citations")}));
    if (!s.blocks.empty()) {
        for (const std::string& b : s.blocks) printLine(b);
        printLine("spec lifecycle plan: blocked (" + std::to_string(s.blocks.size()) + " findings), no plan written");
        return 1;
    }
    Plan p;
    p.head = *head;
    p.features = feats;
    p.files = s.files;
    if (!writeFileBytes(pathFromUtf8(o.one("--out")), formatPlan(p))) return usageErr("cannot write " + o.one("--out"));
    for (const PlanFile& f : p.files) printLine("stage " + f.path);
    printLine("spec lifecycle plan: " + std::to_string(p.files.size()) + " files of " +
              std::to_string(p.features.size()) + " features staged");
    return 0;
}

// ---- dry-run --------------------------------------------------------------------------------------------------------

std::optional<Plan> loadPlan(const std::string& file, std::string& bytesOut, std::string& why) {
    auto bytes = readFileBytes(pathFromUtf8(file));
    if (!bytes) {
        why = "cannot read plan file " + file;
        return std::nullopt;
    }
    Plan p;
    if (!parsePlan(*bytes, p, why)) return std::nullopt;
    bytesOut = *bytes;
    return p;
}

// A plan stays current while the HEAD it was made at is an ancestor of HEAD: later commits (the owner's authorization
// record is committed after the plan) are allowed because every eligibility check is repeated at the current HEAD.
bool planCurrent(const fs::path& repo, const Plan& p, std::optional<std::string>& head) {
    head = resolveCommit(repo, "HEAD");
    return head && lgit(repo, {"merge-base", "--is-ancestor", p.head, *head}).rc == 0;
}

std::string staleLine(const Plan& p, const std::optional<std::string>& head) {
    return "SPEC_PLAN_STALE " + p.head + " (not an ancestor of HEAD " + (head ? *head : std::string("unresolved")) + ")";
}

// Findings of the dry-run comparison at the current HEAD (empty: identical).
std::vector<std::string> dryRun(const fs::path& repo, const Plan& p, bool print) {
    std::vector<std::string> findings;
    std::optional<std::string> head;
    if (!planCurrent(repo, p, head)) {
        findings.push_back(staleLine(p, head));
        return findings;
    }
    std::set<std::string> planned;
    for (const PlanFile& f : p.files) planned.insert(f.path);
    std::set<std::string> would;
    for (const PlanFile& f : p.files) {  // one literal path per call: a missing path names itself
        ProcessResult r = lgit(repo, {"rm", "--dry-run", "--", f.path});
        if (r.rc != 0) {
            findings.push_back("SPEC_DIFF missing " + f.path + " (git rm --dry-run exit " + std::to_string(r.rc) + ")");
            continue;
        }
        for (const std::string& line : splitOn(r.out, '\n')) {
            // "rm '<path>'"
            if (line.size() > 5 && line.rfind("rm '", 0) == 0 && line.back() == '\'') {
                const std::string path = line.substr(4, line.size() - 5);
                would.insert(path);
                if (print) printLine("would remove " + path);
            }
        }
    }
    for (const std::string& w : would)
        if (!planned.count(w)) findings.push_back("SPEC_DIFF extra " + w);
    for (const std::string& pl : planned)
        if (!would.count(pl) &&
            std::none_of(findings.begin(), findings.end(), [&](const std::string& f) { return f == "SPEC_DIFF missing " + pl || f.rfind("SPEC_DIFF missing " + pl + " ", 0) == 0; }))
            findings.push_back("SPEC_DIFF missing " + pl);
    return findings;
}

int doDryRun(const Paths& P, const Opts& o) {
    if (!o.has("--plan")) return usageErr("dry-run: --plan FILE is required");
    std::string why, bytes;
    auto p = loadPlan(o.one("--plan"), bytes, why);
    if (!p) return usageErr(why);
    const std::vector<std::string> f = dryRun(P.root, *p, true);
    if (f.empty()) {
        printLine("spec lifecycle dry-run: OK (" + std::to_string(p->files.size()) + " files)");
        return 0;
    }
    for (const std::string& s : f) printLine(s);
    printLine("spec lifecycle dry-run: " + std::to_string(f.size()) + " findings");
    return 1;
}

// ---- apply ----------------------------------------------------------------------------------------------------------

// FR-005: returns the refusal reason, or empty when the record authorizes exactly this plan.
std::string authorizationProblem(const fs::path& repo, const std::string& authFile, const Plan& p,
                                 const std::string& planBytes) {
    auto rel = relInside(repo, authFile);
    if (!rel) return "record " + authFile + " is not inside the repository";
    if (lgit(repo, {"ls-files", "--error-unmatch", "--", *rel}).rc != 0) return "record " + *rel + " is not tracked";
    ProcessResult st = lgit(repo, {"status", "--porcelain", "--", *rel});
    if (st.rc != 0 || !trimEnd(st.out).empty()) return "record " + *rel + " has local changes";
    ProcessResult committed = lgit(repo, {"cat-file", "blob", "HEAD:" + *rel});
    if (committed.rc != 0) return "record " + *rel + " is not in HEAD";
    auto bytes = readFileBytes(pathFromUtf8(authFile));
    if (!bytes || *bytes != committed.out) return "record " + *rel + " differs from HEAD";
    Value doc;
    try {
        doc = parse(*bytes);
    } catch (const std::exception&) {
        return "record " + *rel + " is not JSON";
    }
    auto str = [&](const char* k) -> std::string {
        const Value* v = doc.isObject() ? doc.find(k) : nullptr;
        return v && v->isString() ? v->text : std::string();
    };
    if (str("schema") != kAuthSchema) return std::string("record schema is not ") + kAuthSchema;
    for (const char* k : {"amendment", "wave", "approved_by", "x06_closeout"})
        if (str(k).empty()) return std::string("record field ") + k + " is missing or empty";
    if (str("plan_sha256") != sha256Hex(planBytes)) return "record plan_sha256 does not name this plan";
    const Value* feats = doc.find("features");
    std::vector<std::string> fs;
    if (feats && feats->isArray())
        for (const Value& v : feats->arr)
            if (v.isString()) fs.push_back(v.text);
    if (!feats || !feats->isArray() || fs.size() != feats->arr.size() || fs != p.features)
        return "record features do not equal the plan's features";
    return {};
}

int doApply(const Paths& P, const Opts& o) {
    const fs::path repo = P.root;
    if (!o.has("--plan") || !o.has("--citations")) return usageErr("apply: --plan FILE and --citations FILE are required");
    std::string why, planBytes;
    auto p = loadPlan(o.one("--plan"), planBytes, why);
    if (!p) return usageErr(why);
    // 1. authorization, before any evaluation or Git write
    if (!o.has("--authorization")) return unauthorized("no authorization record given");
    if (std::string a = authorizationProblem(repo, o.one("--authorization"), *p, planBytes); !a.empty())
        return unauthorized(a);
    // 2. every plan and dry-run check again at the current HEAD
    auto cf = loadCitations(o.one("--citations"), why);
    if (!cf) return usageErr(why);
    std::vector<std::string> findings;
    if (lgit(repo, {"diff", "--cached", "--quiet"}).rc != 0) findings.push_back("SPEC_DIRTY index has staged changes");
    std::optional<std::string> head;
    if (!planCurrent(repo, *p, head)) {
        findings.push_back(staleLine(*p, head));
    } else {
        const Staging s =
            stage(repo, *cf, *head, p->features, exemptFiles(repo, {o.one("--citations"), o.one("--plan")}));
        findings.insert(findings.end(), s.blocks.begin(), s.blocks.end());
        if (s.blocks.empty()) {
            std::set<std::string> a, b;
            for (const PlanFile& f : s.files) a.insert(f.id + " " + f.path + " " + f.sha256);
            for (const PlanFile& f : p->files) b.insert(f.id + " " + f.path + " " + f.sha256);
            for (const std::string& x : a)
                if (!b.count(x)) findings.push_back("SPEC_DIFF unplanned " + x);
            for (const std::string& x : b)
                if (!a.count(x)) findings.push_back("SPEC_DIFF ineligible " + x);
        }
        const std::vector<std::string> d = dryRun(repo, *p, false);
        findings.insert(findings.end(), d.begin(), d.end());
    }
    if (!findings.empty()) {
        for (const std::string& f : findings) printLine(f);
        printLine("spec lifecycle apply: blocked (" + std::to_string(findings.size()) + " findings), nothing changed");
        return 1;
    }
    // 3. one literal `git rm` per planned file
    for (const PlanFile& f : p->files) {
        if (lgit(repo, {"rm", "-q", "--", f.path}).rc != 0) {
            printLine("SPEC_STAGED_MISMATCH git rm failed for " + f.path + " (index left for inspection, nothing committed)");
            return 1;
        }
    }
    // 4. the staged change is exactly the plan
    ProcessResult d = lgit(repo, {"diff", "--cached", "--name-status", "-z"});
    std::set<std::string> staged;
    bool onlyDeletes = d.rc == 0;
    const std::vector<std::string> parts = splitOn(d.out, '\0');
    for (size_t i = 0; i + 1 < parts.size(); i += 2) {
        if (parts[i] != "D") onlyDeletes = false;
        staged.insert(parts[i + 1]);
    }
    std::set<std::string> planned;
    for (const PlanFile& f : p->files) planned.insert(f.path);
    if (!onlyDeletes || staged != planned || parts.size() % 2 != 0) {
        printLine("SPEC_STAGED_MISMATCH staged " + std::to_string(staged.size()) + " paths, planned " +
                  std::to_string(planned.size()) + " (index left for inspection, nothing committed)");
        return 1;
    }
    printLine("spec lifecycle apply: " + std::to_string(planned.size()) + " files staged for deletion (not committed)");
    return 0;
}

}  // namespace

int cmdSpecLifecycle(const Paths& paths, const std::vector<std::string>& rest) {
    if (rest.empty()) return usageErr("expected status, plan, dry-run or apply");
    const std::string sub = rest[0];
    std::string why;
    std::optional<Opts> o;
    if (sub == "status") o = parseOpts(rest, {"--citations", "--rev"}, {}, why);
    else if (sub == "plan") o = parseOpts(rest, {"--citations", "--feature", "--out"}, {"--feature"}, why);
    else if (sub == "dry-run") o = parseOpts(rest, {"--plan"}, {}, why);
    else if (sub == "apply") o = parseOpts(rest, {"--plan", "--citations", "--authorization"}, {}, why);
    else return usageErr("unknown sub-command " + sub);
    if (!o) return usageErr(sub + ": " + why);
    if (lgit(paths.root, {"rev-parse", "--git-dir"}).rc != 0)
        return usageErr(pathToUtf8(paths.root) + " is not a Git repository");
    if (sub == "status") return doStatus(paths, *o);
    if (sub == "plan") return doPlan(paths, *o);
    if (sub == "dry-run") return doDryRun(paths, *o);
    return doApply(paths, *o);
}

}  // namespace mgledger
