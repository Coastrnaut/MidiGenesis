// MG-285 human evaluation study: forms, rating data, preregistered analysis, synthetic data and power simulation.
// No study has been run; see include/midigenesis/analysis/human_study.h. Pure C++20, no Qt, no network.
#include "midigenesis/analysis/human_study.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>

#include "midigenesis/core/random.h"

namespace mg::study {

namespace {

constexpr const char* kFormHeader = "rater,position,code,file,prompt,R1,R2,X1,X2,X3,X4,X5";
constexpr const char* kUsabilityHeader = "usability,U1,U2,U3,U4,U5";

std::string csvField(const std::string& s) {
    if (s.find_first_of(",\"\n\r") == std::string::npos) return s;
    std::string o = "\"";
    for (char c : s) { if (c == '"') o += '"'; o += c; }
    return o + "\"";
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
            else if (c == '"') quoted = false;
            else cur += c;
        } else if (c == '"') quoted = true;
        else if (c == ',') { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : text) {
        if (c == '\n') { if (!cur.empty() && cur.back() == '\r') cur.pop_back(); out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    if (!cur.empty()) { if (cur.back() == '\r') cur.pop_back(); out.push_back(cur); }
    return out;
}

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(" \t") - b + 1);
}

std::optional<int> ratingCell(const std::string& cell) {
    if (cell.size() != 1 || cell[0] < '1' || cell[0] > '7') return std::nullopt;
    return cell[0] - '0';
}

std::string fmt(double v, int digits = 6) {
    if (!std::isfinite(v)) return "nan";
    std::ostringstream o;
    o.setf(std::ios::fixed);
    o.precision(digits);
    o << v;
    std::string s = o.str();
    return s == "-0.000000" ? "0.000000" : s;
}

// Rounds through a fixed decimal string so reports are byte-stable across builds.
Json num(double v, int digits = 6) {
    if (!std::isfinite(v)) return Json(nullptr);
    return Json(std::stod(fmt(v, digits)));
}

// p-values keep 6 significant digits (tiny p must not print as 0).
Json numP(double v) {
    if (!std::isfinite(v)) return Json(nullptr);
    char b[64];
    std::snprintf(b, sizeof b, "%.6g", v);
    return Json(std::strtod(b, nullptr));
}

std::string pairKey(const std::string& prompt, std::uint64_t seed) { return prompt + "#" + std::to_string(seed); }

}  // namespace

std::string scaleRoleName(ScaleRole r) {
    switch (r) {
        case ScaleRole::Primary: return "primary";
        case ScaleRole::Secondary: return "secondary";
        case ScaleRole::Exploratory: return "exploratory";
        case ScaleRole::Usability: return "usability";
    }
    return "exploratory";
}

const std::vector<StudyScale>& studyScales() {
    static const std::vector<StudyScale> s = [] {
        std::vector<StudyScale> v;
        const auto& pre = blind::preregisteredScales();   // R1, R2 verbatim from preregistration v1
        v.push_back({pre[0].id, pre[0].question, 7, ScaleRole::Primary, "O6", "coherence"});
        v.push_back({pre[1].id, pre[1].question, 7, ScaleRole::Secondary, "O7", "description match"});
        v.push_back({"X1", "How memorable and well shaped is the melody?", 7, ScaleRole::Exploratory, "O8", "melody"});
        v.push_back({"X2", "How strongly does the rhythm make you want to move with it?", 7, ScaleRole::Exploratory, "O9", "groove"});
        v.push_back({"X3", "How clearly does this piece express a mood or feeling?", 7, ScaleRole::Exploratory, "O10", "emotion"});
        v.push_back({"X4", "How well do the instruments and parts fit together?", 7, ScaleRole::Exploratory, "O11", "arrangement"});
        v.push_back({"X5", "How much do you like this piece overall?", 7, ScaleRole::Exploratory, "O12", "overall"});
        v.push_back({"U1", "How easy was it to describe the music you wanted?", 7, ScaleRole::Usability, "", "usability"});
        v.push_back({"U2", "How well did the result follow your description?", 7, ScaleRole::Usability, "", "usability"});
        v.push_back({"U3", "How easy was it to change or refine a result?", 7, ScaleRole::Usability, "", "usability"});
        v.push_back({"U4", "How easy was it to understand what the application was doing?", 7, ScaleRole::Usability, "", "usability"});
        v.push_back({"U5", "How likely are you to use the application again for this kind of task?", 7, ScaleRole::Usability, "", "usability"});
        return v;
    }();
    return s;
}

const std::vector<StudyScale>& stimulusScales() {
    static const std::vector<StudyScale> s(studyScales().begin(), studyScales().begin() + 7);
    return s;
}

const std::vector<StudyScale>& usabilityScales() {
    static const std::vector<StudyScale> s(studyScales().begin() + 7, studyScales().end());
    return s;
}

const StudyScale* findScale(const std::string& id) {
    for (const auto& s : studyScales()) if (s.id == id) return &s;
    return nullptr;
}

// ---------------- forms ----------------

std::string extendedFormCsv(const blind::StudyPackage& p, const std::string& rater) {
    std::ostringstream o;
    o << "# MidiGenesis human evaluation form (MG-285); study " << p.design.studyId << "; rater slot " << rater << "\n";
    o << "# provenance: owner-run\n";
    o << "# consent:\n";
    o << "# Write yes after the consent word above only when the volunteer has read the information sheet and agreed.\n";
    o << "# Do not write names or any other personal information anywhere in this form.\n";
    for (const auto& s : stimulusScales())
        o << "# " << s.id << " (" << scaleRoleName(s.role) << "): " << s.question << " (1 = not at all, 7 = completely)\n";
    for (const auto& s : usabilityScales())
        o << "# " << s.id << " (usability, once per session): " << s.question << " (1 = not at all, 7 = completely; na = did not use the application)\n";
    o << kFormHeader << "\n";
    for (const auto& r : p.schedules) {
        if (r.rater != rater) continue;
        for (const auto& t : r.trials)
            o << rater << ',' << t.position << ',' << t.code << ",stimuli/" << t.code << ".wav," << csvField(t.promptText) << ",,,,,,,\n";
    }
    o << kUsabilityHeader << "\n" << rater << ",,,,,\n";
    return o.str();
}

Result<StudyResponses> parseExtendedForm(const blind::StudyPackage& p, const std::string& rater, const std::string& csv) {
    using R = Result<StudyResponses>;
    auto bad = [&](const std::string& m) { return R::fail("study.bad_form", "form of rater slot " + rater + ": " + m); };
    const auto ls = lines(csv);
    std::string consent;
    bool consentLine = false;
    for (const auto& l : ls)
        if (l.rfind("# consent:", 0) == 0) { consent = trim(l.substr(10)); consentLine = true; }
    if (!consentLine || consent != "yes")
        return R::fail("study.no_consent", "form of rater slot " + rater + ": consent line is not 'yes'; the form is not used");
    const blind::RaterSchedule* sch = nullptr;
    for (const auto& r : p.schedules) if (r.rater == rater) sch = &r;
    if (!sch) return bad("unknown rater slot");
    StudyResponses rs;
    rs.rater = rater;
    rs.consent = true;
    enum class Part { Preamble, Stimuli, Usability, Done } part = Part::Preamble;
    std::set<std::string> seen;
    for (const auto& line : ls) {
        if (line.empty()) continue;
        if (line[0] == '#') {
            const std::string tag = "# provenance: ";
            if (line.rfind(tag, 0) == 0) rs.provenance = trim(line.substr(tag.size()));
            continue;
        }
        if (part == Part::Preamble) {
            if (line != kFormHeader) return bad("unexpected header");
            part = Part::Stimuli;
            continue;
        }
        if (part == Part::Stimuli && line == kUsabilityHeader) { part = Part::Usability; continue; }
        const auto f = splitCsvLine(line);
        if (part == Part::Stimuli) {
            if (f.size() != 12) return bad("row needs 12 fields");
            if (f[0] != rater) return bad("row belongs to rater '" + f[0] + "'");
            StimulusRating r;
            r.code = f[2];
            try { r.position = std::stoi(f[1]); } catch (...) { return bad("bad position"); }
            const blind::TrialEntry* t = nullptr;
            for (const auto& e : sch->trials) if (e.code == r.code) t = &e;
            if (!t || t->position != r.position) return bad("code '" + r.code + "' is not at position " + f[1] + " of this schedule");
            if (!seen.insert(r.code).second) return bad("code '" + r.code + "' rated twice");
            for (std::size_t k = 0; k < 7; ++k) {
                auto v = ratingCell(f[5 + k]);
                if (!v) return bad("rating '" + f[5 + k] + "' for " + r.code + " must be an integer 1..7");
                r.scores[stimulusScales()[k].id] = *v;
            }
            rs.ratings.push_back(r);
        } else if (part == Part::Usability) {
            if (f.size() != 6 || f[0] != rater) return bad("usability row needs the rater slot and 5 answers");
            for (std::size_t k = 0; k < 5; ++k) {
                if (f[1 + k] == "na") continue;
                auto v = ratingCell(f[1 + k]);
                if (!v) return bad("usability answer '" + f[1 + k] + "' must be 1..7 or na");
                rs.usability[usabilityScales()[k].id] = *v;
            }
            part = Part::Done;
        } else {
            return bad("unexpected line after the usability row");
        }
    }
    if (part == Part::Preamble) return bad("missing header");
    if (part != Part::Done) return bad("missing usability row");
    if (rs.provenance != "owner-run" && rs.provenance != "synthetic-test") return bad("provenance must be 'owner-run' or 'synthetic-test'");
    if (seen.size() != sch->trials.size()) return bad(std::to_string(sch->trials.size() - seen.size()) + " stimuli are not rated");
    return rs;
}

// ---------------- rating data ----------------

bool isHumanEvidence(const RatingData& d) { return d.provenance == "owner-run" && !d.records.empty(); }

Result<RatingData> ratingData(const blind::StudyPackage& p, const std::vector<StudyResponses>& responses) {
    using R = Result<RatingData>;
    std::map<std::string, const StudyResponses*> byRater;
    for (const auto& rs : responses)
        if (!byRater.emplace(rs.rater, &rs).second) return R::fail("study.duplicate_rater", "two forms for rater slot " + rs.rater);
    for (const auto& [rater, rs] : byRater)
        if (!rs->consent) return R::fail("study.no_consent", "rater slot " + rater + " has no recorded consent");
    for (const auto& sch : p.schedules) {
        auto it = byRater.find(sch.rater);
        if (it == byRater.end() || it->second->ratings.size() != sch.trials.size())
            return R::fail("study.not_locked", "rater slot " + sch.rater + " has no complete, consented form; the key stays sealed");
    }
    if (byRater.size() != p.schedules.size()) return R::fail("study.not_locked", "forms for rater slots outside the package");
    std::map<std::string, const blind::PreparedStimulus*> byCode;
    for (const auto& s : p.stimuli) byCode[s.code] = &s;
    RatingData d;
    std::set<std::string> provs;
    for (const auto& [rater, rs] : byRater) {
        provs.insert(rs->provenance);
        for (const auto& r : rs->ratings) {
            auto it = byCode.find(r.code);
            if (it == byCode.end()) return R::fail("study.not_locked", "unknown stimulus code " + r.code);
            d.records.push_back({rater, it->second->arm, it->second->promptId, it->second->seed, r.scores});
        }
        if (!rs->usability.empty()) d.usability[rater] = rs->usability;
    }
    d.provenance = provs.size() == 1 ? *provs.begin() : "mixed";
    return d;
}

Json ratingDataToJson(const RatingData& d) {
    Json j = Json::object();
    j["schema"] = kRatingsSchema;
    j["version"] = kFormatVersion;
    j["provenance"] = d.provenance;
    j["human_evidence"] = isHumanEvidence(d);
    Json recs = Json::array();
    for (const auto& r : d.records) {
        Json o = Json::object();
        o["rater"] = r.rater;
        o["arm"] = r.arm;
        o["prompt"] = r.promptId;
        o["seed"] = static_cast<std::int64_t>(r.seed);
        Json sc = Json::object();
        for (const auto& [k, v] : r.scores) sc[k] = v;
        o["scores"] = sc;
        recs.push(o);
    }
    j["records"] = recs;
    Json us = Json::object();
    for (const auto& [rater, items] : d.usability) {
        Json o = Json::object();
        for (const auto& [k, v] : items) o[k] = v;
        us[rater] = o;
    }
    j["usability"] = us;
    return j;
}

Result<RatingData> ratingDataFromJson(const Json& j) {
    using R = Result<RatingData>;
    auto bad = [](const std::string& m) { return R::fail("study.bad_data", m); };
    if (!j.isObject() || j["schema"].asString() != kRatingsSchema || j["version"].asInt() != kFormatVersion) return bad("not a midigenesis.study-ratings v1 document");
    RatingData d;
    d.provenance = j["provenance"].asString();
    if (d.provenance != "owner-run" && d.provenance != "synthetic-test" && d.provenance != "mixed") return bad("provenance must be owner-run, synthetic-test or mixed");
    if (!j["records"].isArray()) return bad("records must be an array");
    for (const auto& r : j["records"].asArray()) {
        RatingRecord rec;
        rec.rater = r["rater"].asString();
        rec.arm = r["arm"].asString();
        rec.promptId = r["prompt"].asString();
        if (rec.rater.empty() || rec.arm.empty() || rec.promptId.empty() || !r["seed"].isInt() || r["seed"].asInt() < 0) return bad("record needs rater, arm, prompt and a non-negative seed");
        rec.seed = static_cast<std::uint64_t>(r["seed"].asInt());
        if (!r["scores"].isObject()) return bad("record scores must be an object");
        for (const auto& [k, v] : r["scores"].asObject()) {
            const auto* s = findScale(k);
            if (!s || s->role == ScaleRole::Usability || !v.isInt() || v.asInt() < 1 || v.asInt() > 7) return bad("score " + k + " must be a stimulus scale rated 1..7");
            rec.scores[k] = static_cast<int>(v.asInt());
        }
        d.records.push_back(rec);
    }
    if (j.contains("usability")) {
        if (!j["usability"].isObject()) return bad("usability must be an object");
        for (const auto& [rater, items] : j["usability"].asObject()) {
            if (!items.isObject()) return bad("usability entry must be an object");
            for (const auto& [k, v] : items.asObject()) {
                const auto* s = findScale(k);
                if (!s || s->role != ScaleRole::Usability || !v.isInt() || v.asInt() < 1 || v.asInt() > 7) return bad("usability item " + k + " must be U1..U5 rated 1..7");
                d.usability[rater][k] = static_cast<int>(v.asInt());
            }
        }
    }
    return d;
}

// ---------------- analysis ----------------

std::string combinationName(Combination c) { return c == Combination::Mean ? "mean" : "median"; }

const std::vector<Comparison>& preregisteredComparisons() {
    static const std::vector<Comparison> c = {{"A1 vs A0", "A1", "A0"}, {"A2 vs A1", "A2", "A1"}, {"A3 vs A1", "A3", "A1"}, {"A4 vs A1", "A4", "A1"}};
    return c;
}

Status validatePlan(const AnalysisPlan& p) {
    auto bad = [](const std::string& m) { return Status::fail("study.bad_plan", m); };
    if (p.comparisons.empty()) return bad("no comparisons");
    for (const auto& c : p.comparisons)
        if (c.id.empty() || c.treatment.empty() || c.reference.empty() || c.treatment == c.reference) return bad("comparison needs an id and two different arms");
    if (p.scales.empty()) return bad("no scales");
    for (const auto& s : p.scales) {
        const auto* x = findScale(s);
        if (!x || x->role == ScaleRole::Usability) return bad("unknown stimulus scale " + s);
    }
    if (!(p.alpha > 0 && p.alpha < 1)) return bad("alpha must be in (0, 1)");
    if (p.resamples < 1 || p.resamples > 1000000) return bad("resamples must be 1..1000000");
    return okStatus();
}

namespace {

// Combined value per (arm, prompt#seed) for one scale.
std::map<std::string, std::map<std::string, double>> combine(const RatingData& d, const std::string& scale, Combination how) {
    std::map<std::string, std::map<std::string, std::vector<double>>> vals;
    for (const auto& r : d.records) {
        auto it = r.scores.find(scale);
        if (it != r.scores.end()) vals[r.arm][pairKey(r.promptId, r.seed)].push_back(it->second);
    }
    std::map<std::string, std::map<std::string, double>> out;
    for (const auto& [arm, byKey] : vals)
        for (const auto& [k, v] : byKey) out[arm][k] = how == Combination::Mean ? stats::mean(v) : stats::median(v);
    return out;
}

struct Paired { std::vector<double> diffs; int excluded = 0; };
Paired pairUp(const std::map<std::string, std::map<std::string, double>>& c, const Comparison& cmp) {
    Paired p;
    auto t = c.find(cmp.treatment), r = c.find(cmp.reference);
    std::set<std::string> keys;
    if (t != c.end()) for (const auto& [k, v] : t->second) keys.insert(k);
    if (r != c.end()) for (const auto& [k, v] : r->second) keys.insert(k);
    for (const auto& k : keys) {
        const bool ht = t != c.end() && t->second.count(k), hr = r != c.end() && r->second.count(k);
        if (ht && hr) p.diffs.push_back(t->second.at(k) - r->second.at(k));
        else ++p.excluded;
    }
    return p;
}

}  // namespace

Result<StudyReport> analyze(const RatingData& d, const AnalysisPlan& plan) {
    using R = Result<StudyReport>;
    if (auto st = validatePlan(plan); !st) return R::fail(st.error().code, st.error().message);
    if (d.records.empty()) return R::fail("study.bad_data", "no rating records");
    StudyReport rep;
    rep.plan = plan;
    rep.provenance = d.provenance;
    rep.humanEvidence = isHumanEvidence(d);
    rep.label = rep.humanEvidence ? kOwnerRunLabel : (d.provenance == "synthetic-test" ? kSyntheticLabel : kMixedLabel);
    std::set<std::string> raters, stimuli, arms;
    for (const auto& r : d.records) { raters.insert(r.rater); stimuli.insert(r.arm + "|" + pairKey(r.promptId, r.seed)); arms.insert(r.arm); }
    rep.raters = static_cast<int>(raters.size());
    rep.records = static_cast<int>(d.records.size());
    rep.stimuli = static_cast<int>(stimuli.size());

    int smallest = -1;
    for (const auto& cmp : plan.comparisons) {
        for (const auto& scaleId : plan.scales) {
            const auto* sc = findScale(scaleId);
            ComparisonResult res;
            res.comparison = cmp.id;
            res.scale = scaleId;
            res.outcome = sc->outcome;
            res.role = scaleRoleName(sc->role);
            res.inFamily = sc->role == ScaleRole::Primary;
            if (!arms.count(cmp.treatment) || !arms.count(cmp.reference)) {
                res.note = "not run: arm " + std::string(!arms.count(cmp.treatment) ? cmp.treatment : cmp.reference) + " has no ratings";
                rep.results.push_back(res);
                continue;
            }
            const auto mean = combine(d, scaleId, plan.combination);
            const auto med = combine(d, scaleId, plan.combination == Combination::Mean ? Combination::Median : Combination::Mean);
            const auto p = pairUp(mean, cmp);
            res.pairs = static_cast<int>(p.diffs.size());
            res.excluded = p.excluded;
            if (p.diffs.empty()) {
                res.note = "not run: no complete (prompt, seed) pair";
                rep.results.push_back(res);
                continue;
            }
            res.run = true;
            res.meanDifference = stats::mean(p.diffs);
            res.test = stats::wilcoxonSignedRank(p.diffs);
            res.r = stats::rankBiserial(res.test);
            res.ci = stats::bootstrapRankBiserial(p.diffs, plan.resamples, plan.seed);
            const auto pm = pairUp(med, cmp);
            const auto sm = stats::wilcoxonSignedRank(pm.diffs);
            res.medianSensitivityP = sm.pTwoSided;
            res.medianSensitivityR = stats::rankBiserial(sm);
            if (res.test.n == 0) res.note = "no non-zero differences";
            else if (res.test.exact && res.test.minAttainableP > plan.alpha) res.note = "too few non-zero pairs: the smallest attainable p exceeds alpha";
            if (smallest < 0 || res.pairs < smallest) smallest = res.pairs;
            rep.results.push_back(res);
        }
    }

    // Holm family
    std::vector<stats::FamilyCell> cells;
    if (plan.preregisteredFamily) {
        rep.familyDescription = "preregistered primary family: O1, O3 (metric, supplied by the benchmark or not run) and O6 (R1) x four comparisons; not-run cells count as p = 1";
        for (const char* o : {"O1", "O3", "O6"})
            for (const auto& cmp : preregisteredComparisons()) {
                stats::FamilyCell c;
                c.id = std::string(o) + ":" + cmp.id;
                if (std::string(o) == "O6") {
                    for (const auto& r : rep.results) if (r.scale == "R1" && r.comparison == cmp.id && r.run) c.p = r.test.pTwoSided;
                } else {
                    for (const auto& m : plan.metricCells) if (m.id == c.id) c.p = m.p;
                }
                cells.push_back(c);
            }
    } else {
        rep.familyDescription = "declared family: the O6 (R1) cells of this analysis only (not the full preregistered family)";
        for (const auto& r : rep.results)
            if (r.inFamily) { stats::FamilyCell c; c.id = "O6:" + r.comparison; if (r.run) c.p = r.test.pTwoSided; cells.push_back(c); }
    }
    rep.family = stats::holm(cells, plan.alpha);
    for (auto& r : rep.results) {
        if (!r.inFamily) continue;
        for (const auto& h : rep.family)
            if (h.id == "O6:" + r.comparison) { r.holmAdjustedP = h.adjustedP; r.holmRejected = h.rejected; }
    }

    // usability (descriptive only)
    for (const auto& s : usabilityScales()) {
        UsabilitySummary u;
        u.item = s.id;
        std::vector<double> v;
        for (const auto& [rater, items] : d.usability) { auto it = items.find(s.id); if (it != items.end()) v.push_back(it->second); }
        u.n = static_cast<int>(v.size());
        u.notApplicable = rep.raters - u.n;
        if (!v.empty()) { u.median = stats::median(v); u.mean = stats::mean(v); }
        if (!d.usability.empty()) rep.usability.push_back(u);
    }

    auto& L = rep.limitations;
    if (!rep.humanEvidence) L.push_back(rep.label + ": these numbers say nothing about listeners");
    L.push_back(std::to_string(rep.raters) + " rater(s), " + std::to_string(rep.stimuli) + " stimuli; smallest analysed comparison has " +
                std::to_string(std::max(smallest, 0)) + " (prompt, seed) pairs");
    L.push_back("ratings are ordinal; combining raters by the " + combinationName(plan.combination) +
                " treats them as interval values (preregistration v2 rule); the other combination is reported as a sensitivity check");
    L.push_back("p-values are exact conditional on the observed tied ranks (normal approximation only above " + std::to_string(stats::kExactLimit) + " non-zero pairs)");
    L.push_back("confidence intervals are percentile bootstrap intervals over (prompt, seed) pairs; raters are not resampled, so rater-sampling uncertainty is not included");
    L.push_back("R2 and X1..X5 are secondary or exploratory and are not used for claims; usability answers are descriptive only");
    L.push_back("raters and prompts are not a random sample of listeners or music; results do not generalise beyond the study");
    return rep;
}

Json reportToJson(const StudyReport& r) {
    Json j = Json::object();
    j["schema"] = kReportSchema;
    j["version"] = kFormatVersion;
    j["preregistration_version"] = kPreregistrationVersion;
    j["provenance"] = r.provenance;
    j["human_evidence"] = r.humanEvidence;
    j["label"] = r.label;
    j["raters"] = r.raters;
    j["records"] = r.records;
    j["stimuli"] = r.stimuli;
    Json plan = Json::object();
    plan["alpha"] = r.plan.alpha;
    plan["resamples"] = r.plan.resamples;
    plan["seed"] = static_cast<std::int64_t>(r.plan.seed);
    plan["combination"] = combinationName(r.plan.combination);
    plan["test"] = "Wilcoxon signed-rank, zeros dropped, mid-ranks, exact two-sided p";
    plan["effect_size"] = "matched-pairs rank-biserial r = (W+ - W-) / (W+ + W-)";
    plan["interval"] = "percentile bootstrap over pairs, Hyndman-Fan definition 7";
    plan["family"] = r.familyDescription;
    j["plan"] = plan;
    Json res = Json::array();
    for (const auto& c : r.results) {
        Json o = Json::object();
        o["comparison"] = c.comparison;
        o["scale"] = c.scale;
        o["outcome"] = c.outcome;
        o["role"] = c.role;
        o["run"] = c.run;
        o["note"] = c.note;
        o["pairs"] = c.pairs;
        o["excluded_pairs"] = c.excluded;
        if (c.run) {
            o["mean_difference"] = num(c.meanDifference);
            o["zeros"] = c.test.zeros;
            o["n_nonzero"] = c.test.n;
            o["w_plus"] = num(c.test.wPlus, 1);
            o["w_minus"] = num(c.test.wMinus, 1);
            o["p"] = numP(c.test.pTwoSided);
            o["exact"] = c.test.exact;
            o["rank_biserial"] = num(c.r);
            o["ci95"] = Json(JsonArray{num(c.ci.low), num(c.ci.high)});
            o["degenerate_resamples"] = c.ci.degenerate;
            o["sensitivity_other_combination"] = Json(JsonObject{{"p", numP(c.medianSensitivityP)}, {"rank_biserial", num(c.medianSensitivityR)}});
        }
        if (c.inFamily) {
            o["holm_adjusted_p"] = numP(c.holmAdjustedP);
            o["holm_rejected"] = c.holmRejected;
        }
        res.push(o);
    }
    j["results"] = res;
    Json fam = Json::array();
    for (const auto& h : r.family) {
        Json o = Json::object();
        o["cell"] = h.id;
        o["run"] = h.run;
        o["p"] = numP(h.p);
        o["adjusted_p"] = numP(h.adjustedP);
        o["rejected"] = h.rejected;
        fam.push(o);
    }
    j["holm_family"] = fam;
    Json us = Json::array();
    for (const auto& u : r.usability) {
        Json o = Json::object();
        o["item"] = u.item;
        o["n"] = u.n;
        o["not_applicable"] = u.notApplicable;
        o["median"] = num(u.median, 3);
        o["mean"] = num(u.mean, 3);
        us.push(o);
    }
    j["usability"] = us;
    Json lim = Json::array();
    for (const auto& l : r.limitations) lim.push(l);
    j["limitations"] = lim;
    return j;
}

// ---------------- synthetic data and power ----------------

RatingData synthesize(const SyntheticSpec& s) {
    RatingData d;
    d.provenance = "synthetic-test";
    RandomStream rng(s.seed);
    std::vector<double> bias(static_cast<std::size_t>(std::max(s.raters, 0)));
    for (auto& b : bias) b = rng.gaussian(0.0, s.raterBiasSd);
    char id[16];
    for (int p = 0; p < s.prompts; ++p) {
        std::snprintf(id, sizeof id, "S%03d", p + 1);
        for (auto seed : s.seeds) {
            const double pairEffect = rng.gaussian(0.0, s.pairSd);
            for (const auto& arm : s.arms) {
                auto sh = s.armShift.find(arm);
                const double shift = sh == s.armShift.end() ? 0.0 : sh->second;
                std::map<std::string, double> stimEffect;
                for (const auto& sc : stimulusScales()) stimEffect[sc.id] = rng.gaussian(0.0, s.stimulusSd);
                for (int r = 0; r < s.raters; ++r) {
                    char rid[16];
                    std::snprintf(rid, sizeof rid, "R%03d", r + 1);
                    RatingRecord rec{rid, arm, id, seed, {}};
                    for (const auto& sc : stimulusScales()) {
                        const double v = s.base + shift + pairEffect + stimEffect[sc.id] + bias[static_cast<std::size_t>(r)] + rng.gaussian(0.0, s.noiseSd);
                        rec.scores[sc.id] = std::clamp(static_cast<int>(std::lround(v)), 1, 7);
                    }
                    d.records.push_back(rec);
                }
            }
        }
    }
    if (s.usability)
        for (int r = 0; r < s.raters; ++r) {
            char rid[16];
            std::snprintf(rid, sizeof rid, "R%03d", r + 1);
            for (const auto& u : usabilityScales())
                if (!rng.chance(0.2)) d.usability[rid][u.id] = std::clamp(static_cast<int>(std::lround(rng.gaussian(4.5, 1.2))), 1, 7);
        }
    return d;
}

PowerResult simulatePower(const PowerAssumptions& a) {
    PowerResult out;
    out.replications = std::max(a.replications, 1);
    RandomStream rng(a.seed);
    int hits = 0;
    const int raters = std::max(a.raters, 1);
    for (int k = 0; k < out.replications; ++k) {
        std::vector<double> bias(static_cast<std::size_t>(raters));
        for (auto& b : bias) b = rng.gaussian(0.0, a.raterBiasSd);
        std::vector<double> diffs;
        diffs.reserve(static_cast<std::size_t>(std::max(a.pairs, 0)));
        for (int p = 0; p < a.pairs; ++p) {
            const double pairEffect = rng.gaussian(0.0, a.pairSd);
            double m[2] = {0.0, 0.0};
            for (int arm = 0; arm < 2; ++arm) {
                const double stim = rng.gaussian(0.0, a.stimulusSd);
                double sum = 0.0;
                for (int r = 0; r < raters; ++r) {
                    const double v = 4.0 + (arm == 1 ? a.shift : 0.0) + pairEffect + stim + bias[static_cast<std::size_t>(r)] + rng.gaussian(0.0, a.noiseSd);
                    sum += std::clamp(static_cast<int>(std::lround(v)), 1, 7);
                }
                m[arm] = sum / raters;
            }
            diffs.push_back(m[1] - m[0]);
        }
        if (stats::wilcoxonSignedRank(diffs).pTwoSided <= a.alpha) ++hits;
    }
    out.power = static_cast<double>(hits) / out.replications;
    out.mcse = std::sqrt(out.power * (1.0 - out.power) / out.replications);
    return out;
}

}  // namespace mg::study
