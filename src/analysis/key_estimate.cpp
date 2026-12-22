// MG-736 (R6-177) the single key-estimate module (contract specs/736-*/contracts/key-estimate-api.md, reader-facing
// docs/lab/engineering/rounds/round6/contracts/key-estimate.md). The only place in src/ and include/ that holds key
// profile tables and the 24-key rotation; analysis::estimateKey is a wrapper over estimateKeyWith.
// Legacy fields: the histogram, the Pearson correlation and the argmax keep the exact operation order of the estimator
// before MG-736, so they are bit-identical to it (/fp:precise, no contraction; checked by core.r6_key_shipped_equivalence).
#include "midigenesis/analysis/key_estimate.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "midigenesis/theory/theory.h"

namespace mg::analysis {
namespace {

// Definitions section 12.1 (index 0 = tonic).
const std::array<double, 12> kKkMajor = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
const std::array<double, 12> kKkMinor = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
const std::array<double, 12> kTemperleyMajor = {5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0};
const std::array<double, 12> kTemperleyMinor = {5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0};

constexpr double kTieTolerance = 1e-9;  // definitions D7: absolute tolerance

bool pitchedTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

// Body identical to the estimator before MG-736 (src/analysis/analysis.cpp pearson).
double pearson(const std::vector<double>& a, const std::vector<double>& b) {
    std::size_t n = std::min(a.size(), b.size());
    if (n < 2) return 0;
    double ma = 0, mb = 0; for (std::size_t i = 0; i < n; ++i) { ma += a[i]; mb += b[i]; } ma /= double(n); mb /= double(n);
    double c = 0, va = 0, vb = 0;
    for (std::size_t i = 0; i < n; ++i) { c += (a[i] - ma) * (b[i] - mb); va += (a[i] - ma) * (a[i] - ma); vb += (b[i] - mb) * (b[i] - mb); }
    return (va <= 0 || vb <= 0) ? 0 : c / std::sqrt(va * vb);
}

KeySignature keyOf(int tonic, bool minor) { return KeySignature{tonic, minor ? "minor" : "major"}; }

Json keyJson(const KeySignature& k) {
    JsonObject o;
    o["mode"] = k.scale;
    o["tonic"] = k.tonic;
    return Json(std::move(o));
}

Status validate(const KeyOptions& o) {
    if (!std::isfinite(o.bassWeight) || o.bassWeight <= 0)
        return Status::fail("key.invalid_option", "bass_weight must be finite and > 0");
    if (!std::isfinite(o.finalRootBoost) || o.finalRootBoost <= 0)
        return Status::fail("key.invalid_option", "final_root_boost must be finite and > 0");
    return okStatus();
}

}  // namespace

const std::array<double, 12>& keyProfileValues(KeyProfile p, bool minor) {
    if (p == KeyProfile::Temperley) return minor ? kTemperleyMinor : kTemperleyMajor;
    return minor ? kKkMinor : kKkMajor;
}

KeyProfileInfo keyProfileInfo(KeyProfile p) {
    if (p == KeyProfile::Temperley)
        return {"temperley",
                "Temperley, D. (1999). What's key for key? The Krumhansl-Schmuckler key-finding algorithm reconsidered. "
                "Music Perception 17(1), 65-100",
                "10.2307/40285812", "Essentia (attributed to Temperley 1999); partitura (same values); 1999 table not read",
                "agreed_implementations"};
    return {"kk",
            "Krumhansl, C. L., & Kessler, E. J. (1982). Tracing the dynamic changes in perceived tonal organization in a "
            "spatial representation of musical keys. Psychological Review 89(4), 334-368",
            "10.1037/0033-295X.89.4.334", "music21, Essentia, partitura agree; 1982 table not read",
            "agreed_implementations"};
}

std::string keyModeName(KeyMode m) { return m == KeyMode::NotesOnly ? "notes_only" : "shipped"; }
std::string keyProfileName(KeyProfile p) { return p == KeyProfile::Temperley ? "temperley" : "kk"; }
std::string keyInputName(KeyInput i) { return i == KeyInput::Count ? "count" : "duration"; }

std::string keyNotEstimableText(const std::string& reason) {
    return reason == "flat_distribution" ? "cannot be estimated (flat pitch-class distribution)" : "cannot be estimated (no pitched note sounds)";
}

Result<KeyEstimateResult> estimateKeyWith(const Composition& c, const KeyOptions& o) {
    if (auto v = validate(o); !v.ok()) return v.error();
    KeyEstimateResult r;
    r.options = o;
    r.profileStatus = keyProfileInfo(o.profile).status;

    // Histogram (legacy operation order).
    std::vector<double> h(12, 0.0);
    for (const auto& t : c.tracks) {
        if (!pitchedTrack(t)) continue;
        double w = t.role == TrackRole::Bass ? o.bassWeight : 1.0;
        for (const auto& n : t.notes)
            h[static_cast<std::size_t>(theory::pc(n.pitch))] += o.input == KeyInput::Count ? w * 1.0 : w * double(n.duration);
    }
    if (o.mode == KeyMode::Shipped && !c.chords.empty()) {
        h[static_cast<std::size_t>(theory::pc(c.chords.back().root))] *= o.finalRootBoost;  // reads the chord map
        r.finalRootBoostApplied = true;
    }

    // The 24 keys in D7 order (tonic ascending, major before minor); legacy argmax over the same order.
    const auto& major = keyProfileValues(o.profile, false);
    const auto& minor = keyProfileValues(o.profile, true);
    std::vector<KeyScore> scores;
    scores.reserve(24);
    KeyScore legacy{keyOf(0, false), -2.0};
    for (int k = 0; k < 12; ++k)
        for (int mode = 0; mode < 2; ++mode) {
            std::vector<double> prof(12);
            for (int i = 0; i < 12; ++i) prof[static_cast<std::size_t>(i)] = (mode ? minor : major)[static_cast<std::size_t>((i - k + 12) % 12)];
            double s = pearson(h, prof);
            scores.push_back({keyOf(k, mode != 0), s});
            if (s > legacy.score) legacy = {keyOf(k, mode != 0), s};
        }

    // Undefined input (D7): sum 0 -> empty; 12 equal entries > 0 -> flat_distribution. Legacy keeps C major, 0.
    double sum = 0;
    bool allEqual = true;
    for (double x : h) {
        sum += x;
        allEqual = allEqual && x == h[0];
    }
    // (Every correlation is 0 there, so the legacy argmax is already C major, 0.)
    r.scores = scores;
    r.legacyKey = legacy.key;
    r.legacyScore = legacy.score;
    if (sum == 0.0 || allEqual) {
        r.defined = false;
        r.reason = sum == 0.0 ? "empty" : "flat_distribution";
        return r;
    }
    r.defined = true;

    double best = scores.front().score;
    for (const auto& s : scores) best = std::max(best, s.score);
    for (const auto& s : scores)
        if (std::fabs(best - s.score) <= kTieTolerance) r.tiedKeys.push_back(s.key);
    r.tied = r.tiedKeys.size() > 1;
    r.key = r.tiedKeys.front();
    for (const auto& s : scores)
        if (s.key == *r.key) r.score = s.score;

    // Runner-up: first in D7 order among the best-scoring keys other than `key`.
    std::optional<double> second;
    for (const auto& s : scores)
        if (!(s.key == *r.key) && (!second || s.score > *second)) second = s.score;
    if (second) {
        for (const auto& s : scores)
            if (!(s.key == *r.key) && std::fabs(*second - s.score) <= kTieTolerance) {
                r.runnerUp = s;
                break;
            }
        r.margin = r.tied ? 0.0 : *r.score - r.runnerUp->score;
    }
    return r;
}

Json toJson(const KeyEstimateResult& r) {
    JsonObject o;
    o["bass_weight"] = r.options.bassWeight;
    o["defined"] = r.defined;
    o["final_root_boost"] = r.options.mode == KeyMode::Shipped ? Json(r.options.finalRootBoost) : Json(nullptr);
    o["final_root_boost_applied"] = r.finalRootBoostApplied;
    o["input"] = keyInputName(r.options.input);
    o["key"] = r.key ? keyJson(*r.key) : Json(nullptr);
    o["legacy_key"] = keyJson(r.legacyKey);
    o["legacy_score"] = r.legacyScore;
    o["margin"] = r.margin ? Json(*r.margin) : Json(nullptr);
    o["match"] = "pearson";
    o["mode"] = keyModeName(r.options.mode);
    o["profile"] = keyProfileName(r.options.profile);
    o["profile_status"] = r.profileStatus;
    o["reason"] = r.reason;
    if (r.runnerUp) {
        JsonObject ru;
        ru["key"] = keyJson(r.runnerUp->key);
        ru["score"] = r.runnerUp->score;
        o["runner_up"] = Json(std::move(ru));
    } else {
        o["runner_up"] = Json(nullptr);
    }
    o["score"] = r.score ? Json(*r.score) : Json(nullptr);
    o["tied"] = r.tied;
    JsonArray tk;
    for (const auto& k : r.tiedKeys) tk.push_back(keyJson(k));
    o["tied_keys"] = Json(std::move(tk));
    return Json(std::move(o));
}

Result<KeyOptions> keyOptionsFromJson(const Json& j) {
    if (!j.isObject()) return Result<KeyOptions>::fail("key.unknown_option", "options must be a JSON object");
    KeyOptions o;
    for (const auto& [name, v] : j.asObject()) {
        const std::string s = v.isString() ? v.asString() : std::string();
        if (name == "mode") {
            if (s == "shipped") o.mode = KeyMode::Shipped;
            else if (s == "notes_only") o.mode = KeyMode::NotesOnly;
            else return Result<KeyOptions>::fail("key.unknown_option", "mode: unknown value");
        } else if (name == "profile") {
            if (s == "kk") o.profile = KeyProfile::Kk;
            else if (s == "temperley") o.profile = KeyProfile::Temperley;
            else return Result<KeyOptions>::fail("key.unknown_option", "profile: unknown value (kk or temperley; as is not implemented, MG-876)");
        } else if (name == "input") {
            if (s == "duration") o.input = KeyInput::Duration;
            else if (s == "count") o.input = KeyInput::Count;
            else return Result<KeyOptions>::fail("key.unknown_option", "input: unknown value");
        } else if (name == "match") {
            if (s != "pearson") return Result<KeyOptions>::fail("key.unknown_option", "match: only pearson");
        } else if (name == "bass_weight") {
            if (!v.isNumber()) return Result<KeyOptions>::fail("key.invalid_option", "bass_weight must be a number");
            o.bassWeight = v.asDouble();
        } else if (name == "final_root_boost") {
            if (!v.isNumber()) return Result<KeyOptions>::fail("key.invalid_option", "final_root_boost must be a number");
            o.finalRootBoost = v.asDouble();
        } else {
            return Result<KeyOptions>::fail("key.unknown_option", "unknown option " + name);
        }
    }
    if (auto st = validate(o); !st.ok()) return st.error();
    return o;
}

}  // namespace mg::analysis
