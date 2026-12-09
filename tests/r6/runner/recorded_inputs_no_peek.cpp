// MG-975 (Round 7 HC) governance.r7_recorded_inputs_no_peek (equivalence-checklist section 5.5 and ruling 6.4a 2-4).
// No committed file may carry the bytes of a registered input. The registered hashes come only from the list files
// (never from the registered files themselves):
//   tests/fixtures/r6/holdout/sealed.sha256          every `<sha256>  <path>` line (holdout list)
//   tests/fixtures/r6/manifest.json                  every files[].sha256 except *.schema.json (fixture manifest)
//   docs/lab/engineering/rounds/round6/results/corpus-census.json   sources.*.files_sha256 and metadata_files values
//                                                    (recorded-source hashes)
// scripts/experiments/frozen.json declares no registered-input hash field today; a field `input_sha256` under an entry
// would be read too. Fail closed: a missing or unparsable list, or fewer hashes than the floor (72 sealed, 74 manifest,
// 22 recorded-source), fails the check. Scanned: every tracked file (`git ls-files`) and every file under each --scan
// root, which must lie under tests/ or specs/ (the CTest check never walks out/). A match with a sealed hash is always
// a violation. A match with a manifest hash passes only at the manifest's own registered path or when
// tests/r6/r7/no-peek-intermediates.json lists the file (path, entry, reason, equals = a registered manifest path). A
// match with a recorded-source hash passes only when the allow-list row's `equals` is the census path (or source id)
// registering the same sha256: a reviewed committed record of that source (MG-975 lead decision). --certificate
// (registered-run check at the candidate SHA, never run by CTest) also hashes the files under the explicit root
// out/experiments, refusing any path that resolves under a folder given with --forbid (the operator passes the sealed
// holdout folder and its backup; links and junctions included; certificate mode refuses to run without --forbid, and
// no test source names those folders); it prints paths and hashes only. Self-tests on planted roots run first.
//   mg_core_tests r7_recorded_inputs_no_peek --repo DIR --git EXE --work DIR [--evidence EXE] [--scan DIR]...
//                                            [--cmake EXE --recorded-root DIR] [--certificate --forbid DIR...]
// Recorded-input archives (tests/r6/eNN/recorded.tar.gz, owner 2026-12-09): every file in the configure-extracted
// folder <recorded-root>/eNN (default: each archive extracted with `cmake -E tar xzf` into <work>/recorded-archives/eNN,
// cmake from --cmake or PATH) is hashed as tests/r6/eNN/recorded/<file>, and the archive's own file list and the
// extracted folder must both equal tests/r6/eNN/recorded/manifest.json.
// With --evidence it also checks that `mg_evidence entry analyze` refuses a recorded file without a manifest
// (steps.json) of the same run and a listing of another run (--refusal runs only that part).
#include "files.h"
#include "json_canon.h"
#include "report.h"
#include "subprocess.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;
using mgh::JsonValue;

namespace {

struct Lists {
    std::set<std::string> sealed, manifest, recorded;
    std::set<std::string> registeredPaths;  // repo-relative paths of the manifest's own files
    std::map<std::string, std::string> recordedPaths;  // census path (or source id) -> its recorded sha256
    std::vector<std::string> errors;
};

const char* const kSealed = "tests/fixtures/r6/holdout/sealed.sha256";
const char* const kManifest = "tests/fixtures/r6/manifest.json";
const char* const kCensus = "docs/lab/engineering/rounds/round6/results/corpus-census.json";
const char* const kFrozen = "scripts/experiments/frozen.json";
const char* const kAllow = "tests/r6/r7/no-peek-intermediates.json";

bool isHex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

std::string readOr(const fs::path& p, bool& ok) {
    std::error_code ec;
    ok = fs::is_regular_file(p, ec);
    return ok ? mgh::readBytes(p) : std::string();
}

Lists readLists(const fs::path& repo, std::size_t floorSealed, std::size_t floorManifest, std::size_t floorRecorded) {
    Lists l;
    bool ok = false;
    const std::string sealed = readOr(repo / kSealed, ok);
    if (!ok) l.errors.push_back(std::string("list source missing: ") + kSealed);
    std::istringstream in(sealed);
    std::string line;
    static const std::regex row(R"(^([0-9a-f]{64})  .+$)");
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::smatch m;
        if (std::regex_match(line, m, row)) l.sealed.insert(m[1].str());
    }
    try {
        const JsonValue man = mgh::parseJson(readOr(repo / kManifest, ok));
        const JsonValue* files = man.find("files");
        if (files) {
            for (const auto& f : files->items) {
                const JsonValue* p = f.find("path");
                const JsonValue* h = f.find("sha256");
                if (!p || !h || !isHex64(h->text)) continue;
                const std::string& path = p->text;
                if (path.size() >= 12 && path.compare(path.size() - 12, 12, ".schema.json") == 0) continue;
                l.manifest.insert(h->text);
                l.registeredPaths.insert("tests/fixtures/r6/" + path);
            }
        }
    } catch (const std::exception& e) {
        l.errors.push_back(std::string("list source unreadable: ") + kManifest + ": " + e.what());
    }
    try {
        const JsonValue c = mgh::parseJson(readOr(repo / kCensus, ok));
        if (const JsonValue* s = c.find("sources"))
            for (const auto& [k, v] : s->members)
                if (const JsonValue* h = v.find("files_sha256"); h && isHex64(h->text)) {
                    l.recorded.insert(h->text);
                    l.recordedPaths[k] = h->text;
                }
        if (const JsonValue* md = c.find("metadata_files"))
            for (const auto& [k, v] : md->members)
                if (isHex64(v.text)) {
                    l.recorded.insert(v.text);
                    l.recordedPaths[k] = v.text;
                }
    } catch (const std::exception& e) {
        l.errors.push_back(std::string("list source unreadable: ") + kCensus + ": " + e.what());
    }
    try {
        const JsonValue fz = mgh::parseJson(readOr(repo / kFrozen, ok));
        if (const JsonValue* es = fz.find("entries"))
            for (const auto& [k, v] : es->members)
                if (const JsonValue* h = v.find("input_sha256"); h && isHex64(h->text)) l.recorded.insert(h->text);
    } catch (const std::exception& e) {
        l.errors.push_back(std::string("list source unreadable: ") + kFrozen + ": " + e.what());
    }
    if (l.sealed.size() < floorSealed)
        l.errors.push_back("sealed list has " + std::to_string(l.sealed.size()) + " hashes, floor " + std::to_string(floorSealed));
    if (l.manifest.size() < floorManifest)
        l.errors.push_back("fixture manifest has " + std::to_string(l.manifest.size()) + " hashes, floor " + std::to_string(floorManifest));
    if (l.recorded.size() < floorRecorded)
        l.errors.push_back("recorded-source list has " + std::to_string(l.recorded.size()) + " hashes, floor " + std::to_string(floorRecorded));
    return l;
}

std::string norm(const fs::path& p) { return p.generic_string(); }

bool under(const fs::path& child, const fs::path& parent) {
    const std::string c = norm(child.lexically_normal()), p = norm(parent.lexically_normal());
    return c == p || (c.size() > p.size() && c.compare(0, p.size(), p) == 0 && c[p.size()] == '/');
}

struct Finding {
    std::string path, sha, kind;
};

// The scan. Returns findings (violations); errors are appended to `errors`.
// Recorded-input archives (owner 2026-12-09): a tracked tests/r6/eNN/recorded.tar.gz holds the files listed in
// tests/r6/eNN/recorded/manifest.json; configure extracts it into <recorded root>/eNN. Each archive's file list (read
// with `cmake -E tar tf`) and its extracted folder must equal the manifest's list, so no file hides in an archive, and
// every extracted file is hashed under its virtual path tests/r6/eNN/recorded/<file>.
struct Archives {
    fs::path cmake;         // cmake executable (archive listing)
    fs::path recordedRoot;  // CMAKE_BINARY_DIR/r6-recorded, or a scratch folder when extract is set
    bool extract = false;   // extract each archive here first (cmake -E tar xzf), independent of configure
};

std::set<std::string> manifestPaths(const fs::path& manifest, std::vector<std::string>& errors) {
    std::set<std::string> out;
    try {
        const JsonValue m = mgh::parseJson(mgh::readBytes(manifest));
        if (const JsonValue* fs_ = m.find("files"))
            for (const auto& f : fs_->items)
                if (const JsonValue* p = f.find("path")) out.insert(p->text);
    } catch (const std::exception& e) {
        errors.push_back("recorded manifest unreadable: " + norm(manifest) + ": " + e.what());
    }
    return out;
}

std::vector<Finding> scan(const fs::path& repo, const fs::path& git, const std::vector<std::string>& scanRoots,
                          bool certificate, const std::vector<fs::path>& forbidden, const Lists& l,
                          std::vector<std::string>& errors, std::size_t& hashed, const Archives& ar = Archives()) {
    std::set<std::string> files;
    {
        mgh::RunSpec s;
        s.program = git.string();
        s.args = {"-C", repo.string(), "ls-files", "-z"};
        s.timeoutSeconds = 300;
        const auto r = mgh::run(s);
        if (r.exitCode != 0) errors.push_back("git ls-files failed: " + r.err);
        std::size_t start = 0;
        while (start < r.out.size()) {
            const std::size_t z = r.out.find('\0', start);
            const std::string f = r.out.substr(start, z == std::string::npos ? std::string::npos : z - start);
            if (!f.empty()) files.insert(f);
            if (z == std::string::npos) break;
            start = z + 1;
        }
    }
    auto walk = [&](const fs::path& root) {
        std::error_code ec;
        for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::none, ec);
             !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            const fs::path real = fs::weakly_canonical(it->path(), ec);
            bool bad = false;
            for (const auto& f : forbidden) bad = bad || under(real, f);
            if (bad) {
                errors.push_back("refused path under a holdout folder: " + norm(fs::relative(it->path(), repo)));
                if (it->is_directory()) it.disable_recursion_pending();
                continue;
            }
            if (it->is_regular_file()) files.insert(norm(fs::relative(it->path(), repo)));
        }
    };
    for (const auto& s : scanRoots) {
        const fs::path rel = fs::path(s).is_absolute() ? fs::relative(s, repo) : fs::path(s);
        const std::string r = norm(rel.lexically_normal());
        if (!(r.rfind("tests/", 0) == 0 || r == "tests" || r.rfind("specs/", 0) == 0 || r == "specs")) {
            errors.push_back("--scan root outside tests/ or specs/: " + r);
            continue;
        }
        walk(repo / rel);
    }
    if (certificate) walk(repo / "out" / "experiments");
    std::map<std::string, std::string> allowed;  // path -> equals
    {
        bool ok = false;
        const std::string a = readOr(repo / kAllow, ok);
        if (!ok) {
            errors.push_back(std::string("allow-list missing: ") + kAllow);
        } else {
            try {
                const JsonValue doc = mgh::parseJson(a);
                if (const JsonValue* fs_ = doc.find("files"))
                    for (const auto& f : fs_->items) {
                        const JsonValue* p = f.find("path");
                        const JsonValue* e = f.find("entry");
                        const JsonValue* why = f.find("reason");
                        const JsonValue* eq = f.find("equals");
                        if (p && e && why && eq && !e->text.empty() && !why->text.empty()) allowed[p->text] = eq->text;
                        else errors.push_back("allow-list row without path, entry, reason and equals");
                    }
            } catch (const std::exception& ex) {
                errors.push_back(std::string("allow-list unreadable: ") + ex.what());
            }
        }
    }
    const std::set<std::string> listSources = {kSealed, kManifest, kCensus, kFrozen, kAllow};
    // The archived recorded inputs: path (virtual, tests/r6/eNN/recorded/<file>) -> extracted file.
    std::map<std::string, fs::path> archived;
    static const std::regex archiveName(R"(^tests/r6/(e[0-9][0-9])/recorded\.tar\.gz$)");
    for (const auto& f : files) {
        std::smatch m;
        if (!std::regex_match(f, m, archiveName)) continue;
        const std::string e = m[1].str();
        const std::string base = "tests/r6/" + e + "/recorded/";
        std::set<std::string> listed = manifestPaths(repo / (base + "manifest.json"), errors);
        if (ar.cmake.empty() || ar.recordedRoot.empty()) {
            errors.push_back("recorded archive " + f + " found but no cmake and extraction folder to read it");
            continue;
        }
        mgh::RunSpec s;
        s.program = ar.cmake.string();
        s.args = {"-E", "tar", "tf", (repo / f).string()};
        s.timeoutSeconds = 300;
        const auto r = mgh::run(s);
        std::set<std::string> inArchive;
        std::istringstream in(r.out);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.rfind("./", 0) == 0) line = line.substr(2);
            if (line.empty() || line.back() == '/') continue;
            inArchive.insert(line);
        }
        if (r.exitCode != 0) errors.push_back("cmake -E tar tf failed on " + f + ": " + r.err);
        if (inArchive != listed)
            errors.push_back("recorded archive " + f + " lists " + std::to_string(inArchive.size()) +
                             " files, its manifest " + std::to_string(listed.size()) + ": the lists differ");
        const fs::path dir = ar.recordedRoot / e;
        std::error_code ec;
        if (ar.extract) {
            fs::remove_all(dir, ec);
            fs::create_directories(dir, ec);
            mgh::RunSpec x;
            x.program = ar.cmake.string();
            x.args = {"-E", "tar", "xzf", (repo / f).string()};
            x.workingDir = dir.string();
            x.timeoutSeconds = 300;
            const auto xr = mgh::run(x);
            if (xr.exitCode != 0) errors.push_back("cmake -E tar xzf failed on " + f + ": " + xr.err);
        }
        std::set<std::string> extracted;
        for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::recursive_directory_iterator();
             it.increment(ec)) {
            if (!it->is_regular_file()) continue;
            const std::string rel = norm(fs::relative(it->path(), dir));
            if (rel == "manifest.json") continue;
            extracted.insert(rel);
            archived[base + rel] = it->path();
        }
        if (extracted != inArchive)
            errors.push_back("extracted folder " + norm(dir) + " holds " + std::to_string(extracted.size()) +
                             " files, the archive " + std::to_string(inArchive.size()) + ": re-run configure");
    }
    std::vector<Finding> out;
    std::vector<std::pair<std::string, fs::path>> toHash;
    for (const auto& f : files) toHash.emplace_back(f, repo / f);
    for (const auto& [v, p] : archived) toHash.emplace_back(v, p);
    for (const auto& [f, path] : toHash) {
        if (listSources.count(f)) continue;
        std::error_code ec;
        if (!fs::is_regular_file(path, ec)) continue;
        const std::string sha = mgh::sha256File(path);
        ++hashed;
        if (l.sealed.count(sha)) out.push_back({f, sha, "sealed holdout input"});
        else if (l.recorded.count(sha)) {
            // A reviewed committed record of a recorded source passes only when its allow-list row names, as `equals`,
            // the census path that registers exactly these bytes.
            const auto it = allowed.find(f);
            const auto rp = it == allowed.end() ? l.recordedPaths.end() : l.recordedPaths.find(it->second);
            if (rp == l.recordedPaths.end() || rp->second != sha)
                out.push_back({f, sha, "recorded-source input (not on the allow-list)"});
        }
        else if (l.manifest.count(sha)) {
            if (l.registeredPaths.count(f)) continue;  // the registered fixture itself
            const auto it = allowed.find(f);
            if (it == allowed.end() || !l.registeredPaths.count(it->second))
                out.push_back({f, sha, "fixture-manifest input (not on the allow-list)"});
        }
    }
    return out;
}

// One planted root: list files with known hashes, a git repository, optional extra files.
fs::path plantRoot(const fs::path& work, const std::string& name, const fs::path& git,
                   const std::map<std::string, std::string>& extra, bool allowList = true) {
    const fs::path r = work / name;
    std::error_code ec;
    fs::remove_all(r, ec);
    auto put = [&](const std::string& rel, const std::string& bytes) { mgh::writeBytes(r / rel, bytes); };
    const std::string sealedBody = "planted sealed brief\n";
    const std::string fixtureBody = "planted fixture\n";
    const std::string recordedBody = "planted recorded source\n";
    put("tests/fixtures/r6/holdout/sealed.sha256", mgh::sha256Hex(sealedBody) + "  briefs/brief-01.md\n");
    put("tests/fixtures/r6/dev/song.mgl", fixtureBody);
    put("tests/fixtures/r6/manifest.json",
        "{\"files\":[{\"path\":\"a.schema.json\",\"sha256\":\"" + mgh::sha256Hex("schema") + "\"},{\"path\":\"dev/song.mgl\","
        "\"sha256\":\"" + mgh::sha256Hex(fixtureBody) + "\"}]}");
    put("docs/lab/engineering/rounds/round6/results/corpus-census.json",
        "{\"sources\":{\"s\":{\"files_sha256\":\"" + mgh::sha256Hex(recordedBody) + "\"}},\"metadata_files\":{}}");
    put("scripts/experiments/frozen.json", "{\"entries\":{}}");
    if (allowList) put("tests/r6/r7/no-peek-intermediates.json", "{\"files\":[]}");
    put("tests/plain.txt", "nothing registered\n");
    for (const auto& [rel, body] : extra) put(rel, body == "@sealed" ? sealedBody : body == "@fixture" ? fixtureBody
                                                  : body == "@recorded" ? recordedBody : body);
    auto g = [&](std::vector<std::string> a) {
        mgh::RunSpec s;
        s.program = git.string();
        s.args = {"-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid", "-c", "core.autocrlf=false",
                  "-C", r.string()};
        s.args.insert(s.args.end(), a.begin(), a.end());
        mgh::run(s);
    };
    g({"init", "-q"});
    g({"add", "-A"});
    return r;
}

int runSelfTests(mgh::Report& rep, const fs::path& work, const fs::path& git, const fs::path& cmake) {
    struct Case {
        const char* id;
        std::map<std::string, std::string> extra;
        std::vector<std::string> scan;
        bool allow;
        int wantFindings;
        bool wantErrors;
        const char* what;
    };
    const std::vector<Case> cases = {
        {"NP-001", {}, {}, true, 0, false, "clean planted root passes"},
        {"NP-002", {{"tests/r6/e01/recorded/call-0001.json", "@sealed"}}, {}, true, 1, false,
         "a committed recorded-input file with a sealed hash fails"},
        {"NP-003", {{"specs/999-x/evidence/copy.json", "@recorded"}}, {}, true, 1, false,
         "a committed file with a recorded-source hash fails"},
        {"NP-004", {{"tests/evidence/entries/m9/real/song.mgl", "@fixture"}}, {}, true, 1, false,
         "a copy of a fixture-manifest file not on the allow-list fails"},
        {"NP-005", {{"tests/evidence/entries/m9/real/song.mgl", "@fixture"},
                    {"tests/r6/r7/no-peek-intermediates.json",
                     "{\"files\":[{\"path\":\"tests/evidence/entries/m9/real/song.mgl\",\"entry\":\"E06\",\"reason\":\"D copy\","
                     "\"equals\":\"tests/fixtures/r6/dev/song.mgl\"}]}"}},
         {}, true, 0, false, "an allow-listed byte copy of a development fixture passes"},
        {"NP-006", {{"tests/r6/r7/no-peek-intermediates.json",
                     "{\"files\":[{\"path\":\"tests/x/sealed-copy.md\",\"entry\":\"E06\",\"reason\":\"r\","
                     "\"equals\":\"tests/fixtures/r6/dev/song.mgl\"}]}"},
                    {"tests/x/sealed-copy.md", "@sealed"}},
         {}, true, 1, false, "a sealed match is a violation whatever the allow-list says"},
        {"NP-014", {{"specs/999-x/evidence/copy.json", "@recorded"},
                    {"tests/r6/r7/no-peek-intermediates.json",
                     "{\"files\":[{\"path\":\"specs/999-x/evidence/copy.json\",\"entry\":\"MG-642\",\"reason\":\"record\","
                     "\"equals\":\"s\"}]}"}},
         {}, true, 0, false, "an allow-listed committed record of a recorded source (equals = its census key) passes"},
        {"NP-015", {{"specs/999-x/evidence/copy.json", "@recorded"},
                    {"tests/r6/r7/no-peek-intermediates.json",
                     "{\"files\":[{\"path\":\"specs/999-x/evidence/copy.json\",\"entry\":\"MG-642\",\"reason\":\"record\","
                     "\"equals\":\"tests/fixtures/r6/dev/song.mgl\"}]}"}},
         {}, true, 1, false, "a recorded-source copy whose allow-list row names a non-census path still fails"},
        {"NP-007", {{"tests/untracked-dir/.keep", "x"}}, {"out"}, true, 0, true, "a --scan root outside tests/ or specs/ is refused"},
        {"NP-008", {}, {}, false, 0, true, "a missing allow-list fails closed"},
    };
    for (const auto& c : cases) {
        const fs::path r = plantRoot(work, c.id, git, c.extra, c.allow);
        const Lists l = readLists(r, 1, 1, 1);
        std::vector<std::string> errors = l.errors;
        std::size_t hashed = 0;
        const auto f = scan(r, git, c.scan, false, {}, l, errors, hashed);
        rep.check(static_cast<int>(f.size()) == c.wantFindings && errors.empty() != c.wantErrors, c.id,
                  std::string(c.what) + ": findings " + std::to_string(f.size()) + ", errors " + std::to_string(errors.size()));
    }
    {  // an untracked file found only through a --scan root under tests/
        const fs::path r = plantRoot(work, "NP-009", git, {});
        mgh::writeBytes(r / "tests/scan/untracked.json", "planted sealed brief\n");
        const Lists l = readLists(r, 1, 1, 1);
        std::vector<std::string> errors = l.errors;
        std::size_t hashed = 0;
        const auto f = scan(r, git, {"tests/scan"}, false, {}, l, errors, hashed);
        rep.check(f.size() == 1 && errors.empty(), "NP-009", "an untracked sealed copy under a --scan root fails");
    }
    if (!cmake.empty()) {  // recorded archives: a sealed copy inside an archive is found; a file the manifest omits fails
        auto plantArchive = [&](const char* id, const std::string& manifestFiles, const std::string& body) {
            const fs::path r = plantRoot(work, id, git, {});
            const fs::path stage = work / (std::string(id) + "-stage");
            std::error_code ec;
            fs::remove_all(stage, ec);
            mgh::writeBytes(stage / "blobs/0123456789abcdef.json", body);
            mgh::writeBytes(stage / "cases/a.json", "{}");
            fs::create_directories(r / "tests/r6/e99", ec);
            mgh::RunSpec t;
            t.program = cmake.string();
            t.args = {"-E", "tar", "czf", (r / "tests/r6/e99/recorded.tar.gz").string(), "--format=gnutar",
                      "blobs/0123456789abcdef.json", "cases/a.json"};
            t.workingDir = stage.string();
            t.timeoutSeconds = 120;
            mgh::run(t);
            mgh::writeBytes(r / "tests/r6/e99/recorded/manifest.json", "{\"files\":[" + manifestFiles + "]}");
            const fs::path root = work / (std::string(id) + "-build/r6-recorded");
            fs::remove_all(root, ec);
            fs::create_directories(root / "e99", ec);
            fs::copy(stage, root / "e99", fs::copy_options::recursive, ec);
            mgh::RunSpec g;
            g.program = git.string();
            g.args = {"-C", r.string(), "add", "-A"};
            g.timeoutSeconds = 120;
            mgh::run(g);
            const Lists l = readLists(r, 1, 1, 1);
            std::vector<std::string> errors = l.errors;
            std::size_t hashed = 0;
            const auto f = scan(r, git, {}, false, {}, l, errors, hashed, Archives{cmake, root});
            return std::make_pair(f, errors);
        };
        const std::string both = "{\"path\":\"blobs/0123456789abcdef.json\"},{\"path\":\"cases/a.json\"}";
        const auto r16 = plantArchive("NP-016", both, "planted sealed brief\n");
        rep.check(r16.first.size() == 1 && r16.second.empty() &&
                      r16.first[0].path == "tests/r6/e99/recorded/blobs/0123456789abcdef.json",
                  "NP-016", "a sealed copy inside a recorded archive fails under its recorded path: findings " +
                                std::to_string(r16.first.size()) + ", errors " + std::to_string(r16.second.size()));
        const auto r17 = plantArchive("NP-017", "{\"path\":\"cases/a.json\"}", "nothing registered\n");
        rep.check(!r17.second.empty(), "NP-017",
                  "an archived file the manifest does not list fails (no file hides in an archive)");
        const auto r18 = plantArchive("NP-018", both, "nothing registered\n");
        rep.check(r18.first.empty() && r18.second.empty(), "NP-018",
                  "a clean recorded archive matching its manifest passes: findings " + std::to_string(r18.first.size()) +
                      ", errors " + std::to_string(r18.second.size()));
    }
    {  // fail closed on a floor
        const fs::path r = plantRoot(work, "NP-010", git, {});
        const Lists l = readLists(r, 2, 1, 1);
        rep.check(!l.errors.empty(), "NP-010", "a list below its hash floor fails closed");
    }
    {  // certificate mode: out/experiments is hashed, a path resolving into a holdout folder is refused
        const fs::path r = plantRoot(work, "NP-011", git, {});
        mgh::writeBytes(r / "out/experiments/E-01/run/recorded/call-0001.json", "planted sealed brief\n");
        mgh::writeBytes(r / "out/holdout-standin/briefs/brief-01.md", "never read\n");
        const Lists l = readLists(r, 1, 1, 1);
        std::vector<std::string> errors = l.errors;
        std::size_t hashed = 0;
        const auto f = scan(r, git, {}, true, {fs::weakly_canonical(r / "out/holdout-standin")}, l, errors, hashed);
        bool readHoldout = false;
        for (const auto& x : f) readHoldout = readHoldout || x.path.find("holdout-standin") != std::string::npos;
        rep.check(f.size() == 1 && !readHoldout, "NP-011", "certificate mode hashes out/experiments only");
    }
    return 0;
}

int refusal(mgh::Report& rep, const fs::path& evidence, const fs::path& work) {
    // A recorded file without steps.json (the run's manifest), and a listing of another run, are refused before any
    // analysis (entry.refused.recorded.missing, entry.refused.recorded.other_run; exit 7).
    const fs::path a = work / "refusal-no-manifest";
    const fs::path b = work / "refusal-other-run";
    std::error_code ec;
    fs::remove_all(a, ec);
    fs::remove_all(b, ec);
    mgh::writeBytes(a / "recorded/call-0001.json", "{\"ok\":true}");
    mgh::writeBytes(a / "recorded/index.jsonl",
                    "{\"call\":1,\"path\":\"recorded/call-0001.json\",\"run_id\":\"run-a\",\"sha256\":\"" +
                        mgh::sha256Hex("{\"ok\":true}") + "\"}\n");
    mgh::writeBytes(b / "recorded/call-0001.json", "{\"ok\":true}");
    mgh::writeBytes(b / "recorded/index.jsonl",
                    "{\"call\":1,\"path\":\"recorded/call-0001.json\",\"run_id\":\"run-other\",\"sha256\":\"" +
                        mgh::sha256Hex("{\"ok\":true}") + "\"}\n");
    mgh::writeBytes(b / "steps.json", "{\"schema\":\"mg.entry.steps/1\",\"run_id\":\"run-b\",\"entry\":\"E06\",\"context\":{}}");
    auto runAnalyze = [&](const fs::path& run) {
        mgh::RunSpec s;
        s.program = evidence.string();
        s.args = {"entry", "analyze", "--entry", "E06", "--run", run.string(), "--mode", "dry", "--json"};
        s.timeoutSeconds = 120;
        return mgh::run(s);
    };
    const auto ra = runAnalyze(a);
    rep.check(ra.exitCode == 7 && ra.out.find("entry.refused.recorded.missing") != std::string::npos, "NP-012",
              "a recorded file without a same-run manifest is not refused: exit " + std::to_string(ra.exitCode) + " " + ra.out);
    const auto rb = runAnalyze(b);
    rep.check(rb.exitCode == 7 && rb.out.find("entry.refused.recorded.other_run") != std::string::npos, "NP-013",
              "a listing of another run is not refused: exit " + std::to_string(rb.exitCode) + " " + rb.out);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_recorded_inputs_no_peek, int argc, char** argv) {
    fs::path repo, git = "git", work, evidence, cmake = "cmake", recordedRoot;
    std::vector<std::string> scanRoots;
    std::vector<std::string> forbidArgs;
    bool certificate = false, refusalOnly = false;
    for (int i = 1; i < argc; ++i) {
        const std::string k = argv[i];
        auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (k == "--repo") repo = next();
        else if (k == "--git") git = next();
        else if (k == "--work") work = next();
        else if (k == "--scan") scanRoots.push_back(next());
        else if (k == "--evidence") evidence = next();
        else if (k == "--cmake") cmake = next();
        else if (k == "--recorded-root") recordedRoot = next();
        else if (k == "--certificate") certificate = true;
        else if (k == "--forbid") forbidArgs.push_back(next());
        else if (k == "--refusal") refusalOnly = true;
    }
    if (work.empty() || (refusalOnly ? evidence.empty() : repo.empty())) {
        std::fprintf(stderr, "usage: r7_recorded_inputs_no_peek --repo DIR --git EXE --work DIR [--scan DIR]... "
                             "[--certificate --forbid DIR...] | --refusal --evidence EXE --work DIR\n");
        return 2;
    }
    mgh::Report rep(refusalOnly ? "r7_recorded_inputs_refusal" : "r7_recorded_inputs_no_peek");
    try {
        if (refusalOnly) {
            refusal(rep, evidence, work);
            return rep.finish();
        }
        runSelfTests(rep, work, git, cmake);
        const Lists l = readLists(repo, 72, 74, 22);
        std::vector<std::string> errors = l.errors;
        std::size_t hashed = 0;
        std::vector<fs::path> forbidden;
        for (const auto& f : forbidArgs) forbidden.push_back(fs::weakly_canonical(fs::absolute(f)));
        if (certificate && forbidden.empty()) {
            rep.check(false, "NP-103", "--certificate needs --forbid for each sealed folder (never walked without it)");
            return rep.finish();
        }
        const auto found = scan(repo, git, scanRoots, certificate, forbidden, l, errors, hashed,
                                recordedRoot.empty() ? Archives{cmake, work / "recorded-archives", true}
                                                     : Archives{cmake, recordedRoot, false});
        for (const auto& e : errors) rep.check(false, "NP-100", e);
        for (const auto& f : found) rep.check(false, "NP-101", f.path + " " + f.sha + " matches a " + f.kind);
        rep.check(hashed > 0, "NP-102", "no file hashed");
        if (!evidence.empty()) refusal(rep, evidence, work);
        std::printf("hashed %zu files against %zu sealed, %zu manifest and %zu recorded-source hashes\n", hashed,
                    l.sealed.size(), l.manifest.size(), l.recorded.size());
    } catch (const std::exception& e) {
        rep.check(false, "NP-199", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
