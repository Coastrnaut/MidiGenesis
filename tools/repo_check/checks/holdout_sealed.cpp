// holdout-sealed (CTest governance.r6_holdout_sealed; MG-866 port of tests/r6/holdout_sealed/check_holdout_sealed.py,
// repo_files.py and seal_holdout.py, MG-649 R6-245): the Round 6 sealed holdout set.
//   mg_repo_check holdout-sealed [--all] [--holdout-root DIR] [--git EXE] [--work DIR --round N]
//   mg_repo_check holdout-sealed --self-test
//   mg_repo_check holdout-sealed --seal [--holdout-root DIR] [--out FILE]      (former seal_holdout.py)
// Repository mode:
//   1. tests/fixtures/r6/holdout/sealed.sha256: 72 lines `<sha256>  <relative path>` sorted by path (30 briefs,
//      30 sidecars, 12 MGL songs) and one `set <sha256>` line, set = sha256 of the file lines joined with LF.
//   2. tests/fixtures/r6/brief-targets.schema.json parses and requires the five targets, each an object with `value`
//      and a boolean `stated_in_text`.
//   3. No repository file (tracked or untracked non-ignored, up to 1 MiB) hashes to a listed holdout hash, and no path
//      other than sealed.sha256 exists under tests/fixtures/r6/holdout/ (after the R6-235 unseal record exists,
//      exactly the listed files and that record are accepted there). In a git work tree the index entries are compared
//      by git blob id and only untracked non-ignored or modified files are hashed (git runs through the R6-277 job
//      protocol, because mg_repo_check starts no process; without the job driver the --files list or a pruned walk
//      is hashed instead).
//   4. The authoring record names model id, date and the files read; none is an instrument path; its set hash equals
//      the hash file's.
//   5. R6-245 sits in a batch lower than 5 in docs/lab/engineering/rounds/round6/id-map.json.
//   6. When the shared holdout directory exists (default {main checkout}/out/r6-holdout, main checkout read from the
//      .git file without a process; --holdout-root overrides): every file hash matches and every sidecar validates;
//      otherwise the comparison is skipped and the skip is printed.
// --self-test plants each defect in temporary trees (the git cases in scratch git repositories built through jobs);
// --all runs the self-test and then repository mode. Exit 0 OK, 1 problems, 3 jobs pending (driver only).
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "checks/holdout_seal.h"
#include "checks/doc_jobs.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using namespace seal;
using std::string;
using std::vector;

struct Env {
    docjobs::Jobs* jobs = nullptr;
    string git = "git";
    bool pending = false;
};

string jobId(const string& tag, const vector<string>& argv) {
    string key;
    for (const auto& a : argv) key += a + "\x1f";
    return tag + "-" + sha256Hex(key).substr(0, 16);
}

// _git(repo, *args): stdout, nullopt when git failed; sets env.pending (and returns nullopt) while queued.
std::optional<string> gitRun(Env& env, const fs::path& repo, const vector<string>& args, const string& tag) {
    vector<string> argv = {env.git, "-C", utf8(repo), "-c", "core.quotepath=off"};
    argv.insert(argv.end(), args.begin(), args.end());
    const auto r = env.jobs->get(jobId(tag, argv), repo, argv, 120);
    if (!r) {
        env.pending = true;
        return std::nullopt;
    }
    if (r->exit != 0) return std::nullopt;
    return r->out;
}

// _is_git_top(repo); false without the job driver (no process can be started).
bool isGitTop(Env& env, const fs::path& repo) {
    if (!env.jobs || !env.jobs->enabled()) return false;
    const auto top = gitRun(env, repo, {"rev-parse", "--show-toplevel"}, "seal-top");
    if (!top) return false;
    const string t = py::strip(*top);
    if (t.empty()) return false;
    std::error_code ec;
    return fs::equivalent(pathFromUtf8(t), repo, ec);
}

vector<string> splitNul(const string& s) {
    vector<string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i)
        if (i == s.size() || s[i] == '\0') {
            if (i > start) out.push_back(s.substr(start, i - start));
            start = i + 1;
        }
    return out;
}

vector<string> sortedFiles(const fs::path& root) {
    auto v = rel::walkRel(root);
    std::sort(v.begin(), v.end());
    return v;
}

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

// Spec FR-003 (check_absent).
vector<string> checkAbsent(Env& env, const fs::path& repo, const vector<Entry>& entries,
                           std::optional<vector<string>> files, const std::optional<vector<string>>& blobIds,
                           const std::optional<fs::path>& listFile) {
    vector<string> errors;
    std::set<string> listed;
    for (const auto& e : entries) listed.insert(e.first);
    std::set<string> allowed = {kHashFile};
    if (isFile(repo / kUnsealFile)) {
        for (const auto& e : entries) allowed.insert(string(kHoldoutDir) + e.second);
        allowed.insert(kUnsealFile);
    }
    if (!files) {
        const bool top = isGitTop(env, repo);
        if (env.pending) return {};
        if (top) {
            if (!blobIds || blobIds->empty()) return {"authoring record lacks git_blob_ids for the repository scan"};
            const std::set<string> blobs(blobIds->begin(), blobIds->end());
            const auto staged = gitRun(env, repo, {"ls-files", "-s", "-z"}, "seal-staged");
            const auto changed = gitRun(env, repo, {"ls-files", "-z", "-m", "-o", "--exclude-standard"}, "seal-changed");
            if (env.pending) return {};
            for (const auto& recd : splitNul(staged.value_or(""))) {
                const auto tab = recd.find('\t');
                const string meta = recd.substr(0, tab);
                const string rel = tab == string::npos ? string() : recd.substr(tab + 1);
                if (allowed.count(rel)) continue;
                if (rel.rfind(kHoldoutDir, 0) == 0) errors.push_back("holdout directory holds a file before the unseal: " + rel);
                const auto parts = py::split(meta);
                if (parts.size() >= 2 && blobs.count(parts[1])) errors.push_back("repository file equals a sealed holdout file: " + rel);
            }
            std::set<string> ch;
            for (const auto& rel : splitNul(changed.value_or("")))
                if (isFile(repo / pathFromUtf8(rel))) ch.insert(rel);
            files = vector<string>(ch.begin(), ch.end());
        } else {
            files = listFiles(repo, listFile);
        }
    }
    for (const auto& rel : *files) {
        if (allowed.count(rel)) continue;
        if (rel.rfind(kHoldoutDir, 0) == 0) errors.push_back("holdout directory holds a file before the unseal: " + rel);
        const fs::path p = repo / pathFromUtf8(rel);
        std::error_code ec;
        const auto size = fs::file_size(p, ec);
        if (ec || size > kScanMaxBytes) continue;
        bool ok = false;
        const string data = docjobs::readBytes(p, &ok);
        if (!ok) continue;
        if (listed.count(sha256Hex(data)) ||
            (data.find("\r\n") != string::npos && listed.count(sha256Hex(docjobs::replaceAll(data, "\r\n", "\n")))))
            errors.push_back("repository file equals a sealed holdout file: " + rel);
    }
    return errors;
}

bool isoDate(const py::Value& v) {
    if (!v.isStr()) return false;
    string s = v.str();
    if (s.size() == 11 && s.back() == '\n') s.pop_back();  // Python's `$` also matches before a final newline
    if (s.size() != 10) return false;
    for (int i = 0; i < 10; ++i) {
        const bool dash = i == 4 || i == 7;
        if (dash ? s[i] != '-' : !std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

py::Value countsValue() {
    py::Value c = py::Value::object();
    for (const auto& [k, n] : kCounts) c.set(k, py::Value::integer(n));
    return c;
}

vector<string> checkRecord(const fs::path& path, const std::optional<string>& setHash) {
    if (!isFile(path)) return {string("authoring record missing: ") + kRecordFile};
    const auto text = py::readText(path);
    string err;
    const auto rec = text ? py::loads(*text, &err) : std::nullopt;
    if (!rec) return {"authoring record is not valid JSON: " + err};
    vector<string> errors;
    const py::Value fmt = rec->get("format");
    if (!(fmt.isStr() && fmt.str() == kRecordFormat)) errors.push_back(string("authoring record format must be ") + kRecordFormat);
    const py::Value model = rec->get("model_id");
    if (!model.isStr() || py::strip(model.str()).empty()) errors.push_back("authoring record names no model_id");
    if (!isoDate(rec->get("date"))) errors.push_back("authoring record has no ISO date");
    const py::Value files = rec->get("files_read");
    bool filesOk = files.isArr() && !files.items().empty();
    if (filesOk)
        for (const auto& f : files.items())
            if (!f.isStr() || py::strip(f.str()).empty()) filesOk = false;
    if (!filesOk) {
        errors.push_back("authoring record lists no files_read");
    } else {
        for (const auto& f : files.items())
            if (isInstrumentPath(f.str())) errors.push_back("authoring record lists an instrument path as read: " + f.str());
    }
    if (!py::eq(rec->get("counts"), countsValue())) errors.push_back(string("authoring record counts must be ") + kCountsRepr);
    if (setHash) {
        const py::Value s = rec->get("set_sha256");
        if (!(s.isStr() && s.str() == *setHash)) errors.push_back("authoring record set_sha256 differs from the hash file");
    }
    const py::Value blobs = rec->get("git_blob_ids");
    bool blobsOk = blobs.isArr() && blobs.items().size() == 72;
    if (blobsOk)
        for (const auto& b : blobs.items())
            if (!(b.isStr() && isHex(b.str(), 40))) blobsOk = false;
    if (!blobsOk) errors.push_back("authoring record git_blob_ids must list 72 git blob ids");
    const py::Value ver = rec->get("verification", py::Value::object());
    auto is = [&](const char* k, long long n) { return ver.isObj() && py::eq(ver.get(k), py::Value::integer(n)); };
    if (!is("files_hashed", 72) || !is("mismatches", 0) || !is("sidecars_valid", 30))
        errors.push_back("authoring record verification must be 72 hashed, 0 mismatches, 30 sidecars valid");
    return errors;
}

vector<string> checkBatch(const fs::path& path) {
    const auto text = py::readText(path);
    if (!text) return {"id map unreadable: [Errno 2] No such file or directory: " + py::reprString(path.string())};
    string err;
    const auto doc = py::loads(*text, &err);
    if (!doc) return {"id map unreadable: " + err};
    const py::Value features = doc->isObj() ? doc->get("features", py::Value::array()) : py::Value::array();
    if (features.isArr())
        for (const auto& f : features.items()) {
            if (!f.isObj()) continue;
            const py::Value r6 = f.get("r6");
            if (!(r6.isStr() && r6.str() == "R6-245")) continue;
            const py::Value b = f.get("batch");
            if (!(b.isInt() || b.isBool()) || b.integer() >= kBatchLimit)
                return {"R6-245 is in batch " + py::str(b) + "; it must be in a batch lower than " + std::to_string(kBatchLimit)};
            return {};
        }
    return {"R6-245 is not in the id map"};
}

// check_holdout_root -> (errors, message)
std::pair<vector<string>, string> checkHoldoutRoot(const fs::path& root, const vector<Entry>& entries, const fs::path& schemaPath,
                                                   const std::optional<vector<string>>& blobIds) {
    std::error_code ec;
    fs::path shown = root;
    shown.make_preferred();
    if (!fs::is_directory(root, ec)) return {{}, "holdout files: directory absent (" + shown.string() + "), comparison skipped"};
    vector<string> errors;
    if (blobIds) {
        vector<string> actual;
        for (const auto& e : entries) {
            const fs::path p = root / pathFromUtf8(e.second);
            if (isFile(p)) actual.push_back(gitBlobId(docjobs::readBytes(p)));
        }
        std::sort(actual.begin(), actual.end());
        vector<string> want = *blobIds;
        std::sort(want.begin(), want.end());
        if (want != actual) errors.push_back("authoring record git_blob_ids differ from the holdout files");
    }
    std::optional<py::Value> schema;
    if (const auto st = py::readText(schemaPath)) schema = py::loads(*st);
    std::set<string> listed;
    for (const auto& e : entries) listed.insert(e.second);
    for (const auto& f : sortedFiles(root))
        if (!listed.count(f)) errors.push_back("holdout directory holds an unlisted file: " + f);
    int ok = 0, valid = 0;
    for (const auto& [sha, rel] : entries) {
        const fs::path p = root / pathFromUtf8(rel);
        if (!isFile(p)) {
            errors.push_back("holdout file missing: " + rel);
            continue;
        }
        const string data = docjobs::readBytes(p);
        if (sha256Hex(data) != sha) errors.push_back("holdout file hash differs: " + rel);
        else ++ok;
        if (rel.rfind("sidecars/", 0) == 0 && schema) {
            vector<string> errs;
            string err;
            const auto doc = py::loads(data, &err);
            if (!doc) errs.push_back(err);
            else {
                try {
                    errs = validateSidecar(*doc, *schema, stemOf(rel));
                } catch (const std::exception& e) {
                    errs.push_back(e.what());
                }
            }
            if (!errs.empty()) errors.push_back("sidecar invalid: " + rel + ": " + errs[0]);
            else ++valid;
        }
    }
    return {errors, "holdout files: verified " + std::to_string(ok) + "/" + std::to_string(entries.size()) +
                        ", sidecars valid " + std::to_string(valid)};
}

struct RepoResult {
    vector<string> errors;
    string msg;
};

// run_repo(repo, holdout_root, files): nullopt while jobs are pending.
std::optional<RepoResult> runRepo(Env& env, const fs::path& repo, const fs::path& holdoutRoot,
                                  const std::optional<vector<string>>& files, const std::optional<fs::path>& listFile = {}) {
    RepoResult r;
    const fs::path hp = repo / kHashFile;
    vector<Entry> entries;
    std::optional<string> setHash;
    if (!isFile(hp)) {
        r.errors.push_back(string("hash file missing: ") + kHashFile);
    } else {
        Parsed p = parseHashFile(docjobs::readBytes(hp));
        entries = p.entries;
        setHash = p.setHash;
        r.errors.insert(r.errors.end(), p.errors.begin(), p.errors.end());
    }
    const auto se = checkSchemaFile(repo / kSchemaFile);
    r.errors.insert(r.errors.end(), se.begin(), se.end());
    const auto recErrors = checkRecord(repo / kRecordFile, setHash);
    std::optional<vector<string>> blobIds;
    if (recErrors.empty()) {
        const auto rec = py::loads(*py::readText(repo / kRecordFile));
        const py::Value b = rec->get("git_blob_ids");
        vector<string> ids;
        for (const auto& x : b.items()) ids.push_back(x.str());
        blobIds = ids;
    }
    if (!entries.empty()) {
        const auto ab = checkAbsent(env, repo, entries, files, blobIds, listFile);
        if (env.pending) return std::nullopt;
        r.errors.insert(r.errors.end(), ab.begin(), ab.end());
    }
    r.errors.insert(r.errors.end(), recErrors.begin(), recErrors.end());
    const auto be = checkBatch(repo / kIdMap);
    r.errors.insert(r.errors.end(), be.begin(), be.end());
    if (!entries.empty()) {
        auto [errs, msg] = checkHoldoutRoot(holdoutRoot, entries, repo / kSchemaFile, blobIds);
        r.errors.insert(r.errors.end(), errs.begin(), errs.end());
        r.msg = msg;
    }
    return r;
}

// ---------------------------------------------------------------------------------------------- self-test

struct CaseResult {
    string name;
    bool ok;
    string reason;
};

string reprErrors(const vector<string>& errs) { return py::reprList(errs); }

using Files = vector<std::pair<string, string>>;  // rel -> bytes, in Python dict order

struct Synthetic {
    fs::path repo, root;
    Files files;
    py::Value record;
    const string& data(const string& rel) const {
        for (const auto& f : files)
            if (f.first == rel) return f.second;
        throw std::runtime_error("no synthetic file " + rel);
    }
};

py::Value sidecarDoc(int n) {
    auto target = [](py::Value v, bool stated) {
        py::Value t = py::Value::object();
        t.set("value", std::move(v));
        t.set("stated_in_text", py::Value::boolean(stated));
        return t;
    };
    char id[16];
    std::snprintf(id, sizeof id, "brief-%02d", n);
    py::Value d = py::Value::object();
    d.set("schema", py::Value::string(kSchemaId));
    d.set("brief_id", py::Value::string(id));
    d.set("tempo_bpm", target(py::Value::integer(100), true));
    d.set("metre", target(py::Value::string("4/4"), false));
    d.set("key", target(py::Value::string("D minor"), true));
    d.set("length_bars", target(py::Value::integer(16), false));
    py::Value secs = py::Value::array();
    for (const char* nm : {"A", "B"}) {
        py::Value s = py::Value::object();
        s.set("name", py::Value::string(nm));
        s.set("bars", py::Value::integer(8));
        secs.push(std::move(s));
    }
    d.set("sections", target(std::move(secs), true));
    return d;
}

void writeFile(const fs::path& p, std::string_view bytes) { docjobs::writeBytes(p, bytes); }

Synthetic build(const fs::path& tmp, const py::Value& schema) {
    Synthetic s;
    s.repo = tmp / "repo";
    s.root = tmp / "holdout";
    char buf[64];
    for (int n = 1; n <= 30; ++n) {
        std::snprintf(buf, sizeof buf, "briefs/brief-%02d.md", n);
        s.files.emplace_back(buf, "synthetic brief " + std::to_string(n) + "\n");
        std::snprintf(buf, sizeof buf, "sidecars/brief-%02d.targets.json", n);
        s.files.emplace_back(buf, py::dumps(sidecarDoc(n)));
    }
    for (int n = 1; n <= 12; ++n) {
        std::snprintf(buf, sizeof buf, "songs/song-%02d.mgl", n);
        s.files.emplace_back(buf, "synthetic song " + std::to_string(n) + "\n");
    }
    vector<Entry> entries;
    vector<string> blobs;
    for (const auto& [rel, data] : s.files) {
        writeFile(s.root / pathFromUtf8(rel), data);
        entries.emplace_back(sha256Hex(data), rel);
        blobs.push_back(gitBlobId(data));
    }
    std::sort(blobs.begin(), blobs.end());
    const string text = renderHashFile(entries);
    const string setHash = text.substr(text.rfind("set ") + 4, 64);
    writeFile(s.repo / kHashFile, text);
    writeFile(s.repo / kSchemaFile, py::dumps(schema));
    py::Value rec = py::Value::object();
    rec.set("format", py::Value::string(kRecordFormat));
    rec.set("feature", py::Value::string("MG-649"));
    rec.set("r6", py::Value::string("R6-245"));
    rec.set("model_id", py::Value::string("synthetic-model"));
    rec.set("date", py::Value::string("2026-12-04"));
    rec.set("files_read", py::Value::array({py::Value::string("docs/mgl/README.md"), py::Value::string("docs/samples/a.mgl")}));
    rec.set("counts", countsValue());
    rec.set("set_sha256", py::Value::string(setHash));
    py::Value b = py::Value::array();
    for (const auto& x : blobs) b.push(py::Value::string(x));
    rec.set("git_blob_ids", b);
    py::Value ver = py::Value::object();
    ver.set("files_hashed", py::Value::integer(72));
    ver.set("mismatches", py::Value::integer(0));
    ver.set("sidecars_valid", py::Value::integer(30));
    rec.set("verification", ver);
    writeFile(s.repo / kRecordFile, py::dumps(rec));
    s.record = rec;
    writeFile(s.repo / kIdMap, R"({"features": [{"r6": "R6-245", "batch": 2}]})");
    return s;
}

using Mutate = std::function<void(Synthetic&)>;

// lines_op(fn, reseal)
std::function<string(const string&)> linesOp(std::function<vector<string>(vector<string>)> fn, bool reseal = true) {
    return [fn, reseal](const string& text) {
        string t = text;
        while (!t.empty() && t.back() == '\n') t.pop_back();
        auto lines = splitLf(t);
        const string last = lines.back();
        lines.pop_back();
        auto body = fn(lines);
        if (!reseal) {
            body.push_back(last);
            return joinLf(body) + "\n";
        }
        const string set = "set " + sha256Hex(joinLf(body));
        body.push_back(set);
        return joinLf(body) + "\n";
    };
}

Mutate editHash(std::function<string(const string&)> fn) {
    return [fn](Synthetic& s) {
        const fs::path p = s.repo / kHashFile;
        writeFile(p, fn(docjobs::readBytes(p)));
    };
}

Mutate writeRecord(std::function<void(py::Value&)> fn) {
    return [fn](Synthetic& s) {
        fn(s.record);
        writeFile(s.repo / kRecordFile, py::dumps(s.record));
    };
}

Mutate plantData(const string& rel, const string& data) {
    return [rel, data](Synthetic& s) { writeFile(s.repo / pathFromUtf8(rel), data); };
}
Mutate plantFrom(const string& rel, const string& from) {
    return [rel, from](Synthetic& s) { writeFile(s.repo / pathFromUtf8(rel), s.data(from)); };
}

// Builds the self-test cases. Returns false while jobs are pending (git cases only).
bool selfTestSeal(vector<CaseResult>& out, const fs::path& repoRoot, Env& env) {
    const auto schemaText = py::readText(repoRoot / kSchemaFile);
    const auto schemaOpt = schemaText ? py::loads(*schemaText) : std::nullopt;
    if (!schemaOpt) {
        out.push_back({"schema", false, "self-test: schema missing, cannot build the synthetic set"});
        return true;
    }
    const py::Value schema = *schemaOpt;

    auto judge = [&](const string& name, const vector<string>& errs, const char* expect) {
        if (!expect) {
            out.push_back({name, errs.empty(), errs.empty() ? "" : "expected pass, got " + reprErrors(errs)});
            return;
        }
        bool hit = false;
        for (const auto& e : errs)
            if (e.find(expect) != string::npos) hit = true;
        out.push_back({name, hit, hit ? "" : "expected failure containing " + py::reprString(expect) + ", got " + reprErrors(errs)});
    };
    Env noJobs;
    auto caseRun = [&](const string& name, const Mutate& mutate, const char* expect) {
        TempTree td("seal");
        Synthetic s = build(td.root(), schema);
        mutate(s);
        const auto res = runRepo(noJobs, s.repo, s.root, sortedFiles(s.repo));
        judge(name, res ? res->errors : vector<string>{"pending"}, expect);
    };
    auto writeSchema = [&](std::function<void(py::Value&)> fn) -> Mutate {
        return [fn, schema](Synthetic& s) {
            py::Value v = schema;
            fn(v);
            writeFile(s.repo / kSchemaFile, py::dumps(v));
        };
    };
    auto removeStr = [](py::Value& list, const string& x) {
        auto& it = list.items();
        for (auto i = it.begin(); i != it.end(); ++i)
            if (i->isStr() && i->str() == x) {
                it.erase(i);
                return;
            }
    };
    const Mutate noop = [](Synthetic&) {};
    auto firstLine = [](vector<string> ls) {
        ls[0] = string(64, '0') + ls[0].substr(64);
        return ls;
    };
    caseRun("valid synthetic set", noop, nullptr);
    // US1: hash-file format
    caseRun("changed file line", editHash(linesOp(firstLine, false)), "set hash does not recompute");
    caseRun("missing line", editHash(linesOp([](vector<string> ls) { return vector<string>(ls.begin() + 1, ls.end()); })), "expected 30");
    caseRun("extra line (73)", editHash(linesOp([](vector<string> ls) {
                ls.push_back(string(64, 'a') + "  songs/song-13.mgl");
                return ls;
            })),
            "songs: 13");
    caseRun("unsorted paths", editHash(linesOp([](vector<string> ls) {
                std::swap(ls[0], ls[1]);
                return ls;
            })),
            "not sorted");
    caseRun("duplicate path", editHash(linesOp([](vector<string> ls) {
                ls.insert(ls.begin() + 1, string(64, 'b') + ls[0].substr(64));
                return ls;
            })),
            "duplicate path");
    caseRun("duplicate hash", editHash(linesOp([](vector<string> ls) {
                ls[1] = ls[0].substr(0, 64) + ls[1].substr(64);
                return ls;
            })),
            "duplicate hash");
    caseRun("wrong set hash", editHash([](const string& t) { return t.substr(0, t.rfind("set ") + 4) + string(64, 'f') + "\n"; }),
            "set hash does not recompute");
    caseRun("backslash path", editHash(linesOp([](vector<string> ls) {
                ls[0] = docjobs::replaceAll(ls[0], "briefs/", "briefs\\");
                return ls;
            })),
            "forward slashes");
    caseRun("uppercase hex", editHash(linesOp([](vector<string> ls) {
                string h = ls[0].substr(0, 64);
                for (auto& ch : h) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                ls[0] = h + ls[0].substr(64);
                return ls;
            })),
            "not '<sha256>");
    caseRun("extra blank line", editHash([](const string& t) { return t + "\n"; }), "exactly one LF");
    caseRun("missing hash file", [](Synthetic& s) { fs::remove(s.repo / kHashFile); }, "hash file missing");
    caseRun("holdout file mismatch", [](Synthetic& s) { writeFile(s.root / "songs/song-01.mgl", "changed\n"); }, "hash differs");
    // US3: schema
    caseRun("schema without a required target", writeSchema([&](py::Value& v) { removeStr(v["required"], "metre"); }),
            "does not require target metre");
    caseRun("target without stated_in_text",
            writeSchema([&](py::Value& v) { removeStr(v["properties"]["key"]["required"], "stated_in_text"); }),
            "must require value and stated_in_text");
    caseRun("schema invalid JSON", [](Synthetic& s) { writeFile(s.repo / kSchemaFile, "{"); }, "not valid JSON");
    // US2: absence from the repository
    caseRun("renamed holdout copy committed", plantFrom("docs/notes/idea.txt", "songs/song-05.mgl"), "equals a sealed holdout file");
    caseRun("CRLF holdout copy committed",
            [](Synthetic& s) { plantData("docs/x.md", docjobs::replaceAll(s.data("briefs/brief-02.md"), "\n", "\r\n"))(s); },
            "equals a sealed holdout file");
    caseRun("file under holdout dir", plantData(string(kHoldoutDir) + "briefs/brief-01.md", "other\n"), "holdout directory holds a file");
    auto unsealed = [](const char* extra, bool recordFile) -> Mutate {
        return [extra, recordFile](Synthetic& s) {
            for (const auto& [rel, data] : s.files) plantData(string(kHoldoutDir) + rel, data)(s);
            if (recordFile) plantData(kUnsealFile, "{}\n")(s);
            if (extra) plantData(string(kHoldoutDir) + extra, "other\n")(s);
        };
    };
    caseRun("unsealed set accepted", unsealed(nullptr, true), nullptr);
    caseRun("unsealed set with an unlisted file", unsealed("notes.txt", true), "holdout directory holds a file");
    caseRun("listed files without the unseal record", unsealed(nullptr, false), "holdout directory holds a file");
    // US4: authoring record and batch rule
    for (const char* bad : {"scripts/experiments/run_experiment.py", "scripts/r6/run_experiment.py", "src/analysis/x.cpp",
                            "src/evolution/y.cpp", "tests/fixtures/r6/briefs/a.json", "docs/lab/round6/experiments-r6.md",
                            "src/core/theory.cpp", "src/ai/adherence.cpp", "src/generators/metrics.h"}) {
        const string b = bad;
        caseRun("instrument read " + b, writeRecord([b](py::Value& r) { r["files_read"].push(py::Value::string(b)); }), "instrument path");
    }
    caseRun("record without model_id", writeRecord([](py::Value& r) { r.erase("model_id"); }), "no model_id");
    caseRun("record without date", writeRecord([](py::Value& r) { r.set("date", py::Value::string("today")); }), "no ISO date");
    caseRun("record without files_read", writeRecord([](py::Value& r) { r.set("files_read", py::Value::array()); }), "no files_read");
    caseRun("record set hash differs", writeRecord([](py::Value& r) { r.set("set_sha256", py::Value::string(string(64, '0'))); }),
            "set_sha256 differs");
    caseRun("record missing", [](Synthetic& s) { fs::remove(s.repo / kRecordFile); }, "authoring record missing");
    caseRun("record without git_blob_ids", writeRecord([](py::Value& r) { r.erase("git_blob_ids"); }), "git_blob_ids must list");
    caseRun("record blob ids differ from the files",
            writeRecord([](py::Value& r) { r["git_blob_ids"].at(0) = py::Value::string(string(40, '0')); }), "git_blob_ids differ");

    // US2 in a git work tree (needs the job driver): index entries compared by blob id, untracked files hashed.
    bool done = true;
    if (env.jobs && env.jobs->enabled()) {
        struct GitCase {
            string name, tag;
            int kind;  // 0 clean, 1 staged copy, 2 untracked copy
            const char* expect;
        };
        const vector<GitCase> gcs = {{"git: clean index", "clean", 0, nullptr},
                                     {"git: staged holdout copy", "staged", 1, "equals a sealed holdout file"},
                                     {"git: untracked holdout copy", "untracked", 2, "equals a sealed holdout file"}};
        for (const auto& g : gcs) {
            Env e = env;
            e.pending = false;
            bool fresh = false;
            const fs::path tmp = env.jobs->scratch("seal-git-" + g.tag, &fresh);
            const fs::path repo = tmp / "repo";
            if (fresh) build(tmp, schema);
            const vector<string> initArgv = {env.git, "init", "-q", utf8(repo)};
            const auto init = env.jobs->get("seal-git-" + g.tag + "-init", tmp, initArgv, 120);
            if (!init) {
                done = false;
                continue;
            }
            if (init->exit != 0) {
                out.push_back({g.name, false, g.name + ": git init failed"});
                continue;
            }
            const vector<string> addArgv = {env.git, "-C", utf8(repo), "add", "-A"};
            if (!env.jobs->get("seal-git-" + g.tag + "-add", tmp, addArgv, 120)) {
                done = false;
                continue;
            }
            Synthetic s;
            s.repo = repo;
            s.root = tmp / "holdout";
            if (g.kind == 1) {
                // the planted copy: the bytes of the synthetic holdout file
                writeFile(repo / "notes/kept.txt", docjobs::readBytes(s.root / "sidecars/brief-07.targets.json"));
                const vector<string> add2 = {env.git, "-C", utf8(repo), "add", "notes/kept.txt"};
                if (!env.jobs->get("seal-git-" + g.tag + "-add2", tmp, add2, 120)) {
                    done = false;
                    continue;
                }
            } else if (g.kind == 2) {
                writeFile(repo / "draft.mgl", docjobs::readBytes(s.root / "songs/song-09.mgl"));
            }
            const auto res = runRepo(e, repo, s.root, std::nullopt);
            if (!res) {
                done = false;
                continue;
            }
            judge(g.name, res->errors, g.expect);
        }
    }
    caseRun("batch 5", [](Synthetic& s) { writeFile(s.repo / kIdMap, R"({"features": [{"r6": "R6-245", "batch": 5}]})"); }, "batch 5");

    // Sidecar negative case (shared holdout directory mode) and own-fixture paths are not instruments.
    {
        TempTree td("seal-sc");
        Synthetic s = build(td.root(), schema);
        auto bad = *py::loads(s.data("sidecars/brief-03.targets.json"));
        bad["length_bars"].set("value", py::Value::integer(99));
        const string data = py::dumps(bad);
        writeFile(s.root / "sidecars/brief-03.targets.json", data);
        vector<Entry> entries;
        for (const auto& [rel, d] : s.files)
            entries.emplace_back(rel == "sidecars/brief-03.targets.json" ? sha256Hex(data) : sha256Hex(d), rel);
        const auto errs = checkHoldoutRoot(s.root, entries, s.repo / kSchemaFile, std::nullopt).first;
        bool hit = false;
        for (const auto& e : errs)
            if (e.find("sidecar invalid") != string::npos) hit = true;
        out.push_back({"invalid sidecar", hit, hit ? "" : "invalid sidecar: expected failure, got " + reprErrors(errs)});
    }
    for (const char* own : {kHashFile, kSchemaFile, "docs/lab/round6/prompts.md (preamble and R6-245 section only)", "docs/mgl/README.md"}) {
        const bool inst = isInstrumentPath(own);
        out.push_back({string("own path ") + own, !inst, inst ? string("own or allowed path classified as instrument: ") + own : ""});
    }
    return done;
}

struct Options {
    bool all = false, seal = false;
    std::optional<string> holdoutRoot, out;
    string git = "git";
    string error;
};

Options parse(const vector<string>& args) {
    Options o;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const string& a = args[i];
        auto value = [&](std::optional<string>& slot) {
            if (i + 1 < args.size()) slot = args[++i];
            else o.error = a + " needs a value";
        };
        if (a == "--all") o.all = true;
        else if (a == "--seal") o.seal = true;
        else if (a == "--holdout-root") value(o.holdoutRoot);
        else if (a == "--out") value(o.out);
        else if (a == "--git") {
            std::optional<string> g;
            value(g);
            if (g) o.git = *g;
        } else o.error = "unknown argument: " + a;
    }
    return o;
}

fs::path holdoutRootOf(const Options& o, const fs::path& repo) {
    if (o.holdoutRoot) return fs::absolute(pathFromUtf8(*o.holdoutRoot));
    return mainCheckout(repo) / "out" / kSharedHoldoutFolder;
}

// Former seal_holdout.py: hash the holdout directory, write the hash file, print a JSON verification summary. It never
// copies, prints or commits holdout content.
int runSealMode(const Options& o, const fs::path& repo) {
    const fs::path root = holdoutRootOf(o, repo);
    const fs::path out = o.out ? fs::absolute(pathFromUtf8(*o.out)) : repo / kHashFile;
    const auto files = sortedFiles(root);
    vector<Entry> entries;
    for (const auto& rel : files) entries.emplace_back(sha256Hex(docjobs::readBytes(root / pathFromUtf8(rel))), rel);
    const string text = renderHashFile(entries);
    Parsed parsed = parseHashFile(text);
    auto errors = parsed.errors;
    const auto schema = py::loads(py::readText(repo / kSchemaFile).value_or(""));
    int valid = 0;
    for (const auto& rel : files) {
        if (rel.rfind("sidecars/", 0) != 0) continue;
        string err;
        const auto doc = py::loads(py::readText(root / pathFromUtf8(rel)).value_or(""), &err);
        vector<string> errs;
        if (!doc) errs.push_back(err);
        else if (schema) errs = validateSidecar(*doc, *schema, stemOf(rel));
        if (!errs.empty()) errors.push_back(rel + ": " + py::reprList(errs));
        else ++valid;
    }
    if (!errors.empty()) {
        for (const auto& e : errors) std::cout << "FAIL: " << e << "\n";
        return kExitDefects;
    }
    writeFile(out, text);
    const auto [reErrs, msg] = checkHoldoutRoot(root, parsed.entries, repo / kSchemaFile, std::nullopt);
    vector<string> blobs;
    for (const auto& rel : files) blobs.push_back(gitBlobId(docjobs::readBytes(root / pathFromUtf8(rel))));
    std::sort(blobs.begin(), blobs.end());
    py::Value sum = py::Value::object();
    sum.set("files_hashed", py::Value::integer(static_cast<long long>(parsed.entries.size())));
    sum.set("mismatches", py::Value::integer(static_cast<long long>(reErrs.size())));
    sum.set("sidecars_valid", py::Value::integer(valid));
    sum.set("set_sha256", parsed.setHash ? py::Value::string(*parsed.setHash) : py::Value());
    sum.set("check", py::Value::string(msg));
    py::Value b = py::Value::array();
    for (const auto& x : blobs) b.push(py::Value::string(x));
    sum.set("git_blob_ids", b);
    std::cout << py::dumps(sum, 2, true) << "\n";
    return reErrs.empty() ? kExitOk : kExitDefects;
}

int run(const Context& ctx) {
    vector<string> args = ctx.args;
    docjobs::Jobs jobs = docjobs::Jobs::fromArgs(args);
    const Options o = parse(args);
    if (!o.error.empty()) {
        std::cout << "holdout-sealed: " << o.error << "\n";
        return kExitError;
    }
    if (o.seal) return runSealMode(o, ctx.root);
    Env env;
    env.jobs = &jobs;
    env.git = o.git;
    vector<CaseResult> cases;
    bool stDone = true;
    if (o.all) stDone = selfTestSeal(cases, ctx.root, env);
    std::optional<RepoResult> repo;
    bool stFailed = false;
    for (const auto& c : cases) stFailed = stFailed || !c.ok;
    if (!(stDone && stFailed)) repo = runRepo(env, ctx.root, holdoutRootOf(o, ctx.root), std::nullopt, ctx.files);
    if (!stDone || jobs.pending()) return jobs.flush();
    if (o.all) {
        for (const auto& c : cases)
            if (!c.ok) std::cout << "SELF-TEST FAIL: " << c.name << ": " << c.reason << "\n";
        if (stFailed) return kExitDefects;
        std::cout << "self-test: OK\n";
    }
    if (!repo->msg.empty()) std::cout << repo->msg << "\n";
    for (const auto& e : repo->errors) std::cout << "FAIL: " << e << "\n";
    if (!repo->errors.empty()) {
        std::cout << "holdout sealed: " << repo->errors.size() << " problem(s)\n";
        return kExitDefects;
    }
    std::cout << "holdout sealed: OK\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    vector<string> args = ctx.args;
    docjobs::Jobs jobs = docjobs::Jobs::fromArgs(args);
    const Options o = parse(args);
    Env env;
    env.jobs = &jobs;
    env.git = o.git;
    vector<CaseResult> cases;
    const bool done = selfTestSeal(cases, ctx.root, env);
    if (!done || jobs.pending()) std::exit(jobs.flush());
    for (const auto& k : cases) c.expect(k.name, k.ok, k.reason);
    // parser and helper cases
    c.expect("main checkout of a folder without .git is itself", [] {
        TempTree t("seal-main");
        return mainCheckout(t.root()) == t.root();
    }());
    c.expect("main checkout from a worktree .git file", [] {
        TempTree t("seal-wt");
        writeFile(t.root() / "main/.git/worktrees/w/commondir", "../..\n");
        writeFile(t.root() / "w/.git", "gitdir: " + utf8(t.root() / "main/.git/worktrees/w") + "\n");
        std::error_code ec;
        return fs::equivalent(mainCheckout(t.root() / "w"), t.root() / "main", ec);
    }());
    c.expect("git blob id of empty", gitBlobId("") == "e69de29bb2d1d6434b8b29ae775ad8c2e48c5391");
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(holdout_sealed, "holdout-sealed",
              "MG-649/MG-866: Round 6 sealed holdout (hash file, schema, absence, authoring record, batch rule, seal)",
              mg::repo_check::run, mg::repo_check::selfTest);
