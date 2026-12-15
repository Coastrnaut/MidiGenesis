// See spec_history.h (MG-1003).
#include "spec_history.h"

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
#include "text.h"

namespace mgledger {
namespace {

constexpr const char* kSchema = "mg.r8.spec_citations/1";
constexpr int kMaxTouching = 50;

ProcessResult hgit(const fs::path& repo, std::vector<std::string> args) {
    args.insert(args.begin(), {"-c", "protocol.allow=never"});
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

std::optional<std::string> resolveCommit(const fs::path& repo, const std::string& rev) {
    ProcessResult r = hgit(repo, {"rev-parse", "--verify", "--quiet", rev + "^{commit}"});
    std::string sha = trimEnd(r.out);
    if (r.rc != 0 || !isHex(sha, 40)) return std::nullopt;
    return sha;
}

bool commitPresent(const fs::path& repo, const std::string& c) {
    return hgit(repo, {"cat-file", "-e", c + "^{commit}"}).rc == 0;
}

struct Opts {
    std::vector<std::string> pos;
    std::map<std::string, std::string> val;
};

std::optional<Opts> parseOpts(const std::vector<std::string>& rest, size_t from, const std::set<std::string>& names,
                              std::string& why) {
    Opts o;
    for (size_t i = from; i < rest.size(); ++i) {
        const std::string& a = rest[i];
        if (a.rfind("--", 0) == 0) {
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
            o.val[name] = v;
        } else {
            o.pos.push_back(a);
        }
    }
    return o;
}

int usageErr(const std::string& why) {
    std::fflush(stdout);
    std::fprintf(stderr, "mg_ledger spec-history: %s\n", why.c_str());
    return 2;
}

struct LedgerFeature {
    std::string id;
    std::optional<std::string> specPath;
};

std::vector<LedgerFeature> ledgerFeatures(const Paths& P) {
    LoadedLedger L = loadLedger(P.ledger);
    std::vector<LedgerFeature> out;
    const Value* feats = L.doc.find("features");
    if (!feats || !feats->isArray()) throw PythonError("TypeError: features is not a list");
    // owner decision 97: an archived row is read as its full row at archived_from, so its spec folder stays mapped
    for (const Value& f : resolvedFeatures(L.doc, P.root)) {
        LedgerFeature lf;
        if (const Value* id = f.find("id"); id && id->isString()) lf.id = id->text;
        if (const Value* sp = f.find("spec_path"); sp && sp->isString() && !sp->text.empty())
            lf.specPath = folderOf(sp->text);
        out.push_back(lf);
    }
    return out;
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

std::optional<std::string> blobBytes(const fs::path& repo, const std::string& commit, const std::string& rel) {
    ProcessResult r = hgit(repo, {"cat-file", "blob", commit + ":" + rel});
    if (r.rc != 0) return std::nullopt;
    return r.out;
}

bool isRepo(const fs::path& repo) { return hgit(repo, {"rev-parse", "--git-dir"}).rc == 0; }

int doMap(const Paths& P, const Opts& o) {
    const fs::path repo = P.root;
    const std::string rev = o.val.count("--rev") ? o.val.at("--rev") : "HEAD";
    auto head = resolveCommit(repo, rev);
    if (!head) return usageErr("revision '" + rev + "' does not resolve to a commit");
    const std::optional<std::string> only =
        o.val.count("--feature") ? std::optional<std::string>(o.val.at("--feature")) : std::nullopt;
    SpecCitationFile f;
    f.revision = *head;
    long long without = 0;
    bool seen = false;
    for (const LedgerFeature& lf : ledgerFeatures(P)) {
        if (only && lf.id != *only) continue;
        seen = true;
        if (!lf.specPath) continue;
        SpecCitation c = citeSpecFolder(repo, *head, lf.id, *lf.specPath);
        if (c.commit.empty()) {
            ++without;
            continue;
        }
        f.citations.push_back(std::move(c));
    }
    if (only && !seen) return usageErr("feature " + *only + " is not in the ledger");
    const std::string text = formatSpecCitations(f);
    if (o.val.count("--out")) {
        if (!writeFileBytes(pathFromUtf8(o.val.at("--out")), text)) return usageErr("cannot write " + o.val.at("--out"));
        printLine("spec history: mapped " + std::to_string(f.citations.size()) + " citations (" +
                  std::to_string(without) + " without history)");
    } else {
        std::fwrite(text.data(), 1, text.size(), stdout);
        std::fflush(stdout);
    }
    return 0;
}

int doVerify(const Paths& P, const Opts& o) {
    const fs::path repo = P.root;
    if (!o.val.count("--citations")) return usageErr("verify: --citations FILE is required");
    std::string why;
    auto f = loadCitations(o.val.at("--citations"), why);
    if (!f) return usageErr(why);
    const std::string rev = o.val.count("--rev") ? o.val.at("--rev") : "HEAD";
    auto head = resolveCommit(repo, rev);
    if (!head) return usageErr("revision '" + rev + "' does not resolve to a commit");
    long long findings = 0;
    auto finding = [&](const std::string& s) {
        printLine(s);
        ++findings;
    };
    for (const SpecCitation& c : f->citations) {
        if (!commitPresent(repo, c.commit)) {
            finding("SPEC_UNAVAILABLE " + c.id + " " + c.commit + " (object not in this clone; nothing fetched)");
            continue;
        }
        const int anc = hgit(repo, {"merge-base", "--is-ancestor", c.commit, *head}).rc;
        if (anc != 0)
            finding("SPEC_UNREACHABLE " + c.id + " " + c.commit + " (not an ancestor of " + *head + ", is-ancestor exit " +
                    std::to_string(anc) + ")");
        for (const SpecRecordRef& r : c.records) {
            const std::string rel = c.path + "/" + r.file;
            auto bytes = blobBytes(repo, c.commit, rel);
            if (!bytes) {
                finding("SPEC_MISSING " + c.id + " " + rel);
                continue;
            }
            if (sha256Hex(*bytes) != r.sha256) finding("SPEC_DIGEST " + c.id + " " + rel);
        }
    }
    if (findings == 0) {
        printLine("spec history: OK (" + std::to_string(f->citations.size()) + " citations)");
        return 0;
    }
    printLine("spec history: " + std::to_string(findings) + " findings");
    return 1;
}

int doShow(const Paths& P, const Opts& o) {
    const fs::path repo = P.root;
    if (!o.val.count("--citations") || !o.val.count("--out"))
        return usageErr("show: --citations FILE and --out FILE are required");
    if (o.pos.size() != 2) return usageErr("show: ID and RECORD are required");
    std::string why;
    auto f = loadCitations(o.val.at("--citations"), why);
    if (!f) return usageErr(why);
    const std::string& id = o.pos[0];
    const std::string& file = o.pos[1];
    for (const SpecCitation& c : f->citations) {
        if (c.id != id) continue;
        for (const SpecRecordRef& r : c.records) {
            if (r.file != file) continue;
            const std::string rel = c.path + "/" + r.file;
            if (!commitPresent(repo, c.commit)) {
                std::fprintf(stderr, "SPEC_UNAVAILABLE %s %s\n", id.c_str(), c.commit.c_str());
                return 1;
            }
            auto bytes = blobBytes(repo, c.commit, rel);
            if (!bytes) {
                std::fprintf(stderr, "SPEC_MISSING %s %s\n", id.c_str(), rel.c_str());
                return 1;
            }
            if (sha256Hex(*bytes) != r.sha256) {
                std::fprintf(stderr, "SPEC_DIGEST %s %s\n", id.c_str(), rel.c_str());
                return 1;
            }
            if (!writeFileBytes(pathFromUtf8(o.val.at("--out")), *bytes)) return usageErr("cannot write output file");
            return 0;
        }
        return usageErr("show: " + id + " has no record " + file);
    }
    return usageErr("show: no citation for " + id);
}

int doAudit(const Paths& P, const Opts& o) {
    const fs::path repo = P.root;
    const std::string rev = o.val.count("--rev") ? o.val.at("--rev") : "HEAD";
    auto head = resolveCommit(repo, rev);
    if (!head) return usageErr("revision '" + rev + "' does not resolve to a commit");
    long long cited = 0, none = 0, blocked = 0;
    for (const LedgerFeature& lf : ledgerFeatures(P)) {
        if (!lf.specPath) {
            ++none;
            continue;
        }
        if (!citeSpecFolder(repo, *head, lf.id, *lf.specPath).commit.empty()) {
            ++cited;
            continue;
        }
        ++blocked;
        printLine("SPEC_NO_HISTORY " + lf.id + " " + *lf.specPath);
        printLine("remedial: " + lf.id +
                  " restore the folder from a reachable commit or record the citation by hand after review; do not "
                  "guess a commit");
    }
    if (blocked == 0) {
        printLine("spec history audit: OK (" + std::to_string(cited) + " cited, " + std::to_string(none) +
                  " without spec_path)");
        return 0;
    }
    printLine("spec history audit: " + std::to_string(blocked) + " blocked (" + std::to_string(cited) + " cited, " +
              std::to_string(none) + " without spec_path)");
    return 1;
}

}  // namespace

SpecCitation citeSpecFolder(const fs::path& repo, const std::string& rev, const std::string& id,
                            const std::string& folder) {
    SpecCitation c;
    c.id = id;
    c.path = folderOf(folder);
    ProcessResult touch =
        hgit(repo, {"rev-list", "--max-count=" + std::to_string(kMaxTouching), rev, "--", c.path + "/"});
    if (touch.rc != 0) return c;
    for (const std::string& commit : splitOn(touch.out, '\n')) {
        ProcessResult ls = hgit(repo, {"ls-tree", "-r", "-z", "--full-tree", commit, "--", c.path + "/"});
        if (ls.rc != 0) continue;
        std::vector<SpecRecordRef> recs;
        for (const std::string& entry : splitOn(ls.out, '\0')) {
            // "<mode> <type> <object>\t<path>"
            const size_t tab = entry.find('\t');
            if (tab == std::string::npos) continue;
            const std::vector<std::string> head = splitOn(entry.substr(0, tab), ' ');
            if (head.size() != 3 || head[1] != "blob") continue;
            const std::string path = entry.substr(tab + 1);
            const std::string prefix = c.path + "/";
            if (path.rfind(prefix, 0) != 0) continue;
            ProcessResult blob = hgit(repo, {"cat-file", "blob", head[2]});
            if (blob.rc != 0) continue;
            recs.push_back({path.substr(prefix.size()), head[2], sha256Hex(blob.out)});
        }
        if (recs.empty()) continue;  // the folder does not exist in this commit (a deleting commit)
        std::sort(recs.begin(), recs.end(), [](const SpecRecordRef& a, const SpecRecordRef& b) { return a.file < b.file; });
        c.commit = commit;
        c.records = std::move(recs);
        return c;
    }
    return c;
}

std::string formatSpecCitations(const SpecCitationFile& f) {
    Value doc;
    doc.kind = Value::Kind::Object;
    doc.set("schema", Value::str(kSchema));
    doc.set("revision", Value::str(f.revision));
    Value arr;
    arr.kind = Value::Kind::Array;
    for (const SpecCitation& c : f.citations) {
        Value o;
        o.kind = Value::Kind::Object;
        o.set("id", Value::str(c.id));
        o.set("commit", Value::str(c.commit));
        o.set("path", Value::str(c.path));
        Value recs;
        recs.kind = Value::Kind::Array;
        for (const SpecRecordRef& r : c.records) {
            Value ro;
            ro.kind = Value::Kind::Object;
            ro.set("file", Value::str(r.file));
            ro.set("blob", Value::str(r.blob));
            ro.set("sha256", Value::str(r.sha256));
            recs.arr.push_back(std::move(ro));
        }
        o.set("records", std::move(recs));
        arr.arr.push_back(std::move(o));
    }
    doc.set("citations", std::move(arr));
    return dumpIndent2(doc) + "\n";
}

bool parseSpecCitations(const std::string& text, SpecCitationFile& out, std::string& why) {
    Value doc;
    try {
        doc = parse(text);
    } catch (const std::exception& e) {
        why = std::string("citation file is not JSON: ") + e.what();
        return false;
    }
    auto str = [](const Value* v) -> std::optional<std::string> {
        if (!v || !v->isString()) return std::nullopt;
        return v->text;
    };
    if (!doc.isObject() || str(doc.find("schema")) != std::optional<std::string>(kSchema)) {
        why = std::string("citation file schema must be ") + kSchema;
        return false;
    }
    auto rev = str(doc.find("revision"));
    if (!rev || !isHex(*rev, 40)) {
        why = "citation file revision must be a full commit id";
        return false;
    }
    out.revision = *rev;
    const Value* cs = doc.find("citations");
    if (!cs || !cs->isArray()) {
        why = "citation file needs a citations array";
        return false;
    }
    for (size_t i = 0; i < cs->arr.size(); ++i) {
        const Value& v = cs->arr[i];
        const std::string at = "citations[" + std::to_string(i) + "]";
        SpecCitation c;
        auto id = str(v.find("id"));
        auto commit = str(v.find("commit"));
        auto path = str(v.find("path"));
        const Value* recs = v.find("records");
        if (!id || id->empty() || !commit || !isHex(*commit, 40) || !path || path->rfind("specs/", 0) != 0 || !recs ||
            !recs->isArray() || recs->arr.empty()) {
            why = at + " needs id, a 40-hex commit, a path under specs/ and non-empty records";
            return false;
        }
        c.id = *id;
        c.commit = *commit;
        c.path = folderOf(*path);
        for (const Value& r : recs->arr) {
            auto file = str(r.find("file"));
            auto blob = str(r.find("blob"));
            auto sha = str(r.find("sha256"));
            if (!file || file->empty() || !sha || !isHex(*sha, 64)) {
                why = at + " has a record without a file or a 64-hex sha256";
                return false;
            }
            c.records.push_back({*file, blob.value_or(""), *sha});
        }
        out.citations.push_back(std::move(c));
    }
    return true;
}

int cmdSpecHistory(const Paths& paths, const std::vector<std::string>& rest) {
    if (rest.empty()) return usageErr("expected map, show, verify or audit");
    const std::string sub = rest[0];
    std::string why;
    std::optional<Opts> o;
    if (sub == "map") o = parseOpts(rest, 1, {"--rev", "--feature", "--out"}, why);
    else if (sub == "show") o = parseOpts(rest, 1, {"--citations", "--out"}, why);
    else if (sub == "verify") o = parseOpts(rest, 1, {"--citations", "--rev"}, why);
    else if (sub == "audit") o = parseOpts(rest, 1, {"--rev"}, why);
    else return usageErr("unknown sub-command " + sub);
    if (!o) return usageErr(sub + ": " + why);
    if (sub != "show" && !o->pos.empty()) return usageErr(sub + ": unexpected argument " + o->pos[0]);
    if (!isRepo(paths.root)) return usageErr(pathToUtf8(paths.root) + " is not a Git repository");
    if (sub == "map") return doMap(paths, *o);
    if (sub == "show") return doShow(paths, *o);
    if (sub == "verify") return doVerify(paths, *o);
    return doAudit(paths, *o);
}

}  // namespace mgledger
