// MG-970: see hb_pipeline_root.h.
#include "hb_pipeline_root.h"

#include "files.h"
#include "mg_temp_dir.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <set>
#include <sstream>
#include <system_error>

namespace hb {

namespace {

const char* const kRegistrySchema = "midigenesis.r6.evidence_registry.v1";
const char* const kExperiments = "docs/lab/round6/experiments-r6.md";

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto nl = text.find('\n', start);
        if (nl == std::string::npos) {
            out.push_back(text.substr(start));
            return out;
        }
        out.push_back(text.substr(start, nl - start));
        start = nl + 1;
    }
}

std::string join(const std::vector<std::string>& parts, const std::string& sep) {
    std::string s;
    for (std::size_t i = 0; i < parts.size(); ++i) s += (i ? sep : std::string()) + parts[i];
    return s;
}

std::string rstripNl(std::string s) {
    while (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
}

std::string lf(std::string s) {
    std::string o;
    o.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) o += s[i];
    return o;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size()))
        s.replace(at, from.size(), to);
    return s;
}

std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t");
    if (a == std::string::npos) return std::string();
    const auto b = s.find_last_not_of(" \t");
    return s.substr(a, b - a + 1);
}

void copyFile(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
    if (ec) throw std::runtime_error("copy " + from.generic_string() + ": " + ec.message());
}

}  // namespace

std::string entriesSubset(const std::string& rawText, const std::vector<std::string>& ids) {
    const std::string text = lf(rawText);
    const std::set<std::string> keep(ids.begin(), ids.end());
    const std::string mark = "\n## E";
    const auto at = text.find(mark);
    const std::string head = at == std::string::npos ? text : text.substr(0, at);
    const std::string rest = at == std::string::npos ? std::string() : text.substr(at + mark.size());
    std::vector<std::string> lines;
    for (const auto& ln : splitLines(head)) {
        if (ln.compare(0, 4, "| [E") == 0 && !keep.count(ln.substr(3, 3))) continue;
        lines.push_back(ln);
    }
    std::vector<std::string> body;
    if (at != std::string::npos) {
        std::string all = "## E" + rest;
        std::size_t start = 0;
        std::vector<std::string> sections;
        for (;;) {
            const auto next = all.find(mark, start);
            sections.push_back(all.substr(start, next == std::string::npos ? std::string::npos : next - start));
            if (next == std::string::npos) break;
            start = next + mark.size();
        }
        for (auto s : sections) {
            if (s.empty()) continue;
            if (s.compare(0, 4, "## E") != 0) s = "## E" + s;
            if (keep.count(s.substr(3, 3))) body.push_back(rstripNl(s));
        }
    }
    return rstripNl(join(lines, "\n")) + "\n\n" + join(body, "\n\n") + "\n";
}

std::map<std::string, std::string> entryTexts(const std::string& text) {
    static const std::regex head("^## (E[0-9]+)\\s*$");
    const auto lines = splitLines(text);
    std::map<std::string, std::string> out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::smatch m;
        if (!std::regex_match(lines[i], m, head)) continue;
        std::size_t j = i + 1;
        while (j < lines.size() && lines[j].compare(0, 3, "## ") != 0) ++j;
        std::vector<std::string> part(lines.begin() + static_cast<std::ptrdiff_t>(i),
                                      lines.begin() + static_cast<std::ptrdiff_t>(j));
        out[m[1].str()] = rstripNl(join(part, "\n"));
    }
    return out;
}

std::string exeName(const std::string& base, const fs::path& source) { return base + source.extension().string(); }

PipelineRoot::PipelineRoot(const Bins& bins, std::vector<std::string> ids, Deps deps, PlantOptions opt)
    : bins_(bins), ids_(std::move(ids)), deps_(std::move(deps)), opt_(std::move(opt)) {
    dir_ = std::make_unique<mgtest::ScopedTempDir>("mg970-");
    if (!dir_->ok()) {
        error_ = "cannot create a temporary folder";
        return;
    }
    tmp_ = dir_->path();
    root_ = tmp_ / "root";
    try {
        plant();
    } catch (const std::exception& e) {
        if (error_.empty()) error_ = e.what();
    }
}

PipelineRoot::PipelineRoot(const Bins& bins, AdoptTag) : bins_(bins) {
    dir_ = std::make_unique<mgtest::ScopedTempDir>("mg970-");
    if (!dir_->ok()) {
        error_ = "cannot create a temporary folder";
        return;
    }
    tmp_ = dir_->path();
    root_ = tmp_ / "root";
}

PipelineRoot::~PipelineRoot() = default;

namespace {

// Copies the tree `from` into `to` (created), every file with the source's last-write time, as CMake file(COPY) does.
bool copyTreeKeepTimes(const fs::path& from, const fs::path& to, std::string& error) {
    std::error_code ec;
    fs::create_directories(to, ec);
    if (ec) {
        error = "cannot create " + to.generic_string() + ": " + ec.message();
        return false;
    }
    for (auto it = fs::recursive_directory_iterator(from, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        const fs::path rel = it->path().lexically_relative(from);
        const fs::path dst = to / rel;
        if (it->is_symlink(ec)) {
            error = "the template holds a link: " + rel.generic_string();
            return false;
        }
        if (it->is_directory(ec)) {
            fs::create_directories(dst, ec);
        } else {
            fs::copy_file(it->path(), dst, fs::copy_options::overwrite_existing, ec);
            if (!ec) fs::last_write_time(dst, fs::last_write_time(it->path(), ec), ec);
        }
        if (ec) {
            error = "copy " + rel.generic_string() + ": " + ec.message();
            return false;
        }
    }
    if (ec) error = "cannot read " + from.generic_string() + ": " + ec.message();
    return !ec;
}

}  // namespace

std::string PipelineRoot::freezeManifestHash(const fs::path& root) {
    std::error_code ec;
    const fs::path f = root / "scripts/experiments/frozen.json";
    return fs::is_regular_file(f, ec) ? mgh::sha256Hex(mgh::readBytes(f)) : std::string();
}

bool PipelineRoot::copyRootTo(const fs::path& to, std::string& error) const {
    return copyTreeKeepTimes(root_, to, error);
}

std::unique_ptr<PipelineRoot> PipelineRoot::adoptCopy(const Bins& bins, const fs::path& templateRoot) {
    std::unique_ptr<PipelineRoot> p(new PipelineRoot(bins, AdoptTag{}));
    if (!p->ok()) return p;
    std::error_code ec;
    // A worktree `.git` file or an alternates file points to an absolute path: a copy would share it.
    if (!fs::is_directory(templateRoot / ".git", ec)) {
        p->error_ = "template " + templateRoot.generic_string() + " has no .git folder (a worktree .git file or none)";
        return p;
    }
    if (fs::exists(templateRoot / ".git" / "objects" / "info" / "alternates", ec)) {
        p->error_ = "template .git has objects/info/alternates (an absolute path)";
        return p;
    }
    std::string err;
    if (!copyTreeKeepTimes(templateRoot, p->root_, err)) {
        p->error_ = "template copy: " + err;
        return p;
    }
    const std::string want = freezeManifestHash(templateRoot), got = freezeManifestHash(p->root_);
    if (want.empty() || want != got) {
        p->error_ = "copy differs from the template: freeze manifest hash " + (got.empty() ? "(none)" : got) +
                    ", template " + (want.empty() ? "(none)" : want);
        return p;
    }
    auto head = [&](const fs::path& r) {
        mgh::RunSpec s;
        s.program = "git";
        s.args = {"-C", r.string(), "rev-parse", "HEAD"};
        s.timeoutSeconds = 60;
        const auto res = mgh::run(s);
        return res.exitCode == 0 ? rstripNl(lf(res.out)) : std::string();
    };
    const std::string hw = head(templateRoot), hg = head(p->root_);
    if (hw.empty() || hw != hg) {
        p->error_ = "copy differs from the template: git rev-parse HEAD " + (hg.empty() ? "(failed)" : hg) +
                    ", template " + (hw.empty() ? "(failed)" : hw);
        return p;
    }
    return p;
}

fs::path PipelineRoot::devBin() const {
    std::error_code ec;
    const fs::path p = fs::weakly_canonical(bins_.studioCore, ec);
    return (ec ? bins_.studioCore : p).parent_path();
}

void PipelineRoot::plant() {
    const fs::path fix = bins_.source / opt_.fixtures;
    const fs::path& r = root_;
    // Experiments file: the selected entries, each Index placeholder {Exx} replaced by its entry text sha256.
    std::string text = entriesSubset(mgh::readBytes(fix / "entries.md"), ids_);
    for (const auto& [eid, body] : entryTexts(text)) text = replaceAll(text, "{" + eid + "}", mgh::sha256Hex(body));
    entriesText_ = text;
    mgh::writeBytes(r / kExperiments, text);
    copyFile(bins_.source / "docs/lab/engineering/rounds/round6/claim-table-rules.md",
             r / "docs/lab/engineering/rounds/round6/claim-table-rules.md");
    // MG-2084: the guard of run and run-all fails closed without the dated sealed list
    copyFile(bins_.source / "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json", r / "docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json");
    mgh::writeBytes(r / "scripts/experiments/validated_methods.json",
                    "{\n  \"methods\": {\n"
                    "    \"percentile_bootstrap_ci\": {\n      \"evidence\": \"planted\",\n      \"status\": \"validated\"\n    },\n"
                    "    \"sign_test\": {\n      \"evidence\": \"planted\",\n      \"status\": \"validated\"\n    },\n"
                    "    \"wilcoxon_signed_rank_exact\": {\n      \"evidence\": \"planted\",\n      \"status\": \"validated\"\n    }\n"
                    "  },\n  \"schema\": \"midigenesis.r6.validated_methods.v1\"\n}\n");
    const std::set<std::string> keep(ids_.begin(), ids_.end());
    std::error_code ec;
    for (const auto& de : fs::directory_iterator(fix / "analyses", ec)) {
        const std::string stem = de.path().stem().string();
        if (de.path().extension() != ".py" || stem.size() < 2 || stem[0] != 'e') continue;
        std::string id = stem;
        for (auto& c : id) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if (!keep.count(id)) continue;
        copyFile(de.path(), r / "scripts/experiments" / stem / "analysis.py");
        copyFile(fix / "analyses" / "_common.py", r / "scripts/experiments" / stem / "_common.py");
    }
    copyFile(bins_.source / "tests/fixtures/r6/manifest.json", r / "tests/fixtures/r6/manifest.json");
    copyFile(bins_.source / "tests/fixtures/mgl/valid/reference_plan.json", r / "song.json");
    // Frozen file and multiplicity registry (setup only).
    const auto fr = run({"freeze", "write"});
    if (fr.code() != 0) throw std::runtime_error("planted freeze failed: " + fr.brief());
    if (opt_.bins && !bins_.midigenesis.empty() && !bins_.studioCore.empty()) {
        copyFile(bins_.midigenesis, binRoot() / "release" / exeName("midigenesis", bins_.midigenesis));
        copyFile(bins_.studioCore, binRoot() / "release" / exeName("midigenesis_studio_core", bins_.studioCore));
        // MG-769 amendment 001 (FZ-01 F2/F3): the frozen folder holds the evidence tool and its poller too
        if (!bins_.mgEvidence.empty()) {
            std::error_code tec;
            copyFile(bins_.mgEvidence, binRoot() / "release" / exeName("mg_evidence", bins_.mgEvidence));
            for (const char* tool : {"mg_evidence_poll", "mg_repo_check"}) {  // the poller and the self-check observer
                const fs::path t = bins_.mgEvidence.parent_path() / exeName(tool, bins_.mgEvidence);
                if (fs::is_regular_file(t, tec)) copyFile(t, binRoot() / "release" / t.filename());
            }
        }
    }
    if (opt_.evidenceBuild) {
        mgh::RunSpec vs;
        vs.program = (binRoot() / "release" / exeName("midigenesis", bins_.midigenesis)).string();
        vs.args = {"--version", "--json"};
        vs.timeoutSeconds = 60;
        const auto vr = mgh::run(vs);
        auto lines = splitLines(rstripNl(lf(vr.out)));
        const auto v = mgh::parseJson(lines.empty() ? std::string("{}") : lines.back());
        const auto fm = mgh::parseJson(mgh::readBytes(bins_.source / "tests/fixtures/r6/manifest.json"));
        auto field = [&](const char* k) {
            const auto* x = v.find(k);
            if (!x) throw std::runtime_error(std::string("midigenesis --version --json lacks ") + k);
            return *x;
        };
        mgh::JsonValue rel = jobject();
        rel.members["preset"] = jstring("windows-msvc-release");
        rel.members["build_type"] = field("buildType");
        rel.members["fp_mode"] = field("fpMode");
        rel.members["qt"] = field("qt");
        rel.members["compiler"] = field("compiler");
        rel.members["engine_version"] = field("engineVersion");
        rel.members["clis"] = jarray({"midigenesis", "midigenesis_studio_core"});
        mgh::JsonValue rec = jobject();
        rec.members["schema"] = jstring("midigenesis.r6.evidence_build.v1");
        rec.members["source_commit"] = field("sourceCommit");
        rec.members["bin_root"] = jstring(binRoot().generic_string());
        rec.members["fixture_set_sha256"] = *fm.find("set_sha256");
        mgh::JsonValue conf = jobject();
        conf.members["release"] = rel;
        rec.members["configurations"] = conf;
        for (const auto& [k, val] : opt_.recordOverrides) {
            if (k.compare(0, 8, "release.") == 0) {
                rec.members["configurations"].members["release"].members[k.substr(8)] = val;
            } else {
                rec.members[k] = val;
            }
        }
        mgh::writeBytes(r / "docs/lab/engineering/rounds/round6/evidence-build.json", pyDumps(rec) + "\n");
    }
    writeRegistry(registry());
    if (opt_.git && !commit()) throw std::runtime_error("planted git commit failed");
}

mgh::JsonValue PipelineRoot::registry() const {
    const std::string text = lf(mgh::readBytes(root_ / kExperiments));
    const auto texts = entryTexts(text);
    std::map<std::string, std::string> cost;
    for (const auto& ln : splitLines(text)) {
        if (ln.compare(0, 4, "| [E") != 0) continue;
        const auto id = ln.substr(0, ln.find("](")).substr(3);
        std::vector<std::string> cells;
        std::stringstream ss(ln);
        std::string cell;
        while (std::getline(ss, cell, '|')) cells.push_back(cell);
        cost[id] = cells.size() > 7 ? trim(cells[7]) : std::string();
    }
    mgh::JsonValue reg = jobject();
    reg.members["schema"] = jstring(kRegistrySchema);
    mgh::JsonValue entries;
    entries.kind = mgh::JsonValue::Kind::Array;
    for (const auto& e : ids_) {
        mgh::JsonValue o = jobject();
        o.members["id"] = jstring(e);
        o.members["r6"] = jstring("R6-076");
        o.members["feature"] = jstring("MG-786");
        o.members["cost"] = jstring(cost[e]);
        o.members["entry_sha256"] = jstring(mgh::sha256Hex(texts.count(e) ? texts.at(e) : std::string()));
        o.members["runner"] = jarray({e});
        o.members["studio_steps"] = jarray({"studio info"});
        o.members["inputs"] = jarray({});
        o.members["outputs"] = jarray({});
        o.members["depends_on"] = jarray(deps_.count(e) ? deps_.at(e) : std::vector<std::string>{});
        o.members["depends_reason"] = jstring("planted");
        entries.items.push_back(o);
    }
    reg.members["entries"] = entries;
    return reg;
}

fs::path PipelineRoot::writeRegistry(const mgh::JsonValue& reg, const std::string& rel) const {
    const fs::path p = root_ / rel;
    mgh::writeBytes(p, pyDumps(reg) + "\n");
    return p;
}

mgh::RunResult PipelineRoot::git(const std::vector<std::string>& args) const {
    mgh::RunSpec s;
    s.program = "git";
    s.args = {"-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid", "-c", "core.autocrlf=false",
              "-c", "commit.gpgsign=false", "-C", root_.string()};
    s.args.insert(s.args.end(), args.begin(), args.end());
    // Fixed commit dates (MG-950): two plantings of the same tree get the same commit.
    s.env = {{"GIT_AUTHOR_DATE", "2026-12-01T00:00:00Z"}, {"GIT_COMMITTER_DATE", "2026-12-01T00:00:00Z"}};
    s.timeoutSeconds = 120;
    return mgh::run(s);
}

bool PipelineRoot::commit(const std::string& message) {
    std::error_code ec;
    if (!fs::is_directory(root_ / ".git", ec)) {
        if (git({"init", "-q"}).exitCode != 0) return false;
        mgh::writeBytes(root_ / ".gitignore", "out/\n__pycache__/\n");
    }
    if (git({"add", "-A"}).exitCode != 0) return false;
    return git({"commit", "-q", "-m", message}).exitCode == 0;
}

EvidenceRun PipelineRoot::run(const std::vector<std::string>& args, const fs::path& cwd) const {
    // a registered run (--bin-root) starts the frozen folder's copy (MG-769 amendment 001, FZ-01 F3)
    Bins b = bins_;
    std::error_code ec;
    const fs::path frozen = binRoot() / "release" / exeName("mg_evidence", bins_.mgEvidence);
    if (std::find(args.begin(), args.end(), "--bin-root") != args.end() && fs::is_regular_file(frozen, ec))
        b.mgEvidence = frozen;
    return runEvidence(b, args, root_, cwd.empty() ? tmp_ : cwd);
}

EvidenceRun PipelineRoot::runner(const std::vector<std::string>& args, double timeoutSeconds) const {
    mgh::RunSpec s;
    s.program = bins_.python.string();
    s.args = {"-I", (bins_.source / "scripts/experiments/run_experiment.py").string()};
    s.args.insert(s.args.end(), args.begin(), args.end());
    s.args.push_back("--root");
    s.args.push_back(root_.string());
    s.workingDir = tmp_.string();
    s.timeoutSeconds = timeoutSeconds;
    return runJson(s);
}

std::unique_ptr<PipelineRoot> three(const Bins& bins, PlantOptions opt) {
    return std::make_unique<PipelineRoot>(bins, std::vector<std::string>{"E81", "E82", "E83"},
                                          Deps{{"E83", {"E81", "E82"}}}, std::move(opt));
}

}  // namespace hb
