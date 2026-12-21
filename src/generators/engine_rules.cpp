// MG-2128 engine rule report. See include/midigenesis/generators/engine_rules.h. Original implementation.
#include "midigenesis/generators/engine_rules.h"

#include <cmath>
#include <cstdio>

#include "midigenesis/theory/theory.h"

namespace mg::gen {

std::string ruleLevelName(RuleLevel l) { return l == RuleLevel::Hard ? "hard" : "soft"; }

bool isPitchedRole(TrackRole r) { return r != TrackRole::Drums && r != TrackRole::Percussion; }

std::vector<EngineRule> engineRules(const StrategyInfo& info, const StrategyInput& in) {
    (void)info;  // the generic set depends on the render's role and register; engine-specific rules are a later part
    const bool pitched = isPitchedRole(in.role);
    std::vector<EngineRule> r;
    r.push_back({"span", "every note starts inside the rendered bars and ends by their end", RuleLevel::Hard, true, true});
    r.push_back({"positive_duration", "every note lasts at least one tick", RuleLevel::Hard, true, true});
    r.push_back({"velocity_range", "velocity from 1 to 127", RuleLevel::Hard, true, true});
    if (pitched) {
        r.push_back({"register", "pitch inside the requested register (folded by octaves when it spans at least 11 semitones)", RuleLevel::Hard, true,
                     in.high - in.low >= 11});
        r.push_back({"scale", "the pitch class belongs to the scale of the key", RuleLevel::Soft, true, false});
        r.push_back({"strong_beat_chord_tone", "a note on a strong beat under a chord is a tone of that chord", RuleLevel::Soft, true, false});
    }
    r.push_back({"no_unison_overlap", "no two notes of the same pitch sound at once", RuleLevel::Soft, true, false});
    return r;
}

RuleReport measureRules(const StrategyInfo& info, const StrategyInput& in, const std::vector<Note>& notes) {
    RuleReport rep;
    rep.engine = info.id;
    rep.notes = notes.size();
    const Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    const auto scale = theory::findScale(in.ctx.key.scale);
    for (const auto& rule : engineRules(info, in)) {
        RuleMeasure m;
        m.rule = rule;
        m.measured = true;
        for (std::size_t i = 0; i < notes.size(); ++i) {
            const Note& n = notes[i];
            if (rule.id == "span") {
                ++m.checked;
                if (n.start < t0 || n.start >= t1 || n.end() > t1) ++m.violations;
            } else if (rule.id == "positive_duration") {
                ++m.checked;
                if (n.duration < 1) ++m.violations;
            } else if (rule.id == "velocity_range") {
                ++m.checked;
                if (n.velocity < 1 || n.velocity > 127) ++m.violations;
            } else if (rule.id == "register") {
                ++m.checked;
                if (n.pitch < in.low || n.pitch > in.high) ++m.violations;
            } else if (rule.id == "scale") {
                if (!scale) continue;
                ++m.checked;
                if (!theory::inScale(n.pitch, in.ctx.key.tonic, scale.value())) ++m.violations;
            } else if (rule.id == "strong_beat_chord_tone") {
                if (!isStrongBeat(in.ctx, n.start)) continue;
                const ChordEvent* c = in.ctx.chordAt(n.start);
                if (!c || c->pitchClasses.empty()) continue;
                ++m.checked;
                bool tone = false;
                for (int pc : c->pitchClasses) tone = tone || theory::pc(pc) == theory::pc(n.pitch);
                if (!tone) ++m.violations;
            } else if (rule.id == "no_unison_overlap") {
                ++m.checked;
                for (std::size_t j = 0; j < notes.size(); ++j) {
                    if (j == i) continue;
                    const Note& o = notes[j];
                    const bool earlier = o.start < n.start || (o.start == n.start && j < i);
                    if (earlier && o.pitch == n.pitch && n.start < o.end()) {
                        ++m.violations;
                        break;
                    }
                }
            }
        }
        m.rate = m.checked ? double(m.violations) / double(m.checked) : 0.0;
        rep.measures.push_back(std::move(m));
    }
    return rep;
}

Result<RuleReport> renderRuleReport(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& in, const RandomStream& stream) {
    auto info = reg.info(id);
    if (!info) return info.error();
    auto notes = reg.run(id, in, stream);
    if (!notes) return notes.error();
    return measureRules(info.value(), in, notes.value());
}

Status validateRuleReport(const RuleReport& report) {
    if (report.measures.empty()) return Status::fail("rules.no_rules", "the report lists no rules");
    for (const auto& m : report.measures) {
        if (m.rule.id.empty() || !m.rule.levelSet)
            return Status::fail("rules.unlabelled", "rule '" + m.rule.id + "' has no id or no hard/soft level");
        if (!m.measured)
            return Status::fail("rules.unmeasured", "rule '" + m.rule.id + "'" + (m.rule.guaranteed ? " (guaranteed)" : "") +
                                                        " has no measurement of its own");
        const double want = m.checked ? double(m.violations) / double(m.checked) : 0.0;
        if (m.violations > m.checked || std::fabs(m.rate - want) > 1e-12)
            return Status::fail("rules.bad_rate", "rule '" + m.rule.id + "': rate does not equal violations / checked");
    }
    return okStatus();
}

std::string formatRuleReport(const RuleReport& report) {
    std::string out;
    for (const auto& m : report.measures) {
        char b[64];
        std::snprintf(b, sizeof b, " %zu/%zu (%.3f)", m.violations, m.checked, m.rate);
        out += m.rule.id + " " + ruleLevelName(m.rule.level) + (m.rule.guaranteed ? " guaranteed" : " not guaranteed") + b + "\n";
    }
    return out;
}

}  // namespace mg::gen
