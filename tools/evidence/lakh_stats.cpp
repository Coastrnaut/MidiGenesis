// MG-3705: combined Lakh + GigaMIDI genre statistics (see lakh_stats.h and specs/3705-mg-3705-lakh-genre-statistics).
#include "lakh_stats.h"

#include "canonjson.h"
#include "cli.h"
#include "files.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/random.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <future>
#include <utility>
#include <vector>

namespace mgevidence::lakhstats {

namespace {

using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
constexpr std::array<double, 5> kProbs = {0.05, 0.25, 0.50, 0.75, 0.95};
constexpr std::array<const char*, 5> kQNames = {"p5", "p25", "p50", "p75", "p95"};
// Genre levels (research-lakh.md section 22 rule 5): A = Lakh T1 + Giga G1/G2; B = A + Lakh T2; C = B + Lakh T3 + Giga G3.
constexpr const char* kLevels[3] = {"A", "B", "C"};
constexpr std::array<const char*, 6> kTierNames = {"T1", "T2", "T3", "G1", "G2", "G3"};

// The level index of a tier name (0 = A, 1 = B, 2 = C), -1 for no tier.
int levelOf(const std::string& tier) {
    if (tier == "T1" || tier == "G1" || tier == "G2") return 0;
    if (tier == "T2") return 1;
    if (tier == "T3" || tier == "G3") return 2;
    return -1;
}

[[noreturn]] void refuse(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitValidation, code, message);
}

// ---------------------------------------------------------------- text input

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) out.push_back(std::move(line));
        start = end + 1;
    }
    return out;
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t end = line.find('\t', start);
        if (end == std::string::npos) {
            out.push_back(line.substr(start));
            return out;
        }
        out.push_back(line.substr(start, end - start));
        start = end + 1;
    }
}

struct Tsv {
    std::vector<std::string> header;
    std::vector<std::vector<std::string>> rows;
};

Tsv parseTsv(const std::string& text, const std::string& name) {
    Tsv t;
    auto ls = splitLines(text);
    if (ls.empty()) refuse("lakh.columns", name + ": no header line");
    t.header = splitTabs(ls[0]);
    // MG-3704 and MG-3709 write the header as a comment line ("# path<TAB>..."); the batch list reader skips it.
    if (!t.header.empty() && t.header[0].rfind("# ", 0) == 0) t.header[0] = t.header[0].substr(2);
    for (std::size_t i = 1; i < ls.size(); ++i) {
        auto c = splitTabs(ls[i]);
        if (c.size() != t.header.size()) refuse("lakh.columns", name + ": a row does not have the header's cell count");
        t.rows.push_back(std::move(c));
    }
    return t;
}

int columnOf(const Tsv& t, const std::string& col, bool required, const std::string& name) {
    for (std::size_t i = 0; i < t.header.size(); ++i)
        if (t.header[i] == col) return static_cast<int>(i);
    if (required) refuse("lakh.columns", name + ": required column `" + col + "` is missing");
    return -1;
}

// An empty cell is unknown (NaN); anything else must be a finite number.
bool parseNumber(const std::string& cell, double& out) {
    if (cell.empty()) {
        out = kNaN;
        return true;
    }
    char* end = nullptr;
    out = std::strtod(cell.c_str(), &end);
    return end == cell.c_str() + cell.size() && std::isfinite(out);
}

struct TableRow {
    bool ok = false;
    std::string sha256;
    std::vector<double> values;
};

struct Table {
    std::vector<std::string> metrics;
    std::string scorer;
    std::map<std::string, TableRow> rows;  // by file entry; only the selected files
};

// Reads only the rows whose join key (`file`, or `sha256` when keyCol is 1) is in `wanted` (the source's corpus rows):
// any other row of a superset table is skipped before any other cell of it is looked at (research-lakh.md section 22
// rule 7).
Table parseTable(const std::string& text, const std::string& name, const std::set<std::string>& wanted, std::size_t keyCol) {
    Tsv t = parseTsv(text, name);
    static const std::vector<std::string> fixed = {"file", "sha256", "scorer_sha256", "lead_track", "row_status"};
    if (t.header.size() < fixed.size() || !std::equal(fixed.begin(), fixed.end(), t.header.begin()))
        refuse("lakh.columns", name + ": the header is not the MG-3703 form (file, sha256, scorer_sha256, lead_track, row_status, ...)");
    Table tab;
    std::size_t endMetrics = t.header.size();
    for (std::size_t i = fixed.size(); i < t.header.size(); ++i)
        if (t.header[i].rfind("status:", 0) == 0) {
            endMetrics = i;
            break;
        }
    for (std::size_t i = fixed.size(); i < endMetrics; ++i) tab.metrics.push_back(t.header[i]);
    std::set<std::string> seen(tab.metrics.begin(), tab.metrics.end());
    if (seen.size() != tab.metrics.size()) refuse("lakh.columns", name + ": a metric column repeats");
    bool first = true;
    for (const auto& r : t.rows) {
        if (!wanted.count(r[keyCol])) continue;
        if (first) tab.scorer = r[2];
        else if (r[2] != tab.scorer) refuse("lakh.scorer", name + ": scorer_sha256 differs between rows");
        first = false;
        if (tab.rows.count(r[keyCol])) refuse("lakh.join", name + ": a file entry repeats");
        TableRow row;
        row.ok = r[4] == "ok";
        if (r[1].empty() && row.ok) refuse("lakh.columns", name + ": an ok row has an empty sha256 cell");
        row.sha256 = r[1];
        row.values.resize(tab.metrics.size(), kNaN);
        if (row.ok)
            for (std::size_t m = 0; m < tab.metrics.size(); ++m)
                if (!parseNumber(r[fixed.size() + m], row.values[m]))
                    refuse("lakh.columns", name + ": a metric cell is not a number");
        tab.rows.emplace(r[keyCol], std::move(row));
    }
    return tab;
}

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

// tagtraum .cls: `#` comments; track<TAB>label[<TAB>minority].
void parseCls(const std::string& text, std::map<std::string, std::string>& label, std::set<std::string>* minority,
              std::set<std::string>* labels) {
    for (const auto& line : splitLines(text)) {
        if (line[0] == '#') continue;
        auto c = splitTabs(line);
        if (c.size() < 2 || c[0].empty() || c[1].empty()) continue;
        label[c[0]] = c[1];
        if (labels) labels->insert(c[1]);
        if (minority && c.size() >= 3 && !c[2].empty()) minority->insert(c[0]);
    }
}

// ---------------------------------------------------------------- statistics

double round6(double x) {
    const double y = std::round(x * 1e6) / 1e6;
    return y == 0.0 ? 0.0 : y;
}

Json num(double x) { return std::isfinite(x) ? Json(round6(x)) : Json(nullptr); }

std::uint64_t seedFor(const std::string& population, const std::string& metric) {
    const std::string h = sha256("3705:" + population + "|" + metric);
    return std::strtoull(h.substr(0, 16).c_str(), nullptr, 16);
}

struct File {
    std::string sha, track;  // track: the MSD track id (Lakh only)
    std::string source;      // "lakh" or "giga"
    int cluster = 0;
    int fold = 0;
    double leadPitch = kNaN;
    const std::vector<double>* values = nullptr;
    std::string label;  // empty = unlabelled
    std::string tier;   // T1, T2, T3, G1, G2, G3; empty = unlabelled
    int level = -1;     // 0 = A, 1 = B, 2 = C; -1 = unlabelled
    bool industrial = false;  // industrial_tag = 1 (amendment 16 reference block only)
};

struct Stat {
    std::int64_t nKnown = 0, nUnknown = 0;
    double modeShare = kNaN;
    std::array<double, 5> q{kNaN, kNaN, kNaN, kNaN, kNaN};
    std::array<std::pair<double, double>, 5> ci{};
};

// Type-7 quantiles of a sorted vector.
double q7Sorted(const std::vector<double>& v, double p) {
    if (v.empty()) return kNaN;
    const double h = static_cast<double>(v.size() - 1) * p;
    const auto lo = static_cast<std::size_t>(std::floor(h));
    const std::size_t hi = std::min(lo + 1, v.size() - 1);
    return v[lo] + (h - static_cast<double>(lo)) * (v[hi] - v[lo]);
}

// The five quantiles of one cluster resample: element i of `sorted` appears w[cl[i]] times.
void weightedQuantiles(const std::vector<double>& sorted, const std::vector<int>& cl, const std::vector<std::int64_t>& w,
                       std::array<double, 5>& out) {
    std::int64_t n = 0;
    for (std::size_t i = 0; i < sorted.size(); ++i) n += w[static_cast<std::size_t>(cl[i])];
    if (n == 0) {
        out.fill(kNaN);
        return;
    }
    std::array<std::int64_t, 10> ranks{};
    std::array<double, 5> frac{};
    for (std::size_t k = 0; k < 5; ++k) {
        const double h = static_cast<double>(n - 1) * kProbs[k];
        const auto lo = static_cast<std::int64_t>(std::floor(h));
        ranks[2 * k] = lo;
        ranks[2 * k + 1] = std::min<std::int64_t>(lo + 1, n - 1);
        frac[k] = h - static_cast<double>(lo);
    }
    std::array<double, 10> vals{};
    // ranks are non-decreasing in k (probabilities ascend), so one pass finds them all
    std::size_t next = 0;
    std::int64_t cum = 0;
    for (std::size_t i = 0; i < sorted.size() && next < 10; ++i) {
        cum += w[static_cast<std::size_t>(cl[i])];
        while (next < 10 && ranks[next] < cum) vals[next++] = sorted[i];
    }
    for (std::size_t k = 0; k < 5; ++k) out[k] = vals[2 * k] + frac[k] * (vals[2 * k + 1] - vals[2 * k]);
}

Stat computeStat(const std::vector<const File*>& files, std::size_t m, const std::string& population,
                 const std::string& metric, bool fileUnit) {
    Stat s;
    std::vector<std::pair<double, int>> known;
    for (std::size_t i = 0; i < files.size(); ++i) {
        const double v = (*files[i]->values)[m];
        if (std::isnan(v)) {
            ++s.nUnknown;
            continue;
        }
        known.emplace_back(v, fileUnit ? static_cast<int>(i) : files[i]->cluster);
    }
    s.nKnown = static_cast<std::int64_t>(known.size());
    if (known.empty()) return s;
    std::sort(known.begin(), known.end());
    std::vector<double> sorted;
    sorted.reserve(known.size());
    for (const auto& k : known) sorted.push_back(k.first);
    std::size_t best = 0, run = 0;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        run = (i > 0 && sorted[i] == sorted[i - 1]) ? run + 1 : 1;
        best = std::max(best, run);
    }
    s.modeShare = static_cast<double>(best) / static_cast<double>(sorted.size());
    if (sorted.size() < 2) return s;
    for (std::size_t k = 0; k < 5; ++k) s.q[k] = q7Sorted(sorted, kProbs[k]);
    // clusters: the distinct units among the known values, numbered in ascending unit order
    std::map<int, int> local;
    for (const auto& k : known) local.emplace(k.second, 0);
    int idx = 0;
    for (auto& kv : local) kv.second = idx++;
    std::vector<int> cl;
    cl.reserve(known.size());
    for (const auto& k : known) cl.push_back(local[k.second]);
    const auto clusters = static_cast<std::size_t>(idx);
    mg::RandomStream rng(seedFor(population, metric));
    std::vector<std::int64_t> w(clusters, 0);
    std::array<std::vector<double>, 5> boot;
    for (auto& b : boot) b.reserve(kResamples);
    std::array<double, 5> qs{};
    for (int r = 0; r < kResamples; ++r) {
        std::fill(w.begin(), w.end(), 0);
        for (std::size_t d : mg::xstats::drawIndices(rng, clusters, 0)) ++w[d];
        weightedQuantiles(sorted, cl, w, qs);
        for (std::size_t k = 0; k < 5; ++k)
            if (std::isfinite(qs[k])) boot[k].push_back(qs[k]);
    }
    for (std::size_t k = 0; k < 5; ++k) s.ci[k] = mg::xstats::limits(boot[k], 0.95);
    return s;
}

// Computes every metric's Stat of one population, metrics in parallel (each metric has its own seed, so the result does
// not depend on the thread count).
std::vector<Stat> computeAll(const std::vector<const File*>& files, const std::vector<std::string>& metrics,
                             const std::string& population, bool fileUnit, int jobs) {
    std::vector<Stat> out(metrics.size());
    std::atomic<std::size_t> next{0};
    auto work = [&]() {
        for (std::size_t m = next++; m < metrics.size(); m = next++) out[m] = computeStat(files, m, population, metrics[m], fileUnit);
    };
    const int n = std::max(1, std::min(jobs, static_cast<int>(metrics.size())));
    // std::async, not std::thread: tools/ledger/process.h shadows the CRT <process.h> that std::thread needs on MSVC.
    std::vector<std::future<void>> pool;
    for (int i = 1; i < n; ++i) pool.push_back(std::async(std::launch::async, work));
    work();
    for (auto& f : pool) f.get();
    return out;
}

Json statJson(const Stat& s, const Json& leadRule) {
    JsonObject o;
    const std::int64_t n = s.nKnown + s.nUnknown;
    o["n_known"] = s.nKnown;
    o["n_unknown"] = s.nUnknown;
    o["unknown_share"] = n > 0 ? num(static_cast<double>(s.nUnknown) / static_cast<double>(n)) : Json(nullptr);
    o["mode_share"] = num(s.modeShare);
    o["lead_rule"] = leadRule;
    for (std::size_t k = 0; k < 5; ++k) {
        o[kQNames[k]] = num(s.q[k]);
        const auto& [lo, hi] = s.ci[k];
        if (std::isfinite(s.q[k]) && std::isfinite(lo) && std::isfinite(hi)) o[std::string(kQNames[k]) + "_ci"] = Json(JsonArray{num(lo), num(hi)});
        else o[std::string(kQNames[k]) + "_ci"] = Json(nullptr);
    }
    return Json(std::move(o));
}

std::int64_t artistCount(const std::vector<const File*>& files) {
    std::set<int> c;
    for (const File* f : files) c.insert(f->cluster);
    return static_cast<std::int64_t>(c.size());
}

struct Context {
    std::vector<std::string> metrics;
    std::vector<std::string> sources;  // source names, lakh first
    Json leadRule;
    int jobs = 1;
};

// A population block: n, n_artists and, from 100 files, the per-metric statistics.
JsonObject populationBlock(const Context& cx, const std::vector<const File*>& files, const std::string& name, bool fileUnit) {
    JsonObject o;
    o["n"] = static_cast<std::int64_t>(files.size());
    if (!fileUnit) o["n_artists"] = artistCount(files);
    if (files.size() >= kMinFiles) {
        const auto stats = computeAll(files, cx.metrics, name, fileUnit, cx.jobs);
        JsonObject so;
        for (std::size_t m = 0; m < cx.metrics.size(); ++m) so[cx.metrics[m]] = statJson(stats[m], cx.leadRule);
        o["stats"] = Json(std::move(so));
    }
    return o;
}

Json rotationJson(const Context& cx, const std::vector<const File*>& pop, int r, const std::string& name) {
    std::vector<const File*> fit, held;
    for (const File* f : pop) (f->fold == r ? held : fit).push_back(f);
    JsonObject o;
    o["rotation"] = r;
    o["held_out_fold"] = r;
    JsonArray ff;
    for (int k = 0; k < 5; ++k)
        if (k != r) ff.emplace_back(k);
    o["fit_folds"] = Json(std::move(ff));
    o["n_fit"] = static_cast<std::int64_t>(fit.size());
    o["heldout_n"] = static_cast<std::int64_t>(held.size());
    o["fit_too_small"] = fit.size() < kMinFiles;
    if (fit.size() < kMinFiles) return Json(std::move(o));
    const auto stats = computeAll(fit, cx.metrics, name + "/fit" + std::to_string(r), false, cx.jobs);
    JsonObject so;
    for (std::size_t m = 0; m < cx.metrics.size(); ++m) {
        Json st = statJson(stats[m], cx.leadRule);
        std::int64_t known = 0, below = 0, above = 0;
        for (const File* f : held) {
            const double v = (*f->values)[m];
            if (std::isnan(v)) continue;
            ++known;
            if (v < stats[m].q[0]) ++below;
            if (v > stats[m].q[4]) ++above;
        }
        st["heldout_known"] = known;
        const bool have = std::isfinite(stats[m].q[0]) && std::isfinite(stats[m].q[4]);
        st["heldout_below_p5"] = have ? Json(below) : Json(nullptr);
        st["heldout_above_p95"] = have ? Json(above) : Json(nullptr);
        so[cx.metrics[m]] = std::move(st);
    }
    o["stats"] = Json(std::move(so));
    // Rotation 0 only: the fit files per source, descriptive (MG-3706 reads it; no rule uses it). n_known always; P5 and
    // P95 (type 7, no CI) only from 100 known values (FR-022).
    if (r == 0) {
        JsonObject bySource;
        for (const auto& srcName : cx.sources) {
            JsonObject ms;
            for (std::size_t m = 0; m < cx.metrics.size(); ++m) {
                std::vector<double> v;
                for (const File* f : fit)
                    if (f->source == srcName && !std::isnan((*f->values)[m])) v.push_back((*f->values)[m]);
                const bool enough = v.size() >= kMinFiles;
                JsonObject one;
                one["n_known"] = static_cast<std::int64_t>(v.size());
                one["p5"] = enough ? num(mg::xstats::quantile7(v, 0.05)) : Json(nullptr);
                one["p95"] = enough ? num(mg::xstats::quantile7(v, 0.95)) : Json(nullptr);
                ms[cx.metrics[m]] = Json(std::move(one));
            }
            JsonObject so2;
            so2["stats"] = Json(std::move(ms));
            bySource[srcName] = Json(std::move(so2));
        }
        o["by_source"] = Json(std::move(bySource));
    }
    return Json(std::move(o));
}

Json spearmanJson(const Context& cx, const std::vector<const File*>& fit) {
    std::vector<std::size_t> order(cx.metrics.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return cx.metrics[a] < cx.metrics[b]; });
    JsonObject o;
    std::vector<double> x, y;
    for (std::size_t i = 0; i < order.size(); ++i)
        for (std::size_t j = i + 1; j < order.size(); ++j) {
            x.clear();
            y.clear();
            for (const File* f : fit) {
                const double a = (*f->values)[order[i]], b = (*f->values)[order[j]];
                if (std::isnan(a) || std::isnan(b)) continue;
                x.push_back(a);
                y.push_back(b);
            }
            const double rho = x.size() >= kMinFiles ? mg::xstats::spearman(x, y) : kNaN;
            o[cx.metrics[order[i]] + "|" + cx.metrics[order[j]]] = num(rho);
        }
    return Json(std::move(o));
}

// Research's Lakh-only expectation (section 13) carried to the levels: T1 -> A, T1+T2 -> B.
Json expectedTier(const std::string& genre) {
    if (genre == "Rock" || genre == "Pop" || genre == "Country") return Json("A");
    if (genre == "Electronic" || genre == "RnB") return Json("B");
    if (genre == "Metal") return Json("descriptive");
    return Json(nullptr);
}

Json attribution() {
    auto entry = [](const char* id, const char* name, const char* licence, const char* cite) {
        JsonObject o;
        o["id"] = id;
        o["name"] = name;
        if (licence) o["licence"] = licence;
        o["cite"] = cite;
        return Json(std::move(o));
    };
    return Json(JsonArray{
        entry("S1261", "Lakh MIDI Dataset", "CC-BY 4.0", "Raffel 2016"),
        entry("S1262", "Million Song Dataset", nullptr, "Bertin-Mahieux et al. 2011"),
        entry("S1263", "tagtraum genre annotations (CD2C, CD2)", "research-only, non-commercial", "Schreiber 2015"),
        entry("S1264", "Last.fm dataset for the MSD", "research only, strictly non-commercial",
              "Bertin-Mahieux et al. 2011; Last.fm dataset web resource"),
        entry("GigaMIDI", "GigaMIDI dataset, with its Spotify match and tagtraum audio-text fields", "CC BY-NC 4.0",
              "Lee et al., TISMIR 2025"),
    });
}

}  // namespace

std::string rulesFrozenPart(const std::string& rules) {
    const std::size_t pos = rules.find(std::string("\n\n") + kRulesNextHeading);
    return pos == std::string::npos ? rules : rules.substr(0, pos + 1);
}

bool validUtc(const std::string& s) {
    static const std::string shape = "dddd-dd-ddTdd:dd:ddZ";
    if (s.size() != shape.size()) return false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (shape[i] == 'd') {
            if (s[i] < '0' || s[i] > '9') return false;
        } else if (s[i] != shape[i]) {
            return false;
        }
    }
    return true;
}

namespace {

struct ParsedSource {
    std::string name;  // lakh or giga
    Json selection;
    std::string selectionSha, tableSha;
    Table table;
};

}  // namespace

Json computeStatistics(const Inputs& in, const std::string& rulesPin) {
    // ---- the combined corpus (lakh.columns)
    const std::string cn = "corpus.tsv";
    const Tsv corpus = parseTsv(in.corpus, cn);
    const int cPath = columnOf(corpus, "path", true, cn);
    columnOf(corpus, "md5", true, cn);
    const int cTrack = columnOf(corpus, "track", true, cn);
    const int cFold = columnOf(corpus, "fold", true, cn);
    const int cArtist = columnOf(corpus, "artist_key", true, cn);
    const int cLead = columnOf(corpus, "lead_median_pitch", false, cn);
    const int cSource = columnOf(corpus, "source", false, cn);    // absent: every row is lakh
    const int cGroup = columnOf(corpus, "artist_group", false, cn);  // absent: each key is its own group
    const int cSha = columnOf(corpus, "file_sha256", false, cn);  // present: join to the tables by sha256, else by path
    const int cInd = columnOf(corpus, "industrial_tag", false, cn);  // amendment 16: 1 = in the industrial reference block
    int cGenre = -1, cTier = -1;
    auto cell = [](const std::vector<std::string>& r, int c) -> const std::string& { return r[static_cast<std::size_t>(c)]; };
    auto sourceOf = [&](const std::vector<std::string>& r) { return cSource >= 0 ? cell(r, cSource) : std::string("lakh"); };
    auto keyOf = [&](const std::vector<std::string>& r) -> const std::string& { return cell(r, cSha >= 0 ? cSha : cPath); };
    std::map<std::string, std::set<std::string>> wanted;  // source -> join keys
    {
        std::set<std::string> paths, keys;
        for (const auto& r : corpus.rows) {
            const std::string src = sourceOf(r);
            if (src != "lakh" && src != "giga") refuse("lakh.columns", cn + ": a source is neither lakh nor giga");
            if (src == "giga" && cGenre < 0) {
                cGenre = columnOf(corpus, "genre", true, cn);
                cTier = columnOf(corpus, "tier", true, cn);
            }
            if (src == "giga") {
                const std::string& t = cell(r, cTier);
                if ((t != "G1" && t != "G2" && t != "G3") || cell(r, cGenre).empty())
                    refuse("lakh.columns", cn + ": a giga row has no G1/G2/G3 tier or no genre");
            }
            if (keyOf(r).empty()) refuse("lakh.columns", cn + ": a file_sha256 cell is empty");
            if (cSha >= 0 && !keys.insert(keyOf(r)).second) refuse("lakh.join", cn + ": a file sha256 repeats");
            if (!paths.insert(cell(r, cPath)).second) refuse("lakh.join", cn + ": a path repeats");
            wanted[src].insert(keyOf(r));
        }
    }

    // ---- the sources: one selection and one score table each (lakh.columns, lakh.join, lakh.scorer)
    std::vector<ParsedSource> src;
    for (const Source& s : in.sources) {
        ParsedSource p;
        std::string selError;
        const auto selection = parseJson(s.selection, &selError);
        const std::string schema = selection && selection->isObject() ? (*selection)["schema"].asString() : std::string();
        if (schema == "mg.lakh.selection.v1") p.name = "lakh";
        else if (schema == "mg.giga.selection.v1") p.name = "giga";
        else refuse("lakh.columns", "selection: not an mg.lakh.selection.v1 or mg.giga.selection.v1 document");
        for (const auto& q : src)
            if (q.name == p.name) refuse("lakh.join", "two sources of the kind " + p.name);
        p.selection = *selection;
        p.selectionSha = sha256(s.selection);
        p.tableSha = sha256(s.table);
        const auto& w = wanted[p.name];
        p.table = parseTable(s.table, p.name + " table", w, cSha >= 0 ? 1 : 0);
        if (p.table.rows.size() != w.size()) refuse("lakh.join", p.name + " table: a corpus row has no table row");
        src.push_back(std::move(p));
    }
    std::sort(src.begin(), src.end(), [](const ParsedSource& x, const ParsedSource& y) { return x.name > y.name; });  // lakh, giga
    if (src.empty() || src[0].name != "lakh") refuse("lakh.join", "no lakh source (mg.lakh.selection.v1)");
    for (const auto& [name, keys] : wanted) {
        bool given = false;
        for (const auto& p : src) given = given || p.name == name;
        if (!given && !keys.empty()) refuse("lakh.join", cn + ": rows of source " + name + " but no " + name + " selection and table");
    }
    const ParsedSource* lakhSrc = &src[0];
    for (const auto& p : src) {
        if (p.table.metrics != lakhSrc->table.metrics) refuse("lakh.columns", p.name + " table: metric columns differ from the lakh table");
        if (!p.table.rows.empty() && !lakhSrc->table.rows.empty() && p.table.scorer != lakhSrc->table.scorer)
            refuse("lakh.scorer", p.name + " table: scorer_sha256 differs from the lakh table");
    }
    auto tableRow = [&](const std::vector<std::string>& r) -> const TableRow& {
        const std::string s0 = sourceOf(r);
        for (const auto& p : src)
            if (p.name == s0) return p.table.rows.at(keyOf(r));
        throw EvidenceError(kExitValidation, "lakh.join", "unreachable");
    };

    // ---- folds: read, never recomputed; one fold per artist key and per artist group (amendment 12) (lakh.fold)
    std::map<std::string, int> keyFold, groupFold;
    std::map<std::string, std::string> groupOfKey;
    std::set<std::string> shas;
    for (const auto& r : corpus.rows) {
        const std::string& fs = cell(r, cFold);
        if (fs.size() != 1 || fs[0] < '0' || fs[0] > '4') refuse("lakh.fold", cn + ": a fold is outside 0..4");
        const std::string& key = cell(r, cArtist);
        if (key.empty()) refuse("lakh.fold", cn + ": an artist key is empty");
        const std::string group = cGroup >= 0 ? cell(r, cGroup) : key;
        if (group.empty()) refuse("lakh.fold", cn + ": an artist group is empty");
        const int fold = fs[0] - '0';
        if (const auto [it, fresh] = keyFold.emplace(key, fold); !fresh && it->second != fold)
            refuse("lakh.fold", cn + ": one artist key has two folds");
        if (const auto [it, fresh] = groupFold.emplace(group, fold); !fresh && it->second != fold)
            refuse("lakh.fold", cn + ": one artist group has two folds");
        if (const auto [it, fresh] = groupOfKey.emplace(key, group); !fresh && it->second != group)
            refuse("lakh.fold", cn + ": one artist key is in two groups");
        const std::string& sha = tableRow(r).sha256;
        if (!sha.empty() && !shas.insert(sha).second) refuse("lakh.join", "tables: a file sha256 appears twice in the corpus");
    }

    const std::string frozen = rulesFrozenPart(in.rules);
    if (sha256(frozen) != rulesPin) refuse("lakh.rules", "rules: the pinned part does not hash to the pinned value");

    // ---- labels
    std::map<std::string, std::string> t1, t2;
    std::set<std::string> minority, genres;
    parseCls(in.cd2c, t1, nullptr, &genres);
    parseCls(in.cd2, t2, &minority, nullptr);

    // artist groups numbered in byte order (cluster ids independent of row order); a group is one artist across sources
    // (amendment 12): the bootstrap unit and the T3 majority unit
    std::map<std::string, int> clusterOf;
    for (const auto& kv : groupFold) clusterOf.emplace(kv.first, 0);
    {
        int i = 0;
        for (auto& kv : clusterOf) kv.second = i++;
    }

    std::vector<File> all;
    for (const auto& r : corpus.rows) {
        File f;
        f.source = sourceOf(r);
        const TableRow& tr = tableRow(r);
        f.sha = tr.sha256;
        f.values = tr.ok ? &tr.values : nullptr;
        f.fold = cell(r, cFold)[0] - '0';
        if (cInd >= 0) {
            const std::string& t = cell(r, cInd);
            if (t != "0" && t != "1" && !t.empty()) refuse("lakh.columns", cn + ": an industrial_tag cell is not 0 or 1");
            f.industrial = t == "1";
        }
        f.cluster = clusterOf[cGroup >= 0 ? cell(r, cGroup) : cell(r, cArtist)];
        if (cLead >= 0 && !parseNumber(cell(r, cLead), f.leadPitch))
            refuse("lakh.columns", cn + ": a lead_median_pitch cell is not a number");
        if (f.source == "lakh") {
            f.track = cell(r, cTrack);
            if (auto x = t1.find(f.track); x != t1.end()) {
                f.label = x->second;
                f.tier = "T1";
            } else if (auto y = t2.find(f.track); y != t2.end()) {
                f.label = y->second;
                f.tier = "T2";
            }
        } else {
            f.tier = cell(r, cTier);
            f.label = cell(r, cGenre);
        }
        all.push_back(std::move(f));
    }
    std::sort(all.begin(), all.end(), [](const File& x, const File& y) { return x.sha < y.sha; });

    // Lakh T3: the artist group's Lakh T1/T2 labels over every Lakh corpus file (research rule 2.4, a variant group
    // counted as one artist by amendment 12; GigaMIDI's G3 is assigned by giga-select)
    // With --artist-keys (MG-3704's artist_keys.tsv, every MSD track's artist key) the labels are counted MSD-wide, as
    // rule 2.4 and amendment 10 rule 5 say ("at least 3 tracks labelled in T1 or T2"); a key in the corpus counts toward
    // its artist group. Without it, over the corpus files only.
    std::map<int, std::map<std::string, int>> artistLabels;
    if (in.artistKeys) {
        const Tsv ak = parseTsv(*in.artistKeys, "artist_keys.tsv");
        const int aTrack = columnOf(ak, "track", true, "artist_keys.tsv"), aKey = columnOf(ak, "artist_key", true, "artist_keys.tsv");
        std::map<std::string, int> extra;  // MSD keys outside the corpus get their own ids after the corpus groups
        int nextId = static_cast<int>(clusterOf.size());
        for (const auto& r : ak.rows) {
            const std::string& tr = cell(r, aTrack);
            const std::string* label = nullptr;
            if (auto x = t1.find(tr); x != t1.end()) label = &x->second;
            else if (auto y = t2.find(tr); y != t2.end()) label = &y->second;
            if (!label) continue;
            const std::string& key = cell(r, aKey);
            if (key.empty()) continue;
            int id;
            if (auto g = groupOfKey.find(key); g != groupOfKey.end()) id = clusterOf.at(g->second);
            else if (auto e = extra.find(key); e != extra.end()) id = e->second;
            else id = extra[key] = nextId++;
            ++artistLabels[id][*label];
        }
    } else {
        for (const File& f : all)
            if (f.tier == "T1" || f.tier == "T2") ++artistLabels[f.cluster][f.label];
    }
    std::int64_t multiLabel = 0;
    std::map<int, std::string> artistMajority;
    for (const auto& [cluster, counts] : artistLabels) {
        int total = 0, top = 0;
        std::string topLabel;
        for (const auto& [label, n] : counts) {
            total += n;
            if (n > top) {
                top = n;
                topLabel = label;
            }
        }
        if (counts.size() > 1) ++multiLabel;
        if (total >= 3 && top * 10 >= total * 7) artistMajority[cluster] = topLabel;
    }
    for (File& f : all) {
        if (f.source == "lakh" && f.tier.empty())
            if (auto a = artistMajority.find(f.cluster); a != artistMajority.end()) {
                f.label = a->second;
                f.tier = "T3";
            }
        f.level = levelOf(f.tier);
    }

    std::vector<const File*> kept;
    std::map<std::string, std::int64_t> scoreFailed;
    for (const auto& p : src) scoreFailed[p.name] = 0;
    for (const File& f : all) {
        if (f.values) kept.push_back(&f);
        else ++scoreFailed[f.source];
    }

    Context cx;
    cx.metrics = lakhSrc->table.metrics;
    for (const auto& p : src) cx.sources.push_back(p.name);
    cx.leadRule = in.leadRule ? Json(*in.leadRule) : Json(nullptr);
    cx.jobs = std::max(1, in.jobs);

    auto tierCounts = [](const std::vector<const File*>& files) {
        JsonObject o;
        std::map<std::string, std::int64_t> n;
        for (const File* f : files) ++n[f->tier.empty() ? std::string("unlabelled") : f->tier];
        for (const char* t : kTierNames) o[t] = n[t];
        o["unlabelled"] = n["unlabelled"];
        return Json(std::move(o));
    };
    auto sourceCounts = [&](const std::vector<const File*>& files) {
        JsonObject o;
        for (const auto& p : src) o[p.name] = std::int64_t{0};
        for (const File* f : files) o[f->source] = Json(o[f->source].asInt() + 1);
        return Json(std::move(o));
    };
    // Files held by the 3 largest artist groups (amendments 16 and 19).
    auto top3Files = [](const std::vector<const File*>& files) {
        std::map<int, std::int64_t> perArtist;
        for (const File* f : files) ++perArtist[f->cluster];
        std::vector<std::int64_t> sizes;
        for (const auto& kv : perArtist) sizes.push_back(kv.second);
        std::sort(sizes.rbegin(), sizes.rend());
        std::int64_t top3 = 0;
        for (std::size_t i = 0; i < sizes.size() && i < 3; ++i) top3 += sizes[i];
        return top3;
    };

    JsonObject doc;
    doc["schema"] = kSchema;
    doc["schema_version"] = 1;
    doc["interpretation"] =
        "Distributions of MIDI metrics over human-written transcriptions of known released songs: Lakh files matched to "
        "the MSD and GigaMIDI files with a Spotify match, one combined corpus. Not a quality measure.";
    {
        JsonObject r;
        r["file"] = "research-lakh.md";
        r["sha256"] = sha256(in.rules);
        r["t3_label_scope"] = in.artistKeys ? "MSD-wide (artist_keys.tsv)" : "corpus files";
        r["pinned_sha256"] = sha256(frozen);
        JsonArray sec;
        for (const char* x : {"1", "2", "7", "8", "10", "13", "14", "17", "19", "20", "21", "22", "24", "25", "26", "27", "28", "29", "30", "31", "32"}) sec.emplace_back(x);
        r["sections"] = Json(std::move(sec));
        doc["rules"] = Json(std::move(r));
    }
    {
        JsonObject i;
        i["corpus_sha256"] = sha256(in.corpus);
        JsonArray sl;  // by source name, so the input order does not matter
        for (const auto& p : src) {
            JsonObject o;
            o["source"] = p.name;
            o["selection_sha256"] = p.selectionSha;
            o["table_sha256"] = p.tableSha;
            sl.emplace_back(std::move(o));
        }
        i["sources"] = Json(std::move(sl));
        i["cd2c_sha256"] = sha256(in.cd2c);
        i["cd2_sha256"] = sha256(in.cd2);
        i["lastfm_export_sha256"] = in.lastfm ? Json(sha256(*in.lastfm)) : Json(nullptr);
        i["artist_keys_sha256"] = in.artistKeys ? Json(sha256(*in.artistKeys)) : Json(nullptr);
        doc["inputs"] = Json(std::move(i));
    }
    doc["scorer_sha256"] = lakhSrc->table.scorer;
    doc["computed_utc"] = in.computedUtc;
    doc["quantile_rule"] = "hyndman_fan_7";
    doc["lead_rule"] = cx.leadRule;
    doc["attribution"] = attribution();
    {
        JsonObject b;
        b["resamples"] = kResamples;
        b["level"] = 0.95;
        b["unit"] = "artist group (amendment 12: all files of a drawn artist's variant group, across sources)";
        b["seed_rule"] = "first 8 bytes (big-endian) of sha256(\"3705:\" + population + \"|\" + metric id)";
        doc["bootstrap"] = Json(std::move(b));
    }
    {
        JsonObject lv;
        lv["A"] = "Lakh T1, GigaMIDI G1 and G2";
        lv["B"] = "A plus Lakh T2";
        lv["C"] = "B plus Lakh T3 and GigaMIDI G3";
        lv["rule"] = "smallest level reaching 200 files: profile; 100-199: descriptive; under 100: n only";
        doc["levels"] = Json(std::move(lv));
    }
    {
        JsonObject sel;
        for (const auto& p : src) {
            Json one = p.selection;
            one["score_failed"] = scoreFailed[p.name];
            sel[p.name] = std::move(one);
        }
        doc["selection"] = Json(std::move(sel));
    }

    JsonArray metricList;
    for (const auto& m : cx.metrics) metricList.emplace_back(m);
    doc["metrics"] = Json(std::move(metricList));

    // ---- label counts over kept files
    {
        JsonObject l;
        JsonArray gl;
        for (const auto& g : genres) gl.emplace_back(g);
        l["cd2c_labels"] = Json(std::move(gl));
        l["by_tier"] = tierCounts(kept);
        l["by_source"] = sourceCounts(kept);
        std::int64_t withMinority = 0, other = 0;
        for (const File* f : kept) {
            if (f->tier == "T2" && minority.count(f->track)) ++withMinority;
            if (!f->tier.empty() && !genres.count(f->label)) ++other;
        }
        l["T2_with_minority"] = withMinority;
        l["label_not_in_cd2c"] = other;
        l["artist_keys"] = static_cast<std::int64_t>(keyFold.size());
        l["artist_keys_multi_label"] = multiLabel;
        std::map<std::string, std::int64_t> keysPerGroup;
        for (const auto& kv : groupOfKey) ++keysPerGroup[kv.second];
        std::int64_t multi = 0;
        for (const auto& kv : keysPerGroup)
            if (kv.second > 1) ++multi;
        l["artist_groups"] = static_cast<std::int64_t>(groupFold.size());
        l["artist_groups_multi_key"] = multi;
        doc["labels"] = Json(std::move(l));
    }

    // ---- genres
    JsonObject genreBlocks;
    for (const auto& g : genres) {
        std::array<std::vector<const File*>, 3> sets;
        for (const File* f : kept)
            if (f->level >= 0 && f->label == g)
                for (int s = f->level; s < 3; ++s) sets[static_cast<std::size_t>(s)].push_back(f);
        int chosen = -1;
        std::string status = "count_only";
        for (int s = 0; s < 3; ++s)
            if (sets[static_cast<std::size_t>(s)].size() >= kProfileFiles) {
                chosen = s;
                status = "profile";
                break;
            }
        if (chosen < 0)
            for (int s = 0; s < 3; ++s)
                if (sets[static_cast<std::size_t>(s)].size() >= kMinFiles) {
                    chosen = s;
                    status = "descriptive";
                    break;
                }
        const auto& pop = chosen >= 0 ? sets[static_cast<std::size_t>(chosen)] : sets[2];
        // Amendment 19: when the top 3 artist groups hold more than a third of the files, the genre is descriptive only,
        // whatever its n (exact integer test: 3 * top3 > n, so exactly one third stays a profile).
        const std::int64_t popN = static_cast<std::int64_t>(pop.size());
        const std::int64_t top3 = top3Files(pop);
        const bool concentrated = popN > 0 && 3 * top3 > popN;
        const bool demoted = status == "profile" && concentrated;
        if (demoted) status = "descriptive";
        const bool eligible = status == "profile";
        const std::string popName = "genre/" + g + "/" + (chosen >= 0 ? kLevels[chosen] : "none");
        JsonObject o = chosen >= 0 ? populationBlock(cx, pop, popName, false) : JsonObject{};
        if (chosen < 0) {
            o["n"] = static_cast<std::int64_t>(pop.size());
            o["n_artists"] = artistCount(pop);
        }
        o["genre"] = g;
        o["status"] = status;
        o["eligible"] = eligible;
        o["thin"] = !eligible;
        o["tier"] = chosen >= 0 ? Json(kLevels[chosen]) : Json(nullptr);
        o["expected_tier"] = expectedTier(g);
        o["quantile_rule"] = "hyndman_fan_7";
        o["computed_utc"] = in.computedUtc;
        JsonObject nb;
        for (int s = 0; s < 3; ++s) nb[kLevels[s]] = static_cast<std::int64_t>(sets[static_cast<std::size_t>(s)].size());
        o["n_by_level"] = Json(std::move(nb));
        o["n_by_tier"] = tierCounts(sets[2]);
        o["n_by_source"] = sourceCounts(pop);
        o["top3_artist_share"] = popN > 0 ? num(static_cast<double>(top3) / static_cast<double>(popN)) : Json(nullptr);
        o["concentration"] = demoted ? Json("top 3 artist groups hold more than one third of the files: descriptive only "
                                            "(research-lakh.md section 32, amendment 19)")
                                     : Json(nullptr);
        // Single-source note (research-lakh.md sections 31-32): one source holds at least 4/5 of the files, with more
        // than one source in the run.
        Json dominated(nullptr);
        if (src.size() > 1 && popN > 0)
            for (const auto& p : src) {
                std::int64_t k = 0;
                for (const File* f : pop) k += f->source == p.name ? 1 : 0;
                if (5 * k >= 4 * popN) dominated = Json(p.name == "giga" ? "GigaMIDI" : "Lakh");
            }
        o["single_source_dominated"] = dominated;
        if (chosen > 0 && sets[0].size() >= kMinFiles) o["level_a_only"] = Json(populationBlock(cx, sets[0], "genre/" + g + "/A", false));
        if (eligible) {
            JsonArray rot;
            for (int r = 0; r < 5; ++r) rot.push_back(rotationJson(cx, pop, r, popName));
            o["rotations"] = Json(std::move(rot));
            std::vector<const File*> fit0;
            for (const File* f : pop)
                if (f->fold != 0) fit0.push_back(f);
            o["spearman"] = fit0.size() >= kMinFiles ? spearmanJson(cx, fit0) : Json(JsonObject{});
            std::vector<double> pitches;
            for (const File* f : fit0)
                if (!std::isnan(f->leadPitch)) pitches.push_back(f->leadPitch);
            o["lead_median_pitch_p50"] = pitches.size() >= kMinFiles ? num(mg::xstats::quantile7(pitches, 0.5)) : Json(nullptr);
        }
        genreBlocks[g] = Json(std::move(o));
    }
    doc["genres"] = Json(std::move(genreBlocks));

    // ---- all genres (every kept file, labelled or not)
    {
        JsonObject a = populationBlock(cx, kept, "all", false);
        a["by_tier"] = tierCounts(kept);
        a["by_source"] = sourceCounts(kept);
        doc["all"] = Json(std::move(a));
    }

    // ---- industrial reference (amendment 16): descriptive only, never a profile, cap, score or target. Amendment 1's
    // n-only line is lifted for this block alone, so it has quantiles from 2 known values.
    if (cInd >= 0) {
        std::vector<const File*> members;
        for (const File* f : kept)
            if (f->industrial) members.push_back(f);
        JsonObject o;
        o["label"] = "industrial reference, few artists, descriptive";
        o["use"] = "never a profile, CHART term, gate, cap, score or edit target (research-lakh.md section 28)";
        o["n"] = static_cast<std::int64_t>(members.size());
        o["n_artists"] = artistCount(members);
        const std::int64_t top3 = top3Files(members);
        o["top3_artist_share"] = members.empty() ? Json(nullptr) : num(static_cast<double>(top3) / static_cast<double>(members.size()));
        o["by_source"] = sourceCounts(members);
        const auto stats = computeAll(members, cx.metrics, "industrial_reference", false, cx.jobs);
        JsonObject so;
        for (std::size_t m = 0; m < cx.metrics.size(); ++m) {
            const Stat& st = stats[m];
            JsonObject one;
            one["n_known"] = st.nKnown;
            for (std::size_t k : {std::size_t{0}, std::size_t{2}, std::size_t{4}}) {
                one[kQNames[k]] = num(st.q[k]);
                const auto& [lo, hi] = st.ci[k];
                one[std::string(kQNames[k]) + "_ci"] =
                    std::isfinite(st.q[k]) && std::isfinite(lo) && std::isfinite(hi) ? Json(JsonArray{num(lo), num(hi)}) : Json(nullptr);
            }
            so[cx.metrics[m]] = Json(std::move(one));
        }
        o["stats"] = Json(std::move(so));
        doc["industrial_reference"] = Json(std::move(o));
    }

    // ---- Last.fm funk and industrial sets (descriptive only, Lakh files only)
    if (in.lastfm) {
        std::set<std::string> tracks;
        for (const File* f : kept)
            if (f->source == "lakh" && !f->track.empty()) tracks.insert(f->track);
        std::map<std::string, std::vector<std::pair<double, std::string>>> tags;
        for (const auto& line : splitLines(*in.lastfm)) {
            auto c = splitTabs(line);
            if (c.size() != 3 || !tracks.count(c[0])) continue;
            double v = 0;
            if (!parseNumber(c[2], v) || std::isnan(v)) refuse("lakh.columns", "lastfm: a tag value is not a number");
            tags[c[0]].emplace_back(v, c[1]);
        }
        static const std::set<std::string> funkSet = {"funk", "p-funk"};
        static const std::set<std::string> indSet = {"industrial", "industrial metal", "industrial rock"};
        std::vector<const File*> funk, ind;
        std::int64_t conflict = 0;
        for (const File* f : kept) {
            if (f->source != "lakh") continue;
            auto it = tags.find(f->track);
            if (it == tags.end() || it->second.size() < 3) continue;
            auto list = it->second;
            std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) {
                return a.first != b.first ? a.first > b.first : a.second < b.second;
            });
            const double strongest = list[0].first;
            bool inFunk = false, inInd = false;
            // amendment 18: "among the top 3" = at most 3 of the track's tags have a value at or above this tag's value
            // (a tie that would exceed 3 counts for none of the tied tags; never more than 3 tags)
            for (std::size_t i = 0; i < list.size(); ++i) {
                std::size_t atOrAbove = 0;
                while (atOrAbove < list.size() && list[atOrAbove].first >= list[i].first) ++atOrAbove;
                if (atOrAbove > 3) break;  // sorted descending: every later tag has at least as many
                if (list[i].first < 0.5 * strongest) continue;
                const std::string t = lowerAscii(list[i].second);
                if (funkSet.count(t)) inFunk = true;
                if (indSet.count(t)) inInd = true;
            }
            if (inFunk && inInd) ++conflict;
            else if (inFunk) funk.push_back(f);
            else if (inInd) ind.push_back(f);
        }
        auto setBlock = [&](const std::vector<const File*>& files, const std::string& name) {
            JsonObject o = populationBlock(cx, files, name, false);
            JsonObject labels;
            for (const File* f : files) {
                const std::string key = f->tier.empty() ? std::string("unlabelled") : f->label;
                labels[key] = labels.count(key) ? Json(labels[key].asInt() + 1) : Json(std::int64_t{1});
            }
            o["labels"] = Json(std::move(labels));
            o["tiers"] = tierCounts(files);
            return Json(std::move(o));
        };
        JsonObject l;
        l["note"] = "research statistics only, strictly non-commercial (S1264); Lakh files only";
        l["rule"] = "tag value >= 0.5 x the track's strongest, at most 3 of the track's tags valued at or above it (amendment 18), >= 3 tags, "
                    "tracks in both sets excluded";
        l["funk"] = setBlock(funk, "lastfm/funk");
        l["industrial"] = setBlock(ind, "lastfm/industrial");
        l["conflict"] = conflict;
        doc["lastfm"] = Json(std::move(l));
    }
    return Json(std::move(doc));
}

std::string render(const Json& doc) { return dumps(doc, Form::Pretty); }

Json summaryOf(const Json& doc, const std::string& outSha256) {
    JsonObject o;
    o["schema"] = "mg.lakh.genre_statistics.summary.v1";
    o["out_sha256"] = outSha256;
    std::int64_t profile = 0, descriptive = 0, countOnly = 0;
    for (const auto& [g, b] : doc["genres"].asObject()) {
        const std::string s = b["status"].asString();
        if (s == "profile") ++profile;
        else if (s == "descriptive") ++descriptive;
        else ++countOnly;
    }
    o["genres"] = static_cast<std::int64_t>(doc["genres"].asObject().size());
    o["profile"] = profile;
    o["descriptive"] = descriptive;
    o["count_only"] = countOnly;
    o["kept"] = doc["all"]["n"].asInt();
    std::int64_t failed = 0;
    for (const auto& [name, sel] : doc["selection"].asObject()) failed += sel["score_failed"].asInt();
    o["score_failed"] = failed;
    return Json(std::move(o));
}

}  // namespace mgevidence::lakhstats
