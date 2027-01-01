// Port of `ledger.py validate` (MG-837). Function and variable names follow scripts/ledger.py so the two can
// be read side by side: validate(), _prefetch_git(), _validate_body(), dependency_rules(), round2_rules(),
// wording_drift_problem(), id_set_change(). Where Python raises, PythonError is thrown (empty stdout, exit 1).
#include "validate.h"

#include "archive.h"
#include "commands.h"
#include "mgid.h"
#include "process.h"
#include "pyfmt.h"
#include "references.h"
#include "repath.h"
#include "sha256.h"
#include "text.h"

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <random>
#include <future>
#include <map>
#include <memory>
#include <set>
#include <unordered_map>

namespace mgledger {

namespace {

constexpr long long ROUND2_FIRST = 137;
const std::string kKeySep(1, static_cast<char>(30));  // separates the two parts of a (run_id, name) key
const std::set<std::string> STATES = {"pending", "in_progress", "pass", "blocked", "failed"};
const std::set<std::string> REAL_STATES = {"not_applicable", "pending", "blocked", "pass"};
// NON_MOCK_KINDS - {"native-windows"}
const std::set<std::string> REAL_EVIDENCE_KINDS = {"real-model",       "real-audio-device", "daw",
                                                   "human-listening",  "clean-vm",          "real-integration",
                                                   "real-desktop",     "real-performance",  "real-recovery",
                                                   "real-midi-device"};
const char* const SPEC_DOCS[] = {"spec.md", "plan.md", "tasks.md", "checklists/requirements.md"};

using GitAnswer = std::pair<int, std::string>;

std::string joinKey(const std::vector<std::string>& args) {
    std::string k;
    for (const auto& a : args) {
        k += a;
        k.push_back('\x1f');
    }
    return k;
}

std::vector<std::string> splitKey(const std::string& k) {
    std::vector<std::string> out;
    size_t s = 0;
    for (size_t i = 0; i < k.size(); ++i) {
        if (k[i] == '\x1f') {
            out.push_back(k.substr(s, i - s));
            s = i + 1;
        }
    }
    return out;
}

// The git answer cache across runs at one HEAD, as ledger.py's _disk_cache_path() (RP-172 B) but in a file of its
// own (mg-ledger-cpp-git-<tag>.json beside ledger.py's mg-ledger-git-<tag>.json) so the two tools never read each
// other's files; R6-264 may merge them. Only answers that cannot change for a fixed (revision, HEAD) pair are kept.
// MG_LEDGER_GIT_CACHE=0 turns it off. A cache problem only costs time, never changes a result.
std::optional<fs::path> diskCachePath(const fs::path& root, const std::string& head) {
    const char* env = std::getenv("MG_LEDGER_GIT_CACHE");  // NOLINT(concurrency-mt-unsafe): read once
    if (env && std::string(env) == "0") return std::nullopt;
    if (head.size() < 40 || head.size() > 64) return std::nullopt;
    for (char c : head)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return std::nullopt;
    std::error_code ec;
    fs::path canon = fs::weakly_canonical(root, ec);
    if (ec) canon = root;
    std::string s = pathToUtf8(canon);
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    fs::path dir = fs::temp_directory_path(ec);
    if (ec) return std::nullopt;
    // Chore C11 (2026-12-06): a repository inside the temporary folder is a planted test tree with a random name that
    // is never opened again; a cache file for it only piled up in %TEMP% (governance.temp_leak). No disk cache there.
    std::string tmp = pathToUtf8(fs::weakly_canonical(dir, ec));
    if (!ec) {
        for (char& c : tmp)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        while (!tmp.empty() && (tmp.back() == '/' || tmp.back() == '\\')) tmp.pop_back();
        if (!tmp.empty() && s.size() > tmp.size() && s.compare(0, tmp.size(), tmp) == 0 &&
            (s[tmp.size()] == '/' || s[tmp.size()] == '\\'))
            return std::nullopt;
    }
    ec.clear();
    return dir /("mg-ledger-cpp-git-" + sha256Hex(s).substr(0, 16) + ".json");
}

std::map<std::string, GitAnswer> loadDiskCache(const fs::path& root, const std::string& head) {
    std::map<std::string, GitAnswer> out;
    auto p = diskCachePath(root, head);
    if (!p) return out;
    try {
        auto bytes = readFileBytes(*p);
        if (!bytes) return out;
        Value v = parse(*bytes);
        const Value* h = v.find("head");
        const Value* e = v.find("entries");
        if (!h || !h->isString() || h->text != head || !e || !e->isArray()) return out;
        for (const Value& row : e->arr) {
            if (!row.isArray() || row.arr.size() != 3 || !row.arr[0].isArray() ||
                row.arr[1].kind != Value::Kind::Int || !row.arr[2].isString())
                return {};
            std::vector<std::string> args;
            for (const Value& a : row.arr[0].arr) {
                if (!a.isString()) return {};
                args.push_back(a.text);
            }
            out[joinKey(args)] = {std::stoi(row.arr[1].text), row.arr[2].text};
        }
    } catch (const std::exception&) {
        return {};
    }
    return out;
}

// Chore C49 (2026-12-07): one cache file per checkout path, so removed worktrees, slots and gate worktrees left their
// files behind in %TEMP% (with ledger.py's old mg-ledger-git-*.json). When a checkout writes its cache file for the first
// time (a new checkout, so this scan is rare), remove cache files and stray .tmp parts of both names in the same folder
// that were not written for 7 days. Only those names, only that folder; a removed cache only costs time.
void pruneStaleDiskCaches(const fs::path& dir, const fs::path& keep) {
    std::error_code ec;
    const auto now = fs::file_time_type::clock::now();
    for (auto it = fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::directory_iterator(); it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        const bool ours = name.rfind("mg-ledger-cpp-git-", 0) == 0 || name.rfind("mg-ledger-git-", 0) == 0;
        const bool json = name.size() > 5 && (name.compare(name.size() - 5, 5, ".json") == 0 || name.compare(name.size() - 4, 4, ".tmp") == 0);
        if (!ours || !json || it->path() == keep) continue;
        std::error_code fe;
        if (!it->is_regular_file(fe) || fe) continue;
        const auto when = fs::last_write_time(it->path(), fe);
        if (fe || now - when < std::chrono::hours(24 * 7)) continue;
        fs::remove(it->path(), fe);
    }
}

void storeDiskCache(const fs::path& root, const std::string& head, const std::map<std::string, GitAnswer>& cache) {
    auto p = diskCachePath(root, head);
    if (!p) return;
    Value entries;
    entries.kind = Value::Kind::Array;
    for (const auto& [k, ans] : cache) {
        std::vector<std::string> args = splitKey(k);
        if (!args.empty() && args[0] == "cat-file" && ans.first != 0) continue;  // a missing object may arrive later
        Value key;
        key.kind = Value::Kind::Array;
        for (auto& a : args) key.arr.push_back(Value::str(a));
        Value row;
        row.kind = Value::Kind::Array;
        row.arr.push_back(std::move(key));
        row.arr.push_back(Value::integer(ans.first));
        row.arr.push_back(Value::str(ans.second));
        entries.arr.push_back(std::move(row));
    }
    Value doc;
    doc.kind = Value::Kind::Object;
    doc.set("head", Value::str(head));
    doc.set("entries", std::move(entries));
    std::random_device rd;
    fs::path tmp = *p;
    tmp += "." + std::to_string(rd()) + ".tmp";
    std::error_code ec;
    const bool first = !fs::exists(*p, ec);
    if (writeFileBytes(tmp, dumpIndent2(doc))) {
        fs::rename(tmp, *p, ec);
        if (!ec) {
            if (first) pruneStaleDiskCaches(p->parent_path(), *p);
            return;
        }
    }
    fs::remove(tmp, ec);
}

// `x in SET_OF_STR` (absent counts as None); TypeError for unhashable values
bool inStrSet(const Value* v, const std::set<std::string>& s) {
    if (!v) return false;
    if (v->isArray() || v->isObject()) throw PythonError("TypeError: unhashable type");
    return v->isString() && s.count(v->text) > 0;
}

bool eqStr(const Value* v, const char* s) {
    return v && v->isString() && v->text == s;
}

// a == b where an absent value is None
bool eqOpt(const Value* a, const Value* b) {
    Value none;
    return pyEq(a ? *a : none, b ? *b : none);
}

std::string strOpt(const Value* v) {
    return v ? pyStr(*v) : std::string("None");
}

bool truthyOpt(const Value* v) {
    return v && pyTruthy(*v);
}

// _SAFE_REV = [0-9A-Za-z_./~^@{}-]+
bool safeRev(const std::string& r) {
    if (r.empty()) return false;
    for (char c : r) {
        bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
                  c == '.' || c == '/' || c == '~' || c == '^' || c == '@' || c == '{' || c == '}' || c == '-';
        if (!ok) return false;
    }
    return true;
}

// _SAFE_SPEC = [0-9A-Za-z_.-]+(?:/[0-9A-Za-z_.-]+)*
bool safeSpec(const std::string& s) {
    if (s.empty() || s.front() == '/' || s.back() == '/') return false;
    char prev = '/';
    for (char c : s) {
        bool word = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
                    c == '.' || c == '-';
        if (c == '/') {
            if (prev == '/') return false;
        } else if (!word) {
            return false;
        }
        prev = c;
    }
    return true;
}

std::vector<std::string> splitLinesAscii(const std::string& s) {
    std::vector<std::string> out;
    size_t a = 0;
    while (a < s.size()) {
        size_t b = s.find('\n', a);
        if (b == std::string::npos) b = s.size();
        out.push_back(s.substr(a, b - a));
        a = b + 1;
    }
    return out;
}

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

bool hasNul(const std::string& s) {
    return s.find('\0') != std::string::npos;
}

// read_text(encoding="utf-8", errors="replace") with universal newlines
std::u32string readTextReplace(const fs::path& p) {
    auto b = readFileBytes(p);
    if (!b) throw PythonError("OSError: cannot read " + pathToUtf8(p));
    return decodeUtf8Replace(universalNewlines(*b));
}

// re.search(r"^\s*[-*] \[ \]", text, re.M)
bool hasUncheckedItem(const std::u32string& t) {
    size_t i = 0;
    while (i <= t.size()) {
        size_t j = i;
        while (j < t.size() && isPySpace(t[j])) ++j;
        if (j + 5 <= t.size() && (t[j] == U'-' || t[j] == U'*') && t[j + 1] == U' ' &&
            t[j + 2] == U'[' && t[j + 3] == U' ' && t[j + 4] == U']')
            return true;
        size_t nl = t.find(U'\n', i);
        if (nl == std::u32string::npos) break;
        i = nl + 1;
    }
    return false;
}

// REQ_ID_RE = \b(?:FR|SC)-\d{3,}[a-z]?\b ; findall
std::set<std::string> reqIds(const std::u32string& t) {
    std::set<std::string> out;
    size_t i = 0;
    while (i + 3 <= t.size()) {
        bool head = ((t[i] == U'F' && t[i + 1] == U'R') || (t[i] == U'S' && t[i + 1] == U'C')) && t[i + 2] == U'-';
        if (!head || (i > 0 && isPyWord(t[i - 1]))) {
            ++i;
            continue;
        }
        size_t j = i + 3;
        while (j < t.size() && isPyDigit(t[j])) ++j;
        if (j - (i + 3) < 3) {
            ++i;
            continue;
        }
        size_t end = 0;
        if (j < t.size() && t[j] >= U'a' && t[j] <= U'z' && (j + 1 >= t.size() || !isPyWord(t[j + 1]))) end = j + 1;
        else if (j >= t.size() || !isPyWord(t[j])) end = j;
        if (!end) {
            ++i;
            continue;
        }
        out.insert(u32ToWtf8(t.substr(i, end - i)));
        i = end;
    }
    return out;
}

class Validator {
public:
    Validator(const Value& d, const Paths& paths) : d_(d), P_(paths), root_(paths.root) {}

    std::vector<std::string> run();
    size_t absent() const { return absent_; }

private:
    const Value& d_;
    const Paths& P_;
    fs::path root_;
    std::vector<std::string> errs_;
    size_t absent_ = 0;  // recorded evidence references whose file is not available locally (owner 2026-12-05)
    bool cacheOn_ = false;
    std::map<std::string, GitAnswer> cache_;
    std::map<std::string, GitAnswer> stored_;  // answers of earlier runs at the same HEAD (disk cache)
    std::map<std::string, std::shared_ptr<Value>> manifests_;  // nullptr: unreadable
    std::vector<const Value*> feats_;
    std::vector<Value> featStore_;
    std::unordered_map<std::string, const Value*> by_;
    std::map<std::string, const PlanFeature*> plan_;
    std::vector<PlanFeature> planFeats_;
    int rc_ = -1;
    std::string head_;

    void err(const std::string& e) { errs_.push_back(e); }

    GitAnswer gitRun(const std::vector<std::string>& args, const std::optional<std::string>& in = std::nullopt) const {
        return gitRunLocale(root_, args, in);
    }

    GitAnswer git(const std::vector<std::string>& args) {
        if (cacheOn_) {
            auto it = cache_.find(joinKey(args));
            if (it != cache_.end()) return it->second;
        }
        return gitRun(args);
    }

    fs::path rpath(const std::string& s) const {
        fs::path q = pathFromUtf8(s);
        return q.is_absolute() ? q : root_ / q;
    }

    static long long idNumber(const Value& fid) {
        if (!fid.isString()) throw PythonError("TypeError: id is not a str");
        return pyIntOfString(pySliceFrom(fid.text, 3));
    }

    void prefetch();
    void body();
    void dependencyRules();
    void round8Rules();
    void round2Rules(const Value& f, bool haveGit);
    std::string wordingDriftProblem(const Value& f, const std::string& rev, const std::string& sp);
    // chore C39: true when every changed spec.md/plan.md in `changed` (HEAD blob, recorded repaths reversed) equals
    // its blob at the gated revision; one git cat-file call for all features on first use
    bool repathExplains(const std::string& rev, const std::string& changed);
    void repathPrefetch();
    bool repathDone_ = false;
    std::map<std::string, bool> repathOk_;  // "<rev> <path>" -> accepted
    std::string idSetChange(const std::string& sp, const std::string& rev) { return idSetChangeAt(root_, sp, rev); }
    std::optional<std::string> docBlob(const std::string& rel) const { return docBlobAt(root_, rel); }
    std::shared_ptr<Value> readManifest(const fs::path& p);
};

std::vector<std::string> Validator::run() {
    const Value& features = pyItem(d_, "features");
    if (features.isArray()) {
        for (const auto& f : features.arr) feats_.push_back(&f);
    } else {
        featStore_ = pyIter(features);
        for (const auto& f : featStore_) feats_.push_back(&f);
    }
    std::vector<const Value*> ids;
    for (const Value* f : feats_) ids.push_back(&pyItem(*f, "id"));
    planFeats_ = parseSpec(P_);
    std::vector<std::string> planned;
    for (const auto& f : planFeats_) planned.push_back(f.id);
    bool contiguous = planned.size() >= 581;
    // Four-digit chore 2026-12-09: MG-001, MG-002, ... by number (mgid.h); the only gap allowed is the unused tail of
    // the Round 7 reservation MG-994..MG-999 before MG-1000. A plan that stays at or below MG-993 checks as before.
    long long prevId = 0;
    for (size_t i = 0; contiguous && i < planned.size(); ++i) {
        const auto n = mgid::number(planned[i]);
        if (!n || !mgid::planSuccessor(prevId, *n)) contiguous = false;
        else prevId = *n;
    }
    if (!contiguous) err("plan IDs must be unique and contiguous from MG-001");
    std::vector<Amendment> amendments = round6Amendments(P_);
    std::optional<long long> n = declaredTotal(d_, amendments);
    const long long np = static_cast<long long>(planned.size());
    if (n && *n > np) err("plan defines " + std::to_string(np) + " IDs but the ledger declares " + std::to_string(*n));
    if (std::string e = planIdsWithoutRecord(d_, planFeats_, P_); !e.empty()) err(e);  // MG-3434
    std::vector<std::string> expected = planned;
    if (n && *n <= np) {
        long long k = *n >= 0 ? *n : std::max(0LL, np + *n);
        expected.resize(static_cast<size_t>(k));
    }
    bool same = ids.size() == expected.size();
    for (size_t i = 0; same && i < ids.size(); ++i) same = ids[i]->isString() && ids[i]->text == expected[i];
    if (!same) {
        err(expected.empty() ? std::string("feature IDs missing from plan")
                             : "feature IDs must be exactly " + expected.front() + ".." + expected.back() + " in order");
    }
    for (const Value* f : feats_) by_[pyHashKey(pyItem(*f, "id"))] = f;
    for (const auto& f : planFeats_) plan_["S" + f.id] = &f;
    auto [rc, head] = gitRun({"rev-parse", "HEAD"});
    rc_ = rc;
    head_ = head;
    if (rc_ == 0) prefetch();
    body();
    if (const Value* bl = d_.find("backlog")) {  // MG-3434: the consolidated backlog block
        const Value* fi = bl->isObject() ? bl->find("first_id") : nullptr;
        const Value* c = bl->isObject() ? bl->find("count") : nullptr;
        const Value* pl = bl->isObject() ? bl->find("plan") : nullptr;
        if (!bl->isObject()) err("backlog block is not an object");
        else if (!fi || !fi->isString() || !mgid::isCanonical(fi->text)) err("backlog first_id is not an MG id");
        else if (!c || c->kind != Value::Kind::Int || c->text.rfind("-", 0) == 0) err("backlog count is not an integer >= 0");
        else if (!pl || !pl->isString()) err("backlog plan is not a string");
        else if (n) {  // the block starts at the first plan id after the records the append blocks declare
            const long long first = *n - std::stoll(c->text);
            if (first >= 0 && first < np && fi->text != planned[static_cast<size_t>(first)])
                err("backlog first_id is " + fi->text + " but the first record after the declared blocks is " +
                    planned[static_cast<size_t>(first)]);
        }
    }
    if (d_.isObject())  // owner decision 97: archived rows and the archived_from pointer
        for (const auto& e : archivedRowProblems(d_, root_, rc_ == 0)) err(e);
    if (d_.isObject() && d_.find("path_repins")) {  // chore C39: recorded repaths are well formed, never registration
        const std::vector<std::string> reg = rc_ == 0 ? registrationPaths(root_, "HEAD") : kRegistrationFixed;
        for (const auto& e : repinProblems(d_, reg)) err(e);
    }
    for (const auto& e : referenceViolations(d_)) err(e);  // MG-2151: nothing without a "references" list
    return errs_;
}

void Validator::prefetch() {
    struct Want {
        std::string rev;
        std::optional<std::string> sp;
    };
    std::vector<Want> want;
    stored_ = loadDiskCache(root_, head_);
    for (const Value* f : feats_) {
        const Value* rev = pyGet(*f, "source_revision");
        if (!truthyOpt(rev) || !eqStr(pyGet(*f, "state"), "pass") || idNumber(pyItem(*f, "id")) < ROUND2_FIRST)
            continue;
        const Value* spv = pyGet(*f, "spec_path");
        std::optional<std::string> sp;
        if (truthyOpt(spv)) {
            const std::string& s = pyRequireStr(*spv, "Path()");
            if (!pathFromUtf8(s).is_absolute()) sp = s;
        }
        if (!rev->isString()) throw PythonError("TypeError: source_revision is not a str");
        std::vector<std::string> keys = {joinKey({"cat-file", "-e", rev->text + "^{commit}"}),
                                         joinKey({"merge-base", "--is-ancestor", rev->text, head_})};
        if (sp)
            keys.push_back(joinKey({"diff", "--name-only", rev->text, "HEAD", "--", *sp + "/spec.md", *sp + "/plan.md"}));
        bool all = true;
        for (const auto& k : keys) all = all && stored_.count(k) > 0;
        if (all) {
            for (const auto& k : keys) cache_[k] = stored_[k];
            continue;
        }
        want.push_back(Want{rev->text, sp});
    }
    std::set<std::string> revs;
    for (const auto& w : want) revs.insert(w.rev);
    std::vector<std::string> batch;
    for (const auto& r : revs)
        if (safeRev(r)) batch.push_back(r);
    std::map<std::string, std::string> resolved;
    if (!batch.empty()) {
        std::string in;
        for (const auto& r : batch) in += r + "^{commit}\n";
        auto [rc, out] = gitRun({"cat-file", "--batch-check"}, in);
        std::vector<std::string> lines = rc == 0 ? splitLinesAscii(out) : std::vector<std::string>{};
        if (lines.size() == batch.size()) {
            for (size_t i = 0; i < batch.size(); ++i) {
                const std::string& r = batch[i];
                const std::string& line = lines[i];
                auto parts = pySplitWs(wtf8ToU32(line));
                if (parts.size() == 3 && parts[1] == U"commit") {
                    resolved[r] = u32ToWtf8(parts[0]);
                    cache_[joinKey({"cat-file", "-e", r + "^{commit}"})] = {0, ""};
                } else if (line.size() >= 8 && line.compare(line.size() - 8, 8, " missing") == 0) {
                    cache_[joinKey({"cat-file", "-e", r + "^{commit}"})] = {1, ""};
                }
            }
        }
    }
    if (!resolved.empty()) {
        auto [rc, out] = gitRun({"rev-list", head_});
        if (rc == 0) {
            std::set<std::u32string> reach;
            for (auto& x : pySplitWs(wtf8ToU32(out))) reach.insert(x);
            for (const auto& [r, full] : resolved)
                cache_[joinKey({"merge-base", "--is-ancestor", r, head_})] =
                    reach.count(wtf8ToU32(full)) ? GitAnswer{0, ""} : GitAnswer{1, ""};
        }
    }
    std::set<std::string> diffRevs;
    for (const auto& w : want)
        if (w.sp && resolved.count(w.rev) && safeSpec(*w.sp)) diffRevs.insert(w.rev);
    std::map<std::string, GitAnswer> diffs;
    std::vector<std::string> dr(diffRevs.begin(), diffRevs.end());
    for (size_t i = 0; i < dr.size(); i += 4) {
        std::vector<std::pair<std::string, std::future<GitAnswer>>> jobs;
        for (size_t k = i; k < std::min(dr.size(), i + 4); ++k) {
            std::string r = dr[k];
            jobs.emplace_back(r, std::async(std::launch::async, [this, r] {
                                  return gitRun({"diff", "--name-only", "--no-renames", r, "HEAD"});
                              }));
        }
        for (auto& [r, fut] : jobs) diffs[r] = fut.get();
    }
    for (const auto& w : want) {
        if (!w.sp) continue;
        auto it = diffs.find(w.rev);
        if (it == diffs.end() || it->second.first != 0) continue;
        std::string a = *w.sp + "/spec.md", b = *w.sp + "/plan.md";
        std::string changed;
        for (const auto& p : splitLinesAscii(it->second.second)) {
            if (p == a || p == b) {
                if (!changed.empty()) changed.push_back('\n');
                changed += p;
            }
        }
        cache_[joinKey({"diff", "--name-only", w.rev, "HEAD", "--", a, b})] = {0, changed};
    }
    if (!want.empty()) {
        std::map<std::string, GitAnswer> merged = stored_;
        for (const auto& [k, v] : cache_) merged[k] = v;
        storeDiskCache(root_, head_, merged);
    }
    cacheOn_ = true;
}

void Validator::body() {
    Value emptyObj;
    emptyObj.kind = Value::Kind::Object;
    for (const Value* fp : feats_) {
        const Value& f = *fp;
        const Value& fidV = pyItem(f, "id");
        const std::string fid = pyStr(fidV);
        const Value& st = pyItem(f, "state");
        if (isArchivedRow(f)) {  // owner decision 97: a compact stub; archivedRowProblems() checks it against its parent
            const Value* rev = pyGet(f, "source_revision");
            if (rc_ == 0 && rev && rev->isString() && idNumber(fidV) >= ROUND2_FIRST && eqStr(&st, "pass")) {
                if (git({"cat-file", "-e", rev->text + "^{commit}"}).first != 0)
                    err(fid + ": source_revision " + rev->text + " does not exist");
                else if (git({"merge-base", "--is-ancestor", rev->text, head_}).first != 0)
                    err(fid + ": source_revision " + rev->text + " is not an ancestor of HEAD (stale source)");
            }
            continue;
        }
        if (!inStrSet(&st, STATES)) {
            err(fid + ": invalid state " + pyStr(st));
            continue;
        }
        if ((st.text == "blocked" || st.text == "failed") && !truthyOpt(pyGet(f, "blocker")))
            err(fid + ": " + st.text + " requires blocker text");
        const Value* rvp = pyGet(f, "real_validation");
        const Value& rv = rvp ? *rvp : emptyObj;
        const Value* rvState = pyGet(rv, "state");
        if (!inStrSet(rvState, REAL_STATES)) err(fid + ": invalid real_validation state");
        if (eqStr(rvState, "pass")) {
            const Value* ev = pyGet(rv, "evidence");
            bool any = false;
            if (ev) {
                for (const Value& e : pyIter(*ev)) {
                    if (inStrSet(pyGet(e, "kind"), REAL_EVIDENCE_KINDS)) {
                        any = true;
                        break;
                    }
                }
            }
            if (!any) err(fid + ": real_validation pass requires real (non-mock, non-build) evidence");
        }
        if (st.text != "pass") continue;
        for (const Value& p : pyIter(pyItem(f, "predecessors"))) {
            auto it = by_.find(pyHashKey(p));
            const Value* pst = it == by_.end() ? nullptr : pyGet(*it->second, "state");
            if (!eqStr(pst, "pass") && !truthyOpt(pyGet(f, "divergence")))
                err(fid + ": pass with predecessor " + pyStr(p) + " not passed (skipped dependency) and no divergence note");
        }
        const Value* checksP = pyGet(f, "checks");
        Value emptyArr;
        emptyArr.kind = Value::Kind::Array;
        const Value& checks = checksP ? *checksP : emptyArr;
        if (!pyTruthy(checks)) err(fid + ": pass without checks (fake pass)");
        bool native = false;
        for (const Value& c : pyIter(checks)) {
            if (eqStr(pyGet(c, "kind"), "native-windows")) {
                native = true;
                break;
            }
        }
        if (!native) err(fid + ": pass without native-windows evidence (mock-only cannot pass)");
        for (const Value& c : pyIter(checks)) {
            const Value* ec = pyGet(c, "exit_code");
            Value zero = Value::integer(0);
            if (!ec || !pyEq(*ec, zero))
                err(fid + ": check '" + strOpt(pyGet(c, "name")) + "' exit_code " + strOpt(ec));
            const Value* logV = pyGet(c, "log");
            std::string logS = logV ? pyRequireStr(*logV, "ROOT / log") : std::string();
            fs::path log = root_ / pathFromUtf8(logS);
            if (logS.empty() || hasNul(logS)) {
                err(fid + ": missing evidence log " + strOpt(logV));  // no log recorded: a defective record
            } else if (!isFile(log)) {
                ++absent_;  // .autonomy/evidence/ is local only (not in git): absent is not an error
            } else {
                auto sha = sha256File(log);
                if (!sha) throw PythonError("OSError: cannot read " + logS);
                const Value* want = pyGet(c, "log_sha256");
                if (!(want && want->isString() && want->text == *sha))
                    err(fid + ": evidence hash mismatch for " + strOpt(logV));
            }
        }
        const Value* rev = pyGet(f, "source_revision");
        if (!truthyOpt(rev)) {
            err(fid + ": pass without source_revision");
        } else if (rc_ == 0) {
            if (idNumber(fidV) < ROUND2_FIRST) {
                // round-1 records are frozen; baseline_check.py verifies them
            } else {
                std::string r = pyStr(*rev);
                if (git({"cat-file", "-e", r + "^{commit}"}).first != 0)
                    err(fid + ": source_revision " + r + " does not exist");
                else if (git({"merge-base", "--is-ancestor", r, head_}).first != 0)
                    err(fid + ": source_revision " + r + " is not an ancestor of HEAD (stale source)");
            }
        }
    }
    const Value* cur = d_.find("current");
    if (!by_.count(pyHashKey(cur ? *cur : Value{}))) err("current feature invalid");
    dependencyRules();
    round8Rules();
    for (const Value* fp : feats_) {
        const Value& f = *fp;
        if (isArchivedRow(f)) continue;
        const Value* rvp = pyGet(f, "real_validation");
        const Value& rv = rvp ? *rvp : emptyObj;
        if (eqStr(pyGet(rv, "state"), "blocked")) {
            const Value* note = pyGet(rv, "note");
            std::string s = truthyOpt(note) ? pyStr(*note) : std::string();
            if (pyStrip(wtf8ToU32(s)).empty())
                err(pyStr(pyItem(f, "id")) + ": real_validation blocked without a note naming the owner action");
        }
        if (eqStr(&pyItem(f, "state"), "pass") && idNumber(pyItem(f, "id")) >= ROUND2_FIRST) round2Rules(f, rc_ == 0);
    }
}

void Validator::dependencyRules() {
    std::unordered_map<std::string, size_t> order;
    for (size_t i = 0; i < feats_.size(); ++i) order[pyHashKey(pyItem(*feats_[i], "id"))] = i;
    Value emptyArr;
    emptyArr.kind = Value::Kind::Array;
    for (const Value* fp : feats_) {
        const Value& fidV = pyItem(*fp, "id");
        const std::string fid = pyStr(fidV);
        const Value* pp = pyGet(*fp, "predecessors");
        const Value& preds = pp ? *pp : emptyArr;
        const size_t mine = order[pyHashKey(fidV)];
        for (const Value& p : pyIter(preds)) {
            auto it = order.find(pyHashKey(p));
            if (it == order.end()) err(fid + ": predecessor " + pyStr(p) + " unknown");
            else if (it->second >= mine) err(fid + ": predecessor " + pyStr(p) + " is not earlier in the plan");
        }
        if (!fidV.isString() || isArchivedRow(*fp)) continue;  // a stub's original predecessors stay at its parent
        auto pl = plan_.find("S" + fidV.text);
        if (pl == plan_.end()) continue;
        Value planPreds;
        planPreds.kind = Value::Kind::Array;
        for (const auto& s : pl->second->predecessors) planPreds.arr.push_back(Value::str(s));
        std::vector<Value> a = pySorted(pyIter(preds));
        std::vector<Value> b = pySorted(planPreds.arr);
        bool same = a.size() == b.size();
        for (size_t i = 0; same && i < a.size(); ++i) same = pyEq(a[i], b[i]);
        if (!same) err(fid + ": predecessors " + pyStr(preds) + " differ from plan " + pyStr(planPreds));
    }
}

// MG-1001: successor and retirement accounting (R8F01-AC03) and later-id ordering (R8F01, lead QA item 3).
void Validator::round8Rules() {
    for (const Value* fp : feats_) {
        const Value& f = *fp;
        const Value& fidV = pyItem(f, "id");
        if (!fidV.isString()) continue;
        const std::string& fid = fidV.text;
        if (const Value* s = pyGet(f, "successor")) {
            if (!s->isString() || !mgid::isCanonical(s->text) || !by_.count(pyHashKey(*s)))
                err(fid + ": successor " + pyStr(*s) + " is unknown");
            else if (s->text == fid)
                err(fid + ": successor " + s->text + " is the feature itself");
        }
        if (const Value* r = pyGet(f, "retired")) {
            if (!r->isString() || pyStrip(wtf8ToU32(r->text)).empty()) err(fid + ": retired needs a reason");
        }
        const Value* sc = pyGet(f, "scope");
        if (!sc || !sc->isString()) continue;
        for (const auto& p : laterIdOrdering(sc->text)) {
            if (p == fid) err(fid + ": later-id ordering predecessor " + p + " is the feature itself");
            else if (!by_.count(pyHashKey(Value::str(p)))) err(fid + ": later-id ordering predecessor " + p + " unknown");
        }
    }
    const Value* all = d_.find("features");
    if (!all || !all->isArray()) return;
    for (const auto& e : laterIdEdges(*all)) {
        if (!e.enforced || e.from == e.to || !by_.count(pyHashKey(Value::str(e.to)))) continue;
        if (laterIdCycle(*all, e.from, e.to)) err(e.from + ": later-id ordering cycle through " + e.to);
        auto self = by_.find(pyHashKey(Value::str(e.from)));
        auto pred = by_.find(pyHashKey(Value::str(e.to)));
        if (self != by_.end() && eqStr(pyGet(*self->second, "state"), "pass") &&
            !eqStr(pyGet(*pred->second, "state"), "pass"))
            err(e.from + ": pass before later-id ordering predecessor " + e.to + " passed");
    }
}

std::shared_ptr<Value> Validator::readManifest(const fs::path& p) {
    std::string key = pathToUtf8(p);
    auto it = manifests_.find(key);
    if (it != manifests_.end()) return it->second;
    std::shared_ptr<Value> m;
    auto bytes = readFileBytes(p);
    if (!bytes) throw PythonError("OSError: cannot read " + key);
    std::string b = *bytes;
    if (b.size() >= 3 && b.compare(0, 3, "\xEF\xBB\xBF") == 0) b.erase(0, 3);  // utf-8-sig
    if (decodeUtf8Strict(b)) {
        try {
            m = std::make_shared<Value>(parse(b));
        } catch (const ParseError&) {
            m = nullptr;
        }
    }
    manifests_[key] = m;
    return m;
}

void Validator::round2Rules(const Value& f, bool haveGit) {
    const std::string fid = pyStr(pyItem(f, "id"));
    Value emptyArr;
    emptyArr.kind = Value::Kind::Array;
    std::map<std::string, const Value*> steps;
    std::vector<std::shared_ptr<Value>> keep;
    std::set<std::string> absentRuns;  // run folders whose manifest is not available locally
    const Value* evp = pyGet(f, "evidence");
    for (const Value& e : pyIter(evp ? *evp : emptyArr)) {
        const std::string& es = pyRequireStr(e, "Path(evidence)");
        fs::path mp = rpath(es);
        if (es.empty() || hasNul(es)) {
            err(fid + ": evidence manifest " + es + " missing");
            continue;
        }
        if (!isFile(mp)) {
            // local evidence not available: the checks of this run cannot be cross-checked here (not an error)
            ++absent_;
            absentRuns.insert(pathToUtf8(mp.lexically_normal().parent_path()));
            continue;
        }
        std::shared_ptr<Value> m = readManifest(mp);
        if (!m) {
            err(fid + ": evidence manifest " + es + " unreadable");
            continue;
        }
        keep.push_back(m);
        if (!eqOpt(pyGet(*m, "source_revision"), pyGet(f, "source_revision")))
            err(fid + ": manifest " + es + " source_revision differs from the feature's");
        if (truthyOpt(pyGet(*m, "worktree_dirty"))) err(fid + ": manifest " + es + " recorded a dirty worktree");
        const Value* sp = pyGet(*m, "steps");
        if (sp && !sp->isArray()) {
            // dict keys or characters are str: s.get raises (AttributeError) as soon as there is one
            if (!pyIter(*sp).empty()) throw PythonError("AttributeError: 'str' object has no attribute 'get'");
        } else if (sp) {
            for (const Value& s : sp->arr) {
                const Value* runId = pyGet(*m, "run_id");
                const Value* name = pyGet(s, "name");
                steps[pyHashKey(runId ? *runId : Value{}) + kKeySep + pyHashKey(name ? *name : Value{})] = &s;
            }
        }
    }
    const Value* chp = pyGet(f, "checks");
    for (const Value& c : pyIter(chp ? *chp : emptyArr)) {
        const Value* runId = pyGet(c, "run_id");
        const Value* name = pyGet(c, "name");
        std::string k = pyHashKey(runId ? *runId : Value{}) + kKeySep + pyHashKey(name ? *name : Value{});
        auto it = steps.find(k);
        bool bad = it == steps.end() || !pyTruthy(*it->second);
        if (!bad) {
            for (const char* key : {"command", "exit_code", "log", "log_sha256"}) {
                if (!eqOpt(pyGet(*it->second, key), pyGet(c, key))) {
                    bad = true;
                    break;
                }
            }
        }
        if (bad && it == steps.end()) {
            const Value* lg = pyGet(c, "log");
            if (lg && lg->isString() && !lg->text.empty() && !hasNul(lg->text) &&
                absentRuns.count(pathToUtf8(rpath(lg->text).lexically_normal().parent_path())))
                bad = false;  // its run's manifest is not available locally
        }
        if (bad)
            err(fid + ": check '" + strOpt(name) + "' run " + strOpt(runId) +
                " not found in any recorded manifest (fabricated pass)");
    }
    // spec completeness
    const Value* spv = pyGet(f, "spec_path");
    std::string spS = truthyOpt(spv) ? pyRequireStr(*spv, "Path(spec_path)") : std::string();
    fs::path sp = rpath(spS);
    for (const char* doc : SPEC_DOCS)
        if (!isFile(sp / pathFromUtf8(doc))) err(fid + ": spec directory lacks " + doc);
    std::error_code ec;
    if (fs::is_directory(sp, ec)) {
        std::vector<fs::path> docs = {sp / "tasks.md"};
        std::vector<std::pair<std::u32string, fs::path>> found;
        for (fs::directory_iterator it(sp / "checklists", ec), end; !ec && it != end; it.increment(ec)) {
            std::u32string name = wtf8ToU32(pathToUtf8(it->path().filename()));
            // Windows: case-insensitive glob and Path ordering
            std::u32string cmp = mg::platform::kCaseInsensitiveFileNames ? pyLower(name) : name;
            if (cmp.size() >= 3 && cmp.compare(cmp.size() - 3, 3, U".md") == 0) found.emplace_back(cmp, it->path());
        }
        std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& x : found) docs.push_back(x.second);
        for (const auto& md : docs) {
            if (isFile(md) && hasUncheckedItem(readTextReplace(md)))
                err(fid + ": unchecked item in " + pathToUtf8(md.filename()));
        }
    }
    fs::path spec = sp / "spec.md";
    if (isFile(spec)) {
        auto b = readFileBytes(spec);
        if (!b) throw PythonError("OSError: cannot read spec.md");
        if (b->find("[NEEDS CLARIFICATION") != std::string::npos)
            err(fid + ": open [NEEDS CLARIFICATION] marker in spec.md");
    }
    // stale evidence
    const Value* rev = pyGet(f, "source_revision");
    if (haveGit && truthyOpt(rev) && !pathFromUtf8(spS).is_absolute()) {
        const std::string spRaw = pyStr(pyItem(f, "spec_path"));
        const std::string r = pyStr(*rev);
        auto [rc, out] = git({"diff", "--name-only", r, "HEAD", "--", spRaw + "/spec.md", spRaw + "/plan.md"});
        if (rc == 0 && !out.empty() && !repathExplains(r, out)) {
            std::string why = wordingDriftProblem(f, r, spRaw);
            if (!why.empty()) {
                std::string joined;
                for (const auto& w : pySplitWs(wtf8ToU32(out))) {
                    if (!joined.empty()) joined += ", ";
                    joined += u32ToWtf8(w);
                }
                err(fid + ": stale evidence: spec/plan changed after gated revision " + pySliceTo(r, 10) + " (" +
                    joined + "); " + why);
            }
        }
    }
}

void Validator::repathPrefetch() {
    repathDone_ = true;
    if (!hasRepins(d_) || rc_ != 0) return;
    std::vector<RepathItem> items;
    std::vector<std::string> keys;
    for (const Value* fp : feats_) {
        const Value& f = *fp;
        if (!eqStr(&pyItem(f, "state"), "pass") || idNumber(pyItem(f, "id")) < ROUND2_FIRST) continue;
        const Value* rev = pyGet(f, "source_revision");
        const Value* spv = pyGet(f, "spec_path");
        if (!truthyOpt(rev) || !rev->isString() || !truthyOpt(spv) || !spv->isString() ||
            pathFromUtf8(spv->text).is_absolute())
            continue;
        const std::string& r = rev->text;
        auto [rc, out] = git({"diff", "--name-only", r, "HEAD", "--", spv->text + "/spec.md", spv->text + "/plan.md"});
        if (rc != 0 || out.empty()) continue;
        for (const auto& w : pySplitWs(wtf8ToU32(out))) {
            const std::string p = u32ToWtf8(w);
            items.push_back({r + ":" + p, "HEAD:" + p, p});
            keys.push_back(r + " " + p);
        }
    }
    const std::vector<bool> ok = repathAccepts(root_, d_, "HEAD", items);
    for (size_t i = 0; i < keys.size(); ++i) repathOk_[keys[i]] = ok[i];
}

bool Validator::repathExplains(const std::string& rev, const std::string& changed) {
    if (!repathDone_) repathPrefetch();
    if (repathOk_.empty()) return false;
    for (const auto& w : pySplitWs(wtf8ToU32(changed))) {
        auto it = repathOk_.find(rev + " " + u32ToWtf8(w));
        if (it == repathOk_.end() || !it->second) return false;
    }
    return true;
}

std::string Validator::wordingDriftProblem(const Value& f, const std::string& rev, const std::string& sp) {
    const Value* note = pyGet(f, "wording_note");
    if (!truthyOpt(note)) return "a wording-only change needs `mg_ledger wording ID --note TEXT`; otherwise re-gate";
    const Value* nrev = pyGet(*note, "source_revision");
    Value revV = Value::str(rev);
    if (!eqOpt(nrev, &revV))
        return "the wording note was made for gated revision " + pySliceTo(strOpt(nrev), 10) + ", not " +
               pySliceTo(rev, 10);
    for (const char* doc : {"spec.md", "plan.md"}) {
        std::optional<std::string> blob = docBlob(sp + "/" + doc);
        const Value* blobs = pyGet(*note, "blobs");
        const Value* want = truthyOpt(blobs) ? pyGet(*blobs, doc) : nullptr;
        Value have = blob ? Value::str(*blob) : Value{};
        if (!eqOpt(&have, want)) return std::string(doc) + " was edited after the wording note; a further edit needs a new note";
    }
    std::string change = idSetChange(sp, rev);
    return change.empty() ? std::string() : change + "; not a wording change, re-gate";
}

}  // namespace

// _git_run: stdout decoded with the locale and stripped
std::pair<int, std::string> gitRunLocale(const fs::path& root, const std::vector<std::string>& args,
                                         const std::optional<std::string>& in) {
    ProcessResult r = runGit(root, args, in);
    auto dec = decodeLocale(universalNewlines(r.out));
    if (!dec) throw PythonError("UnicodeDecodeError: git output");
    return {r.rc, u32ToWtf8(pyStrip(*dec))};
}

// doc_blob(): git blob hash of the working-tree file; nullopt when the file is absent
std::optional<std::string> docBlobAt(const fs::path& root, const std::string& rel) {
    std::error_code ec;
    if (!fs::is_regular_file(root / pathFromUtf8(rel), ec)) return std::nullopt;
    auto [rc, out] = gitRunLocale(root, {"hash-object", "--", rel});
    if (rc != 0) return std::nullopt;
    return out;
}

// id_set_change()
std::string idSetChangeAt(const fs::path& root_, const std::string& sp, const std::string& rev) {
    const std::string rel = sp + "/spec.md";
    auto [rc, old] = gitRunLocale(root_, {"show", rev + ":" + rel});
    if (rc != 0) return "spec.md is missing at gated revision " + pySliceTo(rev, 10);
    fs::path curPath = root_ / pathFromUtf8(rel);
    std::u32string cur = isFile(curPath) ? readTextReplace(curPath) : std::u32string();
    std::set<std::string> a = reqIds(wtf8ToU32(old)), b = reqIds(cur);
    if (a == b) return "";
    std::vector<std::string> added, removed;
    for (const auto& x : b)
        if (!a.count(x)) added.push_back(x);
    for (const auto& x : a)
        if (!b.count(x)) removed.push_back(x);
    auto join = [](const std::vector<std::string>& v) {
        std::string s;
        for (const auto& x : v) {
            if (!s.empty()) s += ", ";
            s += x;
        }
        return s;
    };
    std::vector<std::string> parts;
    if (!added.empty()) parts.push_back("added " + join(added));
    if (!removed.empty()) parts.push_back("removed " + join(removed));
    std::string s;
    for (const auto& p : parts) {
        if (!s.empty()) s += "; ";
        s += p;
    }
    return "FR/SC id set changed (" + s + ")";
}

std::vector<std::string> validateLedger(const Value& d, const Paths& paths, size_t* absent) {
    Validator v(d, paths);
    std::vector<std::string> errs = v.run();
    if (absent) *absent = v.absent();
    return errs;
}

std::string absentEvidenceNote(size_t n) {
    return "info: local evidence not available for " + std::to_string(n) +
           " recorded evidence reference(s) (not an error; present files are hash-checked)";
}

}  // namespace mgledger
