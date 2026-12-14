// MG-974 (the platform plan HC): test-only port of standin.py; see holdout_standin.h.
#include "holdout_standin.h"

#include "files.h"

#include <cstdio>
#include <random>
#include <stdexcept>

namespace hs {

const char* const kHashFile = "tests/fixtures/r6/holdout/sealed.sha256";
const char* const kHoldout = "tests/fixtures/r6/holdout";
const char* const kUnseal = "tests/fixtures/r6/holdout/unseal.json";
const char* const kEvidenceBuild = "docs/lab/engineering/rounds/round6/evidence-build.json";

namespace {

const char* const kBadSong = "MGL 1\nTRACK A { ENGINE \n";  // unclosed block: `mgl validate` exits 4 with mgl.parse.*

std::string two(int n) {
    char b[8];
    std::snprintf(b, sizeof b, "%02d", n);
    return b;
}

std::string song(int tempo) {
    return "MGL 1\nTEMPO " + std::to_string(tempo) + "\nSECTION A 2 BARS { TYPE verse; ENERGY 0.5 }\n";
}

}  // namespace

bool parseTools(int argc, char** argv, Tools& t) {
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string k = argv[i];
        const std::string v = argv[i + 1];
        if (k == "--python") {
            t.python = v;
        } else if (k == "--midigenesis") {
            t.midigenesis = v;
        } else if (k == "--studio-core") {
            t.studio = v;
        } else if (k == "--git") {
            t.git = v;
        } else if (k == "--repo") {
            t.repo = r6t::u8path(v);
        } else if (k == "--scratch") {
            t.scratch = r6t::u8path(v);
        }
    }
    if (t.git.empty()) {
        t.git = r6t::which("git");
    }
    if (t.python.empty() || t.midigenesis.empty() || t.studio.empty() || t.git.empty() || t.repo.empty() ||
        t.scratch.empty()) {
        std::printf("usage: --python P --midigenesis EXE --studio-core EXE [--git GIT] --repo ROOT --scratch DIR\n");
        return false;
    }
    std::error_code ec;
    t.scratch = fs::absolute(t.scratch, ec);
    t.repo = fs::absolute(t.repo, ec);
    // As standin.py args(): the executables resolved to absolute paths (the unseal runs in the stand-in folder).
    t.midigenesis = r6t::text(fs::absolute(r6t::u8path(t.midigenesis), ec));
    t.studio = r6t::text(fs::absolute(r6t::u8path(t.studio), ec));
    return true;
}

Files standinFiles(int invalidSong) {
    Files files;
    for (int n = 1; n <= 30; ++n) {
        const std::string id = "brief-" + two(n);
        files["briefs/" + id + ".md"] = "Synthetic stand-in brief " + std::to_string(n) + ": a short piece in D minor.\n";
        // json.dumps({...}, sort_keys=True) + "\n"
        files["sidecars/" + id + ".targets.json"] = "{\"brief_id\": \"" + id +
                                                    "\", \"schema\": \"midigenesis.r6.brief_targets.v1\", \"tempo_bpm\": "
                                                    "{\"stated_in_text\": false, \"value\": " +
                                                    std::to_string(90 + n) + "}}\n";
    }
    for (int n = 1; n <= 12; ++n) {
        files["songs/song-" + two(n) + ".mgl"] = n == invalidSong ? std::string(kBadSong) : song(100 + n);
    }
    return files;
}

std::string renderHashFile(const Files& files) {
    std::string lines;
    bool first = true;
    for (const auto& [rel, data] : files) {
        if (!first) {
            lines += "\n";
        }
        first = false;
        lines += mgh::sha256Hex(data) + "  " + rel;
    }
    return lines + "\nset " + mgh::sha256Hex(lines) + "\n";
}

std::string setHash(const Files& files) {
    const std::string h = renderHashFile(files);
    const auto at = h.rfind("set ");
    return h.substr(at + 4, 64);
}

std::string Answer::outcome() const { return doc ? r6t::strOf(r6t::at(&*doc, "outcome")) : std::string(); }

std::string Answer::problemsJson() const {
    const mgh::JsonValue* p = doc ? r6t::at(&*doc, "problems") : nullptr;
    return p ? r6t::pyDumps(*p) : std::string("null");
}

std::string git(const Tools& t, const fs::path& root, const std::vector<std::string>& args) {
    std::vector<std::string> a = {"-C", r6t::text(root)};
    a.insert(a.end(), args.begin(), args.end());
    const r6t::Proc p = r6t::run(t.git, a, {}, 120.0);
    if (p.code != 0) {
        throw std::runtime_error("git " + (args.empty() ? std::string() : args[0]) + ": " + p.err);
    }
    std::string out = p.out;
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' ')) {
        out.pop_back();
    }
    return out;
}

StandIn::StandIn(const Tools& t, int invalidSong, bool evidenceBuild) : tools(t) {
    static int counter = 0;
    std::random_device rd;
    std::error_code ec;
    fs::create_directories(t.scratch, ec);
    for (;;) {
        tmp = t.scratch / ("mg776-" + std::to_string(++counter) + "-" + std::to_string(rd() % 1000000u));
        if (fs::create_directory(tmp, ec)) {
            break;
        }
    }
    sealed = tmp / "sealed";
    repo = tmp / "repo";
    files = standinFiles(invalidSong);
    for (const auto& [rel, data] : files) {
        r6t::writeFile(sealed / rel, data);
    }
    write(kHashFile, renderHashFile(files));
    write("README.md", "planted MG-776 root\n");
    git(t, repo, {"init", "-q"});
    git(t, repo, {"config", "user.email", "standin@example.invalid"});
    git(t, repo, {"config", "user.name", "standin"});
    git(t, repo, {"config", "core.autocrlf", "false"});
    sourceCommit = commit("planted root before the freeze");
    if (evidenceBuild) {
        freeze();
    }
}

StandIn::~StandIn() { r6t::removeTree(tmp); }

fs::path StandIn::write(const std::string& rel, const std::string& bytes) {
    const fs::path p = repo / r6t::u8path(rel);
    r6t::writeFile(p, bytes);
    return p;
}

std::string StandIn::commit(const std::string& message) {
    git(tools, repo, {"add", "-A"});
    git(tools, repo, {"commit", "-q", "--allow-empty", "-m", message});
    return git(tools, repo, {"rev-parse", "HEAD"});
}

std::string StandIn::freeze(const std::string& source) {
    if (!source.empty()) {
        sourceCommit = source;
    }
    // json.dumps({"schema": ..., "source_commit": ...}, indent=1) + "\n" (keys already in sorted order)
    write(kEvidenceBuild, "{\n \"schema\": \"midigenesis.r6.evidence_build.v1\",\n \"source_commit\": \"" + sourceCommit +
                              "\"\n}\n");
    return commit("evidence build record");
}

Answer StandIn::runCorpus(const std::vector<std::string>& args) {
    std::vector<std::string> a = {"-I", r6t::text(tools.repo / "scripts" / "experiments" / "corpus.py"), "holdout"};
    a.insert(a.end(), args.begin(), args.end());
    a.push_back("--root");
    a.push_back(r6t::text(repo));
    const r6t::Proc p = r6t::run(tools.python, a, tmp, 300.0);
    Answer ans;
    ans.code = p.code;
    ans.out = p.out;
    ans.err = p.err;
    if (p.out.find_first_not_of(" \t\r\n") != std::string::npos) {
        ans.doc = r6t::parse(p.out);
    }
    return ans;
}

Answer StandIn::unseal(const std::optional<fs::path>& source) {
    return runCorpus({"unseal", "--from", r6t::text(source ? *source : sealed), "--midigenesis", tools.midigenesis});
}

Answer verifyRoot(const Tools& t, const fs::path& root) {
    // MG-1022: the evidence-build record is named explicitly (its historical place under the stand-in root)
    const r6t::Studio s = r6t::studio(t.studio, {"corpus", "holdout-verify", "--root", r6t::text(root), "--evidence-build",
                                                 r6t::text(root / r6t::u8path(kEvidenceBuild))});
    Answer ans;
    ans.code = s.proc.code;
    ans.out = s.proc.out;
    ans.err = s.proc.err;
    if (const mgh::JsonValue* r = s.result()) {
        ans.doc = *r;
    }
    return ans;
}

Answer StandIn::verify() { return verifyRoot(tools, repo); }

std::vector<std::string> StandIn::holdoutFiles() const { return r6t::filesUnder(repo / r6t::u8path(kHoldout)); }

}  // namespace hs
