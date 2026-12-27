// `mg_evidence equiv run` (MG-907 FR-006..FR-008): the pre-migration and the current scripts/experiments run one entry
// on the same build and the same development, synthetic or planted inputs, and the two run folders are compared.
// Every refusal is checked before any process starts or any file is written. The runners only ever get --dry-run or
// --mock and --dev-bin: registered mode (--bin-root) is unreachable from here.
#include "equiv.h"

#include "canonjson.h"
#include "proc.h"
#include "refusals.h"
#include "status_guard.h"
#include "worktree_check.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <regex>

namespace mgevidence {

namespace {

constexpr const char* kClock = "2000-01-01T00:00:00+00:00";

struct Worktree {
    fs::path root, path;
    bool added = false;
    // Removes the worktree unless a song would be lost with it (MG-4730); then the reasons are the result.
    std::vector<std::string> remove() {
        if (!added) return {};
        added = false;  // one try only
        std::vector<std::string> kept = worktreeKept(root, path);
        if (!kept.empty()) return kept;
        runGit(root, {"worktree", "remove", "--force", pathToUtf8(path)});
        std::error_code ec;
        fs::remove_all(path, ec);
        runGit(root, {"worktree", "prune"});
        return {};
    }
    // Only after an error: worktreeKept has printed why a worktree stays.
    ~Worktree() {
        try {
            remove();
        } catch (const std::exception& e) {
            std::cerr << "worktree kept: " << pathToUtf8(path) << "\n  " << e.what() << "\n";
        }
    }
};

std::string trimmed(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

std::string anchor(std::string s, const std::vector<std::pair<std::string, std::string>>& anchors) {
    for (const auto& [from, to] : anchors) {
        if (from.empty()) continue;
        std::size_t pos = 0;
        while ((pos = s.find(from, pos)) != std::string::npos) {
            s.replace(pos, from.size(), to);
            pos += to.size();
        }
    }
    return s;
}

bool looksLikePath(const std::string& a) {
    return a.find('/') != std::string::npos || a.find('\\') != std::string::npos;
}

void copyTree(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to, ec);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    if (ec) throw EvidenceError(kExitIo, "evidence.io.copy", "cannot copy " + pathToUtf8(from) + ": " + ec.message());
}

// The songs of a run go into its run folder. They are moved, so that no copy stays behind that only the worktree holds; a
// folder that can't be moved as it is (another drive, or the target is there already) is copied, and the check decides.
void takeSongs(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    if (!fs::exists(to, ec) && !ec) {
        fs::rename(from, to, ec);
        if (!ec) return;
    }
    copyTree(from, to);
}

}  // namespace

Command equivRunCommand() {
    Command c;
    c.name = "equiv run";
    c.summary = "run the old (--old-rev export) and the current scripts/experiments on the same allowed inputs and compare";
    c.schema = "mg.evidence.equiv.run/1";
    c.usage =
        "--entry Exx --old-rev REV --inputs dev|synthetic|planted|intermediate --bin DIR --out WORK [--seeds LIST] "
        "[--input PATH]... [--mock] [--python EXE] [--runner-arg ARG]... [--exclude NAME]... [--root DIR]";
    c.valueOptions = {"entry", "old-rev", "inputs", "bin", "out", "seeds", "python", "root"};
    c.listOptions = {"input", "runner-arg", "exclude"};
    c.flagOptions = {"mock"};
    c.run = [](const Args& a) {
        for (const char* req : {"entry", "old-rev", "inputs", "bin", "out"})
            if (!a.value(req)) throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("missing --") + req);
        std::string entry = *a.value("entry");
        std::transform(entry.begin(), entry.end(), entry.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        if (!std::regex_match(entry, std::regex("E[0-9]{2,3}")))
            throw EvidenceError(kExitUsage, "evidence.usage.entry", "--entry takes an entry id of the form Exx");
        const std::string inputs = *a.value("inputs");
        std::string cls;
        if (inputs == "dev") cls = "D";
        else if (inputs == "synthetic") cls = "S";
        else if (inputs == "planted") cls = "P";
        else if (inputs == "intermediate")
            throw EvidenceError(kExitRefused, "evidence.refused.class_i_run",
                                "class I is never run: compare recorded intermediates with `equiv compare --class I`");
        else throw EvidenceError(kExitUsage, "evidence.usage.inputs", "--inputs takes dev, synthetic, planted or intermediate");
        const fs::path root = fs::absolute(pathFromUtf8(a.value("root").value_or("."))).lexically_normal();
        const fs::path bin = fs::absolute(pathFromUtf8(*a.value("bin"))).lexically_normal();
        const fs::path work = fs::absolute(pathFromUtf8(*a.value("out"))).lexically_normal();

        // --- refusals: lexical checks and the fixture manifest only; nothing starts and nothing is written
        auto refuse = [&](const fs::path& p, const std::string& pos) {
            if (auto r = refusedPath(p, root, pos)) throw EvidenceError(kExitRefused, r->code, r->message);
        };
        refuse(bin, "--bin");
        refuse(work, "--out");
        const auto inputList = a.lists.count("input") ? a.lists.at("input") : std::vector<std::string>{};
        for (std::size_t i = 0; i < inputList.size(); ++i) refuse(pathFromUtf8(inputList[i]), "--input " + std::to_string(i + 1));
        const auto runnerArgs = a.lists.count("runner-arg") ? a.lists.at("runner-arg") : std::vector<std::string>{};
        for (std::size_t i = 0; i < runnerArgs.size(); ++i) {
            const std::string& ra = runnerArgs[i];
            if (ra == "--bin-root" || ra.rfind("--bin-root=", 0) == 0)
                throw EvidenceError(kExitRefused, "evidence.refused.registered_mode",
                                    "--runner-arg " + std::to_string(i + 1) + " names --bin-root (registered mode is never run here)");
            if (looksLikePath(ra)) refuse(pathFromUtf8(ra.substr(ra.find('=') == std::string::npos ? 0 : ra.find('=') + 1)),
                                          "--runner-arg " + std::to_string(i + 1));
        }
        std::vector<std::int64_t> seeds;
        bool seedsGiven = false;
        if (auto s = a.value("seeds")) {
            seedsGiven = true;
            std::string tok;
            for (std::size_t i = 0; i <= s->size(); ++i) {
                if (i == s->size() || (*s)[i] == ',') {
                    if (!tok.empty()) {
                        try {
                            std::size_t used = 0;
                            seeds.push_back(std::stoll(tok, &used));
                            if (used != tok.size()) throw std::invalid_argument(tok);
                        } catch (const std::exception&) {
                            throw EvidenceError(kExitUsage, "evidence.usage.seeds", "--seeds takes a comma-separated list of integers");
                        }
                    }
                    tok.clear();
                } else if ((*s)[i] != ' ') {
                    tok.push_back((*s)[i]);
                }
            }
        }
        std::string seedSource;
        const auto registered = registeredSeeds(root, &seedSource);
        if (cls == "S")
            for (std::size_t i = 0; i < seeds.size(); ++i)
                if (std::find(registered.begin(), registered.end(), seeds[i]) != registered.end())
                    throw EvidenceError(kExitRefused, "evidence.refused.registered_seed",
                                        "--seeds value " + std::to_string(i + 1) + " is a registered run seed (fixture manifest run_seeds)");
        // MG-3810: neither side may start a sealed entry; the old side's scripts know no guard. The list is the current
        // tree's, never the old revision's.
        {
            const auto sealed = guard::sealedIds(guard::loadGuardInputs(root, std::nullopt, std::nullopt));
            std::vector<std::string> asEntry, asArg;
            for (const auto& id : sealed) {
                if (id == entry) asEntry.push_back(id);
                if (std::any_of(runnerArgs.begin(), runnerArgs.end(), [&](const std::string& ra) { return guard::holdsId(ra, id); }))
                    asArg.push_back(id);
            }
            guard::refuseSealed(asEntry, "equiv run names sealed entries");
            guard::refuseSealed(asArg, "--runner-arg names sealed entries");
        }
        if (folderNonEmpty(work))
            throw EvidenceError(kExitRefused, "evidence.refused.not_empty",
                                "--out is not empty (a crashed run may have left worktrees: run `git worktree prune`)");

        // --- the run
        const std::string oldRev = *a.value("old-rev");
        const std::string oldCommit = resolveCommit(root, oldRev);
        const std::string newCommit = trimmed(runGit(root, {"rev-parse", "HEAD"}).out);
        if (newCommit.size() != 40)
            throw EvidenceError(kExitValidation, "evidence.validation.not_git", "--root is not a git repository with a commit");
        const bool dirty = !trimmed(runGit(root, {"status", "--porcelain"}).out).empty();
        std::error_code ec;
        fs::create_directories(work, ec);
        exportTree(root, oldCommit, {"scripts/experiments"}, work / "old-export");

        const std::string python = a.value("python").value_or(mg::platform::kWindows ? "python" : "python3");
        std::set<std::string> excluded = {"scripts_r6_sha256", "driving_clean"};
        if (a.lists.count("exclude"))
            for (const auto& e : a.lists.at("exclude")) excluded.insert(e);
        const std::vector<std::pair<std::string, std::string>> anchors = {
            {pathToUtf8(work), "<work>"}, {pathToUtf8(bin), "<bin>"}};

        mg::JsonObject sides;
        int exits[2] = {0, 0};
        std::string step = "worktrees";
        mg::JsonArray worktreesKept;
        try {
            Worktree trees[2];
            const char* names[2] = {"old", "new"};
            for (int s = 0; s < 2; ++s) {
                trees[s].root = root;
                trees[s].path = work / names[s] / "checkout";
                fs::create_directories(trees[s].path.parent_path(), ec);
                const auto r = runGit(root, {"worktree", "add", "--detach", pathToUtf8(trees[s].path), newCommit});
                trees[s].added = r.rc == 0;
                if (!trees[s].added)
                    throw EvidenceError(kExitInternal, "evidence.internal.worktree", std::string("git worktree add failed (") + names[s] + ")");
            }
            step = "old tree";
            fs::remove_all(trees[0].path / "scripts" / "experiments", ec);
            copyTree(work / "old-export" / "scripts" / "experiments", trees[0].path / "scripts" / "experiments");
            for (int s = 0; s < 2; ++s) {
                step = std::string("runner ") + names[s];
                const fs::path checkout = trees[s].path;
                const fs::path runDir = work / names[s] / "run";
                std::vector<std::string> args = {"-I", pathToUtf8(checkout / "scripts" / "experiments" / "run_experiment.py"),
                                                 entry, a.flag("mock") ? "--mock" : "--dry-run", "--dev-bin", pathToUtf8(bin),
                                                 "--out", pathToUtf8(runDir), "--root", pathToUtf8(checkout), "--clock", kClock};
                if (seedsGiven) args.insert(args.end(), {"--seeds", *a.value("seeds")});
                args.insert(args.end(), runnerArgs.begin(), runnerArgs.end());
                const auto r = runProgram(python, args, checkout);
                exits[s] = r.rc;
                std::vector<std::pair<std::string, std::string>> sideAnchors = {{pathToUtf8(checkout), "<checkout>"}};
                sideAnchors.insert(sideAnchors.end(), anchors.begin(), anchors.end());
                mg::JsonArray argv;
                argv.emplace_back(python);
                for (const auto& x : args) argv.emplace_back(anchor(x, sideAnchors));
                mg::JsonObject side;
                side["argv"] = mg::Json(std::move(argv));
                side["exit"] = r.rc;
                side["run"] = std::string(names[s]) + "/run";
                // keep the songs: the manifest's songs block names the folder relative to the checkout
                std::string why;
                const auto manBytes = readBytes(runDir / "manifest.json");
                const auto man = manBytes ? parseJson(*manBytes, &why) : std::nullopt;
                if (man && man->isObject() && man->contains("songs") && (*man)["songs"]["folder"].isString()) {
                    const std::string folder = (*man)["songs"]["folder"].asString();
                    const fs::path src = checkout / pathFromUtf8(folder);
                    if (folder.find("..") == std::string::npos && fs::is_directory(src, ec)) {
                        const fs::path named = pathFromUtf8(folder).lexically_normal();
                        const bool below = !named.has_root_path() && !named.empty() && named != fs::path(".");
                        if (below) takeSongs(src, runDir / "songs");  // only a folder of this worktree is moved
                        else copyTree(src, runDir / "songs");
                    }
                }
                sides[names[s]] = mg::Json(std::move(side));
            }
            step = "compare";
            for (int s = 0; s < 2; ++s) {
                const auto kept = trees[s].remove();
                if (kept.empty()) continue;
                mg::JsonArray lines;
                for (const auto& l : kept) lines.emplace_back(l);
                mg::JsonObject o;
                o["side"] = std::string(names[s]);
                o["lines"] = mg::Json(std::move(lines));
                worktreesKept.emplace_back(std::move(o));
            }
        } catch (const EvidenceError& e) {  // the destructors have removed the worktrees or said why not; name the failing step
            throw EvidenceError(e.exit, e.code, "step " + step + ": " + e.what());
        }

        CompareOptions opt;
        opt.inputClass = cls;
        opt.exclude = excluded;
        opt.root = root;
        mg::Json comparison;
        try {
            comparison = compareRunFolders(work / "old" / "run", work / "new" / "run", "old/run", "new/run", opt);
        } catch (const EvidenceError& e) {
            if (e.exit != kExitIo) throw;
            mg::JsonObject o;
            o["schema"] = "mg.evidence.equiv.compare/1";
            o["class"] = cls;
            o["verdict"] = "different";
            o["error"] = e.what();
            comparison = mg::Json(std::move(o));
        }
        if (exits[0] != exits[1] && comparison.isObject() && comparison.contains("files")) {
            mg::JsonObject d;
            d["file"] = "<exit>";
            d["path"] = "$";
            d["old"] = exits[0];
            d["new"] = exits[1];
            d["cause"] = "unexplained";
            mg::JsonObject f;
            f["path"] = "<exit>";
            f["verdict"] = "different";
            f["fields_compared"] = 1;
            f["first_difference"] = mg::Json(d);
            auto& obj = comparison.mutObject();
            auto& files = obj["files"].mutArray();
            files.insert(files.begin(), mg::Json(std::move(f)));  // "<exit>" sorts first in byte order
            obj["first_difference"] = mg::Json(std::move(d));
            obj["verdict"] = "different";
            auto& counts = obj["counts"].mutObject();
            counts["different"] = counts["different"].asInt() + 1;
        }

        mg::JsonArray inputsJson;
        for (const auto& i : inputList) {
            mg::JsonObject o;
            o["path"] = relativeUtf8(fs::absolute(pathFromUtf8(i)), root);
            o["sha256"] = fileSha256(pathFromUtf8(i)).value_or("");
            inputsJson.emplace_back(std::move(o));
        }
        mg::JsonArray seedsJson;
        for (auto s : seeds) seedsJson.emplace_back(s);
        mg::JsonArray excludedJson;
        for (const auto& e : excluded) excludedJson.emplace_back(e);
        mg::JsonObject env;
        env["python"] = python;
        env["dirty_tree"] = dirty;
        env["seed_list_source"] = seedSource;
        mg::JsonObject r;
        r["schema"] = "mg.evidence.equiv.run/1";
        r["entry"] = entry;
        r["old_rev"] = oldCommit;
        r["new_commit"] = newCommit;
        r["class"] = cls;
        r["inputs"] = mg::Json(std::move(inputsJson));
        r["seeds"] = seedsGiven ? mg::Json(std::move(seedsJson)) : mg::Json();
        r["sides"] = mg::Json(std::move(sides));
        r["excluded"] = mg::Json(std::move(excludedJson));
        r["comparison"] = comparison;
        if (!worktreesKept.empty()) r["worktrees_kept"] = mg::Json(std::move(worktreesKept));
        r["environment"] = mg::Json(std::move(env));
        mg::Json record(std::move(r));
        if (!atomicWrite(work / "comparison.json", dumps(comparison, Form::Pretty)) ||
            !atomicWrite(work / "run.json", dumps(record, Form::Pretty)))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the comparison or the run record in --out");
        return Outcome::ok(record);
    };
    return c;
}

}  // namespace mgevidence
