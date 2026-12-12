// MG-916: evidence.py build-check and the check-only build-freeze verdict. Git is read with the queries evidence.py uses
// (rev-parse --verify --quiet, merge-base --is-ancestor, show, log, rev-parse --git-common-dir); proc.h refuses a
// literal '%', so `log --format=%H --name-only` becomes `log --pretty=oneline --no-abbrev-commit --name-only` and a
// line starting with 40 hex digits and a space (or ending there) starts a commit.
#include "build_record.h"

#include "canonjson.h"

#include "cli.h"
#include "experiments.h"
#include "proc.h"
#include "pyvalue.h"
#include "runner_checks.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <regex>
#include <set>

namespace mgevidence {

namespace {

const char* const kFreezeConfigs[] = {"release", "core-release", "fp-fast-probe"};
const char* const kConfigFields[] = {"preset", "named_as", "configure_command", "build_command", "extra_flags",
                                     "compile_flags", "build_type", "fp_mode", "qt", "compiler", "engine_version",
                                     "clis", "bin_dir", "build_tree", "binary_sha256"};
const char* const kRecordFields[] = {"schema", "feature", "source_commit", "recorded_utc", "bin_root",
                                     "source_worktree", "fixture_set", "fixture_set_sha256", "holdout_hash_file",
                                     "parser_inputs", "checked", "supersedes", "binary_sha256_note", "configurations"};
const char* const kParserKeys[] = {"prompt_key_parser_fix", "prompt_tempo_parser_fix"};
constexpr const char* kFreezeId = "MG-769";
constexpr const char* kEvidenceBuild = "docs/lab/engineering/rounds/round6/evidence-build.json";

const mg::Json& get(const mg::Json& o, std::string_view k) { return o[k]; }

bool hex40(const std::string& s) {
    if (s.size() != 40) return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::string head12(const std::string& s) { return s.substr(0, 12); }

std::string strip(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

mg::Json strings(const std::vector<std::string>& v) {
    mg::Json a = mg::Json::array();
    for (const auto& s : v) a.push(mg::Json(s));
    return a;
}

bool isEmptyValue(const mg::Json& v) {  // `v in ("", [], {})`
    return (v.isString() && v.asString().empty()) || (v.isArray() && v.asArray().empty()) ||
           (v.isObject() && v.asObject().empty());
}

// ---- git ----
class Git {
public:
    explicit Git(fs::path root) : root_(std::move(root)) {}
    std::optional<std::string> resolve(const std::string& rev) const {
        const auto p = runGit(root_, {"rev-parse", "--verify", "--quiet", rev + "^{commit}"});
        if (p.rc != 0) return std::nullopt;
        return strip(p.out);
    }
    bool isAncestor(const std::string& a, const std::string& b) const {
        return runGit(root_, {"merge-base", "--is-ancestor", a, b}).rc == 0;
    }
    std::optional<std::string> show(const std::string& commit, const std::string& rel) const {
        const auto p = runGit(root_, {"show", commit + ":" + rel});
        if (p.rc != 0) return std::nullopt;
        return p.out;
    }
    std::optional<mg::Json> showJson(const std::string& commit, const std::string& rel) const {
        const auto raw = show(commit, rel);
        if (!raw) return std::nullopt;
        auto j = parseJson(*raw);
        if (!j) throw EvidenceError(kExitValidation, "evidence.validation.json", rel + " at " + head12(commit) + " is not valid JSON");
        return *j;
    }
    fs::path mainCheckout() const {
        const auto p = runGit(root_, {"rev-parse", "--path-format=absolute", "--git-common-dir"});
        if (p.rc != 0) throw EvidenceError(kExitIo, "evidence.io.git", "not a git checkout");
        return pathFromUtf8(strip(p.out)).parent_path();
    }
    ProcResult log(const std::vector<std::string>& args) const { return runGit(root_, args); }

private:
    fs::path root_;
};

// ---- required ids and their checks ----
std::vector<std::string> requiredIds(const mg::Json& ledger, const std::optional<mg::Json>& pre) {
    if (!ledger.isObject() || !get(ledger, "features").isArray())
        throw EvidenceError(kExitValidation, "evidence.validation.ledger", "ledger without a features list");
    const mg::Json* me = nullptr;
    for (const auto& f : get(ledger, "features").asArray())
        if (f.isObject() && py::eq(get(f, "id"), mg::Json(kFreezeId))) {
            me = &f;
            break;
        }
    if (!me || !get(*me, "predecessors").isArray())
        throw EvidenceError(kExitValidation, "evidence.validation.ledger", std::string("ledger has no ") + kFreezeId + " entry with predecessors");
    std::set<std::string> ids;
    for (const auto& p : get(*me, "predecessors").asArray()) ids.insert(py::str(p));
    if (pre && pre->isObject() && get(*pre, "ids").isArray())
        for (const auto& i : get(*pre, "ids").asArray())
            if (i.isObject()) ids.insert(py::str(get(i, "id")));
    return {ids.begin(), ids.end()};
}

struct IdCheck {
    mg::Json rows = mg::Json::array();
    std::vector<std::string> problems;
};

IdCheck checkIds(const Git& git, const mg::Json& ledger, const std::vector<std::string>& ids, const std::string& commit) {
    std::map<std::string, const mg::Json*> feats;
    for (const auto& f : get(ledger, "features").asArray())
        if (f.isObject()) feats[py::str(get(f, "id"))] = &f;
    std::map<std::string, std::pair<bool, bool>> seen;  // revision -> (known, ancestor), once per revision
    auto verdict = [&](const std::string& rev) {
        auto it = seen.find(rev);
        if (it == seen.end()) {
            const bool known = git.resolve(rev).has_value();
            it = seen.emplace(rev, std::make_pair(known, known && git.isAncestor(rev, commit))).first;
        }
        return it->second;
    };
    IdCheck out;
    for (const auto& fid : ids) {
        const auto it = feats.find(fid);
        if (it == feats.end()) {
            out.problems.push_back(fid + ": not in the ledger (open)");
            continue;
        }
        const mg::Json& state = get(*it->second, "state");
        const mg::Json& revJ = get(*it->second, "source_revision");
        const bool hasRev = py::truthy(revJ);
        const std::string rev = py::str(revJ);
        const bool isNa = py::eq(state, mg::Json("not_applicable"));
        auto row = [&](const mg::Json& r) {
            mg::Json o = mg::Json::object();
            o["id"] = mg::Json(fid);
            o["state"] = state;
            o["revision"] = r;
            out.rows.push(o);
        };
        if (isNa && !hasRev) row(mg::Json());
        else if (!py::eq(state, mg::Json("pass")) && !isNa) out.problems.push_back(fid + ": state " + py::str(state));
        else if (!hasRev) out.problems.push_back(fid + ": " + py::str(state) + " without a source_revision");
        else if (!verdict(rev).first) out.problems.push_back(fid + ": source_revision " + rev + " not in the history");
        else if (!verdict(rev).second)
            out.problems.push_back(fid + ": source_revision " + head12(rev) + " is not an ancestor of " + head12(commit));
        else row(revJ);
    }
    return out;
}

std::vector<std::string> parserProblems(const Git& git, const std::optional<mg::Json>& doc, const std::string& commit) {
    if (!doc || !doc->isObject()) return {std::string(kParserInputsFile) + " missing"};
    std::vector<std::string> out;
    for (const char* key : kParserKeys) {
        const mg::Json d = get(*doc, key).isObject() ? get(*doc, key) : mg::Json::object();
        const std::string branch = py::truthy(get(d, "branch")) ? py::str(get(d, "branch")) : std::string(key);
        const mg::Json& decision = get(d, "decision");
        const std::string label = std::string(key) + " (" + branch + "): ";
        if (py::eq(decision, mg::Json("merged"))) {
            const mg::Json& mc = get(d, "merge_commit");
            if (!py::truthy(mc) || !git.resolve(py::str(mc)) || !git.isAncestor(py::str(mc), commit))
                out.push_back(label + "merged but merge_commit " + py::str(mc) + " is not an ancestor of " + head12(commit));
        } else if (py::eq(decision, mg::Json("excluded"))) {
            if (!py::truthy(get(d, "commit_checked"))) out.push_back(label + "excluded without commit_checked");
        } else {
            out.push_back(label + "decision " + py::repr(decision) + " is neither merged nor excluded");
        }
    }
    return out;
}

mg::Json parserRecord(const mg::Json& doc) {
    mg::Json r = mg::Json::object();
    for (const char* k : kParserKeys) {
        mg::Json o = mg::Json::object();
        for (const char* f : {"decision", "merge_commit", "commit_checked"}) o[f] = get(get(doc, k), f);
        r[k] = o;
    }
    return r;
}

// ---- record checks ----
void absolutePaths(const mg::Json& v, const std::string& at, std::vector<std::string>& out) {
    static const std::regex abs(R"((?:\b[A-Za-z]:[\\/]|\\\\[^\\\s])[^\s"'<>|*?]*)");
    static const std::regex slash(R"((?:^|\s)/[^/\s]+/)");
    if (v.isObject()) {
        for (const auto& [k, x] : v.asObject()) absolutePaths(x, at.empty() ? k : at + "." + k, out);
    } else if (v.isArray()) {
        std::size_t i = 0;
        for (const auto& x : v.asArray()) absolutePaths(x, at + "[" + std::to_string(i++) + "]", out);
    } else if (v.isString()) {
        const std::string s = v.asString();
        if (std::regex_search(s, abs) || std::regex_search(s, slash)) out.push_back(at);
    }
}

using Verdict = std::pair<std::string, std::vector<std::string>>;

Verdict checkRecord(const Git& git, const mg::Json& rec) {
    auto bad = recordProblems(rec);
    if (!bad.empty()) return {"record_incomplete", bad};
    const std::string sc = py::str(get(rec, "source_commit"));
    if (!git.resolve(sc)) return {"history_missing", {"source_commit " + sc + " is not in the history (shallow clone or unknown commit)"}};
    const auto p = git.log({"log", "--pretty=oneline", "--no-abbrev-commit", "--no-decorate", "--name-only", sc + "..HEAD"});
    if (p.rc != 0) return {"history_missing", {"git log " + head12(sc) + "..HEAD failed"}};
    std::vector<std::string> hits;
    std::string commit;
    for (const auto& raw : splitLf(p.out)) {
        std::string ln = raw;
        if (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (ln.size() >= 40 && hex40(ln.substr(0, 40)) && (ln.size() == 40 || ln[40] == ' ')) commit = ln.substr(0, 40);
        else if (!ln.empty() && buildInput(ln)) hits.push_back(head12(commit) + " changes build input " + ln);
    }
    if (!hits.empty()) return {"build_input_after_freeze", hits};
    return {"ok", {}};
}

std::optional<mg::Json> readRootJson(const fs::path& root, const std::string& rel) { return readJson(root / pathFromUtf8(rel)); }

Verdict checkAfterProducts(const fs::path& root, const Git& git, const mg::Json& rec) {
    auto bad = recordProblems(rec);
    if (!bad.empty()) return {"record_incomplete", bad};
    const std::string sc = py::str(get(rec, "source_commit"));
    if (!git.resolve(sc)) return {"history_missing", {"source_commit " + sc + " is not in the history"}};
    const auto ledger = readRootJson(root, kLedgerFile);
    const auto pre = readRootJson(root, kPreconditionsFile);
    if (!ledger) throw EvidenceError(kExitIo, "evidence.io.read", std::string(kLedgerFile) + " missing or not JSON");
    const auto ids = requiredIds(*ledger, pre);
    const auto c = checkIds(git, *ledger, ids, sc);
    if (!c.problems.empty()) return {"predecessor_open", c.problems};
    std::vector<std::string> got;
    for (const auto& r : get(rec, "checked").asArray())
        if (r.isObject()) got.push_back(py::str(get(r, "id")));
    std::sort(got.begin(), got.end());
    if (got != ids) {
        const std::set<std::string> gs(got.begin(), got.end()), is(ids.begin(), ids.end());
        std::vector<std::string> missing, extra;
        std::set_difference(is.begin(), is.end(), gs.begin(), gs.end(), std::back_inserter(missing));
        std::set_difference(gs.begin(), gs.end(), is.begin(), is.end(), std::back_inserter(extra));
        return {"checked_list_differs", {"record checks " + std::to_string(got.size()) + " ids, ledger plus preconditions name " +
                                         std::to_string(ids.size()) + ": missing " + py::repr(strings(missing)) +
                                         ", extra " + py::repr(strings(extra))}};
    }
    return {"ok", {}};
}

Verdict checkConfigurations(const mg::Json& rec, const std::optional<fs::path>& binRoot) {
    auto bad = recordProblems(rec);
    if (!bad.empty()) return {"record_incomplete", bad};
    std::vector<std::string> paths;
    absolutePaths(rec, "", paths);
    if (!paths.empty()) {
        std::vector<std::string> p;
        for (const auto& x : paths) p.push_back("absolute path in " + x);
        return {"absolute_path_in_record", p};
    }
    const mg::Json& cfgs = get(rec, "configurations");
    const std::string sc = py::str(get(rec, "source_commit"));
    const std::string base = std::string(kEvidenceRoot) + "/" + sc;
    const mg::Json fast("/fp:fast");
    std::vector<std::string> fp;
    for (const auto& [n, c] : cfgs.asObject()) {
        const bool hasFast = py::contains(get(c, "compile_flags"), fast).value_or(false);
        const bool wrong = n != "fp-fast-probe" ? (hasFast || !py::eq(get(c, "fp_mode"), mg::Json("precise")))
                                                : (!hasFast || !py::eq(get(c, "fp_mode"), mg::Json("fast")));
        if (wrong) fp.push_back(n + ": compile_flags " + py::repr(get(c, "compile_flags")) + ", fp_mode " + py::repr(get(c, "fp_mode")));
    }
    if (!fp.empty()) return {"fp_split_wrong", fp};
    std::vector<std::string> qt;
    for (const auto& [n, c] : cfgs.asObject()) {
        const mg::Json& q = get(c, "qt");
        if (!(q.isBool() && q.asBool() == (n != "core-release"))) qt.push_back(n + ": qt " + py::repr(q));
    }
    if (!qt.empty()) return {"qt_split_wrong", qt};
    std::vector<mg::Json> compilers;
    for (const auto& [n, c] : cfgs.asObject()) {
        const mg::Json& x = get(c, "compiler");
        if (std::none_of(compilers.begin(), compilers.end(), [&](const mg::Json& y) { return py::eq(x, y); })) compilers.push_back(x);
    }
    if (compilers.size() != 1) {
        std::vector<std::string> p;
        for (const auto& [n, c] : cfgs.asObject()) p.push_back(n + ": " + py::str(get(c, "compiler")));
        return {"compiler_differs", p};
    }
    std::vector<std::string> where;
    if (!py::eq(get(rec, "bin_root"), mg::Json(base))) where.push_back("bin_root " + py::str(get(rec, "bin_root")));
    if (!py::eq(get(rec, "source_worktree"), mg::Json(base + "/src")))
        where.push_back("source_worktree " + py::str(get(rec, "source_worktree")));
    for (const auto& [n, c] : cfgs.asObject())
        for (const auto& [k, want] : {std::pair<std::string, std::string>{"bin_dir", base + "/" + n},
                                      std::pair<std::string, std::string>{"build_tree", base + "/trees/" + n}})
            if (!py::eq(get(c, k), mg::Json(want))) where.push_back(n + ": " + k + " " + py::str(get(c, k)));
    if (!where.empty()) return {"built_outside_bin_root", where};
    const mg::Json& pi = get(rec, "parser_inputs");
    std::vector<std::string> undecided;
    for (const char* k : kParserKeys) {
        const mg::Json& d = get(pi, k);
        const mg::Json& dec = get(d, "decision");
        const bool merged = py::eq(dec, mg::Json("merged"));
        if (!d.isObject() || !(merged || py::eq(dec, mg::Json("excluded"))) || (merged && !py::truthy(get(d, "merge_commit"))) ||
            !py::truthy(get(d, "commit_checked")))
            undecided.push_back(k);
    }
    if (!py::eq(get(get(pi, "prompt_key_parser_fix"), "decision"), mg::Json("merged")) &&
        std::find(undecided.begin(), undecided.end(), "prompt_key_parser_fix") == undecided.end())
        undecided.push_back("prompt_key_parser_fix (must be merged)");
    if (!undecided.empty()) return {"parser_inputs_undecided", undecided};
    std::error_code ec;
    if (binRoot && fs::is_directory(*binRoot, ec)) {
        const std::string why = evidenceBuildReason(rec, *binRoot, {std::begin(kFreezeConfigs), std::end(kFreezeConfigs)});
        if (why != "ok") return {"runner_check_failed", {why}};
    }
    return {"ok", {}};
}

}  // namespace

bool buildInput(const std::string& path) {
    auto starts = [&](const char* p) { return path.rfind(p, 0) == 0; };
    const auto slash = path.rfind('/');
    const std::string last = slash == std::string::npos ? path : path.substr(slash + 1);
    // MG-769 amendment 001 (FZ-02 safeguard 3): the docs src/CMakeLists.txt reads at configure time are build inputs
    const bool configureDoc = path == "docs/lab/engineering/rounds/round3/design/tokens.json" ||
                              path == "docs/lab/engineering/rounds/round4/ux/ia-catalogue.json" ||
                              (starts("docs/lab/engineering/rounds/round3/design/icons/") && path.find('/', 48) == std::string::npos &&
                               path.size() > 4 && path.compare(path.size() - 4, 4, ".svg") == 0);
    // MG-1018: the canonical resources tree (manifest and every embedded or installed resource) is a configure input;
    // the docs paths above stay for revisions before the move.
    return starts("src/") || starts("include/") || starts("cmake/") || starts("resources/") || path == "CMakePresets.json" ||
           (last == "CMakeLists.txt" && !starts("tests/")) || configureDoc;
}

std::vector<std::string> recordProblems(const mg::Json& rec) {
    if (!rec.isObject()) return {"record is not a JSON object"};
    std::vector<std::string> out;
    for (const char* k : kRecordFields)
        if (!rec.contains(k)) out.push_back(std::string("field ") + k + " missing");
    if (!py::eq(get(rec, "schema"), mg::Json(kBuildRecordSchema))) out.push_back(std::string("schema is not ") + kBuildRecordSchema);
    if (!hex40(py::str(get(rec, "source_commit")))) out.push_back("source_commit is not a full commit id");
    const std::pair<const char*, std::vector<const char*>> subs[] = {{"fixture_set", {"path", "sha256", "set_sha256"}},
                                                                      {"holdout_hash_file", {"path", "sha256"}}};
    for (const auto& [k, sub] : subs)
        for (const char* s : sub)
            if (!get(rec, k).isObject() || !py::truthy(get(get(rec, k), s))) out.push_back(std::string(k) + "." + s + " missing");
    const mg::Json& pi = get(rec, "parser_inputs");
    if (!pi.isObject() || std::any_of(std::begin(kParserKeys), std::end(kParserKeys), [&](const char* k) { return !pi.contains(k); }))
        out.push_back("parser_inputs incomplete");
    if (!get(rec, "checked").isArray() || !py::truthy(get(rec, "checked"))) out.push_back("checked list missing or empty");
    const mg::Json& cfgs = get(rec, "configurations");
    std::vector<std::string> names;
    if (cfgs.isObject())
        for (const auto& [n, c] : cfgs.asObject()) names.push_back(n);
    std::vector<std::string> want(std::begin(kFreezeConfigs), std::end(kFreezeConfigs));
    std::sort(want.begin(), want.end());
    if (!cfgs.isObject() || names != want) out.push_back("configurations are not exactly release, core-release, fp-fast-probe");
    if (cfgs.isObject())
        for (const auto& [name, c] : cfgs.asObject())
            for (const char* k : kConfigFields)
                if (!c.isObject() || !c.contains(k) || get(c, k).isNull() || (std::string(k) != "extra_flags" && isEmptyValue(get(c, k))))
                    out.push_back(name + "." + k + " missing");
    return out;
}

mg::Json buildCheck(const fs::path& root, const std::string& which) {
    const Git git(root);
    const fs::path recPath = root / pathFromUtf8(kEvidenceBuild);
    const auto rec = readJson(recPath);
    mg::Json doc = mg::Json::object();
    doc["check"] = mg::Json(which);
    if (!rec) {
        std::error_code ec;
        if (fs::exists(recPath, ec))
            throw EvidenceError(kExitValidation, "evidence.validation.json", std::string(kEvidenceBuild) + " is not valid JSON");
        doc["outcome"] = mg::Json("pre_freeze");
        doc["problems"] = mg::Json::array();
        return doc;
    }
    Verdict v;
    if (which == "record") {
        v = checkRecord(git, *rec);
    } else if (which == "after-products") {
        v = checkAfterProducts(root, git, *rec);
    } else {
        const mg::Json sc = rec->isObject() ? get(*rec, "source_commit") : mg::Json();
        std::optional<fs::path> local;
        if (py::truthy(sc)) local = git.mainCheckout() / pathFromUtf8(kEvidenceRoot) / pathFromUtf8(py::str(sc));
        v = checkConfigurations(*rec, local);
    }
    doc["outcome"] = mg::Json(v.first);
    doc["problems"] = strings(v.second);
    return doc;
}

mg::Json buildFreezeCheckOnly(const fs::path& root, const std::string& rev) {
    const Git git(root);
    const auto commit = git.resolve(rev);
    if (!commit) throw EvidenceError(kExitUsage, "evidence.usage.commit", "--commit " + rev + ": not a commit");
    mg::Json doc = mg::Json::object();
    doc["schema"] = mg::Json(kBuildFreezeSchema);
    doc["commit"] = mg::Json(*commit);
    auto refuse = [&](const char* outcome, const std::vector<std::string>& problems) {
        doc["outcome"] = mg::Json(outcome);
        doc["problems"] = strings(problems);
        return doc;
    };
    if (!git.isAncestor(*commit, "main")) return refuse("refused_commit_not_on_main", {*commit + " is neither main nor an ancestor of it"});
    const auto ledger = git.showJson(*commit, kLedgerFile);
    if (!ledger) throw EvidenceError(kExitIo, "evidence.io.read", std::string(kLedgerFile) + " missing at " + head12(*commit));
    const auto pre = git.showJson(*commit, kPreconditionsFile);
    std::vector<std::string> problems;
    if (!(pre && pre->isObject() && py::eq(get(*pre, "schema"), mg::Json(kPreconditionsSchema))))
        problems.push_back(std::string(kPreconditionsFile) + " missing or not " + kPreconditionsSchema + " at " + head12(*commit));
    const auto c = checkIds(git, *ledger, requiredIds(*ledger, pre), *commit);
    if (!problems.empty() || !c.problems.empty()) {
        problems.insert(problems.end(), c.problems.begin(), c.problems.end());
        return refuse("refused_preconditions", problems);
    }
    const auto parser = git.showJson(*commit, kParserInputsFile);
    const auto bad = parserProblems(git, parser, *commit);
    if (!bad.empty()) return refuse("refused_parser_inputs", bad);
    refuse("preconditions_ok", {});
    doc["checked"] = c.rows;
    doc["parser_inputs"] = parserRecord(*parser);
    return doc;
}

}  // namespace mgevidence
