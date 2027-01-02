// Adherence instrument (MG-1029 split of brief_adherence.cpp; MG-668, R6-007): adherence targets from JSON, text or a
// brief, the instrument plan from MGL, the plan-vs-brief and score-vs-targets report and the requested-form check.
// See brief_adherence.h. Read-only, deterministic, offline, Qt-free.
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/chord_beat_fit.h"
#include "midigenesis/analysis/chord_fit_span.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "adherence_util.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

using namespace adherence_detail;

namespace {

std::string keyText(const KeySignature& k) { return theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale)) + " " + k.scale; }

std::string modeFamily(const std::string& s) {
    if (s == "minor" || s == "aeolian" || s == "harmonic_minor" || s == "melodic_minor") return "minor";
    if (s == "major" || s == "ionian") return "major";
    return s;
}

// Signed shortest tonic distance in semitones, -5..6.
int tonicDistance(int requested, int actual) {
    int d = ((actual - requested) % 12 + 12) % 12;
    return d > 6 ? d - 12 : d;
}

double round6(double v) { return std::round(v * 1e6) / 1e6; }

std::string numText(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.6g", v);
    return buf;
}

std::string meterText(const std::pair<int, int>& m) { return std::to_string(m.first) + "/" + std::to_string(m.second); }
double quartersPerBar(const std::pair<int, int>& m) { return 4.0 * m.first / m.second; }

std::string foldLabel(std::string s) {
    for (auto& ch : s) ch = ch == '_' ? ' ' : static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

// One field verdict. pass/margin null when not given or not estimable.
Json fieldJson(bool given, const std::string& requested, const std::string& actual, std::optional<bool> pass, std::optional<double> margin,
               const char* unit, const char* tolerance) {
    Json f = Json::object();
    f["given"] = Json(given);
    f["requested"] = given ? Json(requested) : Json();
    f["actual"] = Json(actual);
    f["pass"] = pass ? Json(*pass) : Json();
    f["margin"] = margin ? Json(round6(*margin)) : Json();
    f["unit"] = Json(unit);
    f["tolerance"] = Json(tolerance);
    return f;
}

Json notGiven(const std::string& actual, const char* unit, const char* tolerance) {
    return fieldJson(false, "", actual, std::nullopt, std::nullopt, unit, tolerance);
}

// Bars of a composition: the bar of its end, rounded up inside a bar.
int compositionBars(const Composition& c) {
    const Tick end = c.endTick();
    if (end <= 0) return 0;
    const auto pos = c.timeMap.tickToBar(end);
    return pos.bar + (pos.tickInBar > 0 ? 1 : 0);
}

std::vector<int> scaleSet(const KeySignature& k) {
    auto s = theory::findScale(k.scale);
    if (!s.ok()) return {};
    auto pcs = theory::scalePitchClasses(k.tonic, s.value());
    std::sort(pcs.begin(), pcs.end());
    return pcs;
}

std::vector<int> pcSet(std::vector<int> v) {
    for (auto& x : v) x = ((x % 12) + 12) % 12;
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

std::string chordText(const ChordEvent& ch) {
    std::string s = ch.symbol.empty() ? theory::spellPitchClass(ch.root, false) : ch.symbol;
    s += " [";
    for (std::size_t i = 0; i < ch.pitchClasses.size(); ++i) s += (i ? " " : "") + std::to_string(ch.pitchClasses[i]);
    return s + "]";
}

// The last chord (by start, stable) sounding at tick t.
const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* best = nullptr;
    for (const auto& ch : chords)
        if (ch.start <= t && t < ch.start + std::max<Tick>(ch.duration, 1) && (!best || ch.start >= best->start)) best = &ch;
    return best;
}

Json sectionDetail(std::size_t index, const SectionTarget* req, const Section* act, bool pass) {
    Json d = Json::object();
    d["index"] = Json(static_cast<std::int64_t>(index));
    d["requested_label"] = req ? Json(req->label) : Json();
    d["requested_bars"] = req ? Json(req->bars) : Json();
    d["actual_label"] = act ? Json(act->label) : Json();
    d["actual_bars"] = act ? Json(act->bars) : Json();
    d["label_match"] = (req && act) ? Json(foldLabel(req->label) == foldLabel(act->label)) : Json(false);
    d["pass"] = Json(pass);
    return d;
}

// Plan vs brief: declared values on both sides.
// MG-2724 (specs/2724-*/contracts/adherence-pickup.md): the pickup asked for, the one the compiled plan has, and whether the song's first
// note comes before its first downbeat. Every tick in the song's PPQ; a verdict of nothing.
Json pickupJson(const InstrumentPlan& plan, const Composition& song) {
    const auto ticks = [&](const Rational& quarters) {
        const Rational t = quarters * Rational(song.timeMap.ppq());
        return t.den == 1 ? Json(static_cast<std::int64_t>(t.num)) : Json();
    };
    // A song has a pickup bar when its first bar is shorter than its second one; else its first downbeat is its start.
    const Tick firstBar = song.timeMap.barToTick(1);
    const Tick downbeat = firstBar < song.timeMap.barToTick(2) - firstBar ? firstBar : 0;
    std::optional<Tick> first;
    for (const Track& t : song.tracks)
        for (const Note& n : t.notes)
            if (!first || n.start < *first) first = n.start;
    Json out = Json::object();
    out["requested"] = Json(JsonObject{{"length", Json(plan.pickup->length)}, {"ticks", ticks(plan.pickup->quarters)}});
    out["realised_ticks"] = ticks(plan.realised.timeMap.tickToQuarters(plan.realised.timeMap.barToTick(1)));
    out["downbeat_tick"] = Json(static_cast<std::int64_t>(downbeat));
    out["first_note_tick"] = first ? Json(static_cast<std::int64_t>(*first)) : Json();
    out["margin_ticks"] = first ? Json(static_cast<std::int64_t>(downbeat - *first)) : Json();
    out["sounds_before_downbeat"] = Json(first && *first < downbeat);
    return out;
}

Json planVsBrief(const AdherenceTargets& b, const InstrumentPlan& plan) {
    const AdherenceTargets& p = plan.targets;
    Json out = Json::object();
    auto stated = [&](const char* field, Json& f) {
        for (const auto& [k, v] : b.statedInText)
            if (k == field) f["stated_in_text"] = Json(v);
    };
    const std::string pTempo = p.tempo ? numText(*p.tempo) : "none";
    if (b.tempo && p.tempo) {
        const double m = *p.tempo - *b.tempo;
        out["tempo"] = fieldJson(true, numText(*b.tempo), pTempo, std::abs(m) <= 0.5, m, "bpm", "abs(margin) <= 0.5 BPM");
    } else if (b.tempo) {
        out["tempo"] = fieldJson(true, numText(*b.tempo), pTempo, false, std::nullopt, "bpm", "abs(margin) <= 0.5 BPM");
    } else {
        out["tempo"] = notGiven(pTempo, "bpm", "abs(margin) <= 0.5 BPM");
    }
    stated("tempo", out["tempo"]);
    const std::string pMetre = p.metre ? meterText(*p.metre) : "none";
    if (b.metre) {
        std::optional<double> m;
        if (p.metre) m = quartersPerBar(*p.metre) - quartersPerBar(*b.metre);
        out["metre"] = fieldJson(true, meterText(*b.metre), pMetre, p.metre && *p.metre == *b.metre, m, "quarters_per_bar", "exact");
    } else {
        out["metre"] = notGiven(pMetre, "quarters_per_bar", "exact");
    }
    stated("metre", out["metre"]);
    const std::string pKey = p.key ? keyText(*p.key) : "none";
    if (b.key) {
        std::optional<double> m;
        bool ok = false;
        if (p.key) {
            m = tonicDistance(b.key->tonic, p.key->tonic);
            ok = p.key->tonic == b.key->tonic && modeFamily(p.key->scale) == modeFamily(b.key->scale);
        }
        out["key"] = fieldJson(true, keyText(*b.key), pKey, ok, m, "semitones", "declared tonic and mode family equal");
    } else {
        out["key"] = notGiven(pKey, "semitones", "declared tonic and mode family equal");
    }
    stated("key", out["key"]);
    const int planBars = p.lengthBars.value_or(compositionBars(plan.realised));
    if (b.lengthBars) {
        const double m = planBars - *b.lengthBars;
        out["length"] = fieldJson(true, std::to_string(*b.lengthBars), std::to_string(planBars), std::abs(m) <= 1.0, m, "bars", "abs(margin) <= 1 bar");
    } else if (b.lengthSeconds) {
        const Composition& r = plan.realised;
        const double secs = r.timeMap.tickToSeconds(r.timeMap.barToTick(planBars));
        const double barSecs = r.timeMap.tickToSeconds(r.timeMap.ticksPerBar(0));
        const double m = secs - *b.lengthSeconds;
        out["length"] = fieldJson(true, numText(*b.lengthSeconds), numText(round6(secs)), std::abs(m) <= barSecs + 1e-6, m, "seconds",
                                  "abs(margin) <= one bar");
    } else {
        out["length"] = notGiven(std::to_string(planBars), "bars", "abs(margin) <= 1 bar");
    }
    stated("length", out["length"]);
    const std::size_t pCount = p.sections ? p.sections->size() : 0;
    if (b.sections) {
        const auto& req = *b.sections;
        JsonArray detail;
        bool all = pCount == req.size();
        for (std::size_t i = 0; i < std::max(req.size(), pCount); ++i) {
            const SectionTarget* r = i < req.size() ? &req[i] : nullptr;
            Section a;
            const Section* ap = nullptr;
            if (i < pCount) {
                a.label = (*p.sections)[i].label;
                a.bars = (*p.sections)[i].bars;
                ap = &a;
            }
            const bool ok = r && ap && r->bars == ap->bars;
            all = all && ok;
            detail.push_back(sectionDetail(i, r, ap, ok));
        }
        Json f = fieldJson(true, std::to_string(req.size()), std::to_string(pCount), all, static_cast<double>(pCount) - static_cast<double>(req.size()),
                           "sections", "count and bars per section equal");
        f["detail"] = Json(std::move(detail));
        out["sections"] = std::move(f);
    } else {
        out["sections"] = notGiven(std::to_string(pCount), "sections", "count and bars per section equal");
    }
    stated("sections", out["sections"]);
    return out;
}

const AdherenceItem* promptItem(const AdherenceReport& r, const char* name) {
    for (const auto& i : r.items)
        if (i.constraint == name) return &i;
    return nullptr;
}

}  // namespace

Result<AdherenceTargets> adherenceTargetsFromJson(const Json& j) {
    if (!j.isObject()) return bad("type", "the brief must be a JSON object");
    if (!j.contains("schema") || !j["schema"].isString() || j["schema"].asString() != kBriefTargetsSchema) {
        auto b = adherenceBriefFromJson(j);
        if (!b.ok()) return b.error();
        return adherenceTargetsFromBrief(b.value());
    }
    static const std::set<std::string, std::less<>> known = {"schema", "brief_id", "tempo_bpm", "metre", "key", "length_bars", "sections", "hints"};
    for (const auto& [k, v] : j.asObject())
        if (!known.count(k)) return bad("field", "unknown brief-targets field '" + k + "'");
    AdherenceTargets t;
    t.source = "brief_targets";
    auto target = [&](const char* name, const char* field) -> Result<const Json*> {
        if (!j.contains(name)) return static_cast<const Json*>(nullptr);
        const Json& o = j[name];
        if (!o.isObject() || !o.contains("value")) return bad("type", std::string(name) + " must be an object with value and stated_in_text");
        for (const auto& [k, v] : o.asObject())
            if (k != "value" && k != "stated_in_text") return bad("field", std::string(name) + ": unknown field '" + k + "'");
        if (o.contains("stated_in_text")) {
            if (!o["stated_in_text"].isBool()) return bad("type", std::string(name) + ".stated_in_text must be a boolean");
            t.statedInText.emplace_back(field, o["stated_in_text"].asBool());
        }
        return &o["value"];
    };
    auto tempo = target("tempo_bpm", "tempo");
    if (!tempo.ok()) return tempo.error();
    if (const Json* v = tempo.value()) {
        auto n = numberFrom(*v, "tempo_bpm.value");
        if (!n.ok()) return n.error();
        if (n.value() < 20 || n.value() > 400) return bad("value", "tempo_bpm.value must lie in 20..400 BPM");
        t.tempo = n.value();
    }
    auto metre = target("metre", "metre");
    if (!metre.ok()) return metre.error();
    if (const Json* v = metre.value()) {
        auto s = stringFrom(*v, "metre.value", 8);
        if (!s.ok()) return s.error();
        auto m = meterFromText(s.value(), "metre.value");
        if (!m.ok()) return m.error();
        t.metre = m.value();
    }
    auto key = target("key", "key");
    if (!key.ok()) return key.error();
    if (const Json* v = key.value()) {
        auto s = stringFrom(*v, "key.value", 32);
        if (!s.ok()) return s.error();
        auto k = keyFromText(s.value(), "key.value");
        if (!k.ok()) return k.error();
        t.key = k.value();
    }
    auto length = target("length_bars", "length");
    if (!length.ok()) return length.error();
    if (const Json* v = length.value()) {
        if (!v->isInt() || v->asInt() < 1 || v->asInt() > 100000) return bad("value", "length_bars.value must be a whole number >= 1");
        t.lengthBars = static_cast<int>(v->asInt());
    }
    auto sections = target("sections", "sections");
    if (!sections.ok()) return sections.error();
    if (const Json* v = sections.value()) {
        if (!v->isArray()) return bad("type", "sections.value must be an array");
        std::vector<SectionTarget> list;
        for (std::size_t i = 0; i < v->asArray().size(); ++i) {
            const Json& s = v->asArray()[i];
            const std::string at = "sections.value[" + std::to_string(i) + "]";
            if (!s.isObject()) return bad("type", at + " must be an object");
            for (const auto& [k, x] : s.asObject())
                if (k != "name" && k != "bars") return bad("field", at + ": unknown field '" + k + "'");
            auto name = stringFrom(s["name"], at + ".name", 64);
            if (!name.ok()) return name.error();
            if (!s["bars"].isInt() || s["bars"].asInt() < 1 || s["bars"].asInt() > 10000) return bad("value", at + ".bars must be a whole number >= 1");
            list.push_back({name.value(), static_cast<int>(s["bars"].asInt())});
        }
        t.sections = std::move(list);
    }
    if (!t.tempo && !t.metre && !t.key && !t.lengthBars && !t.sections) return bad("empty", "the brief states nothing to check");
    return t;
}

Result<AdherenceTargets> adherenceTargetsFromText(std::string_view text) {
    std::size_t i = 0;
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF)
        i = 3;
    auto j = Json::parse(text.substr(i), Json::Limits{1024u * 1024u, 64, 100000});
    if (!j.ok()) return bad("type", "the brief is not valid JSON: " + j.error().message);
    return adherenceTargetsFromJson(j.value());
}

AdherenceTargets adherenceTargetsFromBrief(const AdherenceBrief& b) {
    AdherenceTargets t;
    t.source = b.source == "mgl" ? "mgl" : "brief";
    if (!b.promptText.empty()) t.reading = static_cast<int>(b.reading);  // MG-4254: named as brief_reading
    if (b.prompt) {
        t.tempo = b.prompt->tempo;
        t.metre = b.prompt->meter;
        t.key = b.prompt->key;
        t.lengthSeconds = b.prompt->durationSeconds;
    }
    if (b.structure && !b.structure->sections.empty()) {
        std::vector<SectionTarget> list;
        int total = 0;
        for (const auto& s : b.structure->sections) {
            list.push_back({s.label, s.bars.value_or(0)});
            total += s.bars.value_or(0);
        }
        t.sections = std::move(list);
        if (b.source == "mgl" && total > 0) t.lengthBars = total;
    }
    return t;
}

Result<InstrumentPlan> instrumentPlanFromMgl(std::string_view text) {
    if (text.size() > kMaxBriefMglBytes) return Error{"adherence.plan.size", "the plan is larger than 256 KiB"};
    const mgl::PlanLoad load = mgl::loadPlanSource(text);
    auto firstError = [](const std::vector<mgl::Diagnostic>& ds) {
        for (const auto& d : ds)
            if (d.severity == mgl::Severity::Error) return mgl::formatDiagnostic(d);
        return std::string("no diagnostic");
    };
    if (!load.document) return Error{"adherence.plan.load", "the plan does not load: " + firstError(load.diagnostics)};
    const mgl::Document& doc = *load.document;
    mgl::CompileOptions o;
    o.seed = 1;
    auto compiled = mgl::compile(doc, o);
    if (!compiled.ok()) return Error{"adherence.plan.compile", "the plan does not compile: " + firstError(compiled.diagnostics)};
    InstrumentPlan p;
    p.realised = std::move(*compiled.composition);
    p.targets.source = "plan";
    if (doc.key) {
        auto k = keyFromText(doc.key->tonic + " " + doc.key->mode, "KEY");
        if (k.ok()) p.targets.key = k.value();
    }
    if (doc.pickup) p.pickup = PickupTarget{doc.pickup->toString(), doc.pickup->value() * Rational(4)};
    if (!doc.tempos.empty()) p.targets.tempo = doc.tempos.front().bpm;
    if (!doc.meters.empty()) p.targets.metre = std::pair<int, int>{doc.meters.front().numerator, doc.meters.front().denominator};
    if (!doc.sections.empty()) {
        std::vector<SectionTarget> list;
        int total = 0;
        for (const auto& s : doc.sections) {
            list.push_back({s.name, s.bars});
            total += s.bars;
        }
        p.targets.sections = std::move(list);
        p.targets.lengthBars = total;
    }
    return p;
}

Result<Json> adherenceInstrumentJson(const AdherenceTargets* brief, const InstrumentPlan& plan, const Composition& score) {
    const AdherenceTargets& pt = plan.targets;
    Json out = Json::object();
    out["schema"] = Json(kInstrumentSchema);
    out["interpretation"] = Json("adherence to the plan and brief, field by field; not a judgement of musical quality");
    std::vector<std::string> failed;
    auto collect = [&](const char* part, const Json& fields) {
        for (const auto& [name, f] : fields.asObject())
            if (f["pass"].isBool() && !f["pass"].asBool()) failed.push_back(std::string(part) + "." + name);
    };
    if (brief) {
        Json pvb = planVsBrief(*brief, plan);
        collect("plan_vs_brief", pvb);
        out["plan_vs_brief"] = std::move(pvb);
        out["brief_source"] = Json(brief->source);
        if (brief->reading) out["brief_reading"] = Json(static_cast<std::int64_t>(*brief->reading));  // MG-4254
    }

    // ---- score vs plan ----
    Json svp = Json::object();
    ai::ConstraintSet q;  // wrapped MG-084 check: tempo and meter items only
    q.tempo = pt.tempo;
    q.meter = pt.metre;
    const AdherenceReport pr = promptAdherence(q, score);
    const double bpm = std::round(score.timeMap.bpmAt(0) * 1000.0) / 1000.0;  // MIDI stores whole microseconds per quarter
    if (const AdherenceItem* it = promptItem(pr, "tempo"))
        svp["tempo"] = fieldJson(true, numText(*pt.tempo), numText(round6(bpm)), it->satisfied, bpm - *pt.tempo, "bpm", "abs(margin) <= 0.5 BPM");
    else
        svp["tempo"] = notGiven(numText(round6(bpm)), "bpm", "abs(margin) <= 0.5 BPM");
    const auto m0 = score.timeMap.meterAtBar(0);
    const std::pair<int, int> sMetre{m0.numerator, m0.denominator};
    if (const AdherenceItem* it = promptItem(pr, "meter"))
        svp["metre"] = fieldJson(true, meterText(*pt.metre), meterText(sMetre), it->satisfied, quartersPerBar(sMetre) - quartersPerBar(*pt.metre),
                                 "quarters_per_bar", "exact");
    else
        svp["metre"] = notGiven(meterText(sMetre), "quarters_per_bar", "exact");

    // Realised key: notes only. The declared key and the chord map are never read for the verdict.
    const KeyEstimate realised = estimateKey(score, KeyEvidence::NotesOnly);
    const KeyEstimate shipped = estimateKey(score, KeyEvidence::NotesAndFinalChord);
    // MG-3519: an undefined estimate (no pitched note, or a flat distribution) is reported as "cannot be estimated",
    // never as the legacy C major; its key verdict did not run (pass and margin null). Defined estimates are unchanged.
    std::optional<std::string> realisedUndefined, shippedUndefined;
    {
        KeyOptions o;
        o.mode = KeyMode::NotesOnly;
        if (const auto r = estimateKeyWith(score, o); r.ok() && (!r.value().defined || !r.value().key))
            realisedUndefined = keyNotEstimableText(r.value().reason);
        if (const auto r = estimateKeyWith(score, KeyOptions{}); r.ok() && (!r.value().defined || !r.value().key))
            shippedUndefined = keyNotEstimableText(r.value().reason);
    }
    std::string rule = "tonic_and_mode";
    if (pt.key) {
        // MG-1054 (FR-006): the shared notes-only verdict; pass only when met (never on an undefined, tied or
        // third-poor estimate), modal targets need the tonic too.
        const KeyVerdict v = keyVerdictNotesOnly(*pt.key, score);
        rule = v.rule;
        Json f = v.reason == kKeyModeNotJudged  // MG-4920: shown, neither passed nor failed
                     ? fieldJson(true, keyText(*pt.key), keyText(realised.key), std::nullopt, std::nullopt, "semitones",
                                 "not judged: the estimate names only major and minor keys")
                 : realisedUndefined
                     ? fieldJson(true, keyText(*pt.key), *realisedUndefined, std::nullopt, std::nullopt, "semitones",
                                 "notes-only realised key equals the plan key (rule)")
                     : fieldJson(true, keyText(*pt.key), keyText(realised.key), v.status == "met", tonicDistance(pt.key->tonic, realised.key.tonic),
                                 "semitones", "notes-only realised key equals the plan key (rule)");
        f["rule"] = Json(rule);
        f["evidence"] = Json("notes_only");
        f["status"] = Json(v.status);
        f["reason"] = Json(v.reason);
        JsonArray tied;
        for (const auto& k : v.tiedKeys) tied.emplace_back(keyText(k));
        f["tied_keys"] = Json(std::move(tied));
        svp["key"] = std::move(f);
    } else {
        svp["key"] = notGiven(realisedUndefined ? *realisedUndefined : keyText(realised.key), "semitones", "notes-only realised key equals the plan key (rule)");
    }
    out["realised_key"] = Json(JsonObject{{"evidence", Json("notes_only")}, {"key", Json(realisedUndefined ? *realisedUndefined : keyText(realised.key))},
                                          {"confidence", realisedUndefined ? Json() : Json(round6(realised.correlation))}, {"rule", Json(rule)}});
    out["shipped"] = Json(JsonObject{{"evidence", Json("notes_and_final_chord")}, {"key", Json(shippedUndefined ? *shippedUndefined : keyText(shipped.key))},
                                     {"confidence", shippedUndefined ? Json() : Json(round6(shipped.correlation))}, {"label", Json("shipped")},
                                     {"note", Json("the shipped default estimate; it reads the last chord-map root and feeds no verdict")}});
    out["declared_key"] = Json(keyText(score.key));

    const int sBars = compositionBars(score);
    const int pBars = pt.lengthBars.value_or(compositionBars(plan.realised));
    svp["length"] = fieldJson(true, std::to_string(pBars), std::to_string(sBars), std::abs(sBars - pBars) <= 1, static_cast<double>(sBars - pBars),
                              "bars", "abs(margin) <= 1 bar");

    // Sections: the wrapped MG-271 check (sections by order, bars) plus the count.
    if (pt.sections) {
        StructureRequest sr;
        for (const auto& s : *pt.sections) {
            SectionRequest r;
            r.label = s.label;
            r.bars = s.bars;
            sr.sections.push_back(std::move(r));
        }
        auto rep = evaluateStructureAdherence(sr, score);
        if (!rep.ok()) return rep.error();
        std::vector<Section> actual = score.sections;
        std::stable_sort(actual.begin(), actual.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
        std::map<int, bool> okByIndex;
        for (const auto& it : rep.value().items) {
            if (it.constraint != "section.exists" && it.constraint != "section.bars") continue;
            const int idx = it.region.sectionIndex;
            auto cur = okByIndex.find(idx);
            okByIndex[idx] = (cur == okByIndex.end() ? true : cur->second) && it.satisfied;
        }
        const std::size_t want = pt.sections->size();
        bool all = actual.size() == want;
        JsonArray detail;
        for (std::size_t i = 0; i < std::max(want, actual.size()); ++i) {
            const SectionTarget* r = i < want ? &(*pt.sections)[i] : nullptr;
            const Section* a = i < actual.size() ? &actual[i] : nullptr;
            auto it = okByIndex.find(static_cast<int>(i));
            const bool ok = r && a && (it == okByIndex.end() ? a->bars == r->bars : it->second);
            all = all && ok;
            detail.push_back(sectionDetail(i, r, a, ok));
        }
        Json f = fieldJson(true, std::to_string(want), std::to_string(actual.size()), all,
                           static_cast<double>(actual.size()) - static_cast<double>(want), "sections", "count and bars per section equal");
        f["detail"] = Json(std::move(detail));
        svp["sections"] = std::move(f);
    } else {
        svp["sections"] = notGiven(std::to_string(score.sections.size()), "sections", "count and bars per section equal");
    }

    // Chords: every plan chord against the score chord sounding at its start.
    const auto& planChords = plan.realised.chords;
    if (planChords.empty()) {
        svp["chords"] = notGiven(std::to_string(score.chords.size()), "chords", "root and pitch-class set equal per plan chord");
    } else if (score.chords.empty()) {
        Json f = fieldJson(true, std::to_string(planChords.size()), "0", std::nullopt, std::nullopt, "chords", "root and pitch-class set equal per plan chord");
        f["reason"] = Json("no chord map");
        svp["chords"] = std::move(f);
    } else {
        int mismatches = 0;
        JsonArray detail;
        for (const auto& pc : planChords) {
            const ChordEvent* sc = chordAt(score.chords, pc.start);
            const bool ok = sc && sc->root == pc.root && pcSet(sc->pitchClasses) == pcSet(pc.pitchClasses);
            if (ok) continue;
            ++mismatches;
            if (detail.size() < 16)
                detail.push_back(Json(JsonObject{{"bar", Json(score.timeMap.tickToBar(pc.start).bar + 1)},
                                                 {"requested", Json(chordText(pc))},
                                                 {"actual", sc ? Json(chordText(*sc)) : Json("none")}}));
        }
        Json f = fieldJson(true, std::to_string(planChords.size()), std::to_string(planChords.size() - static_cast<std::size_t>(mismatches)),
                           mismatches == 0, static_cast<double>(mismatches), "chords", "root and pitch-class set equal per plan chord");
        f["detail"] = Json(std::move(detail));
        svp["chords"] = std::move(f);
    }
    collect("score_vs_plan", svp);
    out["score_vs_plan"] = std::move(svp);

    // Chord fit per track (descriptive; not part of the outcome).
    JsonArray tracks;
    // MG-2039: the span reading beside the onset one (same tracks, same order), descriptive and without a pass line.
    const auto spans = spanChordFitByTrack(score, harmonicSettingsFrom(score));
    // MG-2592: the chord-beat share per track and the section-key scale rows (same tracks, same order), descriptive.
    const auto beats = chordBeatAndSectionScaleFit(score, harmonicSettingsFrom(score));
    std::size_t spanIndex = 0;
    // MG-2303: melody (lead) and voicing (chords, pad, piano, strings, guitar) shares apart, weighted by the covered ticks.
    struct GroupAcc { double weighted = 0, covered = 0; JsonArray names; };
    GroupAcc melody, voicing;
    for (const auto& t : melodyChordFitByTrack(score, harmonicSettingsFrom(score))) {
        {
            const SpanChordFit* gs = spanIndex < spans.size() ? &spans[spanIndex] : nullptr;
            const bool isMelody = t.role == "lead";
            const bool isVoicing = t.role == "chords" || t.role == "pad" || t.role == "piano" || t.role == "strings" || t.role == "guitar";
            if (isMelody || isVoicing) {
                GroupAcc& g = isMelody ? melody : voicing;
                g.names.emplace_back(t.track);
                const double cov = gs ? double(gs->coveredTicks) : 0.0;
                g.weighted += t.chordToneTime * cov;
                g.covered += cov;
            }
        }
        const SpanChordFit* sp = spanIndex < spans.size() ? &spans[spanIndex] : nullptr;
        const ChordBeatFit* cb = spanIndex < beats.tracks.size() ? &beats.tracks[spanIndex] : nullptr;
        ++spanIndex;
        Json o = Json::object();
        o["track"] = Json(t.track);
        o["role"] = Json(t.role);
        o["notes"] = Json(static_cast<std::int64_t>(t.notes));
        if (score.chords.empty()) {
            o["chord_tone_time"] = Json();
            o["strong_beat_chord_tones"] = Json();
            o["pass"] = Json();
            o["margin"] = Json();
            o["span_chord_tone_time"] = Json();
            o["uncovered_ticks"] = Json();
            o["reason"] = Json("no chord map");
        } else {
            o["chord_tone_time"] = Json(round6(t.chordToneTime));
            o["strong_beat_chord_tones"] = t.strongBeatChordTones ? Json(round6(*t.strongBeatChordTones)) : Json();
            o["pass"] = Json(t.chordToneTime >= kChordFitThreshold);
            o["margin"] = Json(round6(t.chordToneTime - kChordFitThreshold));
            o["span_chord_tone_time"] = sp && sp->share ? Json(round6(*sp->share)) : Json();
            o["uncovered_ticks"] = sp ? Json(static_cast<std::int64_t>(sp->uncoveredTicks)) : Json();
        }
        o["in_scale_time"] = Json(round6(t.inScaleTime));
        o["chord_beat_chord_tones"] = cb && cb->chordTones ? Json(round6(*cb->chordTones)) : Json();
        o["chord_beat_changes"] = Json(static_cast<std::int64_t>(cb ? cb->changes : 0));
        o["chord_beat_reason"] = cb && !cb->reason.empty() ? Json(cb->reason) : Json();
        tracks.push_back(std::move(o));
    }
    auto group = [&](GroupAcc& g, const char* none) {
        Json o = Json::object();
        const bool noChords = score.chords.empty();
        o["chord_tone_time"] = !noChords && g.covered > 0 ? Json(round6(g.weighted / g.covered)) : Json();
        o["tracks"] = Json(std::move(g.names));
        o["reason"] = noChords ? Json("no chord map") : o["tracks"].asArray().empty() ? Json(none) : Json();
        return o;
    };
    Json groups = Json::object();
    groups["melody"] = group(melody, "no melody track");
    groups["voicing"] = group(voicing, "no voicing track");
    out["chord_fit"] = Json(JsonObject{{"threshold", Json(kChordFitThreshold)}, {"threshold_status", Json("uncalibrated")},
                                       {"in_outcome", Json(false)}, {"tracks", Json(std::move(tracks))},
                                       {"span_pass_line", Json()}, {"sections", sectionScaleJson(beats.sections)}, {"groups", std::move(groups)},
                                       {"span_note", Json("span_chord_tone_time follows each note through every chord sounding under it "
                                                          "(time-weighted); no pass line until research calibrates one. chord_tone_time "
                                                          "judges the whole note by the chord at its onset (the frozen E29 reading, 0.5 line)")}});

    if (plan.pickup) out["pickup"] = pickupJson(plan, score);
    std::sort(failed.begin(), failed.end());
    JsonArray fl;
    for (const auto& f : failed) fl.emplace_back(f);
    out["outcome"] = Json(failed.empty() ? "pass" : "fail");
    out["failed_fields"] = Json(std::move(fl));
    out["note"] = Json(
        "Margins are actual minus requested. The score's key verdict uses only the notes-only realised estimate "
        "(realised_key); the shipped estimate and the declared key are shown for reference and decide nothing. Chord fit is "
        "descriptive (threshold uncalibrated). Not a judgement of musical quality.");
    return out;
}

Result<Json> scoreVsTargets(const AdherenceTargets& brief, const Composition& score) {
    InstrumentPlan plan;
    plan.targets = brief;
    plan.realised = score;
    auto r = adherenceInstrumentJson(nullptr, plan, score);
    if (!r.ok()) return r.error();
    return r.value()[std::string_view("score_vs_plan")];
}

std::vector<std::string> RequestedForm::missing() const {
    std::vector<std::string> out;
    for (const auto& f : fields)
        if (f.status == "missing") out.push_back(f.field);
    if (sectionOrder.status == "missing") out.push_back(sectionOrder.field);
    return out;
}

Json RequestedForm::toJson() const {
    Json o = Json::object();
    o["status"] = Json(status);
    o["stop_reason"] = Json(stopReason);
    Json fs = Json::array();
    for (const auto& f : fields)
        fs.push(Json(JsonObject{{"field", Json(f.field)}, {"status", Json(f.status)}, {"requested", Json(f.requested)}, {"delivered", Json(f.delivered)}}));
    o["fields"] = std::move(fs);
    // MG-2648: the section-order finding and the fixed scope statement.
    o["section_order"] = Json(JsonObject{{"field", Json(sectionOrder.field)},
                                         {"status", Json(sectionOrder.status)},
                                         {"requested", Json(sectionOrder.requested)},
                                         {"delivered", Json(sectionOrder.delivered)},
                                         {"first_difference", Json(static_cast<std::int64_t>(firstDifference))}});
    Json checks = Json::array();
    for (const char* c : {"sections", "section_order", "length", "tempo"}) checks.push(Json(c));
    Json notEstablished = Json::array();
    for (const char* c : {"human_referenced_soft_bands", "genre_soft_ranges", "musical_quality"}) notEstablished.push(Json(c));
    o["scope"] = Json(JsonObject{{"checks", std::move(checks)}, {"not_established", std::move(notEstablished)}});
    return o;
}

Result<RequestedForm> checkRequestedForm(const AdherenceTargets& brief, const Composition& delivered, bool endedNormally, std::string stopReason) {
    RequestedForm out;
    if (!endedNormally) {
        out.status = "not_checked";
        out.stopReason = stopReason.empty() ? std::string("stopped") : std::move(stopReason);
        return out;
    }
    auto svp = scoreVsTargets(brief, delivered);
    if (!svp.ok()) return svp.error();
    const Json& v = svp.value();
    bool incomplete = false;
    for (const char* field : {"sections", "length", "tempo"}) {
        const std::string name = field;
        const bool given = name == "sections" ? brief.sections.has_value() : name == "length" ? brief.lengthBars.has_value() : brief.tempo.has_value();
        const Json& f = v[std::string_view(field)];
        FormField ff;
        ff.field = name;
        ff.requested = f["requested"].isString() ? f["requested"].asString() : "";
        ff.delivered = f["actual"].isString() ? f["actual"].asString() : "";
        if (!given) {
            ff.status = "not_stated";
            ff.requested.clear();
        } else {
            ff.status = f["pass"].isBool() && f["pass"].asBool() ? "delivered" : "missing";
            if (ff.status == "missing") incomplete = true;
        }
        out.fields.push_back(std::move(ff));
    }
    // MG-2648: section order over the positions present on both sides (the count is the sections field's finding).
    // Labels compare folded (letter case, '_' as space) and without surrounding spaces.
    auto orderLabel = [](const std::string& label) {
        std::string s = foldLabel(label);
        const auto b = s.find_first_not_of(" \t");
        if (b == std::string::npos) return std::string();
        return s.substr(b, s.find_last_not_of(" \t") - b + 1);
    };
    bool labelled = false;
    if (brief.sections)
        for (const auto& s : *brief.sections)
            if (!orderLabel(s.label).empty()) labelled = true;
    if (labelled) {
        const auto& want = *brief.sections;
        const auto& got = delivered.sections;
        std::string req, act;
        for (const auto& s : want) req += (req.empty() ? "" : ",") + orderLabel(s.label);
        for (const auto& s : got) act += (act.empty() ? "" : ",") + orderLabel(s.label);
        out.sectionOrder.requested = req;
        out.sectionOrder.delivered = act;
        out.sectionOrder.status = "delivered";
        for (std::size_t i = 0; i < std::min(want.size(), got.size()); ++i)
            if (orderLabel(want[i].label) != orderLabel(got[i].label)) {
                out.sectionOrder.status = "missing";
                out.firstDifference = static_cast<int>(i) + 1;
                incomplete = true;
                break;
            }
    }
    out.status = incomplete ? "incomplete" : "complete";
    return out;
}

// ---------------- MG-1054 notes-only key verdict ----------------
std::string adherenceKeyText(const KeySignature& k) { return keyText(k); }

bool keyModeJudged(const KeySignature& key) {
    const std::string family = modeFamily(key.scale);
    if (family == "major" || family == "minor") return true;
    const auto notes = scaleSet(key);
    return !notes.empty() && (notes == scaleSet({key.tonic, "major"}) || notes == scaleSet({key.tonic, "minor"}));
}

std::string keyModeNotJudgedText(const std::string& estimatedKey) {
    return "the key can't be judged for this mode; the estimate from the notes names only major and minor keys, here " + estimatedKey;
}

KeyVerdict keyVerdictNotesOnly(const KeySignature& target, const Composition& c, KeyVerdictRule rule) {
    KeyVerdict v;
    const std::string fam = modeFamily(target.scale);
    const bool family = fam == "major" || fam == "minor";
    const bool judged = rule == KeyVerdictRule::V1 || keyModeJudged(target);
    v.rule = family ? "tonic_and_mode" : judged ? "tonic_and_pitch_class_set" : "modes_not_judged_v2";
    KeyOptions o;
    o.mode = KeyMode::NotesOnly;
    const auto est = estimateKeyWith(c, o);  // default options are valid
    if (!est.ok() || !est.value().defined || !est.value().key) {
        v.status = "not_estimable";
        v.reason = est.ok() ? est.value().reason : "empty";
        return v;
    }
    const KeyEstimateResult& r = est.value();
    v.realised = r.key;
    v.realisedText = keyText(*r.key);
    v.score = r.score;
    v.margin = r.margin;
    const auto wantSet = scaleSet(target);
    auto matches = [&](const KeySignature& k) {
        if (k.tonic != target.tonic) return false;
        if (family) return modeFamily(k.scale) == fam;
        return !wantSet.empty() && wantSet == scaleSet(k);
    };
    // Third share over the estimate's own weighted histogram (duration; Bass-role notes x bassWeight; pitched roles).
    std::vector<double> h(12, 0.0);
    double total = 0.0;
    for (const auto& t : c.tracks) {
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
        const double w = t.role == TrackRole::Bass ? o.bassWeight : 1.0;
        for (const auto& n : t.notes) h[static_cast<std::size_t>(((n.pitch % 12) + 12) % 12)] += w * static_cast<double>(n.duration);
    }
    for (double x : h) total += x;
    const int tonic = r.key->tonic;
    v.thirdShare = total > 0 ? (h[static_cast<std::size_t>((tonic + 3) % 12)] + h[static_cast<std::size_t>((tonic + 4) % 12)]) / total : 0.0;
    if (!judged) {  // MG-4920
        v.status = "not_estimable";
        v.reason = kKeyModeNotJudged;
        return v;
    }
    if (r.tied) {
        v.status = "ambiguous";
        v.reason = "tie";
        v.tiedKeys = r.tiedKeys;
        for (const auto& k : r.tiedKeys) v.targetInTie = v.targetInTie || matches(k);
        return v;
    }
    if (v.thirdShare < kKeyThirdShareMin) {
        v.status = "ambiguous";
        v.reason = "third_poor";
        v.realisedText = theory::spellPitchClass(tonic, false) + " undecided";
        return v;
    }
    v.status = matches(*r.key) ? "met" : "violated";
    return v;
}

}  // namespace mg::analysis
