// MG-3713: `mg_evidence fidelity-compare | fidelity-members | fidelity-run | fidelity-report`
// (specs/3713-mg-3713-translation-fidelity-set, contracts/cli.md). The rules are in fidelity.cpp.
// Exit: 0 ok, 2 usage, 3 io, 5 validation (MG-3720: evidence.validation.runner_fault for a run that cannot be measured),
// 7 an output exists without --overwrite. Offline: the only program started is the recorded product binary named by
// --midigenesis (fidelity-run), through mg_evidence_poll's exec launch (MG-3720).
#include "cli.h"
#include "commands.h"
#include "fidelity.h"
#include "files.h"
#include "proc.h"

#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/chart.h"

#include <algorithm>
#include <atomic>
#include <future>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <system_error>

namespace mgevidence {

namespace {

using mg::Json;
using mg::JsonArray;
using mg::JsonObject;
namespace fid = fidelity;

[[noreturn]] void fail(int exit, const std::string& code, const std::string& message) { throw EvidenceError(exit, code, message); }

std::string required(const Args& a, const char* name) {
    const auto v = a.value(name);
    if (!v || v->empty()) fail(kExitUsage, "evidence.usage.argument", std::string("--") + name + " is required");
    return *v;
}

std::string readOrFail(const fs::path& p) {
    auto b = readBytes(p);
    if (!b) fail(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(p));
    return std::move(*b);
}

void writeOrFail(const fs::path& p, const std::string& data) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    if (!atomicWrite(p, data)) fail(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p));
}

void refuseExisting(const std::vector<fs::path>& outs, bool overwrite) {
    if (overwrite) return;
    for (const auto& p : outs) {
        std::error_code ec;
        if (fs::exists(p, ec)) fail(kExitRefused, "evidence.refused.exists", pathToUtf8(p) + " exists (use --overwrite)");
    }
}

// FR-014: per-song outputs never lie inside a Git working tree.
void refuseInsideGit(const fs::path& target) {
    std::error_code ec;
    fs::path p = fs::absolute(target, ec).lexically_normal();
    for (;;) {
        if (fs::exists(p / ".git", ec))
            fail(kExitValidation, "evidence.validation.inside_repository",
                 pathToUtf8(target) + " lies inside a Git working tree; fidelity outputs stay outside every repository");
        if (!p.has_parent_path() || p.parent_path() == p) break;
        p = p.parent_path();
    }
}

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> out;
    std::string line;
    std::istringstream in(text);
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(line);
    }
    return out;
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> cells;
    std::size_t start = 0;
    for (;;) {
        const auto tab = line.find('\t', start);
        cells.push_back(line.substr(start, tab == std::string::npos ? std::string::npos : tab - start));
        if (tab == std::string::npos) return cells;
        start = tab + 1;
    }
}

std::string clean(std::string s) {  // one TSV cell: no tab or line break
    for (auto& c : s) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    return s;
}

std::int64_t positiveOption(const Args& a, const char* name, std::int64_t fallback) {
    const auto v = a.value(name);
    if (!v) return fallback;
    if (v->empty() || v->size() > 6 || v->find_first_not_of("0123456789") != std::string::npos || std::stoll(*v) < 1)
        fail(kExitUsage, "evidence.usage.argument", std::string("--") + name + " takes a positive whole number");
    return std::stoll(*v);
}

Json diffJson(const fid::Diff& d) {
    JsonObject counts;
    for (int c = 1; c <= fid::kCategories; ++c) counts[fid::categoryName(c)] = d.count[c];
    JsonArray ex;
    for (const auto& e : d.examples) ex.push_back(Json(e));
    JsonObject r;
    r["lossless"] = d.lossless();
    r["note_ok"] = d.noteOk();
    r["track_ok"] = d.trackOk();
    r["meta_ok"] = d.metaOk();
    r["counts"] = Json(std::move(counts));
    r["examples"] = Json(std::move(ex));
    return Json(std::move(r));
}

// ---- fidelity-compare --------------------------------------------------------------------------------------------
Outcome runCompare(const Args& a) {
    const auto src = readOrFail(pathFromUtf8(required(a, "source")));
    const auto dst = readOrFail(pathFromUtf8(required(a, "target")));
    const fid::Diff d = fid::compareSmf(src, dst);
    JsonObject r = diffJson(d).asObject();
    r["schema"] = "mg.fidelity.compare.v1";
    return Outcome::ok(Json(std::move(r)));
}

// ---- fidelity-members ----------------------------------------------------------------------------------------------
const char* kMembersHeader = "# set\tid\tpath\tsha256\tsource\tdialect\tgenre\n";

Outcome runMembers(const Args& a) {
    const fs::path defPath = pathFromUtf8(required(a, "definition"));
    const fs::path dir = pathFromUtf8(required(a, "out-dir"));
    refuseInsideGit(dir);
    const fs::path tsv = dir / "members.tsv", json = dir / "members.json";
    refuseExisting({tsv, json}, a.flag("overwrite"));
    const std::string defSha = sha256(readOrFail(defPath));
    // The pin is research's frozen definition. --definition-sha256 exists for the synthetic tests only; a list made
    // under it says "test" in its first line, and run.json and report.json carry that.
    const auto testPin = a.value("definition-sha256");
    const std::string pin = testPin ? *testPin : fid::kDefinitionSha256;
    if (defSha != pin)
        fail(kExitValidation, "evidence.validation.definition", "the definition's sha256 is " + defSha + ", not the pinned " + pin);
    const bool pinned = !testPin && defSha == fid::kDefinitionSha256;
    // Set sizes are the definition's (400; 200 per source). The two options exist for the synthetic tests only and are
    // recorded in members.json, so a report made from other sizes says so.
    const std::int64_t sizeA = positiveOption(a, "set-a-size", 400), perSource = positiveOption(a, "per-source", 200);
    std::string out = "# definition " + defSha + (pinned ? " pinned\n" : " test\n") + kMembersHeader;
    JsonObject doc;
    doc["schema"] = "mg.fidelity.members.v1";
    doc["definition_sha256"] = defSha;
    doc["definition_pinned"] = pinned;
    doc["set_a_size"] = sizeA;
    doc["per_source"] = perSource;
    doc["definition_sizes"] = sizeA == 400 && perSource == 200;
    if (const auto m = a.value("set-a")) {
        const fs::path manifest = pathFromUtf8(*m);
        const std::string text = readOrFail(manifest);
        std::int64_t rows = 0, missing = 0;
        std::string body;
        for (const auto& line : splitLines(text)) {
            if (line.empty() || line.front() == '#') continue;
            const auto c = splitTabs(line);
            if (c.size() < 3 || c[0].empty() || c[1].empty() || c[2].empty())
                fail(kExitValidation, "evidence.validation.manifest", "a set A manifest row needs id, mgchart_path and dialect");
            fs::path p = pathFromUtf8(c[1]);
            if (p.is_relative()) p = manifest.parent_path() / p;
            const auto sha = fileSha256(p);
            if (!sha) ++missing;  // kept: the run records it as category 1 (definition amendment 1)
            body += "A\t" + clean(c[0]) + "\t" + pathToUtf8(p) + "\t" + sha.value_or("") + "\tfactory\t" + clean(c[2]) + "\t\n";
            ++rows;
        }
        if (rows != sizeA)
            fail(kExitValidation, "evidence.validation.set_a_size", "set A has " + std::to_string(rows) + " rows, not " + std::to_string(sizeA));
        out += body;
        doc["set_a_rows"] = rows;
        doc["set_a_missing_sources"] = missing;
        doc["set_a_manifest_sha256"] = sha256(text);
    }
    if (const auto cpath = a.value("set-b-corpus")) {
        const fs::path corpus = pathFromUtf8(*cpath);
        const std::string text = readOrFail(corpus);
        const auto lines = splitLines(text);
        std::map<std::string, std::size_t> col;
        for (const auto& line : lines) {
            if (line.rfind("# ", 0) != 0) continue;
            const auto names = splitTabs(line.substr(2));
            for (std::size_t i = 0; i < names.size(); ++i) col[names[i]] = i;
            break;
        }
        for (const char* need : {"path", "fold", "source"})
            if (!col.count(need)) fail(kExitValidation, "evidence.validation.corpus", std::string("the corpus header has no '") + need + "' column");
        const bool hasGenre = col.count("genre") > 0;
        struct Cand { std::string key, path, sha, genre; };
        std::map<std::string, std::vector<Cand>> bySource;
        for (const auto& line : lines) {
            if (line.empty() || line.front() == '#') continue;
            const auto c = splitTabs(line);
            auto cell = [&](const char* n) { const auto i = col.at(n); return i < c.size() ? c[i] : std::string(); };
            if (cell("fold") != "0") continue;
            const std::string source = cell("source");
            if (source != "lakh" && source != "giga") continue;
            fs::path p = pathFromUtf8(cell("path"));
            if (p.is_relative()) p = corpus.parent_path() / p;
            const auto sha = fileSha256(p);
            if (!sha) fail(kExitIo, "evidence.io.read", "cannot read a fold-0 corpus file");
            bySource[source].push_back({fid::drawKey(*sha), pathToUtf8(p), *sha, hasGenre ? cell("genre") : std::string()});
        }
        JsonObject counts;
        for (const char* source : {"lakh", "giga"}) {
            auto& v = bySource[source];
            if (static_cast<std::int64_t>(v.size()) < perSource)
                fail(kExitValidation, "evidence.validation.set_b_short",
                     std::string("source ") + source + " has " + std::to_string(v.size()) + " fold-0 files, fewer than " + std::to_string(perSource));
            std::sort(v.begin(), v.end(), [](const Cand& x, const Cand& y) { return std::tie(x.key, x.sha) < std::tie(y.key, y.sha); });
            for (std::int64_t i = 0; i < perSource; ++i) {
                char id[32];
                std::snprintf(id, sizeof id, "b-%s-%04lld", source, static_cast<long long>(i + 1));
                out += std::string("B\t") + id + "\t" + v[i].path + "\t" + v[i].sha + "\t" + source + "\t\t" + clean(v[i].genre) + "\n";
            }
            counts[source] = static_cast<std::int64_t>(v.size());
        }
        doc["set_b_fold0_available"] = Json(std::move(counts));
        doc["set_b_corpus_sha256"] = sha256(text);
    }
    writeOrFail(tsv, out);
    doc["members_sha256"] = sha256(out);
    writeOrFail(json, Json(std::move(doc)).dump(2) + "\n");
    JsonObject r;
    r["schema"] = "mg.fidelity.members.v1";
    r["members_sha256"] = sha256(out);
    return Outcome::ok(Json(std::move(r)));
}

// ---- fidelity-run -------------------------------------------------------------------------------------------------
struct Member { std::string set, id, path, sha, source, dialect, genre; };

std::vector<Member> readMembers(const std::string& text) {
    std::vector<Member> v;
    for (const auto& line : splitLines(text)) {
        if (line.empty() || line.front() == '#') continue;
        const auto c = splitTabs(line);
        if (c.size() < 7 || (c[0] != "A" && c[0] != "B")) fail(kExitValidation, "evidence.validation.members", "a members.tsv row is malformed");
        v.push_back({c[0], c[1], c[2], c[3], c[4], c[5], c[6]});
    }
    return v;
}

struct Stage { bool ok; std::string reason; };

std::string firstLine(const std::string& s);

// MG-3720: a fault of the runner or its product call, not of a member: the run stops with exit 5.
[[noreturn]] void runnerFault(const std::string& message) { fail(kExitValidation, "evidence.validation.runner_fault", message); }

// MG-3720 FR-009: --members names members.tsv or members.json; for members.json the members.tsv beside it must hash to
// the members_sha256 it records. Returns the members.tsv text.
std::string readMembersFile(const fs::path& p) {
    if (p.extension() != ".json") return readOrFail(p);
    auto doc = Json::parse(readOrFail(p));
    if (!doc || !doc.value().isObject() || !doc.value()["members_sha256"].isString())
        runnerFault("--members " + pathToUtf8(p) + " is not a members.json that records members_sha256");
    const std::string text = readOrFail(p.parent_path() / "members.tsv");
    if (sha256(text) != doc.value()["members_sha256"].asString())
        runnerFault("members.tsv beside " + pathToUtf8(p) + " does not hash to the members_sha256 it records");
    return text;
}

// One product call through mg_evidence_poll's exec launch (MG-3720 FR-005..007): arguments travel as JSON, so '%', quotes
// and spaces reach the child unchanged; a stage still running at the limit is stopped ("timeout"); a call that cannot
// start is a runner fault.
Stage productCall(const std::string& exe, const std::vector<std::string>& args, const fs::path& work, double timeoutS) {
    std::vector<std::string> argv{exe};
    argv.insert(argv.end(), args.begin(), args.end());
    const TimedResult r = runTimed(argv, work, timeoutS);
    if (!r.started) runnerFault("the product call " + (args.empty() ? std::string() : args.front()) + " cannot start: " + r.startError);
    if (!r.exit) return {false, "timeout"};
    if (*r.exit == 0) return {true, {}};
    return {false, "exit " + std::to_string(*r.exit) + ": " + firstLine(r.err.empty() ? r.out : r.err)};
}

std::string firstLine(const std::string& s) {
    std::string l = s.substr(0, s.find('\n'));
    if (!l.empty() && l.back() == '\r') l.pop_back();
    return clean(l.substr(0, 200));
}

// Set A, definition section 1: chart 1 against chart 2, as sorted notes per track. Both charts are compiled with the
// member's dialect by the product's chart compiler and the two results compared like MIDI 1 and MIDI 2 (R9).
void chartCompare(const Member& m, const fs::path& chart1, const fs::path& chart2, fid::Diff& d) {
    const auto dialect = mg::chart::dialectFromName(m.dialect);
    const auto t1 = readBytes(chart1), t2 = readBytes(chart2);
    auto c1 = dialect && t1 ? mg::chart::compileChart(*t1, *dialect) : mg::Result<mg::chart::CompileOutput>::fail("x", "x");
    if (!c1) { d.add(fid::kParse, 1, "chart1"); return; }
    auto c2 = t2 ? mg::chart::compileChart(*t2, *dialect) : mg::Result<mg::chart::CompileOutput>::fail("x", "x");
    if (!c2) { d.add(fid::kRefusal, 1, "chart2_does_not_compile"); return; }
    const auto& s1 = c1.value().smf;
    const auto& s2 = c2.value().smf;
    const fid::Diff cd = fid::compareSmf(std::string(s1.begin(), s1.end()), std::string(s2.begin(), s2.end()));
    for (int k = 1; k <= fid::kCategories; ++k) d.count[k] += cd.count[k];
    for (const auto& e : cd.examples)
        if (d.examples.size() < 3) d.examples.push_back("chart:" + e);
}

struct RunConfig {
    std::string exe, importCommand, setBDialect;
    double timeoutS = 600;
};

std::string rowDialect(const Member& m, const RunConfig& rc) { return m.dialect.empty() && m.set == "B" ? rc.setBDialect : m.dialect; }

std::string rowFor(const Member& m, const RunConfig& rc, const fs::path& work) {
    const std::string& importCommand = rc.importCommand;
    const std::string dialect = rowDialect(m, rc);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    std::string reached = "input";
    fid::Diff d;
    auto product = [&](const std::vector<std::string>& args) { return productCall(rc.exe, args, work, rc.timeoutS); };
    auto exportStage = [&](const fs::path& chart, const fs::path& midi) {
        std::vector<std::string> args{"midi-export", pathToUtf8(chart), "--dialect", dialect};
        args.push_back("--out");
        args.push_back(pathToUtf8(midi));
        return product(args);
    };
    auto importStage = [&](const fs::path& midi, const fs::path& chart) -> Stage {
        if (importCommand.empty()) return {false, "no_midi_to_mgchart_importer"};
        // MG-3714: chart-import FILE.mid --out SONG.mgchart; MG-3720: with the row's dialect, as the export stage.
        std::vector<std::string> args{importCommand, pathToUtf8(midi), "--dialect", dialect};
        args.push_back("--out");
        args.push_back(pathToUtf8(chart));
        return product(args);
    };
    const auto input = readBytes(pathFromUtf8(m.path));
    std::string a, b;
    bool compared = false;
    if (!input || m.sha.empty()) {
        d.add(fid::kParse, 1, "input");
    } else if (sha256(*input) != m.sha) {
        d.add(fid::kParse, 1, "input_sha_mismatch");  // MG-3720 FR-008: never measure other bytes than the list's
    } else if (m.set == "A") {
        const fs::path midi1 = work / "midi1.mid", chart2 = work / "chart2.mgchart", midi2 = work / "midi2.mid";
        Stage s = exportStage(pathFromUtf8(m.path), midi1);
        if (!s.ok) { reached = "export"; d.add(fid::kRefusal, 1, "export:" + s.reason); }
        else if (!(s = importStage(midi1, chart2)).ok) { reached = "import"; d.add(fid::kRefusal, 1, "import:" + s.reason); }
        else if (!(s = exportStage(chart2, midi2)).ok) { reached = "export2"; d.add(fid::kRefusal, 1, "export2:" + s.reason); }
        else { a = readBytes(midi1).value_or(""); b = readBytes(midi2).value_or(""); compared = true; }
    } else {
        if (!mg::midi::readSmf(std::vector<std::uint8_t>(input->begin(), input->end()))) {
            d.add(fid::kParse, 1, "input");
        } else {
            const fs::path chart = work / "chart.mgchart", midi1 = work / "midi1.mid";
            Stage s = importStage(pathFromUtf8(m.path), chart);
            if (!s.ok) { reached = "import"; d.add(fid::kRefusal, 1, "import:" + s.reason); }
            else if (!(s = exportStage(chart, midi1)).ok) { reached = "export"; d.add(fid::kRefusal, 1, "export:" + s.reason); }
            else { a = *input; b = readBytes(midi1).value_or(""); compared = true; }
        }
    }
    if (compared) {
        reached = "compare";
        d = fid::compareSmf(a, b);
        if (m.set == "A") chartCompare(m, pathFromUtf8(m.path), work / "chart2.mgchart", d);
    }
    fs::remove_all(work, ec);
    std::string row = m.set + "\t" + m.id + "\t" + reached + "\t" + (d.lossless() ? "1" : "0") + "\t" + (d.noteOk() ? "1" : "0") + "\t" +
                      (d.trackOk() ? "1" : "0") + "\t" + (d.metaOk() ? "1" : "0");
    for (int c = 1; c <= fid::kCategories; ++c) row += "\t" + std::to_string(d.count[c]);
    std::string ex;
    for (const auto& e : d.examples) ex += (ex.empty() ? "" : ";") + clean(e);
    return row + "\t" + ex + "\n";
}

std::string rowsHeader() {
    std::string h = "# set\tid\tstage_reached\tlossless\tnote_ok\ttrack_ok\tmeta_ok";
    for (int c = 1; c <= fid::kCategories; ++c) {
        char b[8];
        std::snprintf(b, sizeof b, "\tc%02d", c);
        h += b;
    }
    return h + "\texamples\n";
}

// A planted two-note song (format 0, PPQ 480) for the probe.
std::string probeSong() {
    const unsigned char b[] = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0x01, 0xE0, 'M', 'T', 'r', 'k', 0, 0, 0, 22,
                               0x00, 0x90, 60, 90, 0x83, 0x60, 0x80, 60, 64, 0x00, 0x90, 64, 90, 0x83, 0x60, 0x80, 64, 64,
                               0x00, 0xFF, 0x2F, 0x00};
    return std::string(reinterpret_cast<const char*>(b), sizeof b);
}

void probe(const RunConfig& cfg, const std::string& dialect, const fs::path& dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    auto check = [&](const char* stage, const std::vector<std::string>& args) {
        const Stage s = productCall(cfg.exe, args, dir, cfg.timeoutS);
        if (!s.ok && (s.reason == "timeout" || s.reason.rfind("exit 2:", 0) == 0)) {
            fs::remove_all(dir, ec);
            runnerFault(std::string("the probe of the ") + stage + " stage with dialect " + dialect + " failed (" + s.reason +
                        "): fix the product command line before any row runs");
        }
        return s.ok;
    };
    const fs::path mid = dir / "probe.mid", chart = dir / "probe.mgchart", back = dir / "back.mid";
    if (!cfg.importCommand.empty()) {
        if (!writeBytes(mid, probeSong())) runnerFault("cannot write the probe song in " + pathToUtf8(dir));
        if (check("import", {cfg.importCommand, pathToUtf8(mid), "--dialect", dialect, "--out", pathToUtf8(chart)}))
            check("export", {"midi-export", pathToUtf8(chart), "--dialect", dialect, "--out", pathToUtf8(back)});
    } else {
        if (!writeBytes(chart, "CHART 3\nSONG \"probe\"\nSECTION \"a\" bars=1\nEND OF SONG\n"))
            runnerFault("cannot write the probe chart in " + pathToUtf8(dir));
        check("export", {"midi-export", pathToUtf8(chart), "--dialect", dialect, "--out", pathToUtf8(back)});
    }
    fs::remove_all(dir, ec);
}

Outcome runRun(const Args& a) {
    const fs::path membersPath = pathFromUtf8(required(a, "members"));
    const std::string wantSha = required(a, "members-sha256");
    RunConfig cfg;
    cfg.exe = required(a, "midigenesis");
    cfg.importCommand = a.value("import-command").value_or("");
    const std::string& exe = cfg.exe;
    const std::string& importCommand = cfg.importCommand;
    cfg.setBDialect = a.value("set-b-dialect").value_or("");
    if (a.value("set-b-dialect") && !mg::chart::dialectFromName(cfg.setBDialect))
        fail(kExitUsage, "evidence.usage.argument", "--set-b-dialect takes funk or industrial");
    if (const auto t = a.value("stage-timeout")) {
        if (t->empty() || t->size() > 5 || t->find_first_not_of("0123456789") != std::string::npos || std::stoll(*t) < 1 ||
            std::stoll(*t) > 86400)
            fail(kExitUsage, "evidence.usage.argument", "--stage-timeout takes a whole number of seconds from 1 to 86400");
        cfg.timeoutS = static_cast<double>(std::stoll(*t));
    }
    const fs::path dir = pathFromUtf8(required(a, "out-dir"));
    const std::int64_t jobs = positiveOption(a, "jobs", 1);
    refuseInsideGit(dir);
    const fs::path runJson = dir / "run.json", rows = dir / "rows.tsv";
    refuseExisting({runJson, rows}, a.flag("overwrite"));
    const std::string text = readMembersFile(membersPath);
    if (sha256(text) != wantSha)
        fail(kExitValidation, "evidence.validation.members_sha256", "members.tsv has sha256 " + sha256(text) + ", not " + wantSha);
    const auto members = readMembers(text);
    std::string defLine = text.substr(0, text.find('\n'));
    if (defLine.rfind("# definition ", 0) != 0) fail(kExitValidation, "evidence.validation.members", "members.tsv does not start with its definition line");
    defLine = defLine.substr(13);
    const std::string defSha = defLine.substr(0, defLine.find(' '));
    const bool pinned = defLine.size() > defSha.size() && defLine.substr(defSha.size() + 1) == "pinned";
    // MG-3720 FR-003: every row has a dialect before anything is written.
    std::set<std::string> dialects;
    for (const auto& m : members) {
        const std::string d = rowDialect(m, cfg);
        if (d.empty())
            runnerFault(m.set == "B" ? "set B member " + m.id + " has no dialect: give --set-b-dialect funk|industrial"
                                     : "set A member " + m.id + " has no dialect");
        dialects.insert(d);
    }
    const auto binSha = fileSha256(pathFromUtf8(exe));
    if (!binSha) runnerFault("cannot read the product binary " + exe);
    // MG-3720 FR-004 (research P6): each stage once per dialect on a planted song before any row.
    for (const auto& d : dialects) probe(cfg, d, dir / "work" / ("probe-" + d));
    // FR-015: the binary and inputs are recorded before the first round trip.
    JsonObject run;
    run["schema"] = "mg.fidelity.run.v1";
    run["definition_sha256"] = defSha;
    run["definition_pinned"] = pinned;
    run["members_sha256"] = wantSha;
    run["binary_sha256"] = *binSha;
    run["import_command"] = importCommand.empty() ? Json() : Json(importCommand);
    run["set_b_dialect"] = cfg.setBDialect.empty() ? Json() : Json(cfg.setBDialect);
    run["stage_timeout_s"] = static_cast<std::int64_t>(cfg.timeoutS);
    run["members"] = static_cast<std::int64_t>(members.size());
    writeOrFail(runJson, Json(std::move(run)).dump(2) + "\n");
    std::vector<std::string> out(members.size());
    std::atomic<std::size_t> next{0};
    std::atomic<bool> stop{false};
    auto worker = [&]() {
        for (std::size_t i = next++; i < members.size() && !stop; i = next++) {
            try {
                out[i] = rowFor(members[i], cfg, dir / "work" / members[i].id);
            } catch (...) {
                stop = true;  // MG-3720 FR-007: a call that cannot start stops the run; the fault is rethrown below
                throw;
            }
        }
    };
    std::vector<std::future<void>> pool;  // std::async, as runall.cpp starts its workers
    for (std::int64_t j = 0; j < jobs; ++j) pool.push_back(std::async(std::launch::async, worker));
    std::exception_ptr fault;
    for (auto& t : pool) {
        try {
            t.get();
        } catch (...) {
            if (!fault) fault = std::current_exception();
        }
    }
    std::error_code ec;
    fs::remove_all(dir / "work", ec);
    if (fault) std::rethrow_exception(fault);
    std::string table = rowsHeader();
    for (const auto& r : out) table += r;
    writeOrFail(rows, table);
    JsonObject r;
    r["schema"] = "mg.fidelity.run.v1";
    r["rows"] = static_cast<std::int64_t>(members.size());
    r["rows_sha256"] = sha256(table);
    return Outcome::ok(Json(std::move(r)));
}

// ---- fidelity-report ----------------------------------------------------------------------------------------------
Outcome runReport(const Args& a) {
    const fs::path rowsPath = pathFromUtf8(required(a, "rows"));
    const fs::path runPath = pathFromUtf8(required(a, "run"));
    const fs::path membersPath = pathFromUtf8(required(a, "members"));
    const fs::path out = pathFromUtf8(required(a, "out"));
    refuseExisting({out}, a.flag("overwrite"));
    const std::string rowsText = readOrFail(rowsPath), runText = readOrFail(runPath), membersText = readMembersFile(membersPath);
    auto run = Json::parse(runText);
    if (!run || !run.value().isObject() || run.value()["schema"].asString() != "mg.fidelity.run.v1")
        fail(kExitValidation, "evidence.validation.run", "--run is not an mg.fidelity.run.v1 document");
    if (run.value()["members_sha256"].asString() != sha256(membersText))
        fail(kExitValidation, "evidence.validation.members_sha256", "members.tsv is not the one the run recorded");
    std::map<std::string, Member> byId;
    for (const auto& m : readMembers(membersText)) byId[m.id] = m;
    struct Tally {
        std::int64_t n = 0, completed = 0, lossless = 0, note = 0, track = 0, meta = 0;
        std::array<std::int64_t, fid::kCategories + 1> files{}, items{};
    };
    std::map<std::string, Tally> sets;
    std::map<std::string, std::map<std::string, std::pair<std::int64_t, std::int64_t>>> breakdown;  // by -> key -> (n, lossless)
    for (const auto& line : splitLines(rowsText)) {
        if (line.empty() || line.front() == '#') continue;
        const auto c = splitTabs(line);
        if (c.size() != 8 + fid::kCategories || !byId.count(c[1]))
            fail(kExitValidation, "evidence.validation.rows", "a rows.tsv row is malformed or names no member");
        Tally& t = sets[c[0]];
        ++t.n;
        const bool done = c[2] == "compare", ok = c[3] == "1";
        t.completed += done;
        t.lossless += ok;
        if (done) { t.note += c[4] != "1"; t.track += c[5] != "1"; t.meta += c[6] != "1"; }
        for (int k = 1; k <= fid::kCategories; ++k) {
            const std::int64_t v = std::stoll(c[6 + k]);
            t.items[k] += v;
            t.files[k] += v > 0;
        }
        if (c[0] == "B") {
            const auto& m = byId.at(c[1]);
            auto& s = breakdown["source"][m.source];
            ++s.first; s.second += ok;
            auto& g = breakdown["genre"][m.genre.empty() ? "unlabelled" : m.genre];
            ++g.first; g.second += ok;
        }
    }
    JsonObject setsJson;
    for (const auto& [name, t] : sets) {
        const std::int64_t losslessDone = t.lossless;  // a lossless row always completed the round trip
        JsonObject s;
        s["n"] = t.n;
        s["completed"] = t.completed;
        s["lossless"] = t.lossless;
        s["end_to_end_share"] = fid::fixed6(t.n ? static_cast<double>(t.lossless) / t.n : 0.0);
        s["end_to_end_wilson_lower"] = fid::fixed6(fid::wilsonLower(t.lossless, t.n));
        s["conditional_share"] = fid::fixed6(t.completed ? static_cast<double>(losslessDone) / t.completed : 0.0);
        s["conditional_wilson_lower"] = fid::fixed6(fid::wilsonLower(losslessDone, t.completed));
        const bool isA = name == "A";
        s["claim_rate"] = isA ? "end_to_end" : "conditional";
        s["threshold"] = isA ? "0.950000" : "0.900000";
        const double rate = isA ? (t.n ? static_cast<double>(t.lossless) / t.n : 0.0)
                                : (t.completed ? static_cast<double>(losslessDone) / t.completed : 0.0);
        s["verdict"] = t.n > 0 && rate >= (isA ? 0.95 : 0.90) ? "pass" : "fail";
        JsonObject levels;
        levels["note_failures"] = t.note;
        levels["track_failures"] = t.track;
        levels["meta_failures"] = t.meta;
        s["level_failures_among_completed"] = Json(std::move(levels));
        JsonObject cats;
        for (int k = 1; k <= fid::kCategories; ++k) {
            JsonObject c;
            c["files"] = t.files[k];
            c["items"] = t.items[k];
            cats[fid::categoryName(k)] = Json(std::move(c));
        }
        s["categories"] = Json(std::move(cats));
        if (!isA) {
            JsonObject by;
            for (const auto& [dim, keys] : breakdown) {
                JsonObject d;
                for (const auto& [key, v] : keys) {
                    JsonObject e;
                    e["n"] = v.first;
                    e["lossless"] = v.second;
                    d[key] = Json(std::move(e));
                }
                by[dim] = Json(std::move(d));
            }
            s["descriptive_breakdown"] = Json(std::move(by));
        }
        setsJson[name] = Json(std::move(s));
    }
    JsonObject doc;
    doc["schema"] = "mg.fidelity.report.v1";
    doc["definition_sha256"] = run.value()["definition_sha256"];
    doc["definition_pinned"] = run.value()["definition_pinned"];
    doc["binary_sha256"] = run.value()["binary_sha256"];
    doc["import_command"] = run.value()["import_command"];
    doc["members_sha256"] = sha256(membersText);
    doc["run_sha256"] = sha256(runText);
    doc["rows_sha256"] = sha256(rowsText);
    doc["sets"] = Json(std::move(setsJson));
    doc["interpretation"] =
        "Lossless means categories 1-12 are zero (note, track and meta levels). Categories 13-16 are reported only. No member is excluded; "
        "parse failures and refusals count in the end-to-end denominator. Genre and source breakdowns are descriptive.";
    const std::string text = Json(std::move(doc)).dump(2) + "\n";
    writeOrFail(out, text);
    JsonObject r;
    r["schema"] = "mg.fidelity.report.v1";
    r["report_sha256"] = sha256(text);
    return Outcome::ok(Json(std::move(r)));
}

}  // namespace

std::vector<Command> fidelityCommands() {
    Command cmp;
    cmp.name = "fidelity-compare";
    cmp.summary = "MG-3713: compare two MIDI files under the frozen translation fidelity definition (16 loss categories)";
    cmp.schema = "mg.fidelity.compare.v1";
    cmp.usage = "--source <a.mid> --target <b.mid>";
    cmp.valueOptions = {"source", "target"};
    cmp.run = runCompare;
    Command mem;
    mem.name = "fidelity-members";
    mem.summary = "MG-3713: write and hash the fidelity member lists (set A factory originals, set B fold-0 draw)";
    mem.schema = "mg.fidelity.members.v1";
    mem.usage = "--definition <research-fidelity.md> --out-dir <dir> [--set-a <manifest.tsv>] [--set-b-corpus <corpus.tsv>] [--overwrite]";
    mem.valueOptions = {"definition", "definition-sha256", "out-dir", "set-a", "set-b-corpus", "set-a-size", "per-source"};
    mem.flagOptions = {"overwrite"};
    mem.run = runMembers;
    Command run;
    run.name = "fidelity-run";
    run.summary = "MG-3713: run the chart and MIDI round trips through one recorded product binary";
    run.schema = "mg.fidelity.run.v1";
    run.usage = "--members <members.tsv|members.json> --members-sha256 <hex> --midigenesis <exe> [--import-command <subcommand>] "
                "[--set-b-dialect funk|industrial] [--stage-timeout SECONDS] --out-dir <dir> [--jobs N] [--overwrite]";
    run.valueOptions = {"members", "members-sha256", "midigenesis", "import-command", "set-b-dialect", "stage-timeout", "out-dir", "jobs"};
    run.flagOptions = {"overwrite"};
    run.run = runRun;
    Command rep;
    rep.name = "fidelity-report";
    rep.summary = "MG-3713: aggregate fidelity rows into shares, Wilson bounds and verdicts (no paths, no per-song rows)";
    rep.schema = "mg.fidelity.report.v1";
    rep.usage = "--rows <rows.tsv> --run <run.json> --members <members.tsv|members.json> --out <report.json> [--overwrite]";
    rep.valueOptions = {"rows", "run", "members", "out"};
    rep.flagOptions = {"overwrite"};
    rep.run = runReport;
    return {cmp, mem, run, rep};
}

}  // namespace mgevidence
