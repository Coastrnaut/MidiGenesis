// MG-3040: section contrast contributions listed apart. See midigenesis/analysis/section_contrast_parts.h.
#include "midigenesis/analysis/section_contrast_parts.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <set>

#include "metric_families.h"
#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

namespace {

constexpr const char* kFields[] = {"onset", "voicing", "dynamics", "density", "material"};

struct Measure {
    double onsets = 0, velSum = 0, pitched = 0;
    std::set<Tick> pitchedStarts;
    std::array<double, kContrastOnsetGrid> grid{};
    std::array<double, 12> pcs{};
};

Measure measure(const Composition& c, Tick a, Tick b) {
    Measure m;
    for (const auto& t : c.tracks) {
        const bool pitched = detail::isPitched(t);
        for (const auto& n : t.notes) {
            if (n.start < a || n.start >= b) continue;
            m.onsets += 1;
            m.velSum += n.velocity;
            const BarPosition pos = c.timeMap.tickToBar(n.start);
            const Tick len = std::max<Tick>(1, c.timeMap.ticksPerBar(pos.bar));
            const auto step = std::clamp<long long>(static_cast<long long>(pos.tickInBar) * kContrastOnsetGrid / len, 0, kContrastOnsetGrid - 1);
            m.grid[static_cast<std::size_t>(step)] += 1;
            if (pitched) {
                m.pitched += 1;
                m.pitchedStarts.insert(n.start);
                m.pcs[static_cast<std::size_t>(((n.pitch % 12) + 12) % 12)] += 1;
            }
        }
    }
    return m;
}

template <std::size_t N>
double halfL1(const std::array<double, N>& x, double nx, const std::array<double, N>& y, double ny) {
    double d = 0;
    for (std::size_t i = 0; i < N; ++i) d += std::fabs(x[i] / nx - y[i] / ny);
    return d / 2.0;
}

double relative(double x, double y) {
    const double hi = std::max(x, y);
    return hi > 0 ? std::fabs(x - y) / hi : 0.0;
}

Json optional(const std::optional<double>& v) { return v ? Json(*v) : Json(); }

}  // namespace

SectionContrastPartsReport sectionContrastPartsReport(const Composition& c) {
    SectionContrastPartsReport r;
    const auto segs = songContrastSegments(c);
    r.source = segs.empty() ? "none" : segs.front().declared ? "declared" : "fallback_8_bar_blocks";
    struct Measured {
        std::string label;
        int bars;
        Measure m;
    };
    std::vector<Measured> kept;
    for (const auto& s : segs) {
        const Tick a = c.timeMap.barToTick(std::max(0, s.startBar)), b = c.timeMap.barToTick(std::max(0, s.startBar + std::max(0, s.bars)));
        Measure m = measure(c, a, b);
        ContrastPartsSegment seg{s.label, s.startBar, s.bars, static_cast<int>(m.onsets), false, {}};
        if (!(m.onsets > 0 && s.bars > 0)) {
            seg.skipped = true;
            seg.reason = "no onset";
        }
        r.segments.push_back(seg);
        if (!seg.skipped) kept.push_back({s.label, s.bars, std::move(m)});
    }
    if (kept.size() < 2) {
        r.reason = "fewer than two segments with onsets";
        return r;
    }
    for (std::size_t i = 0; i + 1 < kept.size(); ++i) {
        const Measure& X = kept[i].m;
        const Measure& Y = kept[i + 1].m;
        ContrastPartsPair p;
        p.from = kept[i].label;
        p.to = kept[i + 1].label;
        p.onset = halfL1(X.grid, X.onsets, Y.grid, Y.onsets);
        p.dynamics = std::fabs(X.velSum / X.onsets - Y.velSum / Y.onsets) / 127.0;
        p.density = relative(X.onsets / kept[i].bars, Y.onsets / kept[i + 1].bars);
        if (X.pitched > 0 && Y.pitched > 0) {
            p.voicing = relative(X.pitched / double(X.pitchedStarts.size()), Y.pitched / double(Y.pitchedStarts.size()));
            p.material = halfL1(X.pcs, X.pitched, Y.pcs, Y.pitched);
        } else {
            p.reasons["voicing"] = p.reasons["material"] = "no pitched onset";
        }
        r.pairs.push_back(std::move(p));
    }
    return r;
}

Json sectionContrastPartsJson(const SectionContrastPartsReport& r) {
    Json segs = Json::array(), pairs = Json::array();
    for (const auto& s : r.segments) {
        Json j = Json::object();
        j["label"] = s.label;
        j["first_bar"] = s.firstBar;
        j["bars"] = s.bars;
        j["onsets"] = s.onsets;
        j["skipped"] = s.skipped;
        if (s.skipped) j["reason"] = s.reason;
        segs.push(j);
    }
    for (const auto& p : r.pairs) {
        Json j = Json::object();
        j["from"] = p.from;
        j["to"] = p.to;
        j["onset"] = p.onset;
        j["voicing"] = optional(p.voicing);
        j["dynamics"] = p.dynamics;
        j["density"] = p.density;
        j["material"] = optional(p.material);
        Json reasons = Json::object();
        for (const auto& [k, v] : p.reasons) reasons[k] = v;
        j["reasons"] = reasons;
        pairs.push(j);
    }
    Json out = Json::object();
    out["schema"] = kSectionContrastPartsSchema;
    out["source"] = r.source;
    out["segments"] = segs;
    out["pairs"] = pairs;
    out["reason"] = r.reason.empty() ? Json() : Json(r.reason);
    return out;
}

Status checkSectionContrastParts(const Json& report) {
    if (report["schema"].asString() != kSectionContrastPartsSchema) return Status::fail("section.parts.schema", "not a section contrast parts report");
    for (const auto& s : report["segments"].asArray()) {
        if (s["onsets"].asInt() == 0 && !s["skipped"].asBool()) return Status::fail("section.parts.skipped", "segment " + s["label"].asString() + " has no onset and is not flagged");
        if (s["skipped"].asBool() && s["reason"].asString().empty()) return Status::fail("section.parts.skipped", "skipped segment " + s["label"].asString() + " has no reason");
    }
    for (const auto& p : report["pairs"].asArray()) {
        for (const char* f : kFields) {
            const Json& v = p[f];
            if (v.isNull()) {
                if (p["reasons"][f].asString().empty()) return Status::fail("section.parts.field", std::string(f) + " is missing (null without a reason)");
            } else if (!v.isNumber() || v.asDouble() < 0.0 || v.asDouble() > 1.0) {
                return Status::fail("section.parts.field", std::string(f) + " is not a number in [0, 1]");
            }
        }
    }
    return okStatus();
}

}  // namespace mg::analysis
