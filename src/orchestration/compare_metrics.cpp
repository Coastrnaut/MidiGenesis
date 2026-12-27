// Compare metrics (MG-502). See include/midigenesis/orchestration/compare_metrics.h.
#include "midigenesis/orchestration/compare_metrics.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/ai/model_names.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/localization.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_store.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool symbolic(const analysis::MetricSpec* s) { return s && s->family != "audio"; }

std::string num(double v) {
    char b[48];
    std::snprintf(b, sizeof b, "%.4g", v);
    return b;
}

std::string signedNum(double v) { return (v > 0 ? "+" : "") + num(v); }

struct Column {
    ComparedColumn info;
    const Composition* music = nullptr;
    std::map<std::string, analysis::MetricValue> values;
};

Json valueJson(const ComparedValue& v) {
    Json j = Json::object();
    j["unknown"] = Json(v.unknown);
    j["explanation"] = Json(v.explanation);
    j["fit"] = Json(analysis::targetFitName(v.fit));
    if (!v.unknown) {
        j["raw"] = Json(std::isfinite(v.raw) ? v.raw : 0.0);
        j["value"] = Json(v.value);
        j["confidence"] = Json(v.confidence);
    }
    if (v.delta) {
        j["delta"] = Json(*v.delta);
        j["deltaConfidence"] = Json(v.deltaConfidence);
    }
    return j;
}

}  // namespace

std::string MetricComparisonRow::text(const std::vector<ComparedColumn>& columns) const {
    std::string t = id + " (" + units + "; higher means " + direction + "; advisory range " + num(targetLow) + ".." + num(targetHigh) +
                    " from " + targetSource + "):";
    for (std::size_t i = 0; i < values.size() && i < columns.size(); ++i) {
        const auto& v = values[i];
        t += " " + columns[i].label + " = ";
        if (v.unknown) {
            t += "unknown (" + v.explanation + ")";
        } else {
            t += num(v.raw) + " " + units + " [normalized " + num(v.value) + ", confidence " + num(v.confidence) + ", " +
                 analysis::targetFitName(v.fit) + "]";
            if (v.delta) t += " difference " + signedNum(*v.delta) + " (confidence " + num(v.deltaConfidence) + ")";
        }
        t += ";";
    }
    return t;
}

std::string LocalizedMetricFinding::text() const {
    return metric + " in " + label + " (" + kind + ", bars " + std::to_string(startBar + 1) + "-" + std::to_string(endBar) + "): value " +
           num(value) + ", " + signedNum(deviation) + " from the typical value, confidence " + num(confidence) + ". Advisory: " + suggestion;
}

Json MetricComparison::toJson() const {
    Json j = Json::object();
    j["schema"] = Json(kMetricComparisonSchema);
    j["metricSchema"] = Json(metricSchema);
    j["registeredMetrics"] = Json(static_cast<std::int64_t>(registeredMetrics));
    j["style"] = Json(style);
    j["styleSource"] = Json(styleSource);
    j["basesDiffer"] = Json(basesDiffer);
    j["disclaimer"] = Json(disclaimer);
    Json cols = Json::array();
    for (const auto& c : columns) {
        Json o = Json::object();
        o["label"] = Json(c.label);
        o["base"] = Json(c.base);
        o["candidate"] = Json(c.candidate);
        o["task"] = Json(c.task);
        o["role"] = Json(c.role);
        o["providerProfile"] = Json(c.providerProfile);
        o["model"] = Json(c.model);
        if (!c.servedModel.empty()) o["servedModel"] = Json(c.servedModel);  // MG-3798
        o["mock"] = Json(c.mock);
        o["revision"] = Json(c.revision);
        o["versionHash"] = Json(c.versionHash);
        o["baseRevision"] = Json(c.baseRevision);
        if (c.storedMeasuresAgree) o["storedMeasuresAgree"] = Json(*c.storedMeasuresAgree);
        cols.push(std::move(o));
    }
    j["columns"] = std::move(cols);
    Json rs = Json::array();
    for (const auto& r : rows) {
        Json o = Json::object();
        o["id"] = Json(r.id);
        o["family"] = Json(r.family);
        o["units"] = Json(r.units);
        o["direction"] = Json(r.direction);
        o["confidenceRule"] = Json(r.confidenceRule);
        o["targetLow"] = Json(r.targetLow);
        o["targetHigh"] = Json(r.targetHigh);
        o["targetSource"] = Json(r.targetSource);
        o["changed"] = Json(r.changed);
        Json vs = Json::array();
        for (const auto& v : r.values) vs.push(valueJson(v));
        o["values"] = std::move(vs);
        rs.push(std::move(o));
    }
    j["rows"] = std::move(rs);
    Json lm = Json::array();
    for (const auto& m : localizedMetrics) lm.push(Json(m));
    j["localizedMetrics"] = std::move(lm);
    Json fs = Json::array();
    for (const auto& f : findings) {
        Json o = Json::object();
        o["column"] = Json(static_cast<std::int64_t>(f.column));
        o["metric"] = Json(f.metric);
        o["kind"] = Json(f.kind);
        o["label"] = Json(f.label);
        o["startBar"] = Json(f.startBar);
        o["endBar"] = Json(f.endBar);
        o["track"] = Json(f.track);
        o["value"] = Json(f.value);
        o["deviation"] = Json(f.deviation);
        o["confidence"] = Json(f.confidence);
        o["suggestion"] = Json(f.suggestion);
        Json ns = Json::array();
        for (auto n : f.notes) ns.push(Json(static_cast<std::int64_t>(n)));
        o["notes"] = std::move(ns);
        fs.push(std::move(o));
    }
    j["findings"] = std::move(fs);
    if (!fingerprint.empty()) j["fingerprint"] = Json(fingerprint);
    return j;
}

std::string MetricComparison::text() const {
    std::string t = std::string(disclaimer) + "\n";
    t += "Compared: ";
    for (std::size_t i = 0; i < columns.size(); ++i) {
        const auto& c = columns[i];
        if (i) t += "; ";
        t += c.label + (i == 0 ? " (reference)" : "") + " = version " + c.revision + " (hash " + c.versionHash.substr(0, 12) + ")";
        if (!c.base) t += ", role " + c.role + ", " + (c.mock ? "scripted test result" : c.providerProfile + " " + ai::modelNamesText(c.servedModel, c.model));
    }
    t += "\nMetric registry " + metricSchema + " (" + std::to_string(registeredMetrics) + " metrics); target ranges: " +
         (style.empty() ? std::string("registry neutral ranges (no style)") : "style " + style + " (" + styleSource + ")") + ".";
    if (basesDiffer) t += " The candidates were prepared against different base versions.";
    t += "\nFingerprint " + fingerprint + "\n";
    for (const auto& r : rows) t += "- " + r.text(columns) + "\n";
    if (!findings.empty()) {
        t += "Localized findings (advisory; nothing is changed):\n";
        for (const auto& f : findings) t += "  " + columns[f.column].label + ": " + f.text() + "\n";
    }
    return t;
}

Result<MetricComparison> compareCandidateMetrics(ws::WorkspaceService& song, const CompareMetricsRequest& request) {
    if (request.candidates.empty() || request.candidates.size() > kMaxComparedCandidates)
        return fail("orch.compare.count", "choose between 1 and 8 stored candidates to compare");
    {
        std::set<std::string> seen;
        for (const auto& c : request.candidates)
            if (!seen.insert(c).second) return fail("orch.compare.duplicate", "candidate " + c.substr(0, 12) + " is chosen twice");
    }
    std::vector<std::string> metricIds = request.metrics;
    if (metricIds.empty()) {
        for (const auto& s : analysis::metricRegistry())
            if (symbolic(&s) && std::find(metricIds.begin(), metricIds.end(), s.id) == metricIds.end()) metricIds.push_back(s.id);
    }
    for (const auto& id : metricIds)
        if (!symbolic(analysis::findMetricSpec(id))) return fail("orch.compare.metric", "'" + id + "' is not a registered symbolic metric");
    if (request.localize)
        for (const auto& id : *request.localize)
            if (!symbolic(analysis::findMetricSpec(id))) return fail("orch.compare.metric", "'" + id + "' is not a registered symbolic metric");

    // Load every input first; any failure refuses the whole comparison.
    std::vector<LoadedCandidate> loaded;
    loaded.reserve(request.candidates.size());
    for (const auto& h : request.candidates) {
        auto l = loadCandidate(song, h);
        if (!l.ok()) return l.error();
        loaded.push_back(std::move(l).take());
    }
    std::optional<ws::Snapshot> base;
    if (request.baseReference) {
        auto b = song.snapshotAt(loaded.front().record.baseRevision.str());
        if (!b.ok()) return b.error();
        if (b.value().token.str() != loaded.front().record.baseToken)
            return fail("orch.compare.base", "the base version of the first candidate does not match its recorded token");
        base = std::move(b).take();
    }

    std::vector<Column> cols;
    if (base) {
        Column c;
        c.info.label = "base";
        c.info.base = true;
        c.info.revision = base->revision.id.str();
        c.info.versionHash = base->revision.envelopeHash;
        c.info.baseRevision = c.info.revision;
        c.music = &base->envelope.score;
        cols.push_back(std::move(c));
    }
    for (std::size_t i = 0; i < loaded.size(); ++i) {
        const auto& l = loaded[i];
        Column c;
        c.info.label = "candidate " + std::to_string(i + 1);
        c.info.candidate = l.recordHash;
        c.info.task = l.record.task.str();
        c.info.role = l.record.provenance.role;
        c.info.providerProfile = l.record.provenance.providerProfile;
        c.info.model = l.record.provenance.model;
        c.info.servedModel = l.record.provenance.servedModel;
        c.info.mock = l.record.provenance.mock;
        c.info.revision = l.record.candidateRevision.str();
        c.info.versionHash = l.record.candidateHash;
        c.info.baseRevision = l.record.baseRevision.str();
        c.music = &l.envelope.score;
        if (l.record.evaluation.metricsAvailable) {
            std::map<std::string, std::optional<double>> now;
            for (const auto& m : analysis::computeMetrics(l.envelope.score))
                now[m.id] = (!m.unknown && std::isfinite(m.value)) ? std::optional<double>(m.value) : std::nullopt;
            bool agree = now.size() == l.record.evaluation.candidateMetrics.size();
            for (const auto& [id, v] : l.record.evaluation.candidateMetrics) {
                auto it = now.find(id);
                if (it == now.end() || it->second.has_value() != v.has_value() || (v && std::fabs(*v - *it->second) > 1e-9)) agree = false;
            }
            c.info.storedMeasuresAgree = agree;
        }
        cols.push_back(std::move(c));
    }
    for (auto& c : cols)
        for (auto& v : analysis::computeSymbolicMetrics(*c.music)) c.values.emplace(v.id, std::move(v));

    MetricComparison out;
    out.metricSchema = analysis::kMetricSchemaVersion;
    out.registeredMetrics = analysis::metricCount();
    out.disclaimer = kCompareMetricsDisclaimer;
    if (request.style) {
        out.style = *request.style;
        out.styleSource = "chosen";
    } else {
        out.style = analysis::styleFrom(*cols.front().music);
        out.styleSource = out.style.empty() ? "none" : "song metadata";
    }
    for (const auto& l : loaded)
        if (l.record.baseRevision != loaded.front().record.baseRevision) out.basesDiffer = true;
    for (const auto& c : cols) out.columns.push_back(c.info);

    for (const auto& id : metricIds) {
        const analysis::MetricSpec* spec = analysis::findMetricSpec(id);
        MetricComparisonRow row;
        row.id = id;
        row.family = spec->family;
        row.units = spec->units;
        row.direction = spec->direction;
        row.confidenceRule = spec->confidence;
        const auto st = out.style.empty() ? std::nullopt : analysis::findStyleTarget(out.style, id);
        row.targetLow = st ? st->low : spec->targetLow;
        row.targetHigh = st ? st->high : spec->targetHigh;
        row.targetSource = st ? "style:" + out.style : kRegistryNeutralRange;
        const analysis::MetricValue* ref = nullptr;
        for (std::size_t k = 0; k < cols.size(); ++k) {
            ComparedValue v;
            auto it = cols[k].values.find(id);
            if (it != cols[k].values.end()) {
                const auto& m = it->second;
                v.unknown = m.unknown || !std::isfinite(m.value);
                v.explanation = m.explanation;
                v.fit = analysis::interpretMetric(m, out.style);
                if (!v.unknown) {
                    v.raw = m.raw;
                    v.value = m.value;
                    v.confidence = m.confidence;
                }
                if (k == 0) {
                    ref = &m;
                } else if (!v.unknown && ref && !ref->unknown && std::isfinite(ref->value)) {
                    v.delta = m.value - ref->value;
                    v.deltaConfidence = std::min(m.confidence, ref->confidence);
                    if (*v.delta != 0.0) row.changed = true;
                }
            } else {
                v.explanation = "not computed for this version";
            }
            row.values.push_back(std::move(v));
        }
        out.rows.push_back(std::move(row));
    }

    // Localized findings on candidate columns.
    if (request.localize) {
        out.localizedMetrics = *request.localize;
    } else {
        std::vector<std::pair<double, std::string>> moved;
        for (const auto& r : out.rows) {
            double m = 0.0;
            for (const auto& v : r.values)
                if (v.delta) m = std::max(m, std::fabs(*v.delta));
            if (m > 0.0) moved.emplace_back(m, r.id);
        }
        std::sort(moved.begin(), moved.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
        for (std::size_t i = 0; i < moved.size() && i < kDefaultLocalizedMetrics; ++i) out.localizedMetrics.push_back(moved[i].second);
    }
    for (std::size_t k = 0; k < cols.size(); ++k) {
        if (cols[k].info.base) continue;
        for (const auto& id : out.localizedMetrics) {
            auto L = analysis::localizeMetric(*cols[k].music, id);
            if (!L.ok()) continue;  // an unlocalizable metric yields no findings
            const auto& loc = L.value();
            for (std::size_t i = 0; i < loc.flagged.size() && i < kMaxFindingsPerMetric; ++i) {
                const auto& s = loc.slices[loc.flagged[i].slice];
                LocalizedMetricFinding f;
                f.column = k;
                f.metric = id;
                f.kind = analysis::sliceKindName(s.kind);
                f.label = s.label;
                f.startBar = s.startBar;
                f.endBar = s.endBar;
                f.track = s.track;
                f.value = s.value;
                f.deviation = s.deviation;
                f.confidence = loc.flagged[i].confidence;
                f.suggestion = loc.flagged[i].suggestion;
                f.notes = s.noteIds;
                out.findings.push_back(std::move(f));
            }
        }
    }
    out.fingerprint = sha256Hex(out.toJson().dump());
    return out;
}

// ---------------- MG-1385 section values ----------------

std::string SectionRef::text() const {
    const std::string shown = name.empty() ? "Section" : name;
    if (bars <= 1) return shown + ", bar " + std::to_string(startBar + 1);
    return shown + ", bars " + std::to_string(startBar + 1) + "-" + std::to_string(startBar + bars);
}

std::string sectionValueText(const analysis::SectionValue& value, const std::string& units) {
    if (!value.measured) return "unmeasured (" + value.reason + ")";
    return num(value.raw) + (units.empty() ? "" : " " + units);
}

Result<SectionMeasures> measureSections(ws::WorkspaceService& song, const MetricComparison& comparison) {
    // The columns name the exact versions that were compared.
    std::vector<Composition> music;
    for (const auto& c : comparison.columns) {
        if (c.base) {
            auto b = song.snapshotAt(c.revision);
            if (!b.ok()) return b.error();
            music.push_back(b.value().envelope.score);
        } else {
            auto l = loadCandidate(song, c.candidate);
            if (!l.ok()) return l.error();
            music.push_back(l.value().envelope.score);
        }
    }
    auto refOf = [](const Section& s) { return SectionRef{s.label, s.startBar, s.bars}; };
    SectionMeasures out;
    for (const auto& m : music)
        for (const auto& s : m.sections) {
            if (s.startBar < 0 || s.bars < 1) continue;
            const SectionRef ref = refOf(s);
            if (std::find(out.sections.begin(), out.sections.end(), ref) == out.sections.end()) out.sections.push_back(ref);
        }
    std::sort(out.sections.begin(), out.sections.end(), [](const SectionRef& a, const SectionRef& b) {
        if (a.startBar != b.startBar) return a.startBar < b.startBar;
        return a.bars != b.bars ? a.bars < b.bars : a.name < b.name;
    });
    for (const auto& m : music) {
        std::vector<std::map<std::string, analysis::SectionValue>> column;
        for (const auto& ref : out.sections) {
            const auto it = std::find_if(m.sections.begin(), m.sections.end(), [&](const Section& s) { return refOf(s) == ref; });
            column.push_back(it == m.sections.end() ? std::map<std::string, analysis::SectionValue>{} : analysis::measureSection(m, *it));
        }
        out.values.push_back(std::move(column));
    }
    return out;
}

Result<SectionLines> sectionLines(const SectionMeasures& measures, const std::vector<std::string>& metrics) {
    SectionLines out;
    out.sections = measures.sections;
    for (std::size_t i = 0; i < metrics.size(); ++i) {
        const analysis::MetricSpec* spec = analysis::findMetricSpec(metrics[i]);
        if (!symbolic(spec)) return fail("orch.compare.metric", "'" + metrics[i] + "' is not a registered symbolic metric");
        if (i >= kMaxSectionMetrics) {
            ++out.leftOut;
            continue;
        }
        for (std::size_t c = 0; c < measures.values.size(); ++c) {
            SectionLine line;
            line.metric = metrics[i];
            line.units = spec->units;
            line.column = c;
            for (const auto& section : measures.values[c]) {
                const auto it = section.find(metrics[i]);
                analysis::SectionValue v;
                if (section.empty()) v.reason = kNoSuchSection;
                else if (it == section.end()) v.reason = "not computed for this version";
                else v = it->second;
                line.values.push_back(std::move(v));
            }
            out.lines.push_back(std::move(line));
        }
    }
    return out;
}

analysis::ComparisonSample comparisonSample(const MetricComparison& c) { return analysis::singleSampleStatement(c.columns.size()); }

}  // namespace mg::orch
