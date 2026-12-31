// MG-720 (R6-011): `studio lab arm|plant|detect|rank|critic-ablation|critique-loop|qd|retry` (studio family
// mg.studio.cli/1). Experimental research commands: they reach library-only capabilities without a test binary through
// the Qt-free facade midigenesis/evolution/lab_commands.h. This file reads the named files, checks option values,
// writes --out files and maps facade errors to the studio exit codes (lab.usage.* -> 2, unreadable file -> 3, every
// other error -> 5). Offline: no provider (the retry runner uses the in-process scripted mock), 0 USD. Contract:
// specs/720-mg-720-lab-command-surface-for-library-only-capabilitie/contracts/lab-commands.md. Qt-free.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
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
// `swaps` (MG-4278) receives the parts of a plan that another engine than the asked one played.
Result<Composition> readSong(const std::string& path, std::uint64_t compileSeed, const char* what = "song", std::vector<gen::EngineSwap>* swaps = nullptr) {
    std::error_code ec;
    if (path.empty()) return Result<Composition>::fail(std::string("studio.usage.") + what, std::string("give --") + what + " FILE");
    const auto fmt = ws::legacyFormatForPath(path);
    if (!fmt || *fmt == ws::LegacyFormat::Journal)
        return Result<Composition>::fail(std::string("studio.usage.") + what + "_format", "a song must be a .mgl, .json, .mid, .midi, .mgproj or song text (.txt) file");
    if (!fs::is_regular_file(pathFromUtf8(path), ec)) return Result<Composition>::fail(std::string("studio.io.") + what, std::string("the ") + what + " file cannot be read");
    auto r = ws::readLegacy(path, *fmt, compileSeed);
    if (!r) return Error{"studio.validation." + r.error().code, r.error().message};
    if (swaps) *swaps = r.value().engineSwaps;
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
    if (auto kept = inv.keepInputs({out, str(inv, "labels_out")}); !kept.ok()) return kept.error();  // MG-4917: both, before the first
    std::vector<gen::EngineSwap> swaps;
    auto song = readSong(str(inv, "song"), static_cast<std::uint64_t>(cs.value()), "song", &swaps);
    if (!song) return song.error();
    std::string songId = str(inv, "song_id");
    if (songId.empty()) songId = pathToUtf8(pathFromUtf8(str(inv, "song")).stem());
    auto r = labcmd::plant(song.value(), songId, transform, static_cast<int>(level.value()), seed.value());
    if (!r) return mapError(r.error());
    Json j = r.value().result;
    j["compile_seed"] = static_cast<std::int64_t>(cs.value());
    gen::addEngineSwapList(j, swaps);  // MG-4278: an experiment's answer gets the list only, nothing without a swap
    if (!out.empty()) {
        std::string bytes;
        if (fmt == "mgproj") {
            bytes = projectText(r.value().output);
            if (auto st = checkProjectText(bytes); !st.ok()) return R::fail("studio.export.too_large", st.error().message);  // MG-4922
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
    std::vector<gen::EngineSwap> swaps;
    auto song = readSong(str(inv, "song"), static_cast<std::uint64_t>(cs.value()), "song", &swaps);
    if (!song) return song.error();
    auto r = labcmd::detect(song.value(), detector, src);
    if (!r) return mapError(r.error());
    Json j = r.value();
    gen::addEngineSwapList(j, swaps);
    j["song"] = fileName(str(inv, "song"));
    return j;
}

// ---- lab rank pools (chore C28) ----
// A pool is (a) a plan realised at each seed of a list (--plan FILE with --seeds LIST or repeated --compile-seed, or a
// pool.json {"plan": FILE, "seeds": [N, ...]} in --pool DIR), (b) listed plan files each compiled at its own seed
// (pool.json {"candidates": [{"file": FILE, "seed": N}, ...]}, or the .mgl files of --pool DIR in name order with one
// --compile-seed per file), or (c) the .mgl files of --pool DIR at one compile seed (the MG-720 form; candidate ids are
// the file names). A candidate that does not compile is reported in pool.excluded and left out; the pool never aborts
// on it, and a pool where nothing compiles fails (exit 5). Ids of seeded candidates start with "seed-" and the seed
// zero-padded to the pool's widest seed, so every ranker's last tie-break (the id) picks the lowest seed. lab rank opens
// only pool.json and the plan files it names (never prompt_attributes.json or any other file of the pool directory).
struct PoolMember {
    std::string id;
    fs::path file;
    std::optional<long long> seed;
};

constexpr long long kMaxSeed = 999999999999999999LL;
constexpr std::size_t kMaxPool = 200;

// A whole number 0..kMaxSeed from a decimal string or a JSON integer.
std::optional<long long> seedValue(const Json& v) {
    if (v.isInt()) {
        const auto n = v.asInt();
        if (n < 0 || n > kMaxSeed) return std::nullopt;
        return static_cast<long long>(n);
    }
    if (!v.isString()) return std::nullopt;
    const std::string s = v.asString();
    if (s.empty() || s.size() > 18) return std::nullopt;
    for (char ch : s)
        if (ch < '0' || ch > '9') return std::nullopt;
    return std::stoll(s);
}

// --seeds "a,b,c" with "a..b" ranges (inclusive); at most kMaxPool seeds.
Result<std::vector<long long>> parseSeedList(const std::string& text) {
    const auto bad = [&](const std::string& why) {
        return Result<std::vector<long long>>::fail("studio.usage.seeds", "--seeds takes whole numbers and ranges a..b separated by commas: " + why);
    };
    std::vector<long long> out;
    std::stringstream ss(text);
    std::string item;
    while (std::getline(ss, item, ',')) {
        const auto dots = item.find("..");
        if (dots == std::string::npos) {
            auto v = seedValue(Json(item));
            if (!v) return bad("'" + item + "'");
            out.push_back(*v);
        } else {
            auto a = seedValue(Json(item.substr(0, dots)));
            auto b = seedValue(Json(item.substr(dots + 2)));
            if (!a || !b || *b < *a || *b - *a >= static_cast<long long>(kMaxPool)) return bad("'" + item + "'");
            for (long long s = *a; s <= *b; ++s) out.push_back(s);
        }
        if (out.size() > kMaxPool) return bad("more than 200 seeds");
    }
    if (out.empty()) return bad("no seed given");
    return out;
}

std::string seedId(long long seed, std::size_t width) {
    std::string s = std::to_string(seed);
    if (s.size() < width) s.insert(0, width - s.size(), '0');
    return "seed-" + s;
}

// Reads pool.json (condition 10: each key read is required in its form; a missing or mistyped key exits 5 naming the
// key and the file). Relative file names are resolved against the pool directory.
Result<std::pair<std::string, std::vector<PoolMember>>> readPoolFile(const fs::path& poolDir) {
    using PR = Result<std::pair<std::string, std::vector<PoolMember>>>;
    const fs::path pf = poolDir / "pool.json";
    auto j = readJsonFile(pathToUtf8(pf), "pool_file");
    if (!j) return j.error();
    const Json& doc = j.value();
    const auto need = [](const std::string& key, const std::string& why) {
        return PR::fail("studio.validation.lab.pool_file", "pool.json: key '" + key + "' " + why);
    };
    const auto resolve = [&](const std::string& name) {
        fs::path p = pathFromUtf8(name);
        return p.is_absolute() ? p : poolDir / p;
    };
    if (!doc.isObject()) return need("plan", "missing (pool.json must be an object with plan and seeds, or candidates)");
    const bool hasPlan = doc.contains("plan"), hasCands = doc.contains("candidates");
    if (hasPlan == hasCands)
        return need(hasPlan ? "candidates" : "plan", hasPlan ? "given beside plan (give one form)" : "missing (give plan and seeds, or candidates)");
    std::vector<PoolMember> out;
    if (hasPlan) {
        if (!doc["plan"].isString() || doc["plan"].asString().empty()) return need("plan", "must be a file name");
        if (!doc.contains("seeds")) return need("seeds", "missing (required with plan)");
        if (!doc["seeds"].isArray() || doc["seeds"].size() == 0) return need("seeds", "must be a non-empty array of whole numbers");
        if (doc["seeds"].size() > kMaxPool) return need("seeds", "lists more than 200 seeds");
        for (const auto& s : doc["seeds"].asArray()) {
            auto v = seedValue(s);
            if (!v) return need("seeds", "must hold whole numbers 0..999999999999999999");
            out.push_back({"", resolve(doc["plan"].asString()), *v});
        }
        return std::make_pair(std::string("plan_seeds"), out);
    }
    if (!doc["candidates"].isArray() || doc["candidates"].size() == 0) return need("candidates", "must be a non-empty array");
    if (doc["candidates"].size() > kMaxPool) return need("candidates", "lists more than 200 candidates");
    for (const auto& c : doc["candidates"].asArray()) {
        if (!c.isObject() || !c.contains("file")) return need("candidates[].file", "missing");
        if (!c["file"].isString() || c["file"].asString().empty()) return need("candidates[].file", "must be a file name");
        if (!c.contains("seed")) return need("candidates[].seed", "missing");
        auto v = seedValue(c["seed"]);
        if (!v) return need("candidates[].seed", "must be a whole number 0..999999999999999999");
        out.push_back({"", resolve(c["file"].asString()), *v});
    }
    return std::make_pair(std::string("listed"), out);
}

R cmdRank(Invocation& inv) {
    const std::string ranker = str(inv, "ranker");
    if (ranker.empty()) return R::fail("studio.usage.ranker", "give --ranker pareto|composite|chebyshev|sweep");
    if (ranker != "pareto" && ranker != "composite" && ranker != "chebyshev" && ranker != "sweep")
        return R::fail("studio.usage.ranker", "unknown ranker '" + ranker + "' (pareto, composite, chebyshev, sweep)");
    const std::string pool = str(inv, "pool"), plan = str(inv, "plan");
    if (pool.empty() && plan.empty()) return R::fail("studio.usage.pool", "give --pool DIR, or --plan FILE with --seeds LIST");
    if (!pool.empty() && !plan.empty()) return R::fail("studio.usage.pool", "give --pool DIR or --plan FILE, not both");

    // Seeds given on the command line: --seeds LIST or repeated --compile-seed (two or more).
    std::optional<std::vector<long long>> cliSeeds;
    const Json& many = inv.params["compile_seeds"];
    if (many.isArray()) {
        if (inv.params["seeds"].isString()) return R::fail("studio.usage.seeds", "give --seeds or repeated --compile-seed, not both");
        if (many.size() > kMaxPool) return R::fail("studio.usage.compile_seed", "more than 200 --compile-seed values");
        std::vector<long long> v;
        for (const auto& s : many.asArray()) {
            auto n = seedValue(s);
            if (!n) return R::fail("studio.usage.compile_seed", "--compile-seed must be a whole number from 0 to 999999999999999999");
            v.push_back(*n);
        }
        cliSeeds = v;
    } else if (inv.params["seeds"].isString()) {
        auto v = parseSeedList(str(inv, "seeds"));
        if (!v) return v.error();
        cliSeeds = v.value();
    }
    const bool oneSeedGiven = !many.isArray() && !inv.params["compile_seed"].isNull();
    auto cs = compileSeedOf(inv);
    if (!cs) return cs.error();

    std::string mode, source;
    std::vector<PoolMember> members;
    std::error_code ec;
    if (!plan.empty()) {
        source = "--plan";
        mode = "plan_seeds";
        if (!cliSeeds && !oneSeedGiven) return R::fail("studio.usage.seeds", "--plan needs --seeds LIST or --compile-seed N (repeatable)");
        for (long long s : cliSeeds ? *cliSeeds : std::vector<long long>{cs.value()}) members.push_back({"", pathFromUtf8(plan), s});
    } else {
        const fs::path dir = pathFromUtf8(pool);
        if (!fs::is_directory(dir, ec)) return R::fail("studio.io.pool", "the pool directory cannot be read");
        if (fs::is_regular_file(dir / "pool.json", ec)) {
            if (cliSeeds || oneSeedGiven)
                return R::fail("studio.usage.compile_seed", "the pool's pool.json lists the seeds; give no --seeds or --compile-seed with it");
            source = "pool.json";
            auto pf = readPoolFile(dir);
            if (!pf) return pf.error();
            mode = pf.value().first;
            members = pf.value().second;
        } else {
            source = "directory";
            std::vector<fs::path> files;
            for (const auto& e : fs::directory_iterator(dir, ec))
                if (e.is_regular_file() && e.path().extension() == ".mgl") files.push_back(e.path());
            std::sort(files.begin(), files.end());
            if (files.size() > kMaxPool) return R::fail("studio.validation.lab.pool", "the pool holds more than 200 candidate songs");
            if (cliSeeds) {
                if (cliSeeds->size() != files.size())
                    return R::fail("studio.usage.compile_seed", "give one --compile-seed per .mgl file of the pool (" + std::to_string(files.size()) +
                                                                    " files in name order, " + std::to_string(cliSeeds->size()) + " seeds)");
                mode = "files_per_seed";
                for (std::size_t i = 0; i < files.size(); ++i) members.push_back({"", files[i], (*cliSeeds)[i]});
            } else {
                mode = "files";
                for (const auto& f : files) members.push_back({pathToUtf8(f.filename()), f, std::nullopt});
            }
        }
    }
    if (members.size() > kMaxPool) return R::fail("studio.validation.lab.pool", "the pool holds more than 200 candidate songs");
    if (members.empty()) return R::fail("studio.validation.lab.pool", "the pool has no candidate songs (.mgl files)");

    // Ids: seeded candidates "seed-<padded seed>" (plan pools) or "seed-<padded seed>-<file name>" (listed files).
    std::size_t width = 0;
    for (const auto& m : members)
        if (m.seed) width = std::max(width, std::to_string(*m.seed).size());
    std::set<std::string> ids;
    for (auto& m : members) {
        if (m.file.extension() != ".mgl")
            return R::fail("studio.validation.lab.pool_file", "a pool candidate must be an .mgl plan: " + pathToUtf8(m.file.filename()));
        if (m.seed) m.id = mode == "plan_seeds" ? seedId(*m.seed, width) : seedId(*m.seed, width) + "-" + pathToUtf8(m.file.filename());
        if (!ids.insert(m.id).second) return R::fail("studio.validation.lab.pool_file", "the pool lists candidate '" + m.id + "' twice");
    }
    // Seeded pools are ranked in seed order (then file name), so order-dependent tie-breaks (Pareto crowding at the
    // ends of a tied front) also favour the lowest seed.
    if (mode != "files")
        std::stable_sort(members.begin(), members.end(), [](const PoolMember& a, const PoolMember& b) {
            return *a.seed != *b.seed ? *a.seed < *b.seed : a.id < b.id;
        });

    std::vector<std::pair<std::string, Composition>> cands;
    Json kept = Json::array(), excluded = Json::array();
    std::map<std::string, std::string> fileSha;
    for (const auto& m : members) {
        const std::string path = pathToUtf8(m.file);
        std::vector<gen::EngineSwap> swaps;
        auto s = readSong(path, static_cast<std::uint64_t>(m.seed ? *m.seed : cs.value()), "pool", &swaps);
        Json row = Json::object();
        row["id"] = m.id;
        row["file"] = pathToUtf8(m.file.filename());
        row["seed"] = m.seed ? Json(static_cast<std::int64_t>(*m.seed)) : Json(static_cast<std::int64_t>(cs.value()));
        if (!s) {
            if (s.error().code.rfind("studio.validation.", 0) != 0) return s.error();  // unreadable or unknown format: not a compile failure
            row["code"] = s.error().code;
            row["message"] = s.error().message;
            excluded.push(row);
            continue;
        }
        if (!fileSha.count(path)) {
            auto bytes = readFile(path, "pool");
            if (!bytes) return bytes.error();
            fileSha[path] = sha256Hex(bytes.value());
        }
        row["sha256"] = fileSha[path];
        gen::addEngineSwapList(row, swaps);
        kept.push(row);
        cands.emplace_back(m.id, s.value());
    }
    const auto poolJson = [&] {
        Json pj = Json::object();
        pj["mode"] = mode;
        pj["source"] = source;
        pj["requested"] = static_cast<std::int64_t>(members.size());
        pj["compiled"] = static_cast<std::int64_t>(cands.size());
        pj["members"] = kept;
        pj["excluded"] = excluded;
        return pj;
    };
    if (const std::string saved = str(inv, "resolve"); !saved.empty()) {  // MG-2138: check a saved ranking, rank nothing
        for (const char* key : {"objectives", "weight_profile", "previous_weights", "previous_profile"})
            if (!str(inv, key).empty()) return R::fail("studio.usage.resolve", "--resolve checks a saved ranking; give no objectives or weights with it");
        auto doc = readJsonFile(saved, "rank_result");
        if (!doc) return doc.error();
        auto resolved = labcmd::resolveRanks(doc.value(), ranker, kept, excluded);
        if (!resolved) return mapError(resolved.error());
        Json j = resolved.value();
        j["pool"] = poolJson();
        return j;
    }
    if (cands.empty()) {
        std::string why;
        for (const auto& x : excluded.asArray()) why += (why.empty() ? "" : "; ") + x["id"].asString() + ": " + x["code"].asString();
        return R::fail("studio.validation.lab.pool_none_compiles",
                       "no candidate of the pool compiles (" + std::to_string(excluded.size()) + " excluded: " + why.substr(0, 2000) + ")");
    }
    // MG-1551: an optional genre weight profile (disclosed) and an earlier setting whose reversed pairs are marked.
    const labcmd::RankPresentation presentation{str(inv, "weight_profile"), str(inv, "previous_weights"), str(inv, "previous_profile")};
    auto r = labcmd::rank(cands, ranker, str(inv, "objectives"), presentation);
    if (!r) return mapError(r.error());
    Json j = r.value();
    j["pool"] = poolJson();
    return j;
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
    std::vector<gen::EngineSwap> swaps;
    auto song = readSong(str(inv, "song"), static_cast<std::uint64_t>(cs.value()), "song", &swaps);
    if (!song) return song.error();
    auto r = labcmd::criticAblation(song.value(), seed.value(), static_cast<int>(budget.value()), static_cast<int>(seeds.value()));
    if (!r) return mapError(r.error());
    Json j = r.value();
    gen::addEngineSwapList(j, swaps);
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
    auto r = labcmd::critiqueLoop(project, mode, seed.value(), static_cast<int>(rounds.value()), static_cast<int>(budget.value()),
                                  labcmd::RefineSource{path, cs.value()});  // MG-1551: the regenerate offer names this song
    if (!r) return mapError(r.error());
    Json j = r.value();
    j["song"] = fileName(path);
    gen::addEngineSwapList(j, mgl::engineSwaps(compiled));  // the song before the loop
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
    // MG-1245: optional approved references (an MG-669 references manifest) and what to do with flagged candidates.
    const bool hasRefs = inv.params["references"].isString();
    evo::ReferencePolicy policy = evo::ReferencePolicy::Flag;
    if (inv.params["reference_policy"].isString()) {
        const std::string p = str(inv, "reference_policy");
        if (!hasRefs) return R::fail("studio.usage.reference_policy", "--reference-policy needs --references");
        if (p == "exclude") policy = evo::ReferencePolicy::Exclude;
        else if (p != "flag") return R::fail("studio.usage.reference_policy", "unknown reference policy '" + p + "' (flag, exclude)");
    }
    std::vector<analysis::ScreenSource> refs;
    if (hasRefs) {
        auto loaded = loadScreenReferences(str(inv, "references"));
        if (!loaded) return loaded.error();
        refs = std::move(loaded).take();
    }
    std::vector<gen::EngineSwap> swaps;
    auto song = readSong(str(inv, "song"), static_cast<std::uint64_t>(cs.value()), "song", &swaps);
    if (!song) return song.error();
    auto r = labcmd::qd(song.value(), method, static_cast<int>(evals.value()), seed.value(), refs, policy);
    if (!r) return mapError(r.error());
    Json j = r.value();
    gen::addEngineSwapList(j, swaps);
    j["song"] = fileName(str(inv, "song"));
    if (hasRefs) j["references"] = fileName(str(inv, "references"));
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

void addRow(Registry& r, const char* name, const std::string& summary, bool writesFiles, Handler h, CatalogInfo c,
            std::vector<std::string> valueOptions = {}) {
    CommandRow row{name, kExperimental + summary, nullptr, false, writesFiles ? std::vector<int>{0, 1, 2, 3, 5, 7} : std::vector<int>{0, 1, 2, 3, 5},
                   std::move(h)};
    row.catalog = std::move(c);
    row.songOptional = true;
    row.valueOptions = std::move(valueOptions);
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
    // chore C57: the transform enum is every transform the plant facade accepts (labcmd::plantTransformNames()).
    std::string transforms;
    for (const auto& t : labcmd::plantTransformNames()) transforms += std::string(transforms.empty() ? "" : ", ") + "\"" + t + "\"";
    addRow(r, "lab plant", "plant one R6-018 transform into a song (--song F --transform T --level L --seed N) and print its labels", true, cmdPlant,
           info(kSongProps + ", \"transform\": {\"type\": \"string\", \"enum\": [" + transforms +
                    "], \"description\": \"a motif transform (R6-018), or a whole-song copy type: exact (the song unchanged) or section_transplant (one section's notes and chords copied over another section)\"}, \"level\": " + wholeSchema("1..4") +
                    ", \"song_id\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 64}, \"out\": " + file("output song (.mgproj or .mid)") +
                    ", \"labels_out\": " + file("label document output (JSON)") + ", \"overwrite\": {\"type\": \"boolean\"}",
                "[\"song\", \"transform\", \"level\"]",
                R"js({"type": "object", "required": ["transform", "level", "seed", "output_sha256", "labels", "label"], "properties": {
                    "transform": {"type": "string"}, "level": {"type": "integer"}, "seed": {"type": "integer"}, "output_sha256": {"type": "string"},
                    "labels": {"type": "array", "items": {"type": "object", "required": ["type", "track", "bar", "beat"], "properties": {"type": {"type": "string"}, "track": {"type": "string"}, "bar": {"type": "integer"}, "beat": {"type": "integer"}}}}, "label": {"type": "object"}}})js",
                {}, "read",
                {{{"studio", "lab", "plant", "--song", "{song}", "--transform", "exact", "--level", "1", "--seed", "1", "--out", "{outdir}/copy.mgproj", "--json"}, 0,
                  "an exact copy of the song as a project file (the input of album add-track --song)"},
                 {{"studio", "lab", "plant", "--song", "{song}", "--transform", "nosuch", "--level", "1", "--seed", "1", "--json"}, 2,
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
    addRow(r, "lab rank",
           "rank a pool of candidate songs with an R6-010 ranker (--ranker pareto|composite|chebyshev|sweep): the .mgl files of --pool DIR "
           "at one --compile-seed, or one seed per file (repeated --compile-seed), or a plan at each seed (--plan FILE --seeds LIST, or "
           "pool.json in DIR); a candidate that does not compile is reported and excluded; ties go to the lowest seed; --resolve FILE "
           "checks each rank of a saved answer against the pool instead and marks stale ranks",
           false, cmdRank,
           info("\"pool\": " + file("directory of candidate .mgl songs, or holding pool.json {plan, seeds} or {candidates: [{file, seed}]}") +
                ", \"plan\": " + file("one .mgl plan realised at each seed of --seeds or of the repeated --compile-seed") +
                ", \"seeds\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 8000, \"description\": \"compile seeds: N,N,... or a..b (at most 200)\"}, "
                "\"ranker\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 32}, "
                "\"objectives\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 4000, \"description\": \"id[:more|less][:weight],...\"}, "
                "\"weight_profile\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 64, \"description\": \"MG-1551: rank with a genre weight profile (shown, labelled a developer preference); not with --objectives\"}, "
                "\"previous_weights\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 4000, \"description\": \"MG-1551: an earlier id[:more|less][:weight],... setting; pairs whose order reversed are marked\"}, "
                "\"previous_profile\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 64, \"description\": \"MG-1551: an earlier genre weight profile; pairs whose order reversed are marked\"}, "
                "\"resolve\": " + file("MG-2138: a saved answer of lab rank; each rank is checked against the pool as it is now (current or stale), nothing is ranked") + ", "
                "\"compile_seed\": " + wholeSchema("MGL compile seed (default 20261203); repeated: one per candidate") +
                ", \"compile_seeds\": {\"type\": \"array\", \"minItems\": 2, \"maxItems\": 200, \"items\": " + wholeSchema("compile seed") +
                ", \"description\": \"the values of a repeated --compile-seed\"}",
                "[\"ranker\"]",
                R"js({"type": "object", "required": ["ranker", "pool"], "properties": {
                    "resolved": {"type": "array", "items": {"type": "object", "required": ["rank", "id", "state"], "properties": {"rank": {"type": "integer"}, "id": {"type": "string"}, "state": {"type": "string", "enum": ["current", "stale"]}, "reason": {"type": "string", "enum": ["not_in_pool", "does_not_compile", "song_changed", "seed_changed"]}, "file": {"type": "string"}, "seed": {"type": "integer"}, "sha256": {"type": "string"}}}}, "stale": {"type": "integer"},
                    "ranker": {"type": "string"}, "objectives": {"type": "array", "items": {"type": "object"}}, "candidates": {"type": "array", "items": {"type": "string"}}, "ranking": {"type": "object"},
                    "missing_objectives": {"type": "array", "items": {"type": "object"}},
                    "weight_profile": {"type": "object", "properties": {"name": {"type": "string"}, "version": {"type": "string"}, "label": {"type": "string"}, "weights": {"type": "array", "items": {"type": "object"}}}, "required": ["name", "version", "label", "weights"]}, "previous": {"type": "object"},
                    "current_order": {"type": "array", "items": {"type": "string"}}, "rank_reversals": {"type": "array", "items": {"type": "object"}},
                    "summary": {"type": "array", "items": {"type": "string"}},
                    "pool": {"type": "object", "required": ["mode", "source", "requested", "compiled", "members", "excluded"], "properties": {
                        "mode": {"type": "string", "enum": ["files", "files_per_seed", "plan_seeds", "listed"]}, "source": {"type": "string", "enum": ["directory", "pool.json", "--plan"]},
                        "requested": {"type": "integer"}, "compiled": {"type": "integer"},
                        "members": {"type": "array", "items": {"type": "object", "required": ["id", "file", "seed", "sha256"], "properties": {"id": {"type": "string"}, "file": {"type": "string"}, "seed": {"type": "integer"}, "sha256": {"type": "string"}}}},
                        "excluded": {"type": "array", "items": {"type": "object", "required": ["id", "file", "seed", "code", "message"], "properties": {"id": {"type": "string"}, "file": {"type": "string"}, "seed": {"type": "integer"}, "code": {"type": "string"}, "message": {"type": "string"}}}}}}}})js",
                {}, "read",
                {{{"studio", "lab", "rank", "--pool", "{outdir}", "--ranker", "nosuch", "--json"}, 2, "an unknown ranker is a usage error"},
                 {{"studio", "lab", "rank", "--pool", "{outdir}", "--ranker", "pareto", "--json"}, 5, "a pool without candidate songs is refused"}}),
           {"weight-profile", "previous-weights", "previous-profile", "resolve"});
    addRow(r, "lab critic-ablation", "MG-281 critic ablation: critique-guided versus random search from a song with equal budgets", false, cmdCriticAblation,
           info(kSongProps + ", \"budget\": " + wholeSchema("proposals per run, 1..100000 (default 24)") + ", \"seeds\": " + wholeSchema("ablation seeds from --seed, 1..64 (default 1)"),
                "[\"song\"]", R"js({"type": "object", "required": ["ablation", "manifest"], "properties": {"ablation": {"type": "object"}, "manifest": {"type": "object"}}})js",
                {}, "read",
                {{{"studio", "lab", "critic-ablation", "--song", "{song}", "--seed", "1", "--budget", "4", "--json"}, 0, "guided versus random search, 4 proposals"}}));
    addRow(r, "lab critique-loop", "the offline critique iteration (--mode loop) or the MG-281 A1 refinement (--mode a1) on an MGL song", false, cmdCritiqueLoop,
           info(kSongProps + ", \"mode\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 16}, \"rounds\": " + wholeSchema("1..8 (default 3)") +
                    ", \"budget\": " + wholeSchema("a1 proposals, 1..100000 (default 24)"),
                "[\"song\"]", R"js({"type": "object", "required": ["mode", "seed"], "properties": {"mode": {"type": "string"}, "seed": {"type": "integer"},
                    "catalog_version": {"type": "string", "description": "a1: the set of mutation operators"}, "iteration": {"type": "object"}, "refinement": {"type": "object"},
                    "changed_notes": {"type": "object", "description": "MG-1551 a1: added, removed, changed, total notes"}, "regenerate_offer": {"type": "object"},
                    "summary": {"type": "array", "items": {"type": "string"}}}})js",
                {}, "read",
                {{{"studio", "lab", "critique-loop", "--song", "{song}", "--seed", "1", "--mode", "a1", "--budget", "4", "--json"}, 0, "the A1 refinement, 4 proposals"},
                 {{"studio", "lab", "critique-loop", "--song", "{song}", "--seed", "1", "--mode", "nosuch", "--json"}, 2, "an unknown mode is a usage error"}}));
    addRow(r, "lab qd", "quality-diversity (or novelty, crowding) search from a song with a fixed seed", false, cmdQd,
           info(kSongProps + ", \"method\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 32}, \"evaluations\": " + wholeSchema("1..100000 (default 64)") +
                    ", \"references\": " + file("approved references (MG-669 references manifest; MG-1245 screens the final set)") +
                    ", \"reference_policy\": {\"type\": \"string\", \"enum\": [\"flag\", \"exclude\"], \"description\": \"flagged candidates: flag (default) or exclude; needs references\"}",
                "[\"song\"]", R"js({"type": "object", "required": ["method", "evaluations", "seed", "report", "final_set"], "properties": {
                    "method": {"type": "string"}, "evaluations": {"type": "integer"}, "seed": {"type": "integer"}, "catalog_version": {"type": "string", "description": "the set of mutation operators"},
                    "report": {"type": "object", "description": "reference_screen (policy, threshold, references, items, flagged, excluded) only with --references"},
                    "final_set": {"type": "array", "items": {"type": "object"}}, "references": {"type": "string"}}})js",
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
