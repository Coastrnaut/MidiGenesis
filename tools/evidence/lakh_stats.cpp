// MG-3705: Lakh genre statistics (see lakh_stats.h and specs/3705-mg-3705-lakh-genre-statistics).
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
constexpr const char* kTierSets[3] = {"T1", "T1+T2", "T1+T2+T3"};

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
    std::vector<double> values;
};

struct Table {
    std::vector<std::string> metrics;
    std::string scorer;
    std::map<std::string, TableRow> rows;  // by file entry
};

Table parseTable(const std::string& text, const std::string& name) {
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
        if (first) tab.scorer = r[2];
        else if (r[2] != tab.scorer) refuse("lakh.scorer", name + ": scorer_sha256 differs between rows");
        first = false;
        if (tab.rows.count(r[0])) refuse("lakh.join", name + ": a file entry repeats");
        TableRow row;
        row.ok = r[4] == "ok";
        row.values.resize(tab.metrics.size(), kNaN);
        if (row.ok)
            for (std::size_t m = 0; m < tab.metrics.size(); ++m)
                if (!parseNumber(r[fixed.size() + m], row.values[m]))
                    refuse("lakh.columns", name + ": a metric cell is not a number");
        tab.rows.emplace(r[0], std::move(row));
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
    std::string md5, path, track;
    int cluster = 0;
    int fold = 0;
    double leadPitch = kNaN;
    const std::vector<double>* values = nullptr;
    std::string label;  // empty = unlabelled
    int tier = 0;       // 1, 2, 3; 0 = unlabelled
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

Json expectedTier(const std::string& genre) {
    if (genre == "Rock" || genre == "Pop" || genre == "Country") return Json("T1");
    if (genre == "Electronic" || genre == "RnB") return Json("T1+T2");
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
    });
}

}  // namespace

std::string rulesFrozenPart(const std::string& rules) {
    const std::size_t pos = rules.find("\n\n## 10.");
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

Json computeStatistics(const Inputs& in, const std::string& rulesPin) {
    // ---- parse and check (lakh.columns, lakh.join, lakh.scorer, lakh.fold)
    const Tsv corpus = parseTsv(in.corpus, "corpus.tsv");
    const int cPath = columnOf(corpus, "path", true, "corpus.tsv");
    const int cMd5 = columnOf(corpus, "md5", true, "corpus.tsv");
    const int cTrack = columnOf(corpus, "track", true, "corpus.tsv");
    columnOf(corpus, "score", true, "corpus.tsv");
    const int cFold = columnOf(corpus, "fold", true, "corpus.tsv");
    const int cArtist = columnOf(corpus, "artist_key", true, "corpus.tsv");
    const int cLead = columnOf(corpus, "lead_median_pitch", false, "corpus.tsv");

    std::string selError;
    const auto selection = parseJson(in.selection, &selError);
    if (!selection || !selection->isObject() || (*selection)["schema"].asString() != "mg.lakh.selection.v1")
        refuse("lakh.columns", "selection.json: not an mg.lakh.selection.v1 document");

    const Table table = parseTable(in.table, "table");
    std::optional<Table> rest;
    if (in.restTable) {
        rest = parseTable(*in.restTable, "rest-table");
        if (!rest->rows.empty() && !table.rows.empty() && rest->scorer != table.scorer)
            refuse("lakh.scorer", "rest-table: scorer_sha256 differs from the stage 1 table");
        if (rest->metrics != table.metrics) refuse("lakh.columns", "rest-table: metric columns differ from the stage 1 table");
    }

    std::set<std::string> paths;
    std::map<std::string, int> artistFold;
    for (const auto& r : corpus.rows) {
        const std::string& path = r[static_cast<std::size_t>(cPath)];
        if (!paths.insert(path).second) refuse("lakh.join", "corpus.tsv: a path repeats");
        const std::string& fs = r[static_cast<std::size_t>(cFold)];
        if (fs.size() != 1 || fs[0] < '0' || fs[0] > '4') refuse("lakh.fold", "corpus.tsv: a fold is outside 0..4");
        const std::string& key = r[static_cast<std::size_t>(cArtist)];
        if (key.empty()) refuse("lakh.fold", "corpus.tsv: an artist key is empty");
        const auto [it, fresh] = artistFold.emplace(key, fs[0] - '0');
        if (!fresh && it->second != fs[0] - '0') refuse("lakh.fold", "corpus.tsv: one artist key has two folds");
        if (!table.rows.count(path)) refuse("lakh.join", "corpus.tsv and the table do not hold the same files");
    }
    if (table.rows.size() != paths.size()) refuse("lakh.join", "corpus.tsv and the table do not hold the same files");

    const std::string frozen = rulesFrozenPart(in.rules);
    if (sha256(frozen) != rulesPin) refuse("lakh.rules", "rules: sections 1-9 do not hash to the pinned value");

    // ---- labels
    std::map<std::string, std::string> t1, t2;
    std::set<std::string> minority, genres;
    parseCls(in.cd2c, t1, nullptr, &genres);
    parseCls(in.cd2, t2, &minority, nullptr);

    // artist keys numbered in byte order (cluster ids independent of row order)
    std::map<std::string, int> clusterOf;
    for (const auto& kv : artistFold) clusterOf.emplace(kv.first, 0);
    {
        int i = 0;
        for (auto& kv : clusterOf) kv.second = i++;
    }

    std::vector<File> all;
    all.reserve(corpus.rows.size());
    for (const auto& r : corpus.rows) {
        File f;
        f.path = r[static_cast<std::size_t>(cPath)];
        f.md5 = r[static_cast<std::size_t>(cMd5)];
        f.track = r[static_cast<std::size_t>(cTrack)];
        f.fold = r[static_cast<std::size_t>(cFold)][0] - '0';
        f.cluster = clusterOf[r[static_cast<std::size_t>(cArtist)]];
        if (cLead >= 0 && !parseNumber(r[static_cast<std::size_t>(cLead)], f.leadPitch))
            refuse("lakh.columns", "corpus.tsv: a lead_median_pitch cell is not a number");
        const TableRow& tr = table.rows.at(f.path);
        f.values = tr.ok ? &tr.values : nullptr;
        if (auto a = t1.find(f.track); a != t1.end()) {
            f.label = a->second;
            f.tier = 1;
        } else if (auto b = t2.find(f.track); b != t2.end()) {
            f.label = b->second;
            f.tier = 2;
        }
        all.push_back(std::move(f));
    }
    std::sort(all.begin(), all.end(), [](const File& a, const File& b) { return a.md5 != b.md5 ? a.md5 < b.md5 : a.path < b.path; });

    // T3: the artist's T1/T2 labels over every corpus file (research rule 2.4; FR-011)
    std::map<int, std::map<std::string, int>> artistLabels;
    for (const File& f : all)
        if (f.tier == 1 || f.tier == 2) ++artistLabels[f.cluster][f.label];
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
    for (File& f : all)
        if (f.tier == 0)
            if (auto a = artistMajority.find(f.cluster); a != artistMajority.end()) {
                f.label = a->second;
                f.tier = 3;
            }

    std::vector<const File*> kept;
    std::int64_t scoreFailed = 0;
    for (const File& f : all) {
        if (f.values) kept.push_back(&f);
        else ++scoreFailed;
    }

    Context cx;
    cx.metrics = table.metrics;
    cx.leadRule = in.leadRule ? Json(*in.leadRule) : Json(nullptr);
    cx.jobs = std::max(1, in.jobs);

    JsonObject doc;
    doc["schema"] = kSchema;
    doc["schema_version"] = 1;
    doc["interpretation"] =
        "Distributions of MIDI metrics over human-written Lakh transcriptions matched to the MSD. Not a quality measure.";
    {
        JsonObject r;
        r["file"] = "research-lakh.md";
        r["sha256"] = sha256(in.rules);
        r["frozen_sha256"] = sha256(frozen);
        r["sections"] = Json(JsonArray{Json("1"), Json("2"), Json("7"), Json("8"), Json("10")});
        doc["rules"] = Json(std::move(r));
    }
    {
        JsonObject i;
        i["corpus_sha256"] = sha256(in.corpus);
        i["selection_sha256"] = sha256(in.selection);
        i["table_sha256"] = sha256(in.table);
        i["rest_table_sha256"] = in.restTable ? Json(sha256(*in.restTable)) : Json(nullptr);
        i["cd2c_sha256"] = sha256(in.cd2c);
        i["cd2_sha256"] = sha256(in.cd2);
        i["lastfm_export_sha256"] = in.lastfm ? Json(sha256(*in.lastfm)) : Json(nullptr);
        doc["inputs"] = Json(std::move(i));
    }
    doc["scorer_sha256"] = table.scorer;
    doc["computed_utc"] = in.computedUtc;
    doc["quantile_rule"] = "hyndman_fan_7";
    doc["lead_rule"] = cx.leadRule;
    doc["attribution"] = attribution();
    {
        JsonObject b;
        b["resamples"] = kResamples;
        b["level"] = 0.95;
        b["unit"] = "artist_key (all files of a drawn artist); file for all_lakh_full";
        b["seed_rule"] = "first 8 bytes (big-endian) of sha256(\"3705:\" + population + \"|\" + metric id)";
        doc["bootstrap"] = Json(std::move(b));
    }
    Json sel = *selection;
    sel["score_failed"] = scoreFailed;
    doc["selection"] = sel;

    JsonArray metricList;
    for (const auto& m : cx.metrics) metricList.emplace_back(m);
    doc["metrics"] = Json(std::move(metricList));

    // ---- label counts over kept files
    {
        JsonObject l;
        JsonArray gl;
        for (const auto& g : genres) gl.emplace_back(g);
        l["cd2c_labels"] = Json(std::move(gl));
        std::array<std::int64_t, 4> byTier{};
        std::int64_t withMinority = 0, other = 0;
        for (const File* f : kept) {
            ++byTier[static_cast<std::size_t>(f->tier)];
            if (f->tier == 2 && minority.count(f->track)) ++withMinority;
            if (f->tier != 0 && !genres.count(f->label)) ++other;
        }
        l["T1"] = byTier[1];
        l["T2"] = byTier[2];
        l["T2_with_minority"] = withMinority;
        l["T3"] = byTier[3];
        l["unlabelled"] = byTier[0];
        l["label_not_in_cd2c"] = other;
        l["artist_keys"] = artistCount(kept);
        l["artist_keys_multi_label"] = multiLabel;
        doc["labels"] = Json(std::move(l));
    }

    // ---- genres
    JsonObject genreBlocks;
    for (const auto& g : genres) {
        std::array<std::vector<const File*>, 3> sets;
        for (const File* f : kept)
            if (f->tier != 0 && f->label == g)
                for (int s = f->tier - 1; s < 3; ++s) sets[static_cast<std::size_t>(s)].push_back(f);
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
        const bool eligible = status == "profile";
        const auto& pop = chosen >= 0 ? sets[static_cast<std::size_t>(chosen)] : sets[2];
        const std::string popName = "genre/" + g + "/" + (chosen >= 0 ? kTierSets[chosen] : "none");
        JsonObject o = chosen >= 0 ? populationBlock(cx, pop, popName, false) : JsonObject{};
        if (chosen < 0) {
            o["n"] = static_cast<std::int64_t>(pop.size());
            o["n_artists"] = artistCount(pop);
        }
        o["genre"] = g;
        o["status"] = status;
        o["eligible"] = eligible;
        o["thin"] = !eligible;
        o["tier"] = chosen >= 0 ? Json(kTierSets[chosen]) : Json(nullptr);
        o["expected_tier"] = expectedTier(g);
        o["quantile_rule"] = "hyndman_fan_7";
        o["computed_utc"] = in.computedUtc;
        JsonObject nb;
        for (int s = 0; s < 3; ++s) nb[kTierSets[s]] = static_cast<std::int64_t>(sets[static_cast<std::size_t>(s)].size());
        o["n_by_tierset"] = Json(std::move(nb));
        if (chosen > 0 && sets[0].size() >= kMinFiles) o["t1_only"] = Json(populationBlock(cx, sets[0], "genre/" + g + "/T1", false));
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
        JsonObject bt;
        std::array<std::int64_t, 4> byTier{};
        for (const File* f : kept) ++byTier[static_cast<std::size_t>(f->tier)];
        bt["T1"] = byTier[1];
        bt["T2"] = byTier[2];
        bt["T3"] = byTier[3];
        bt["unlabelled"] = byTier[0];
        a["by_tier"] = Json(std::move(bt));
        doc["all"] = Json(std::move(a));
    }

    // ---- all Lakh (stage 1 and stage 2 ok rows, no filter, no genre; file bootstrap)
    std::vector<File> restFiles;
    if (rest) {
        std::vector<const TableRow*> rows;
        for (const auto& kv : table.rows)
            if (kv.second.ok) rows.push_back(&kv.second);
        for (const auto& kv : rest->rows)
            if (kv.second.ok) rows.push_back(&kv.second);
        restFiles.resize(rows.size());
        // order: stage 1 then stage 2, each by file entry (std::map order), so input row order does not matter
        std::vector<const File*> full;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            restFiles[i].values = &rows[i]->values;
            full.push_back(&restFiles[i]);
        }
        JsonObject a = populationBlock(cx, full, "all_lakh_full", true);
        a["bootstrap_unit"] = "file";
        a["note"] = "stage 1 and stage 2 scored files, no filter and no genre";
        doc["all_lakh_full"] = Json(std::move(a));
    }

    // ---- Last.fm funk and industrial sets (descriptive only)
    if (in.lastfm) {
        std::set<std::string> tracks;
        for (const File* f : kept) tracks.insert(f->track);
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
            auto it = tags.find(f->track);
            if (it == tags.end() || it->second.size() < 3) continue;
            auto list = it->second;
            std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) {
                return a.first != b.first ? a.first > b.first : a.second < b.second;
            });
            const double strongest = list[0].first;
            bool inFunk = false, inInd = false;
            for (std::size_t i = 0; i < 3; ++i) {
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
            JsonObject labels, tiers;
            std::array<std::int64_t, 4> byTier{};
            for (const File* f : files) {
                const std::string key = f->tier == 0 ? std::string("unlabelled") : f->label;
                labels[key] = labels.count(key) ? Json(labels[key].asInt() + 1) : Json(std::int64_t{1});
                ++byTier[static_cast<std::size_t>(f->tier)];
            }
            tiers["T1"] = byTier[1];
            tiers["T2"] = byTier[2];
            tiers["T3"] = byTier[3];
            tiers["unlabelled"] = byTier[0];
            o["labels"] = Json(std::move(labels));
            o["tiers"] = Json(std::move(tiers));
            return Json(std::move(o));
        };
        JsonObject l;
        l["note"] = "research statistics only, strictly non-commercial (S1264)";
        l["rule"] = "tag value >= 0.5 x the track's strongest, tag among the track's top 3 (ties by tag text), >= 3 tags, "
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
    o["score_failed"] = doc["selection"]["score_failed"].asInt();
    return Json(std::move(o));
}

}  // namespace mgevidence::lakhstats
