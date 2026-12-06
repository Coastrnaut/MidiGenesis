// MG-720 (R6-011): `studio lab arm|plant|detect|rank|critic-ablation|critique-loop|qd|retry` (studio family
// mg.studio.cli/1). Experimental research commands: they reach library-only capabilities without a test binary through
// the Qt-free facade midigenesis/evolution/lab_commands.h. This file reads the named files, checks option values,
// writes --out files and maps facade errors to the studio exit codes (lab.usage.* -> 2, unreadable file -> 3, every
// other error -> 5). Offline: no provider (the retry runner uses the in-process scripted mock), 0 USD. Contract:
// specs/720-mg-720-lab-command-surface-for-library-only-capabilitie/contracts/lab-commands.md. Qt-free.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "studio_core.h"

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/evolution/lab_commands.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/legacy_import.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;
using R = Result<Json>;

constexpr const char* kExperimental = "experimental research command: ";

// Facade and library errors: lab.usage.X -> studio.usage.X (2); everything else -> studio.validation.<code> (5).
Error mapError(const Error& e) {
    const std::string usagePrefix = "lab.usage.";
    if (e.code.rfind(usagePrefix, 0) == 0) return Error{"studio.usage." + e.code.substr(usagePrefix.size()), e.message};
    return Error{"studio.validation." + e.code, e.message};
}

std::string str(const Invocation& inv, const char* key) { return inv.params[key].isString() ? inv.params[key].asString() : std::string(); }

// A whole-number option given as a decimal string (or a JSON integer through --request); `def` when absent.
Result<long long> whole(const Invocation& inv, const char* key, long long lo, long long hi, std::optional<long long> def) {
    const Json& v = inv.params[key];
    std::string opt(key);
    std::replace(opt.begin(), opt.end(), '_', '-');
    const std::string msg = "--" + opt + " must be a whole number from " + std::to_string(lo) + " to " + std::to_string(hi);
    if (v.isNull()) {
        if (def) return *def;
        return Result<long long>::fail("studio.usage." + std::string(key), msg + " (missing)");
    }
    long long n = 0;
    if (v.isInt()) {
        n = v.asInt();
    } else {
        const std::string s = v.isString() ? v.asString() : std::string();
        bool ok = !s.empty() && s.size() <= 18;
        for (char ch : s) ok = ok && ch >= '0' && ch <= '9';
        if (!ok) return Result<long long>::fail("studio.usage." + std::string(key), msg);
        n = std::stoll(s);
    }
    if (n < lo || n > hi) return Result<long long>::fail("studio.usage." + std::string(key), msg);
    return n;
}

Result<std::uint64_t> needSeed(const Invocation& inv) {
    if (!inv.seed) return Result<std::uint64_t>::fail("studio.usage.seed", "give --seed N (a whole number); lab commands are seeded");
    return *inv.seed;
}

Result<std::string> readFile(const std::string& path, const char* what) {
    std::error_code ec;
    const fs::path p = pathFromUtf8(path);
    if (path.empty()) return Result<std::string>::fail(std::string("studio.usage.") + what, std::string("give --") + what + " FILE");
    if (!fs::is_regular_file(p, ec)) return Result<std::string>::fail(std::string("studio.io.") + what, std::string("the ") + what + " file cannot be read");
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    if (!f.good() && !f.eof()) return Result<std::string>::fail(std::string("studio.io.") + what, std::string("the ") + what + " file cannot be read");
    return ss.str();
}

Result<Json> readJsonFile(const std::string& path, const char* what) {
    auto t = readFile(path, what);
    if (!t) return t.error();
    auto j = Json::parse(t.value());
    if (!j.ok()) return Result<Json>::fail(std::string("studio.validation.lab.") + what, std::string("the ") + what + " file is not valid JSON");
    return j.value();
}

// A song file read by extension (.mgl/.json MGL compiled with the compile seed, .mid/.midi, .mgproj).
Result<Composition> readSong(const std::string& path, std::uint64_t compileSeed, const char* what = "song") {
    std::error_code ec;
    if (path.empty()) return Result<Composition>::fail(std::string("studio.usage.") + what, std::string("give --") + what + " FILE");
    const auto fmt = ws::legacyFormatForPath(path);
    if (!fmt || *fmt == ws::LegacyFormat::Journal)
        return Result<Composition>::fail(std::string("studio.usage.") + what + "_format", "a song must be a .mgl, .json, .mid, .midi or .mgproj file");
    if (!fs::is_regular_file(pathFromUtf8(path), ec)) return Result<Composition>::fail(std::string("studio.io.") + what, std::string("the ") + what + " file cannot be read");
    auto r = ws::readLegacy(path, *fmt, compileSeed);
    if (!r) return Error{"studio.validation." + r.error().code, r.error().message};
    return r.value().envelope.score;
}

Result<long long> compileSeedOf(const Invocation& inv) {
    return whole(inv, "compile_seed", 0, 999999999999999999LL, static_cast<long long>(labcmd::kDefaultCompileSeed));
}

std::string fileName(const std::string& path) { return pathToUtf8(pathFromUtf8(path).filename()); }

// ---------------- handlers ----------------

R cmdArm(Invocation& inv) {
    auto budget = whole(inv, "budget", 1, 10000, labcmd::kDefaultArmBudget);
    if (!budget) return budget.error();
    if (inv.params["replay"].isString()) {
        const std::string report = str(inv, "replay");
        std::error_code ec;
        Json j = Json::object();
        j["report"] = fileName(report);
        if (!fs::exists(pathFromUtf8(report), ec)) {  // never a pass: the comparison is not available
            j["outcome"] = "not_available";
            j["reason"] = "the recorded report file does not exist";
            j["cells"] = Json::array();
            return j;
        }
        auto rep = readJsonFile(report, "replay");
        if (!rep) return rep.error();
        auto text = readFile(str(inv, "prompts"), "prompts");
        if (!text) return text.error();
        auto set = bench::loadPromptSet(text.value(), "", bench::PromptMode::Development);
        if (!set) return Error{"studio.validation.lab.prompts", set.error().code + ": " + set.error().message};
        auto r = labcmd::replayA0(rep.value(), set.value(), static_cast<int>(budget.value()));
        if (!r) return mapError(r.error());
        Json out = r.value();
        out["report"] = fileName(report);
        return out;
    }
    labcmd::ArmRequest q;
    q.arm = str(inv, "arm");
    if (q.arm.empty()) return R::fail("studio.usage.arm", "give --arm A0|A1|A2|A3|P-text|P-hint, or --replay REPORT --prompts SET");
    q.prompt = str(inv, "prompt");
    if (q.prompt.empty()) return R::fail("studio.usage.prompt", "give --prompt TEXT");
    auto seed = needSeed(inv);
    if (!seed) return seed.error();
    q.seed = seed.value();
    if (inv.params["prompt_id"].isString()) q.promptId = str(inv, "prompt_id");
    if (inv.params["tempo_hint"].isString()) {
        const std::string t = str(inv, "tempo_hint");
        try {
            std::size_t used = 0;
            const double v = std::stod(t, &used);
            if (used != t.size() || !(v > 0) || v > 1000) throw std::invalid_argument("t");
            q.tempoHint = v;
        } catch (...) {
            return R::fail("studio.usage.tempo_hint", "--tempo-hint must be a number of BPM above 0 and at most 1000");
        }
    }
    if (inv.params["genre_hint"].isString()) q.genreHint = str(inv, "genre_hint");
    q.budget = static_cast<int>(budget.value());
    q.keyReport = inv.params["key_report"].isBool() && inv.params["key_report"].asBool();  // MG-889, opt-in
    auto r = labcmd::runArm(q);
    if (!r) return mapError(r.error());
    Json j = r.value().result;
    if (inv.params["out"].isString()) {
        auto w = inv.writeOutput(str(inv, "out"), r.value().smf, "midi");
        if (!w) return w.error();
        j["out"] = w.value();
        j["out"]["file"] = fileName(str(inv, "out"));
    }
    return j;
}

R cmdPlant(Invocation& inv) {
    const std::string transform = str(inv, "transform");
    if (transform.empty()) return R::fail("studio.usage.transform", "give --transform NAME");
    auto level = whole(inv, "level", 1, 4, std::nullopt);
    if (!level) return level.error();
    auto seed = needSeed(inv);
    if (!seed) return seed.error();
    auto cs = compileSeedOf(inv);
    if (!cs) return cs.error();
    const std::string out = str(inv, "out");
    std::string fmt;
    if (!out.empty()) {
        const auto f = ws::legacyFormatForPath(out);
        if (f == ws::LegacyFormat::Project) fmt = "mgproj";
        else if (f == ws::LegacyFormat::Midi) fmt = "midi";
        else return R::fail("studio.usage.out_format", "--out must end in .mgproj (lossless, the input of lab detect) or .mid");
    }
    auto song = readSong(str(inv, "song"), static_cast<std::uint64_t>(cs.value()));
    if (!song) return song.error();
    std::string songId = str(inv, "song_id");
    if (songId.empty()) songId = pathToUtf8(pathFromUtf8(str(inv, "song")).stem());
    auto r = labcmd::plant(song.value(), songId, transform, static_cast<int>(level.value()), seed.value());
    if (!r) return mapError(r.error());
    Json j = r.value().result;
    j["compile_seed"] = static_cast<std::int64_t>(cs.value());
    if (!out.empty()) {
        std::string bytes;
        if (fmt == "mgproj") {
            bytes = projectText(r.value().output);
        } else {
            const auto b = midi::writeSmf(midi::compositionToSmf(r.value().output, midi::SmfExportVersion::V3));
            bytes.assign(b.begin(), b.end());
        }
        auto w = inv.writeOutput(out, bytes, fmt);
        if (!w) return w.error();
        j["out"] = w.value();
        j["out"]["file"] = fileName(out);
    }
    if (inv.params["labels_out"].isString()) {
        auto w = inv.writeOutput(str(inv, "labels_out"), r.value().result["label"].dump(1) + "\n", "json");
        if (!w) return w.error();
        j["labels_out"] = w.value();
        j["labels_out"]["file"] = fileName(str(inv, "labels_out"));
    }
    return j;
}

R cmdDetect(Invocation& inv) {
    const std::string detector = str(inv, "detector");
    if (detector.empty()) return R::fail("studio.usage.detector", "give --detector motif|development");
    if (detector != "motif" && detector != "development") return R::fail("studio.usage.detector", "unknown detector '" + detector + "' (motif, development)");
    labcmd::MotifSource src;
    if (inv.params["labels"].isString()) {
        auto l = readJsonFile(str(inv, "labels"), "labels");
        if (!l) return l.error();
        src.label = l.value();
    } else {
        src.track = str(inv, "motif_track");
        auto bar = whole(inv, "motif_bar", 1, 100000, 0LL);
        if (!bar) return bar.error();
        auto bars = whole(inv, "motif_bars", 1, 64, 0LL);
        if (!bars) return bars.error();
        src.bar = static_cast<int>(bar.value());
        src.bars = static_cast<int>(bars.value());
        if (src.track.empty() || src.bar < 1 || src.bars < 1)
            return R::fail("studio.usage.motif", "give --labels FILE or --motif-track NAME --motif-bar B --motif-bars K");
    }
    auto cs = compileSeedOf(inv);
    if (!cs) return cs.error();
    auto song = readSong(str(inv, "song"), static_cast<std::uint64_t>(cs.value()));
    if (!song) return song.error();
    auto r = labcmd::detect(song.value(), detector, src);
    if (!r) return mapError(r.error());
    Json j = r.value();
    j["song"] = fileName(str(inv, "song"));
    return j;
}

R cmdRank(Invocation& inv) {
    const std::string ranker = str(inv, "ranker");
    if (ranker.empty()) return R::fail("studio.usage.ranker", "give --ranker pareto|composite|chebyshev|sweep");
    if (ranker != "pareto" && ranker != "composite" && ranker != "chebyshev" && ranker != "sweep")
        return R::fail("studio.usage.ranker", "unknown ranker '" + ranker + "' (pareto, composite, chebyshev, sweep)");
    const std::string pool = str(inv, "pool");
    if (pool.empty()) return R::fail("studio.usage.pool", "give --pool DIR");
    std::error_code ec;
    if (!fs::is_directory(pathFromUtf8(pool), ec)) return R::fail("studio.io.pool", "the pool directory cannot be read");
    auto cs = compileSeedOf(inv);
    if (!cs) return cs.error();
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(pathFromUtf8(pool), ec))
        if (e.is_regular_file() && e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    if (files.size() > 200) return R::fail("studio.validation.lab.pool", "the pool holds more than 200 candidate songs");
    std::vector<std::pair<std::string, Composition>> cands;
    for (const auto& f : files) {
        auto s = readSong(pathToUtf8(f), static_cast<std::uint64_t>(cs.value()), "pool");
        if (!s) return s.error();
        cands.emplace_back(pathToUtf8(f.filename()), s.value());
    }
    auto r = labcmd::rank(cands, ranker, str(inv, "objectives"));
    if (!r) return mapError(r.error());
    return r.value();
}

R cmdCriticAblation(Invocation& inv) {
    auto seed = needSeed(inv);
    if (!seed) return seed.error();
    auto budget = whole(inv, "budget", 1, 100000, 24LL);
    if (!budget) return budget.error();
    auto seeds = whole(inv, "seeds", 1, 64, 1LL);
    if (!seeds) return seeds.error();
    auto cs = compileSeedOf(inv);
    if (!cs) return cs.error();
    auto song = readSong(str(inv, "song"), static_cast<std::uint64_t>(cs.value()));
    if (!song) return song.error();
    auto r = labcmd::criticAblation(song.value(), seed.value(), static_cast<int>(budget.value()), static_cast<int>(seeds.value()));
    if (!r) return mapError(r.error());
    Json j = r.value();
    j["song"] = fileName(str(inv, "song"));
    return j;
}

R cmdCritiqueLoop(Invocation& inv) {
    const std::string mode = inv.params["mode"].isString() ? str(inv, "mode") : std::string("loop");
    if (mode != "loop" && mode != "a1") return R::fail("studio.usage.mode", "unknown mode '" + mode + "' (loop, a1)");
    auto seed = needSeed(inv);
    if (!seed) return seed.error();
    auto rounds = whole(inv, "rounds", 1, 8, 3LL);
    if (!rounds) return rounds.error();
    auto budget = whole(inv, "budget", 1, 100000, 24LL);
    if (!budget) return budget.error();
    auto cs = compileSeedOf(inv);
    if (!cs) return cs.error();
    const std::string path = str(inv, "song");
    const auto fmt = ws::legacyFormatForPath(path);
    if (path.empty()) return R::fail("studio.usage.song", "give --song FILE");
    if (fmt != ws::LegacyFormat::Mgl) return R::fail("studio.usage.song_format", "critique-loop needs an MGL song (.mgl or .json): the loop edits the plan");
    auto text = readFile(path, "song");
    if (!text) return text.error();
    auto parsed = mgl::parseAny(text.value());
    if (!parsed.ok()) return R::fail("studio.validation.mgl.parse", "the song does not parse as MGL");
    mgl::CompileOptions o;
    o.seed = static_cast<std::uint64_t>(cs.value());
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.ok()) return R::fail("studio.validation.mgl.compile", "the song does not compile");
    mgl::Project project{*parsed.document, *compiled.composition};
    auto r = labcmd::critiqueLoop(project, mode, seed.value(), static_cast<int>(rounds.value()), static_cast<int>(budget.value()));
    if (!r) return mapError(r.error());
    Json j = r.value();
    j["song"] = fileName(path);
    return j;
}

R cmdQd(Invocation& inv) {
    const std::string method = inv.params["method"].isString() ? str(inv, "method") : std::string("quality_diversity");
    if (method != "quality_diversity" && method != "novelty" && method != "crowding")
        return R::fail("studio.usage.method", "unknown method '" + method + "' (quality_diversity, novelty, crowding)");
    auto seed = needSeed(inv);
    if (!seed) return seed.error();
    auto evals = whole(inv, "evaluations", 1, 100000, 64LL);
    if (!evals) return evals.error();
    auto cs = compileSeedOf(inv);
    if (!cs) return cs.error();
    auto song = readSong(str(inv, "song"), static_cast<std::uint64_t>(cs.value()));
    if (!song) return song.error();
    auto r = labcmd::qd(song.value(), method, static_cast<int>(evals.value()), seed.value());
    if (!r) return mapError(r.error());
    Json j = r.value();
    j["song"] = fileName(str(inv, "song"));
    return j;
}

R cmdRetry(Invocation& inv) {
    auto automatic = whole(inv, "automatic", 1, 10, 3LL);
    if (!automatic) return automatic.error();
    auto max = whole(inv, "max", 1, 10, 6LL);
    if (!max) return max.error();
    auto script = readJsonFile(str(inv, "script"), "script");
    if (!script) return script.error();
    auto r = labcmd::retry(script.value(), static_cast<int>(automatic.value()), static_cast<int>(max.value()));
    if (!r) return mapError(r.error());
    Json j = r.value();
    j["script"] = fileName(str(inv, "script"));
    return j;
}

// ---------------- catalog ----------------

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

// Parameter schema: a closed object of the given properties (common ones added), `required` as listed.
Json paramsSchema(const char* properties, const char* required) {
    std::string s = std::string(R"({"type": "object", "additionalProperties": false, "required": )") + required +
                    R"(, "properties": {"branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head the envelope reports"}, )" +
                    properties + "}}";
    return schemaOf(s.c_str());
}

constexpr const char* kWhole = R"("type": "string", "minLength": 1, "maxLength": 18, "pattern": "^[0-9]+$")";
std::string wholeSchema(const char* desc) { return std::string("{") + kWhole + R"(, "description": ")" + desc + "\"}"; }
std::string file(const char* desc) { return std::string(R"({"type": "string", "minLength": 1, "maxLength": 4096, "description": ")") + desc + "\"}"; }

CatalogInfo info(const std::string& params, const char* required, const char* output, std::vector<std::string> outcomes,
                 const char* sideEffect, std::vector<CatalogExample> examples) {
    CatalogInfo c;
    c.params = paramsSchema(params.c_str(), required);
    c.output = schemaOf(output);
    c.outcomes = std::move(outcomes);
    c.sideEffect = sideEffect;
    c.baseRevision = "none";
    c.examples = std::move(examples);
    return c;
}

const std::string kSongProps = "\"song\": " + file("song file: .mgl/.json (compiled with --compile-seed), .mid or .mgproj") +
                               ", \"compile_seed\": " + wholeSchema("MGL compile seed (default 20261203, the R6-004 freeze)");

void addRow(Registry& r, const char* name, const std::string& summary, bool writesFiles, Handler h, CatalogInfo c) {
    CommandRow row{name, kExperimental + summary, nullptr, false, writesFiles ? std::vector<int>{0, 1, 2, 3, 5, 7} : std::vector<int>{0, 1, 2, 3, 5},
                   std::move(h)};
    row.catalog = std::move(c);
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace

void addLabCommand(Registry& r) {
    addRow(r, "lab arm",
           "an MG-286 offline arm (A0-A3) or a parser-only stand-in (P-text, P-hint) for a prompt and seed, or --replay of a recorded report's A0 cells",
           true, cmdArm,
           info("\"arm\": {\"type\": \"string\", \"enum\": [\"A0\", \"A1\", \"A2\", \"A3\", \"P-text\", \"P-hint\"]}, "
                "\"prompt\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 4000}, \"prompt_id\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 64}, "
                "\"tempo_hint\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 16, \"description\": \"BPM\"}, "
                "\"genre_hint\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 64}, \"budget\": " + wholeSchema("A1/A3 refinement proposals, 1..10000 (default 24)") +
                ", \"out\": " + file("SMF output file (.mid)") + ", \"overwrite\": {\"type\": \"boolean\"}, "
                "\"key_report\": {\"type\": \"boolean\", \"description\": \"add key_report: declared and stored key, notes-only estimate, pitch-class histogram (MG-889)\"}, "
                "\"replay\": " + file("recorded MG-286 comparative report (JSON); a missing file reports not_available") +
                ", \"prompts\": " + file("prompt set of the report (midigenesis.prompts JSON)"),
                "[]",
                R"js({"type": "object", "properties": {"arm": {"type": "string"}, "constraint_set": {"type": "object"}, "defaulted": {"type": "array", "items": {"type": "string"}},
                    "midi_sha256": {"type": "string"}, "manifest": {"type": "object"}, "outcome": {"type": "string", "enum": ["match", "drift", "not_available"]},
                    "cells": {"type": "array", "items": {"type": "object"}}, "counts": {"type": "object"}, "key_report": {"type": "object"}}})js",
                {"match", "drift", "not_available"}, "read",
                {{{"studio", "lab", "arm", "--arm", "A0", "--prompt", "A calm piano piece in D minor at 80 bpm", "--seed", "7", "--json"}, 0,
                  "the A0 arm: constraint set, MIDI sha256 and manifest"},
                 {{"studio", "lab", "arm", "--arm", "Z9", "--prompt", "x", "--seed", "1", "--json"}, 2, "an unknown arm is a usage error"}}));
    addRow(r, "lab plant", "plant one R6-018 transform into a song (--song F --transform T --level L --seed N) and print its labels", true, cmdPlant,
           info(kSongProps + ", \"transform\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 32}, \"level\": " + wholeSchema("1..4") +
                    ", \"song_id\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 64}, \"out\": " + file("output song (.mgproj or .mid)") +
                    ", \"labels_out\": " + file("label document output (JSON)") + ", \"overwrite\": {\"type\": \"boolean\"}",
                "[\"song\", \"transform\", \"level\"]",
                R"js({"type": "object", "required": ["transform", "level", "seed", "output_sha256", "labels", "label"], "properties": {
                    "transform": {"type": "string"}, "level": {"type": "integer"}, "seed": {"type": "integer"}, "output_sha256": {"type": "string"},
                    "labels": {"type": "array", "items": {"type": "object", "required": ["type", "track", "bar", "beat"], "properties": {"type": {"type": "string"}, "track": {"type": "string"}, "bar": {"type": "integer"}, "beat": {"type": "integer"}}}}, "label": {"type": "object"}}})js",
                {}, "read",
                {{{"studio", "lab", "plant", "--song", "{song}", "--transform", "nosuch", "--level", "1", "--seed", "1", "--json"}, 2,
                  "an unknown transform is a usage error"}}));
    addRow(r, "lab detect", "run the R6-019 all-voices motif finder or the R6-016 development detector on a song for a motif (planted labels or a track window)",
           false, cmdDetect,
           info(kSongProps + ", \"detector\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 32}, \"labels\": " + file("planted-label document (JSON)") +
                    ", \"motif_track\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 128}, \"motif_bar\": " + wholeSchema("1-based bar") +
                    ", \"motif_bars\": " + wholeSchema("bars, 1..64"),
                "[\"song\", \"detector\"]",
                R"js({"type": "object", "required": ["detector", "motif", "matches", "threshold", "report"], "properties": {
                    "detector": {"type": "string"}, "motif": {"type": "object"}, "threshold": {"type": "object"}, "report": {"type": "object"},
                    "matches": {"type": "array", "items": {"type": "object", "required": ["track", "voice", "type", "bar", "beat", "span_ticks", "score"], "properties": {"track": {"type": "string"}, "voice": {"type": "string"}, "type": {"type": "string"}, "bar": {"type": "integer"}, "beat": {"type": "integer"}, "span_ticks": {"type": "integer"}, "score": {"type": "number"}}}}}})js",
                {}, "read",
                {{{"studio", "lab", "detect", "--song", "{song}", "--detector", "nosuch", "--json"}, 2, "an unknown detector is a usage error"}}));
    addRow(r, "lab rank", "rank the .mgl candidate songs of a directory with an R6-010 ranker (--pool DIR --ranker pareto|composite|chebyshev|sweep)", false, cmdRank,
           info("\"pool\": " + file("directory of candidate .mgl songs") + ", \"ranker\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 32}, "
                "\"objectives\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 4000, \"description\": \"id[:more|less][:weight],...\"}, "
                "\"compile_seed\": " + wholeSchema("MGL compile seed (default 20261203)"),
                "[\"pool\", \"ranker\"]",
                R"js({"type": "object", "required": ["ranker", "objectives", "candidates", "ranking", "missing_objectives"], "properties": {
                    "ranker": {"type": "string"}, "objectives": {"type": "array", "items": {"type": "string"}}, "candidates": {"type": "array", "items": {"type": "object"}}, "ranking": {"type": "object"},
                    "missing_objectives": {"type": "array", "items": {"type": "string"}}}})js",
                {}, "read",
                {{{"studio", "lab", "rank", "--pool", "{outdir}", "--ranker", "nosuch", "--json"}, 2, "an unknown ranker is a usage error"},
                 {{"studio", "lab", "rank", "--pool", "{outdir}", "--ranker", "pareto", "--json"}, 5, "a pool without candidate songs is refused"}}));
    addRow(r, "lab critic-ablation", "MG-281 critic ablation: critique-guided versus random search from a song with equal budgets", false, cmdCriticAblation,
           info(kSongProps + ", \"budget\": " + wholeSchema("proposals per run, 1..100000 (default 24)") + ", \"seeds\": " + wholeSchema("ablation seeds from --seed, 1..64 (default 1)"),
                "[\"song\"]", R"js({"type": "object", "required": ["ablation", "manifest"], "properties": {"ablation": {"type": "object"}, "manifest": {"type": "object"}}})js",
                {}, "read",
                {{{"studio", "lab", "critic-ablation", "--song", "{song}", "--seed", "1", "--budget", "4", "--json"}, 0, "guided versus random search, 4 proposals"}}));
    addRow(r, "lab critique-loop", "the offline critique iteration (--mode loop) or the MG-281 A1 refinement (--mode a1) on an MGL song", false, cmdCritiqueLoop,
           info(kSongProps + ", \"mode\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 16}, \"rounds\": " + wholeSchema("1..8 (default 3)") +
                    ", \"budget\": " + wholeSchema("a1 proposals, 1..100000 (default 24)"),
                "[\"song\"]", R"js({"type": "object", "required": ["mode", "seed"], "properties": {"mode": {"type": "string"}, "seed": {"type": "integer"},
                    "iteration": {"type": "object"}, "refinement": {"type": "object"}}})js",
                {}, "read",
                {{{"studio", "lab", "critique-loop", "--song", "{song}", "--seed", "1", "--mode", "a1", "--budget", "4", "--json"}, 0, "the A1 refinement, 4 proposals"},
                 {{"studio", "lab", "critique-loop", "--song", "{song}", "--seed", "1", "--mode", "nosuch", "--json"}, 2, "an unknown mode is a usage error"}}));
    addRow(r, "lab qd", "quality-diversity (or novelty, crowding) search from a song with a fixed seed", false, cmdQd,
           info(kSongProps + ", \"method\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 32}, \"evaluations\": " + wholeSchema("1..100000 (default 64)"),
                "[\"song\"]", R"js({"type": "object", "required": ["method", "evaluations", "seed", "report", "final_set"], "properties": {
                    "method": {"type": "string"}, "evaluations": {"type": "integer"}, "seed": {"type": "integer"}, "report": {"type": "object"},
                    "final_set": {"type": "array", "items": {"type": "object"}}}})js",
                {}, "read",
                {{{"studio", "lab", "qd", "--song", "{song}", "--seed", "1", "--evaluations", "6", "--json"}, 0, "a 6-evaluation QD search"}}));
    addRow(r, "lab retry", "the retry runner over the scripted fault-injection mock (mg.mock_script v1); never a real provider, 0 USD", false, cmdRetry,
           info("\"script\": " + file("mock script (mg.mock_script v1: replies and an optional fault schedule)") + ", \"automatic\": " +
                    wholeSchema("automatic attempts, 1..10 (default 3)") + ", \"max\": " + wholeSchema("maximum attempts, 1..10 (default 6)"),
                "[\"script\"]", R"js({"type": "object", "required": ["outcome", "requests_sent", "steps", "is_mock", "cost_usd"], "properties": {
                    "outcome": {"type": "string", "enum": ["succeeded", "exhausted", "stopped", "paused", "failed"]}, "requests_sent": {"type": "integer"},
                    "steps": {"type": "array", "items": {"type": "object"}}, "is_mock": {"type": "boolean", "enum": [true]}, "cost_usd": {"type": "number"}}})js",
                {"succeeded", "exhausted", "stopped", "paused", "failed"}, "read",
                {{{"studio", "lab", "retry", "--script", "{song}", "--json"}, 5, "a file that is not a mock script is refused"}}));
}

}  // namespace mg::studio
