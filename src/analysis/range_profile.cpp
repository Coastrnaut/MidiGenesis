// MG-3706: cross-genre range profiles; see include/midigenesis/analysis/range_profile.h.
#include "midigenesis/analysis/range_profile.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <set>

#include "midigenesis/analysis/lead_lane_rule.h"
#include "midigenesis/analysis/lead_map.h"
#include "midigenesis/core/project.h"

namespace mg::analysis {

namespace {

Error declarationError(const std::string& why) { return Error{"range.declaration", why}; }
Error fieldError(const std::string& genre, const std::string& metric, const std::string& field) {
    return Error{"range.statistics_field", "statistics genre " + genre + (metric.empty() ? "" : " metric " + metric) + ": no field " + field};
}
Error profileError(const std::string& why) { return Error{"score.unknown_profile", "range profile: " + why}; }

bool startsWith(const std::string& s, std::string_view p) { return s.compare(0, p.size(), p) == 0; }

std::string lowerSlug(const std::string& genre) {
    std::string slug;
    for (char c : genre) slug += static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : (c == ' ' || c == '_' ? '-' : c));
    return slug;
}

std::string lastPart(const std::string& id) {
    const auto dot = id.rfind('.');
    return dot == std::string::npos ? id : id.substr(dot + 1);
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto tab = line.find('\t', start);
        out.push_back(line.substr(start, tab == std::string::npos ? std::string::npos : tab - start));
        if (tab == std::string::npos) break;
        start = tab + 1;
    }
    return out;
}

std::vector<std::string> lines(std::string_view text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('\n', start);
        std::string l(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
        while (!l.empty() && l.back() == '\r') l.pop_back();
        out.push_back(std::move(l));
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return out;
}

std::string canonical(const Json& j) { return j.dump(2) + "\n"; }

std::optional<double> optNumber(const Json& j) {
    if (j.isNumber()) return j.asDouble();
    return std::nullopt;
}

}  // namespace

// ---- declaration ----

const std::vector<std::string>& rangeFamilies() {
    static const std::vector<std::string> f = {"form", "groove", "development", "texture", "tension_harmony", "melody"};
    return f;
}

std::string rangeFamilyOf(const std::string& m) {
    // Named ids first (section 12), then prefixes.
    if (m == "arrangement.section_contrast" || m == "song.section_contrast") return "form";
    if (m == "melody.motif_recurrence" || m == "interval.longest_repeat") return "development";
    if (startsWith(m, "song.melody_")) return "tension_harmony";
    if (startsWith(m, "form.") || startsWith(m, "longform.") || startsWith(m, "seam.")) return "form";
    if (startsWith(m, "groove.") || startsWith(m, "rhythm.")) return "groove";
    if (startsWith(m, "development.")) return "development";
    if (startsWith(m, "texture.") || startsWith(m, "arrangement.")) return "texture";
    if (startsWith(m, "tension.") || startsWith(m, "harmony.") || startsWith(m, "voice.")) return "tension_harmony";
    if (startsWith(m, "melody.") || startsWith(m, "pitch.") || startsWith(m, "interval.")) return "melody";
    return "other";
}

Result<std::string> convertSidesTable(std::string_view tsv, const std::string& expectedSha256, const std::string& sourcePath,
                                      const std::string& sourceCommit, const std::string& declaredUtc) {
    const std::string sha = sha256Hex(std::string(tsv));
    if (sha != expectedSha256) return declarationError("the side file's sha256 is " + sha + ", not the declared " + expectedSha256);
    const auto ls = lines(tsv);
    if (ls.empty() || ls[0] != "metric_id\tside\treason") return declarationError("the side file's header is not metric_id<TAB>side<TAB>reason");
    Json terms = Json::array(), notTerms = Json::array();
    std::set<std::string> seen;
    int position = 0;
    for (std::size_t i = 1; i < ls.size(); ++i) {
        if (ls[i].empty()) continue;
        const auto f = splitTabs(ls[i]);
        if (f.size() != 3) return declarationError("line " + std::to_string(i + 1) + " does not have three fields");
        if (!seen.insert(f[0]).second) return declarationError("metric " + f[0] + " repeats");
        if (f[2].empty()) return declarationError("metric " + f[0] + " has no reason");
        if (f[1] == "low" || f[1] == "high") {
            terms.push(JsonObject{{"metric", f[0]}, {"side", f[1] == "low" ? "lower" : "upper"}, {"reason", f[2]},
                                  {"family", rangeFamilyOf(f[0])}, {"position", ++position}});
        } else if (f[1] == "excluded" || f[1] == "none") {
            notTerms.push(JsonObject{{"metric", f[0]}, {"side", f[1]}, {"reason", f[2]}});
        } else {
            return declarationError("metric " + f[0] + " has side '" + f[1] + "' (low, high, excluded or none)");
        }
    }
    JsonObject doc{{"schema", kRangeDeclarationSchema},
                   {"version", "declaration-v1"},
                   {"declared_utc", declaredUtc},
                   {"author", "research"},
                   {"source", JsonObject{{"path", sourcePath}, {"commit", sourceCommit}, {"sha256", sha}}},
                   {"rules_sha256", kRangeRulesSha256},
                   {"family_rule", "research-lakh.md section 12 (amendment 3): family by metric id prefix"},
                   {"terms", terms},
                   {"not_terms", notTerms}};
    return canonical(Json(std::move(doc)));
}

Result<RangeDeclaration> readRangeDeclaration(std::string_view text) {
    auto parsed = Json::parse(text);
    if (!parsed.ok() || !parsed.value().isObject()) return declarationError("not a JSON object");
    const Json& d = parsed.value();
    if (d["schema"].asString() != kRangeDeclarationSchema) return declarationError("schema is not mg.range_declaration/1");
    RangeDeclaration out;
    out.version = d["version"].asString();
    out.declaredUtc = d["declared_utc"].asString();
    if (out.version.empty() || out.declaredUtc.empty()) return declarationError("no version or declared_utc");
    if (!d["terms"].isArray()) return declarationError("no terms");
    std::set<std::string> seen;
    for (const auto& t : d["terms"].asArray()) {
        DeclaredTerm term{t["metric"].asString(), t["side"].asString(), t["reason"].asString(), t["family"].asString(),
                          static_cast<int>(t["position"].asInt())};
        if (term.metric.empty() || !seen.insert(term.metric).second) return declarationError("metric '" + term.metric + "' is empty or repeats");
        if (term.side != "lower" && term.side != "upper") return declarationError("metric " + term.metric + " side is not lower or upper");
        if (term.reason.empty()) return declarationError("metric " + term.metric + " has no reason");
        out.terms.push_back(std::move(term));
    }
    if (d["not_terms"].isArray())
        for (const auto& t : d["not_terms"].asArray()) out.notTerms.emplace_back(t["metric"].asString(), t["side"].asString());
    out.sha256 = sha256Hex(std::string(text));
    return out;
}

Result<RangeDeclaration> embeddedRangeDeclaration() {
    const auto text = embeddedResource(kRangeDeclarationResourceId);
    if (text.empty()) return declarationError("the build carries no analysis.range.declaration-v1 resource");
    return readRangeDeclaration(text);
}

// ---- order and clusters ----

std::vector<std::string> sectionTwelveOrder(const std::vector<DeclaredTerm>& terms) {
    std::map<std::string, std::vector<std::string>> byFamily;
    std::vector<std::string> other;
    for (const auto& t : terms) {
        const std::string family = t.family.empty() ? rangeFamilyOf(t.metric) : t.family;
        if (std::find(rangeFamilies().begin(), rangeFamilies().end(), family) == rangeFamilies().end()) other.push_back(t.metric);
        else byFamily[family].push_back(t.metric);
    }
    std::vector<std::string> order;
    for (std::size_t round = 0;; ++round) {
        bool any = false;
        for (const auto& f : rangeFamilies()) {
            const auto& list = byFamily[f];
            if (round < list.size()) { order.push_back(list[round]); any = true; }
        }
        if (!any) break;
    }
    order.insert(order.end(), other.begin(), other.end());
    return order;
}

std::vector<std::string> clusterWinners(const std::vector<std::string>& order, const std::vector<std::string>& survivors,
                                        const std::map<std::string, std::optional<double>>& spearman,
                                        std::vector<std::string>* missingPairs) {
    std::vector<std::string> nodes;  // survivors in `order`
    const std::set<std::string> alive(survivors.begin(), survivors.end());
    for (const auto& m : order)
        if (alive.count(m)) nodes.push_back(m);
    std::vector<std::size_t> parent(nodes.size());
    for (std::size_t i = 0; i < parent.size(); ++i) parent[i] = i;
    std::function<std::size_t(std::size_t)> root = [&](std::size_t i) { return parent[i] == i ? i : parent[i] = root(parent[i]); };
    for (std::size_t i = 0; i < nodes.size(); ++i)
        for (std::size_t j = i + 1; j < nodes.size(); ++j) {
            const std::string& a = std::min(nodes[i], nodes[j]);
            const std::string& b = std::max(nodes[i], nodes[j]);
            const auto it = spearman.find(a + "|" + b);
            if (it == spearman.end() || !it->second) {
                if (missingPairs) missingPairs->push_back(a + "|" + b);
                continue;
            }
            if (std::abs(*it->second) > kRangeClusterRho) {
                const std::size_t ri = root(i), rj = root(j);
                parent[std::max(ri, rj)] = std::min(ri, rj);  // the root is the earliest member in `order`
            }
        }
    std::vector<std::string> kept;
    for (std::size_t i = 0; i < nodes.size(); ++i)
        if (root(i) == i) kept.push_back(nodes[i]);
    if (missingPairs) std::stable_sort(missingPairs->begin(), missingPairs->end());
    return kept;
}

// ---- statistics ----

std::string rangeSourceDominance(const std::map<std::string, long long>& nBySource) {
    long long total = 0, top = 0;
    std::string topName;
    for (const auto& [src, n] : nBySource) {
        total += n;
        if (n > top) { top = n; topName = src; }
    }
    if (total <= 0 || top * 100 < total * 85) return {};
    const std::string shown = topName == "giga" ? "GigaMIDI" : topName == "lakh" ? "Lakh" : topName;
    return "single-source dominated: " + shown;
}

Result<RangeGenreStats> readGenreStatistics(std::string_view text, const std::string& genre) {
    auto parsed = Json::parse(text);
    if (!parsed.ok() || !parsed.value().isObject()) return fieldError(genre, "", "(the file is not a JSON object)");
    const Json& d = parsed.value();
    if (d["schema"].asString() != kLakhStatisticsSchema || d["schema_version"].asInt() != 1) return fieldError(genre, "", "schema");
    const Json& g = d["genres"][genre];
    if (!g.isObject()) return Error{"range.genre_unknown", "the statistics file holds no genre " + genre};
    RangeGenreStats s;
    s.genre = genre;
    s.sha256 = sha256Hex(std::string(text));
    s.attribution = d["attribution"];
    if (!g["eligible"].isBool()) return fieldError(genre, "", "eligible");
    s.eligible = g["eligible"].asBool();
    s.tier = g["tier"].isString() ? g["tier"].asString() : std::string();
    if (g.contains("single_source_dominated"))
        s.singleSourceDominated = g["single_source_dominated"].isString() ? std::optional<std::string>(g["single_source_dominated"].asString())
                                                                          : std::optional<std::string>();
    if (g["n_by_source"].isObject())
        for (const auto& [src, n] : g["n_by_source"].asObject())
            if (n.isNumber()) s.nBySource[src] = n.asInt();
    for (const char* f : {"quantile_rule", "computed_utc"}) {
        const Json& v = g[f].isString() ? g[f] : d[f];
        if (!v.isString()) return fieldError(genre, "", f);
    }
    s.quantileRule = g["quantile_rule"].isString() ? g["quantile_rule"].asString() : d["quantile_rule"].asString();
    s.computedUtc = g["computed_utc"].isString() ? g["computed_utc"].asString() : d["computed_utc"].asString();
    if (!s.eligible) return s;  // descriptive genres carry no rotations, Spearman or lead median
    if (!g["rotations"].isArray() || g["rotations"].size() == 0) return fieldError(genre, "", "rotations");
    const Json* rot0 = nullptr;
    for (const auto& r : g["rotations"].asArray())
        if (r["rotation"].isNumber() && r["rotation"].asInt() == 0) rot0 = &r;
    if (!rot0) return fieldError(genre, "", "rotations[0]");
    if (!(*rot0)["n_fit"].isNumber()) return fieldError(genre, "", "rotations[0].n_fit");
    s.nFit = (*rot0)["n_fit"].asInt();
    if (!(*rot0)["stats"].isObject()) return fieldError(genre, "", "rotations[0].stats");
    if (!g.contains("lead_median_pitch_p50")) return fieldError(genre, "", "lead_median_pitch_p50");
    s.leadMedianPitchP50 = optNumber(g["lead_median_pitch_p50"]);
    if (!g["spearman"].isObject()) return fieldError(genre, "", "spearman");
    for (const auto& [k, v] : g["spearman"].asObject()) s.spearman[k] = optNumber(v);
    for (const auto& [id, st] : (*rot0)["stats"].asObject()) {
        RangeMetricStats m;
        for (const char* f : {"n_known", "unknown_share", "mode_share", "lead_rule", "p5", "p25", "p50", "p75", "p95", "p5_ci", "p95_ci"})
            if (!st.contains(f)) return fieldError(genre, id, f);
        m.nKnown = st["n_known"].asInt();
        m.unknownShare = st["unknown_share"].asDouble();
        m.modeShare = optNumber(st["mode_share"]);
        if (st["lead_rule"].isString()) m.leadRule = st["lead_rule"].asString();
        m.p5 = optNumber(st["p5"]);
        m.p25 = optNumber(st["p25"]);
        m.p50 = optNumber(st["p50"]);
        m.p75 = optNumber(st["p75"]);
        m.p95 = optNumber(st["p95"]);
        auto ci = [](const Json& c) -> std::optional<std::pair<double, double>> {
            if (c.isArray() && c.size() == 2 && c.asArray()[0].isNumber() && c.asArray()[1].isNumber())
                return std::make_pair(c.asArray()[0].asDouble(), c.asArray()[1].asDouble());
            return std::nullopt;
        };
        m.p5Ci = ci(st["p5_ci"]);
        m.p95Ci = ci(st["p95_ci"]);
        s.metrics[id] = m;
    }
    if ((*rot0)["by_source"].isObject())  // optional, descriptive: {source: {"stats": {id: {n_known, p5, p95}}}}
        for (const auto& [src, block] : (*rot0)["by_source"].asObject())
            for (const auto& [id, st] : block["stats"].isObject() ? block["stats"].asObject() : JsonObject{})
                if (auto it = s.metrics.find(id); it != s.metrics.end())
                    it->second.bySource[src] = RangeSourceStats{st["n_known"].asInt(), optNumber(st["p5"]), optNumber(st["p95"])};
    return s;
}

// ---- screen rules ----

std::vector<RuleOutcome> rangeE41Rules(const std::string& metric, const Json& e41) {
    static const std::set<std::string> gameable = {"leap_recovery", "accent_alignment", "phrase_development", "gap_fill",
                                                   "stepwise_ratio", "role_separation"};
    const Json* card = nullptr;
    if (e41["metrics"].isArray())
        for (const auto& m : e41["metrics"].asArray())
            if (m["metric"].asString() == metric) card = &m;
    const Json& rel = card ? (*card)["relations"] : Json();
    auto verdict = [&](const char* r) { return rel[r].isString() ? rel[r].asString() : std::string(); };
    RuleOutcome s1{"S1", "pass", ""};
    if (startsWith(metric, "audio.") || startsWith(metric, "expression.") || startsWith(metric, "expressive.") || startsWith(metric, "dynamics."))
        s1 = {"S1", "fail", "audio preview, expression or dynamics metric"};
    else if (gameable.count(lastPart(metric)))
        s1 = {"S1", "fail", "known gameable metric"};
    else if (verdict("time_shift:bars") == "fails" || verdict("time_shift:ticks") == "fails" || verdict("time_shift") == "fails")
        s1 = {"S1", "fail", "E-41 time_shift fails"};
    RuleOutcome s8{"S8", "pass", ""};
    if (verdict("velocity_scale") != "holds") s8 = {"S8", "fail", card ? "E-41 velocity_scale is not declared invariant and holding" : "no E-41 card"};
    RuleOutcome s9{"S9", "pass", ""};
    if (verdict("transpose") != "holds" || verdict("tempo_scale") != "holds")
        s9 = {"S9", "fail", card ? "E-41 transpose or tempo_scale does not hold" : "no E-41 card"};
    return {s1, s8, s9};
}

std::vector<RuleOutcome> rangeDistributionRules(const std::string& metric, const RangeGenreStats& stats) {
    const auto it = stats.metrics.find(metric);
    if (it == stats.metrics.end()) return {{"S2", "fail", "no statistics for the metric"}, {"S3", "n/a", ""}};
    const auto& m = it->second;
    RuleOutcome s2{"S2", m.unknownShare <= 0.10 ? "pass" : "fail", m.unknownShare <= 0.10 ? "" : "unknown on more than 10% of the fitting files"};
    RuleOutcome s3{"S3", "pass", ""};
    if (!m.p25 || !m.p75 || !(*m.p75 - *m.p25 > 0)) s3 = {"S3", "fail", "IQR is 0 or unknown"};
    else if (!m.modeShare || *m.modeShare > 0.80) s3 = {"S3", "fail", "one value on more than 80% of the fitting files"};
    return {s2, s3};
}

RuleOutcome rangeChartOnlyRule(const std::string& metric, const RangeGenreStats& stats) {
    const auto it = stats.metrics.find(metric);
    const std::optional<std::string> rule = it == stats.metrics.end() ? std::nullopt : it->second.leadRule;
    const bool leadMetric = startsWith(metric, "melody.") || startsWith(metric, "song.melody_");
    if (rule && *rule != kLeadLaneRuleName) return {"S7", "fail", "lead lane by rule " + *rule + ", not " + kLeadLaneRuleName};
    if (leadMetric && !rule) return {"S7", "fail", std::string("a lead-lane metric without the declared lead rule ") + kLeadLaneRuleName};
    return {"S7", "pass", ""};
}

// ---- screen tables and S4/S5 ----

std::optional<double> MetricsTable::value(const std::string& sha, const std::string& metric) const {
    const auto r = bySha.find(sha);
    const auto c = column.find(metric);
    if (r == bySha.end() || c == column.end()) return std::nullopt;
    return r->second[c->second];
}

Result<MetricsTable> readMetricsTable(std::string_view text) {
    const auto ls = lines(text);
    auto bad = [](const std::string& why) { return Error{"studio.validation.list", "metrics table: " + why}; };
    if (ls.empty()) return bad("empty");
    const auto head = splitTabs(ls[0]);
    if (head.size() < 5 || head[0] != "file" || head[1] != "sha256" || head[4] != "row_status") return bad("the header is not a metrics batch header");
    MetricsTable t;
    std::size_t first = 5, end = head.size();
    for (std::size_t i = first; i < head.size(); ++i)
        if (startsWith(head[i], "status:")) { end = i; break; }
    for (std::size_t i = first; i < end; ++i) {
        t.column[head[i]] = t.metrics.size();
        t.metrics.push_back(head[i]);
    }
    for (std::size_t li = 1; li < ls.size(); ++li) {
        if (ls[li].empty()) continue;
        const auto f = splitTabs(ls[li]);
        if (f.size() != head.size()) return bad("line " + std::to_string(li + 1) + " has " + std::to_string(f.size()) + " cells");
        if (f[1].empty() || f[4] != "ok") continue;  // unreadable or failed rows give no values
        std::vector<std::optional<double>> v(t.metrics.size());
        for (std::size_t i = first; i < end; ++i) {
            if (f[i].empty()) continue;
            try {
                std::size_t used = 0;
                const double x = std::stod(f[i], &used);
                if (used == f[i].size()) v[i - first] = x;
            } catch (...) {
            }
        }
        t.bySha.emplace(f[1], std::move(v));
    }
    return t;
}

Result<std::vector<VariantListRow>> readVariantsList(std::string_view text) {
    std::vector<VariantListRow> rows;
    bool header = false;
    for (const auto& l : lines(text)) {
        if (l.empty() || l[0] == '#') continue;
        const auto f = splitTabs(l);
        if (!header) {
            if (f.size() < 9 || f[0] != "source_sha256" || f[1] != "op" || f[7] != "variant_sha256")
                return Error{"studio.validation.list", "variants list: the column line is not that of mg.range_variants/1"};
            header = true;
            continue;
        }
        if (f.size() < 9) return Error{"studio.validation.list", "variants list: a row has fewer than 9 cells"};
        VariantListRow r;
        r.source = f[0];
        r.op = f[1];
        r.seed = std::atoi(f[2].c_str());
        r.status = f[4];
        r.eligible = f[6] == "1";
        r.variant = f[7];
        rows.push_back(std::move(r));
    }
    if (!header) return Error{"studio.validation.list", "variants list: no column line"};
    return rows;
}

RobustnessResult rangeEditRobustness(const std::string& metric, const std::string& side, const std::vector<ScreenSet>& sets) {
    RobustnessResult res;
    res.outcome = {"S5", "pass", ""};
    res.floors = Json::object();
    const bool lower = side == "lower";
    for (const auto& set : sets) {
        std::map<int, std::map<std::string, std::map<std::string, const VariantListRow*>>> bySeed;  // seed -> source -> op
        for (const auto& r : set.variants)
            if (r.status == "ok") bySeed[r.seed][r.source][r.op] = &r;
        Json floors = Json::object();
        for (const auto& [seed, sources] : bySeed) {
            double floor = 1e-6;
            for (const auto& [src, ops] : sources) {
                const auto c0 = ops.find("C0");
                if (c0 == ops.end()) continue;
                const auto o = set.scored.value(c0->second->variant, metric);
                const auto s = set.scored.value(src, metric);
                if (o && s) floor = std::max(floor, std::abs(*o - *s));
                if (const auto first = bySeed.begin()->second.find(src); first != bySeed.begin()->second.end()) {
                    const auto c01 = first->second.find("C0");
                    if (c01 != first->second.end()) {
                        const auto o1 = set.scored.value(c01->second->variant, metric);
                        if (o && o1) floor = std::max(floor, std::abs(*o - *o1));
                    }
                }
            }
            floors[std::to_string(seed)] = floor;
            for (int op = 1; op <= 9; ++op) {
                const std::string name = "C" + std::to_string(op);
                long long denom = 0, toward = 0, moved = 0;
                for (const auto& [src, ops] : sources) {
                    const auto c0 = ops.find("C0");
                    const auto v = ops.find(name);
                    if (c0 == ops.end() || v == ops.end() || !v->second->eligible) continue;
                    const auto orig = set.scored.value(c0->second->variant, metric);
                    if (!orig) continue;
                    ++denom;
                    const auto after = set.scored.value(v->second->variant, metric);
                    if (!after) { ++moved; continue; }
                    const double d = *after - *orig;
                    if (std::abs(d) > floor) ++moved;
                    if ((lower && d > floor) || (!lower && d < -floor)) ++toward;
                }
                if (denom == 0) continue;
                const bool destructive = op == 1 || op == 2 || op == 5 || op == 7 || op == 8;
                const bool velocity = op == 3 || op == 4 || op == 9;
                long long count = 0;
                bool fail = false;
                if (destructive) { count = toward; fail = toward * 20 > denom; }
                else if (velocity) { count = moved; fail = moved > 0; }
                else if (op == 6) { count = moved; fail = moved * 20 > denom; }
                if (fail && res.outcome.result == "pass") {
                    res.outcome = {"S5", "fail", name + (destructive ? " moves it toward the good side" : " moves it beyond the C0 noise floor") +
                                                     " on " + std::to_string(count) + "/" + std::to_string(denom) + " eligible files (set " + set.name +
                                                     ", seed " + std::to_string(seed) + ")"};
                    res.firstFailure = JsonObject{{"rule", "S5"}, {"set", set.name}, {"seed", seed}, {"operator", name},
                                                  {"count", static_cast<std::int64_t>(count)}, {"denominator", static_cast<std::int64_t>(denom)},
                                                  {"share", std::round(static_cast<double>(count) / static_cast<double>(denom) * 1e6) / 1e6}};
                }
            }
        }
        res.floors[set.name] = floors;
    }
    return res;
}

RuleOutcome rangeDeterminism(const std::string& metric, const MetricsTable& run1, const MetricsTable& run2) {
    if (!run1.column.count(metric) || !run2.column.count(metric)) return {"S4", "fail", "the determinism runs do not hold the metric"};
    long long compared = 0;
    for (const auto& [sha, unused] : run1.bySha) {
        if (!run2.has(sha)) continue;
        ++compared;
        const auto a = run1.value(sha, metric), b = run2.value(sha, metric);
        if (a.has_value() != b.has_value() || (a && *a != *b)) return {"S4", "fail", "the two runs differ on a file"};
    }
    if (compared == 0) return {"S4", "fail", "the determinism runs share no file"};
    return {"S4", "pass", ""};
}

Result<std::string> rangeScreenRecord(const ScreenInput& in) {
    auto decl = readRangeDeclaration(in.declarationText);
    if (!decl) return decl.error();
    auto stats = readGenreStatistics(in.statisticsText, in.genre);
    if (!stats) return stats.error();
    if (!stats->eligible) return Error{"range.genre_ineligible", "genre " + in.genre + " is not eligible for a profile (descriptive only)"};
    auto e41 = Json::parse(in.e41Text);
    if (!e41.ok() || !e41.value()["metrics"].isArray()) return Error{"studio.validation.list", "the E-41 file is not a metric card results document"};
    struct Row { const DeclaredTerm* term; std::vector<RuleOutcome> rules; Json firstFailure; Json floors; };
    std::vector<Row> rows;
    std::vector<std::string> survivors;
    for (const auto& t : decl->terms) {
        Row r{&t, {}, Json(), Json()};
        for (auto& o : rangeE41Rules(t.metric, e41.value())) r.rules.push_back(o);
        for (auto& o : rangeDistributionRules(t.metric, stats.value())) r.rules.push_back(o);
        r.rules.push_back(rangeChartOnlyRule(t.metric, stats.value()));
        RobustnessResult robust;
        if (in.prototype) {
            r.rules.push_back({"S4", "not_run", "prototype: no determinism tables"});
            r.rules.push_back({"S5", "not_run", "prototype: no variant tables"});
        } else {
            r.rules.push_back(rangeDeterminism(t.metric, in.determinism1, in.determinism2));
            robust = rangeEditRobustness(t.metric, t.side, in.sets);
            r.rules.push_back(robust.outcome);
            r.floors = robust.floors;
        }
        static const std::vector<std::string> ruleOrder = {"S1", "S8", "S9", "S2", "S3", "S7", "S4", "S5"};
        for (const auto& id : ruleOrder)
            for (const auto& o : r.rules)
                if (o.rule == id && o.result == "fail" && r.firstFailure.isNull())
                    r.firstFailure = o.rule == "S5" && robust.firstFailure.isObject() ? robust.firstFailure
                                                                                       : Json(JsonObject{{"rule", o.rule}, {"why", o.why}});
        if (r.firstFailure.isNull()) survivors.push_back(t.metric);
        rows.push_back(std::move(r));
    }
    const auto order = sectionTwelveOrder(decl->terms);
    std::vector<std::string> missing;
    const auto winners = clusterWinners(order, survivors, stats->spearman, &missing);
    const std::set<std::string> survivorSet(survivors.begin(), survivors.end()), winnerSet(winners.begin(), winners.end());
    std::vector<std::string> kept(winners.begin(), winners.begin() + std::min<std::size_t>(winners.size(), kRangeMaxTerms));
    const std::vector<std::string> candidate(winners.begin(), winners.begin() + std::min<std::size_t>(winners.size(), kRangeCandidateTerms));
    const std::set<std::string> keptSet(kept.begin(), kept.end()), candidateSet(candidate.begin(), candidate.end());
    Json metrics = Json::array();
    for (auto& r : rows) {
        const std::string& id = r.term->metric;
        Json rules = Json::object();
        for (const auto& o : r.rules) rules[o.rule] = o.result;
        rules["S6"] = !survivorSet.count(id) ? "n/a" : winnerSet.count(id) ? "pass" : "fail";
        if (survivorSet.count(id) && !winnerSet.count(id))
            r.firstFailure = JsonObject{{"rule", "S6"}, {"why", "|Spearman| > 0.8 with a metric earlier in the section 12 order"}};
        Json m = JsonObject{{"metric", id}, {"side", r.term->side}, {"family", r.term->family}, {"rules", rules},
                            {"first_failure", r.firstFailure}, {"c0_noise_floor", r.floors}};
        m["outcome"] = keptSet.count(id) ? "kept" : candidateSet.count(id) ? "candidate" : winnerSet.count(id) ? "cut_cap" : "excluded";
        metrics.push(std::move(m));
    }
    Json keptJson = Json::array(), candidateJson = Json::array(), screenedJson = Json::array();
    for (const auto& k : kept) keptJson.push(k);
    for (const auto& k : candidate) candidateJson.push(k);  // amendment 15: the same order past term 8, up to 16
    for (const auto& k : winners) screenedJson.push(k);     // every metric that passes the screen (diagnostics)
    Json missingJson = Json::array();
    for (const auto& m : missing) missingJson.push(m);
    Json variantPins = Json::object(), scoredPins = Json::object();
    for (const auto& s : in.sets) {
        variantPins[s.name] = s.variantsSha256;
        scoredPins[s.name] = s.scoredSha256;
    }
    JsonObject doc{{"schema", kRangeScreenSchema},
                   {"genre", in.genre},
                   {"declaration_sha256", decl->sha256},
                   {"statistics_sha256", stats->sha256},
                   {"e41_sha256", sha256Hex(in.e41Text)},
                   {"variant_table_sha256", variantPins},
                   {"scored_table_sha256", scoredPins},
                   {"determinism_sha256", in.determinismSha256},
                   {"rules_sha256", kRangeRulesSha256},
                   {"metrics", metrics},
                   {"kept_order", keptJson},
                   {"candidate_order", candidateJson},
                   {"screened", screenedJson},
                   {"missing_spearman_pairs", missingJson},
                   {"interpretation", kRangeDisclaimer}};
    if (in.prototype) doc["prototype"] = true;
    if (kept.size() < static_cast<std::size_t>(kRangeMinTerms))
        doc["no_profile"] = "fewer than 3 metrics pass the screen (" + std::to_string(kept.size()) + ")";
    return canonical(Json(std::move(doc)));
}

// ---- profile ----

Result<std::string> buildRangeProfile(const RangeBuildInput& in) {
    auto decl = readRangeDeclaration(in.declarationText);
    if (!decl) return decl.error();
    auto stats = readGenreStatistics(in.statisticsText, in.genre);
    if (!stats) return stats.error();
    if (!(decl->declaredUtc < stats->computedUtc))
        return Error{"range.declaration_late", "the declaration (" + decl->declaredUtc + ") is not earlier than the statistics (" + stats->computedUtc + ")"};
    if (!stats->eligible) return Error{"range.genre_ineligible", "genre " + in.genre + " is not eligible for a profile (descriptive only)"};
    if (rangeIndustrialName("range-" + lowerSlug(in.genre)))
        return Error{"range.genre_ineligible", "the industrial reference is descriptive only (decision 259); industrial charts use range-metal"};
    auto screenJson = Json::parse(in.screenText);
    if (!screenJson.ok() || screenJson.value()["schema"].asString() != kRangeScreenSchema)
        return Error{"range.screen_pins", "the screen record is not mg.range_screen/1"};
    const Json& screen = screenJson.value();
    if (screen["genre"].asString() != in.genre || screen["declaration_sha256"].asString() != decl->sha256 ||
        screen["statistics_sha256"].asString() != stats->sha256 || screen["e41_sha256"].asString() != in.e41Sha256)
        return Error{"range.screen_pins", "the screen record's genre or input sha256 differ from the given files"};
    if (in.termCap != kRangeMaxTerms && in.termCap != kRangeCandidateTerms)
        return declarationError("the term cap is 8 (primary) or 16 (candidate)");
    if (in.adopt && in.termCap != kRangeCandidateTerms) return declarationError("adoption builds the 16-term candidate as the next lock");
    std::map<std::string, const DeclaredTerm*> declared;
    for (const auto& t : decl->terms) declared[t.metric] = &t;
    Json terms = Json::array();
    const char* orderKey = in.termCap == kRangeMaxTerms ? "kept_order" : "candidate_order";
    if (!screen[orderKey].isArray()) return Error{"range.screen_pins", std::string("the screen record has no ") + orderKey};
    for (const auto& k : screen[orderKey].asArray()) {
        const std::string id = k.asString();
        const auto d = declared.find(id);
        if (d == declared.end()) return declarationError("the screen keeps " + id + ", which the declaration does not declare");
        const auto st = stats->metrics.find(id);
        if (st == stats->metrics.end()) return fieldError(in.genre, id, "rotations[0].stats");
        const auto& m = st->second;
        const bool lower = d->second->side == "lower";
        const auto bound = lower ? m.p5 : m.p95;
        const auto ci = lower ? m.p5Ci : m.p95Ci;
        if (!bound) return fieldError(in.genre, id, lower ? "p5" : "p95");
        if (!m.p25 || !m.p75) return fieldError(in.genre, id, "p25/p75");
        const double width = *m.p75 - *m.p25;
        if (!(width > 0)) return Error{"range.too_few_terms", "metric " + id + " has width 0"};
        Json t = JsonObject{{"metric", id}, {"side", d->second->side}, {"reason", d->second->reason}, {"bound", *bound},
                            {"width", width}, {"n_known", static_cast<std::int64_t>(m.nKnown)}};
        t["bound_ci"] = ci ? Json(JsonArray{ci->first, ci->second}) : Json();
        if (const auto tag = rangeOwnerSuspectTag(id); !tag.empty()) t["tag"] = tag;  // label only (decision 243)
        if (!m.bySource.empty()) {  // descriptive per-source block (research-datasets.md): a report, never a rule
            Json src = Json::object(), flags = Json::array();
            for (const auto& [name, ss] : m.bySource) {
                const auto own = lower ? ss.p5 : ss.p95;
                const bool outside = own && ci && (*own < ci->first || *own > ci->second);
                src[name] = JsonObject{{"n_known", static_cast<std::int64_t>(ss.nKnown)}, {"p5", ss.p5 ? Json(*ss.p5) : Json()},
                                       {"p95", ss.p95 ? Json(*ss.p95) : Json()}, {"outside_pooled_ci", outside}};
                if (outside) flags.push(name);
            }
            t["by_source"] = src;
            t["source_flags"] = flags;  // flagged terms stay in the profile
        }
        terms.push(std::move(t));
        if (static_cast<int>(terms.size()) == in.termCap) break;
    }
    // Amendment 15 rule 5: every screened metric's one-sided bound, for the unscored diagnostic flags (never scored).
    Json diagnostics = Json::array();
    for (const auto& k : screen["screened"].isArray() ? screen["screened"].asArray() : JsonArray{}) {
        const auto d = declared.find(k.asString());
        const auto st = stats->metrics.find(k.asString());
        if (d == declared.end() || st == stats->metrics.end()) continue;
        const bool lower = d->second->side == "lower";
        const auto bound = lower ? st->second.p5 : st->second.p95;
        if (!bound) continue;
        diagnostics.push(JsonObject{{"metric", k.asString()}, {"side", d->second->side}, {"bound", *bound}});
    }
    if (static_cast<int>(terms.size()) < kRangeMinTerms)
        return Error{"range.too_few_terms", "genre " + in.genre + " keeps " + std::to_string(terms.size()) + " terms (at least 3)"};
    std::string slug;
    for (char c : in.genre) slug += static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : (c == ' ' || c == '_' ? '-' : c));
    const std::string name = "range-" + slug + (in.termCap == kRangeCandidateTerms && !in.adopt ? "-c" + std::to_string(kRangeCandidateTerms) : std::string());
    if (in.version.find_first_of("/\\ \t.") != std::string::npos) return declarationError("the profile version suffix is malformed");
    JsonObject doc{{"schema", kRangeProfileSchema},
                   {"name", name},
                   {"version", in.version.empty() ? name : name + "-" + in.version},
                   {"genre", in.genre},
                   {"tier", stats->tier},
                   {"fit_folds", JsonArray{1, 2, 3, 4}},
                   {"held_out_fold", 0},
                   {"quantile_rule", stats->quantileRule},
                   {"unknown_rule", "term scores 0"},
                   {"terms", terms},
                   {"term_cap", in.termCap},
                   {"prototype", screen["prototype"].isBool() && screen["prototype"].asBool()},
                   {"diagnostics", diagnostics},
                   {"inputs", JsonObject{{"declaration_sha256", decl->sha256}, {"statistics_sha256", stats->sha256},
                                         {"screen_sha256", sha256Hex(in.screenText)}, {"e41_sha256", in.e41Sha256},
                                         {"rules_sha256", kRangeRulesSha256}, {"amended_rules_sha256", kRangeAmendedRulesSha256}}},
                   {"attribution", stats->attribution},
                   {"disclaimer", kRangeDisclaimer}};
    // Report wording only (research, 2026-12-18): written only for a dominated genre, so every other profile is unchanged.
    const std::string note = stats->singleSourceDominated
                                 ? (*stats->singleSourceDominated ? "single-source dominated: " + **stats->singleSourceDominated : std::string())
                                 : rangeSourceDominance(stats->nBySource);
    if (!note.empty()) {
        Json counts = Json::object();
        for (const auto& [src, n] : stats->nBySource) counts[src] = static_cast<std::int64_t>(n);
        doc["source_dominance"] = JsonObject{{"label", note}, {"n_by_source", counts}};
    }
    return canonical(Json(std::move(doc)));
}

Result<WeightProfile> readRangeProfileDocument(std::string_view text) {
    auto parsed = Json::parse(text);
    if (!parsed.ok() || !parsed.value().isObject()) return profileError("not a JSON object");
    const Json& d = parsed.value();
    if (d["schema"].asString() != kRangeProfileSchema) return profileError("schema is not mg.range_profile/1");
    WeightProfile p;
    p.name = d["name"].asString();
    p.version = d["version"].asString();
    if (!rangeProfileName(p.name) || p.version.empty()) return profileError("name must start with range- and the version must be set");
    if (!d["terms"].isArray()) return profileError("no terms");
    const auto& terms = d["terms"].asArray();
    if (terms.size() < static_cast<std::size_t>(kRangeMinTerms) || terms.size() > static_cast<std::size_t>(kRangeCandidateTerms))
        return profileError("it has " + std::to_string(terms.size()) + " terms (3 to 16)");
    for (const auto& t : terms) {
        const std::string id = t["metric"].asString();
        const std::string side = t["side"].asString();
        if (id.empty() || p.sides.count(id)) return profileError("a term metric is empty or repeats");
        if (side != "lower" && side != "upper") return profileError("term " + id + " side is not lower or upper");
        if (!t["bound"].isNumber() || !t["width"].isNumber()) return profileError("term " + id + " has no bound or width");
        if (!(t["width"].asDouble() > 0)) return profileError("term " + id + " width must be above 0");
        p.weights[id] = 1.0;
        p.sides[id] = side;
        p.bounds[id] = t["bound"].asDouble();
        p.widths[id] = t["width"].asDouble();
    }
    p.basis = "range:" + d["genre"].asString() + " (Lakh MIDI Dataset transcriptions, fitting folds 1-4)";
    if (d["tier"].isString()) p.rangeLevel = d["tier"].asString();
    if (d["source_dominance"]["label"].isString()) p.rangeSourceNote = d["source_dominance"]["label"].asString();
    p.sha256 = sha256Hex(std::string(text));
    return p;
}

std::string rangeOwnerSuspectTag(const std::string& metric) {
    if (metric == "melody.motif_recurrence" || metric == "harmony.scale_alignment" || metric == "harmony.chromaticism")
        return "owner-suspect (decision 243)";
    return {};
}

bool rangeProfileName(const std::string& name) { return startsWith(name, "range-") && name.size() > 6; }

bool rangeIndustrialName(const std::string& name) { return startsWith(name, "range-industrial"); }

bool rangeCandidateName(const std::string& name) {
    const auto dash = name.rfind("-c");
    return rangeProfileName(name) && dash != std::string::npos && dash > 6 && dash + 2 < name.size() &&
           name.find_first_not_of("0123456789", dash + 2) == std::string::npos;
}

std::string rangeProfileResourceId(const std::string& name) {
    const std::string v = kRangeDefaultVersion;
    return "analysis.profile." + (v.empty() ? name : name + "-" + v);
}

Result<WeightProfile> embeddedRangeProfile(const std::string& name) {
    if (!rangeProfileName(name)) return profileError("'" + name + "' is not a range profile name");
    if (rangeIndustrialName(name))
        return Error{"range.genre_ineligible", "there is no range-industrial profile (decision 259): industrial charts use range-metal"};
    const auto text = embeddedResource(rangeProfileResourceId(name));
    if (text.empty()) return Error{"score.unknown_profile", "no weight profile for '" + name + "' (no built range profile)"};
    auto p = readRangeProfileDocument(text);
    if (p && rangeGateState(p.value()).labelled()) p.value().basis += "; " + std::string(kRangeUnvalidatedLabel);  // amendment 11
    return p;
}

std::string rangeProfileForDialect(const std::string& dialect, const std::string& version) {
    const std::string suffix = version.empty() ? std::string() : "-" + version;
    if (dialect == "funk") return "range-rnb" + suffix;
    if (dialect == "industrial") return "range-metal" + suffix;  // decision 259 / amendment 16
    return {};
}

namespace {
std::map<std::string, std::string> lockDocuments(const std::string& name, const std::string& gateText);
}  // namespace

Result<Json> rangeIndustrialReference(const Json& metrics, const std::string& statisticsText, const Json& diagnostics) {
    auto doc = Json::parse(statisticsText);
    if (!doc.ok() || !doc.value()["genres"].isObject()) return fieldError("industrial reference", "", "genres (not a statistics file)");
    const Json& ref = doc.value()["industrial_reference"];
    if (!ref.isObject()) return Json();
    Json rows = Json::array();
    for (const auto& d : diagnostics.isArray() ? diagnostics.asArray() : JsonArray{}) {
        const std::string id = d["metric"].asString(), side = d["side"].asString();
        const Json& st = ref["stats"][id];
        if (!st.isObject()) continue;
        const Json& v = metrics[id];
        std::string flag = "unknown";
        if (v.isNumber()) {
            if (side == "lower" && st["p5"].isNumber()) flag = v.asDouble() < st["p5"].asDouble() ? "below P5" : "inside";
            if (side == "upper" && st["p95"].isNumber()) flag = v.asDouble() > st["p95"].asDouble() ? "above P95" : "inside";
        }
        rows.push(JsonObject{{"metric", id}, {"side", side}, {"value", v.isNumber() ? v : Json()}, {"p5", st["p5"]}, {"p50", st["p50"]},
                             {"p95", st["p95"]}, {"n_known", st["n_known"]}, {"flag", flag}});
    }
    return Json(JsonObject{{"label", kIndustrialReferenceLabel}, {"n", ref["n"]}, {"n_artists", ref["n_artists"]},
                           {"top3_artist_share", ref["top3_artist_share"]}, {"by_source", ref["by_source"]}, {"metrics", rows},
                           {"statistics_sha256", sha256Hex(statisticsText)},
                           {"use", "descriptive only: never scored, gated or used to choose a profile or cap (amendment 16)"}});
}

Json rangeProfileDiagnostics(const WeightProfile& profile) {
    const auto gate = embeddedResource("analysis.gate." + profile.name);
    for (const auto& [id, text] : lockDocuments(profile.name, gate))
        if (!text.empty() && sha256Hex(text) == profile.sha256)
            if (auto d = Json::parse(text); d.ok()) return d.value()["diagnostics"];
    return Json();
}

Json rangeTermReport(const Json& metrics, const WeightProfile& profile, const RangeGateState& gate, const Json& diagnostics) {
    const bool gated = gate.gated;
    Json terms = Json::array(), out = Json::array(), unknown = Json::array();
    double acc = 0, known = 0;
    for (const auto& [id, side] : profile.sides) {
        const Json& v = metrics[id];
        const double bound = profile.bounds.at(id);
        Json t = JsonObject{{"metric", id}, {"side", side}, {"bound", bound}, {"width", profile.widths.at(id)}};
        const std::string tag = rangeOwnerSuspectTag(id);
        if (!tag.empty()) t["tag"] = tag;
        if (!v.isNumber()) {
            t["value"] = Json();
            t["unknown"] = true;
            t["score"] = 0.0;
            unknown.push(id);
        } else {
            const double x = v.asDouble(), s = termFit(profile, id, x);
            t["value"] = x;
            t["unknown"] = false;
            t["score"] = s;
            acc += s;
            known += 1;
            if (side == "lower" ? x < bound : x > bound) {
                Json o = JsonObject{{"metric", id}, {"value", x}, {"side", side}, {"bound", bound}};
                if (!tag.empty()) o["tag"] = tag;
                out.push(std::move(o));
            }
        }
        terms.push(std::move(t));
    }
    const double n = profile.sides.empty() ? 1.0 : static_cast<double>(profile.sides.size());
    Json r = JsonObject{{"profile", profile.name}, {"version", profileVersion(profile)}, {"sha256", profile.sha256}, {"kind", "range"},
                        {"terms", terms}, {"out_of_bounds", out}, {"unknown_terms", unknown}, {"composite", acc / n},
                        {"coverage", known / n}, {"gated", gated}, {"disclaimer", kRangeDisclaimer}};
    r["agreement"] = gate.agreement.empty() ? Json() : Json(gate.agreement);
    r["profile_label"] = rangeProfileLabel(profile, gate);
    r["level"] = profile.rangeLevel.empty() ? Json() : Json(profile.rangeLevel);  // report wording only, never scored
    if (!profile.rangeSourceNote.empty()) r["source_note"] = profile.rangeSourceNote;
    if (diagnostics.isArray()) {
        Json flags = Json::array();
        for (const auto& d : diagnostics.asArray()) {
            const std::string id = d["metric"].asString(), side = d["side"].asString();
            const double bound = d["bound"].asDouble();
            const Json& v = metrics[id];
            std::string flag = "unknown";
            if (v.isNumber()) flag = side == "lower" ? (v.asDouble() < bound ? "below P5" : "inside") : (v.asDouble() > bound ? "above P95" : "inside");
            flags.push(JsonObject{{"metric", id}, {"side", side}, {"bound", bound}, {"value", v.isNumber() ? v : Json()},
                                  {"flag", flag}, {"label", kRangeDiagnosticLabel}});
        }
        r["diagnostics"] = flags;  // never in the composite
    }  // amendment 14: lock date and sha prefix, never "current"
    if (!gate.lockedUtc.empty()) r["locked_utc"] = gate.lockedUtc;
    if (!gated) r["note"] = kRangeNotGatedNote;
    if (gate.labelled()) r["label"] = kRangeUnvalidatedLabel;
    return r;
}

namespace {
// The records of a gate resource in lock order (a single record or a "records" list); empty when malformed.
std::vector<Json> gateRecords(const std::optional<std::string>& text) {
    std::vector<Json> out;
    if (!text || text->empty()) return out;
    auto g = Json::parse(*text);
    if (!g.ok() || g.value()["schema"].asString() != kRangeGateSchema) return out;
    if (g.value()["records"].isArray()) {
        for (const auto& r : g.value()["records"].asArray()) out.push_back(r);
    } else {
        out.push_back(g.value());
    }
    return out;
}

RangeGateState stateOfRecord(const WeightProfile& profile, const Json& r) {
    RangeGateState st;
    const std::string agreement = r["agreement"].asString();
    if (agreement != "not run" && agreement != "pass" && agreement != "fail") { st.why = "the gate record has no agreement field"; return st; }
    if (profile.sha256.empty() || r["profile_sha256"].asString() != profile.sha256) { st.why = "the gate record names another profile sha256"; return st; }
    st.agreement = agreement;
    if (r["verdict"].asString() != "pass") { st.why = "the gate record's C0-C10 verdict is " + r["verdict"].asString(); return st; }
    st.gated = true;
    st.lockedUtc = r["locked_utc"].asString();
    return st;
}
}  // namespace

RangeGateState rangeGateStateBy(const WeightProfile& profile, const std::optional<std::string>& gateRecordText) {
    const auto records = gateRecords(gateRecordText);
    if (records.empty()) {
        RangeGateState st;
        st.why = gateRecordText && !gateRecordText->empty() ? "the gate record is not mg.range_gate/1" : "no MG-3707 gate record";
        return st;
    }
    // The last record naming this profile's sha256 decides; with none, report why the last record does not apply.
    for (auto it = records.rbegin(); it != records.rend(); ++it)
        if (!profile.sha256.empty() && (*it)["profile_sha256"].asString() == profile.sha256) return stateOfRecord(profile, *it);
    return stateOfRecord(profile, records.back());
}

RangeGateState rangeGateState(const WeightProfile& profile) {
    const auto text = embeddedResource("analysis.gate." + profile.name);
    return rangeGateStateBy(profile, text.empty() ? std::nullopt : std::optional<std::string>(text));
}

std::string rangeProfileLabel(const WeightProfile& profile, const RangeGateState& gate) {
    const std::string prefix = profile.sha256.substr(0, 12);
    return gate.gated ? profile.name + " locked " + (gate.lockedUtc.empty() ? std::string("(no date)") : gate.lockedUtc) + " sha256 " + prefix
                      : profile.name + " unlocked sha256 " + prefix;
}

Result<WeightProfile> rangeLatestLockedBy(const std::string& name, const std::optional<std::string>& gateText,
                                          const std::map<std::string, std::string>& documents) {
    if (!rangeProfileName(name)) return profileError("'" + name + "' is not a range profile name");
    if (rangeIndustrialName(name))
        return Error{"range.genre_ineligible", "there is no range-industrial profile (decision 259): industrial charts use range-metal"};
    if (rangeCandidateName(name))
        return Error{"range.candidate_not_target", "candidate profile " + name + " is never an optimisation target; adoption is an owner step (amendment 15)"};
    const auto records = gateRecords(gateText);
    for (auto it = records.rbegin(); it != records.rend(); ++it) {
        const Json& r = *it;
        if (r["verdict"].asString() != "pass") continue;
        const std::string res = r["profile_resource"].isString() ? r["profile_resource"].asString() : rangeProfileResourceId(name);
        const auto doc = documents.find(res);
        if (doc == documents.end() || doc->second.empty()) continue;
        if (auto d = Json::parse(doc->second); d.ok() && d.value()["prototype"].isBool() && d.value()["prototype"].asBool()) continue;  // never locks
        auto p = readRangeProfileDocument(doc->second);
        if (!p || p->name != name || p->sha256 != r["profile_sha256"].asString()) continue;
        const RangeGateState st = stateOfRecord(p.value(), r);
        if (!st.gated) continue;  // a record without a valid agreement field does not lock
        if (st.agreement == "fail")
            return Error{"range.agreement_failed", "the latest lock of " + name + " (" + rangeProfileLabel(p.value(), st) +
                                                       ") failed the listening agreement; refused as a target until a new owner decision"};
        if (st.labelled()) p.value().basis += "; " + std::string(kRangeUnvalidatedLabel);
        return p;
    }
    return Error{"range.not_gated", "range profile " + name + " has no MG-3707 lock (no gate record with verdict pass names an embedded profile sha256)"};
}

Result<WeightProfile> rangeLockedBySha256By(const std::string& name, const std::string& sha256, const std::optional<std::string>& gateText,
                                            const std::map<std::string, std::string>& documents) {
    for (const auto& r : gateRecords(gateText)) {
        if (r["profile_sha256"].asString() != sha256 || r["verdict"].asString() != "pass") continue;
        const std::string res = r["profile_resource"].isString() ? r["profile_resource"].asString() : rangeProfileResourceId(name);
        const auto doc = documents.find(res);
        if (doc == documents.end()) continue;
        if (auto d = Json::parse(doc->second); d.ok() && d.value()["prototype"].isBool() && d.value()["prototype"].asBool()) continue;
        auto p = readRangeProfileDocument(doc->second);
        if (!p || p->name != name || p->sha256 != sha256 || !stateOfRecord(p.value(), r).gated) continue;
        if (stateOfRecord(p.value(), r).labelled()) p.value().basis += "; " + std::string(kRangeUnvalidatedLabel);
        return p;
    }
    return Error{"range.not_gated", "no lock of " + name + " names profile sha256 " + sha256};
}

namespace {
std::map<std::string, std::string> lockDocuments(const std::string& name, const std::string& gateText) {
    std::map<std::string, std::string> docs;
    const std::string def = rangeProfileResourceId(name);
    docs[def] = embeddedResource(def);
    for (const auto& r : gateRecords(gateText.empty() ? std::nullopt : std::optional<std::string>(gateText)))
        if (r["profile_resource"].isString() && startsWith(r["profile_resource"].asString(), "analysis.profile." + name))
            docs[r["profile_resource"].asString()] = embeddedResource(r["profile_resource"].asString());
    return docs;
}
}  // namespace

Result<WeightProfile> rangeLockedBySha256(const std::string& name, const std::string& sha256) {
    const auto text = embeddedResource("analysis.gate." + name);
    return rangeLockedBySha256By(name, sha256, text.empty() ? std::nullopt : std::optional<std::string>(text), lockDocuments(name, text));
}

Result<WeightProfile> rangeLatestLocked(const std::string& name) {
    const auto text = embeddedResource("analysis.gate." + name);
    std::map<std::string, std::string> docs;
    const std::string def = rangeProfileResourceId(name);
    docs[def] = embeddedResource(def);
    for (const auto& r : gateRecords(text.empty() ? std::nullopt : std::optional<std::string>(text)))
        if (r["profile_resource"].isString() && startsWith(r["profile_resource"].asString(), "analysis.profile." + name))
            docs[r["profile_resource"].asString()] = embeddedResource(r["profile_resource"].asString());
    return rangeLatestLockedBy(name, text.empty() ? std::nullopt : std::optional<std::string>(text), docs);
}

Result<WeightProfile> rangeReportProfile(const std::string& name) {
    if (auto locked = rangeLatestLocked(name)) return locked;
    return embeddedRangeProfile(name);
}

namespace {
Status allowedBy(const WeightProfile& profile, const RangeGateState& st) {
    if (!st.gated)
        return Status::fail("range.not_gated", "range profile " + profileVersion(profile) + " is not an optimisation target: " + st.why);
    if (st.agreement == "fail")
        return Status::fail("range.agreement_failed", "range profile " + profileVersion(profile) +
                                                          " failed the listening agreement; it is refused as a target until a new owner decision");
    return okStatus();
}
}  // namespace

Status optimisationTargetAllowedBy(const WeightProfile& profile, const std::optional<std::string>& gateRecordText) {
    if (!rangeProfile(profile)) return okStatus();
    return allowedBy(profile, rangeGateStateBy(profile, gateRecordText));
}

Status optimisationTargetAllowed(const WeightProfile& profile) {
    if (!rangeProfile(profile)) return okStatus();
    return allowedBy(profile, rangeGateState(profile));
}

}  // namespace mg::analysis
