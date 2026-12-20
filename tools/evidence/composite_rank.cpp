// MG-1900: `mg_evidence composite-rank` (specs/1900-mg-1900-experiment-runner-mg-evidence-researcher-guard-part-3/
// contracts/cli.md). Ranks candidates by pairwise wins that no single metric can carry: X beats Y when the weight of the
// metrics on which X fits better exceeds Y's, and still does after the heaviest of X's metrics is taken away. A candidate
// that leads the plain composite only because one metric was pushed up is therefore not the winner. Per-term fit is the
// composite's own (analysis::termFit). Read-only: no file written, no network, no provider.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kPoolSchema = "mg.evidence.composite_candidates/1";
constexpr const char* kWeightsSchema = "mg.evidence.composite_weights/1";
constexpr double kEqual = 1e-9;

[[noreturn]] void refuse(const std::string& what, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.composite." + what, message);
}

mg::Json readJsonFile(const std::string& path, const char* what) {
    const auto bytes = readBytes(pathFromUtf8(path));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + path);
    std::string err;
    const auto j = parseJson(*bytes, &err);
    if (!j || !j->isObject()) refuse("input", std::string("the ") + what + " file is not a JSON object: " + path);
    return *j;
}

struct Candidate {
    std::string id;
    std::map<std::string, std::optional<double>> metrics;  // nullopt = unknown
};

std::vector<Candidate> readPool(const std::string& path) {
    const mg::Json doc = readJsonFile(path, "candidates");
    if (doc["schema"].asString() != kPoolSchema) refuse("input", std::string("the candidates schema must be ") + kPoolSchema);
    if (!doc["candidates"].isArray()) refuse("input", "`candidates` must be a list");
    const auto& list = doc["candidates"].asArray();
    if (list.size() < 2 || list.size() > 500)
        refuse("pool", "a pool holds 2 to 500 candidates (got " + std::to_string(list.size()) + ")");
    std::vector<Candidate> out;
    std::set<std::string> seen;
    for (const auto& c : list) {
        if (!c.isObject() || !c["id"].isString()) refuse("input", "every candidate needs a text `id`");
        Candidate k;
        k.id = c["id"].asString();
        if (k.id.empty() || k.id.size() > 200) refuse("input", "a candidate id has 1 to 200 characters");
        if (!seen.insert(k.id).second) refuse("input", "candidate id repeated: " + k.id);
        if (!c["metrics"].isObject()) refuse("input", "candidate " + k.id + ": `metrics` must be an object");
        for (const auto& [mid, v] : c["metrics"].asObject()) {
            if (v.isNull()) { k.metrics[mid] = std::nullopt; continue; }
            if (!v.isNumber()) refuse("input", "candidate " + k.id + ": metric " + mid + " must be a number or null");
            const double d = v.asDouble();
            if (!std::isfinite(d)) refuse("input", "candidate " + k.id + ": metric " + mid + " is not finite");
            k.metrics[mid] = d;
        }
        out.push_back(std::move(k));
    }
    return out;
}

mg::analysis::WeightProfile readProfile(const Args& a) {
    const auto name = a.value("profile");
    const auto file = a.value("weights");
    if (name.has_value() == file.has_value())
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "give exactly one of --profile NAME or --weights FILE");
    mg::analysis::WeightProfile p;
    if (name) {
        auto r = mg::analysis::weightProfileFor(*name);
        if (!r.ok()) refuse("profile", "profile " + *name + ": " + r.error().message + " (" + r.error().code + ")");
        p = r.value();
        if (mg::analysis::rangeProfile(p))  // range profiles weigh every term 1
            for (const auto& [id, side] : p.sides) p.weights[id] = 1.0;
    } else {
        const mg::Json doc = readJsonFile(*file, "weights");
        if (doc["schema"].asString() != kWeightsSchema) refuse("input", std::string("the weights schema must be ") + kWeightsSchema);
        if (!doc["weights"].isObject()) refuse("input", "`weights` must be an object");
        p.name = "weights-file";
        for (const auto& [id, w] : doc["weights"].asObject()) {
            if (!w.isNumber() || !std::isfinite(w.asDouble()) || w.asDouble() < 0) refuse("input", "weight of " + id + " must be a number >= 0");
            p.weights[id] = w.asDouble();
        }
        if (doc.contains("targets")) {
            if (!doc["targets"].isObject()) refuse("input", "`targets` must be an object");
            for (const auto& [id, t] : doc["targets"].asObject()) {
                if (!t.isNumber() || !std::isfinite(t.asDouble())) refuse("input", "target of " + id + " must be a finite number");
                p.targets[id] = t.asDouble();
            }
        }
    }
    int positive = 0;
    for (const auto& [id, w] : p.weights)
        if (w > 0) ++positive;
    if (positive < 2) refuse("profile", "a ranking robust to one metric needs at least two positive-weight metrics");
    return p;
}

// Does X beat Y? W+ (W-) = weight of metrics, known on both, where X (Y) fits better; w* = heaviest metric on X's side.
bool beats(const Candidate& x, const Candidate& y, const mg::analysis::WeightProfile& p) {
    double wPlus = 0, wMinus = 0, wStar = 0;
    for (const auto& [id, w] : p.weights) {
        if (w <= 0) continue;
        const auto ix = x.metrics.find(id), iy = y.metrics.find(id);
        if (ix == x.metrics.end() || iy == y.metrics.end() || !ix->second || !iy->second) continue;
        const double d = mg::analysis::termFit(p, id, *ix->second) - mg::analysis::termFit(p, id, *iy->second);
        if (std::abs(d) <= kEqual) continue;
        if (d > 0) {
            wPlus += w;
            wStar = std::max(wStar, w);
        } else {
            wMinus += w;
        }
    }
    return wPlus > wMinus + kEqual && wPlus - wStar > wMinus + kEqual;
}

mg::analysis::CompositeScore plainComposite(const Candidate& c, const mg::analysis::WeightProfile& p) {
    std::vector<mg::analysis::MetricResult> ms;
    for (const auto& [id, v] : c.metrics) {
        mg::analysis::MetricResult m{};
        m.id = id;
        m.unknown = !v.has_value();
        m.value = v.value_or(0.0);
        ms.push_back(m);
    }
    return mg::analysis::compositeScore(ms, p);
}

std::string fmt4(double v) {
    std::ostringstream o;
    o.setf(std::ios::fixed);
    o.precision(4);
    o << v;
    return o.str();
}

Outcome runRank(const Args& a) {
    const auto poolPath = a.value("candidates");
    if (!poolPath || poolPath->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--candidates is required");
    const mg::analysis::WeightProfile profile = readProfile(a);
    const std::vector<Candidate> pool = readPool(*poolPath);
    const std::size_t n = pool.size();

    std::vector<std::vector<std::string>> beaten(n);
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j)
            if (i != j && beats(pool[i], pool[j], profile)) beaten[i].push_back(pool[j].id);
    std::vector<mg::analysis::CompositeScore> comp;
    for (const auto& c : pool) comp.push_back(plainComposite(c, profile));

    std::vector<std::size_t> order(n);
    for (std::size_t i = 0; i < n; ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t l, std::size_t r) {
        if (beaten[l].size() != beaten[r].size()) return beaten[l].size() > beaten[r].size();
        return pool[l].id < pool[r].id;
    });
    // The candidate with the strictly highest plain composite, if any (a tie at the top means none).
    std::optional<std::size_t> compFirst;
    {
        double best = -1e300;
        for (const auto& c : comp) best = std::max(best, c.score);
        std::vector<std::size_t> top;
        for (std::size_t i = 0; i < n; ++i)
            if (std::abs(comp[i].score - best) <= kEqual) top.push_back(i);
        compFirst = top.size() == 1 ? std::optional<std::size_t>(top[0]) : std::nullopt;
    }
    const std::size_t topStanding = beaten[order[0]].size();
    std::vector<std::string> tied;
    for (const auto i : order)
        if (beaten[i].size() == topStanding) tied.push_back(pool[i].id);
    const std::optional<std::string> winner = tied.size() == 1 ? std::optional<std::string>(tied[0]) : std::nullopt;

    mg::JsonArray rows, orderIds;
    std::string text;
    std::size_t rank = 0, prevStanding = static_cast<std::size_t>(-1);
    for (std::size_t k = 0; k < n; ++k) {
        const std::size_t i = order[k];
        if (beaten[i].size() != prevStanding) rank = k + 1, prevStanding = beaten[i].size();
        mg::Json row = mg::Json::object();
        row["id"] = pool[i].id;
        row["rank"] = static_cast<std::int64_t>(rank);
        row["standing"] = static_cast<std::int64_t>(beaten[i].size());
        mg::JsonArray b;
        for (const auto& id : beaten[i]) b.push_back(mg::Json(id));
        std::sort(b.begin(), b.end(), [](const mg::Json& l, const mg::Json& r) { return l.asString() < r.asString(); });
        row["beats"] = mg::Json(std::move(b));
        row["composite"] = comp[i].score;
        row["coverage"] = comp[i].coverage;
        row["composite_first_not_winner"] = compFirst && *compFirst == i && (!winner || *winner != pool[i].id);
        rows.push_back(row);
        orderIds.push_back(mg::Json(pool[i].id));
        text += std::to_string(rank) + " " + pool[i].id + " standing=" + std::to_string(beaten[i].size()) +
                " composite=" + fmt4(comp[i].score) + "\n";
    }
    mg::Json r = mg::Json::object();
    mg::Json prof = mg::Json::object();
    prof["name"] = profile.name;
    std::int64_t terms = 0;
    for (const auto& [id, w] : profile.weights)
        if (w > 0) ++terms;
    prof["terms"] = terms;
    r["profile"] = prof;
    r["rule"] = "X beats Y when the weight of the metrics where X fits better exceeds Y's, also after removing X's heaviest "
                "such metric; standing = number of candidates beaten; the winner is the single top standing";
    r["candidates"] = mg::Json(std::move(rows));
    r["order"] = mg::Json(std::move(orderIds));
    r["winner"] = winner ? mg::Json(*winner) : mg::Json();
    mg::JsonArray tiedJ;
    if (!winner)
        for (const auto& id : tied) tiedJ.push_back(mg::Json(id));
    r["tied"] = mg::Json(std::move(tiedJ));
    r["composite_first"] = compFirst ? mg::Json(pool[*compFirst].id) : mg::Json();
    if (winner) text += "winner: " + *winner + "\n";
    else {
        text += "winner: none (tie:";
        for (std::size_t k = 0; k < tied.size(); ++k) text += (k ? ", " : " ") + tied[k];
        text += ")\n";
    }
    Outcome o = Outcome::ok(r);
    o.text = text;
    return o;
}

}  // namespace

Command compositeRankCommand() {
    Command c;
    c.name = "composite-rank";
    c.summary = "rank candidates so that no single inflated metric can carry a win (MG-1900)";
    c.schema = "mg.evidence.composite_rank/1";
    c.usage = "--candidates FILE (--profile NAME | --weights FILE) [--json]";
    c.valueOptions = {"candidates", "profile", "weights"};
    c.run = runRank;
    return c;
}

}  // namespace mgevidence
