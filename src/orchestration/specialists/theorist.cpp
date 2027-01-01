// Music theorist role (MG-204). See include/midigenesis/orchestration/theorist.h.
// Analysis rules are textbook harmonic practice stated in our own words (functional tonic/predominant/dominant
// classes, secondary dominants, modal mixture, cadence types); key-relative analysis follows the preference-rule
// view of key and harmony (Temperley 2001, S016) and treats departures as style-relative expectations (Pearce 2018,
// S006; Krumhansl et al. 2000, S018) rather than errors. Original implementation; no corpus or published weights.
#include "midigenesis/orchestration/theorist.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <map>
#include <set>

#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/theory.h"

namespace mg::orch {

namespace {

constexpr std::array<const char*, 7> kNumerals = {"I", "II", "III", "IV", "V", "VI", "VII"};

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

struct KeyCtx {
    KeySignature key;
    std::vector<int> scalePcs;        // 7 (or more) pitch classes, degree order
    std::set<int> allowed;            // diatonic set (minor adds the raised leading tone)
    std::set<int> parallel;           // parallel major/minor collection (modal mixture)
    bool minor = false;
    bool flats = false;
    std::string text;
};

KeyCtx keyCtx(const KeySignature& k) {
    KeyCtx c;
    c.key = k;
    auto sc = theory::findScale(k.scale);
    const theory::Scale scale = sc.ok() ? sc.value() : theory::findScale("major").value();
    c.scalePcs = theory::scalePitchClasses(k.tonic, scale);
    c.allowed.insert(c.scalePcs.begin(), c.scalePcs.end());
    c.minor = std::find(scale.intervals.begin(), scale.intervals.end(), 3) != scale.intervals.end();
    if (k.scale == "minor") c.allowed.insert((k.tonic + 11) % 12);  // harmonic-minor leading tone
    const auto par = theory::findScale(c.minor ? "major" : "minor").value();
    for (int pc : theory::scalePitchClasses(k.tonic, par)) c.parallel.insert(pc);
    c.flats = theory::keyPrefersFlats(k.tonic, k.scale);
    c.text = theory::spellPitchClass(k.tonic, c.flats) + " " + k.scale;
    return c;
}

struct Parsed {
    int root = 0;
    std::vector<int> pcs;
    bool majorTriad = false, minorTriad = false, dim = false, aug = false, seventh = false;
};

Parsed parseEvent(const ChordEvent& ev) {
    Parsed p;
    auto ch = theory::parseChordSymbol(ev.symbol);
    if (ch.ok()) {
        p.root = ch.value().root;
        p.pcs = ch.value().pitchClasses();
    } else {
        p.root = ev.root;
        p.pcs = ev.pitchClasses;
    }
    auto has = [&](int iv) { return std::find(p.pcs.begin(), p.pcs.end(), (p.root + iv) % 12) != p.pcs.end(); };
    p.majorTriad = has(4) && has(7);
    p.minorTriad = has(3) && has(7);
    p.dim = has(3) && has(6) && !has(7);
    p.aug = has(4) && has(8) && !has(7);
    p.seventh = has(10) || has(11);
    return p;
}

// Degree (0..6) of a pitch class in the key's scale, or -1.
int degreeOf(const KeyCtx& k, int pc) {
    for (std::size_t i = 0; i < k.scalePcs.size() && i < 7; ++i)
        if (k.scalePcs[i] == pc) return static_cast<int>(i);
    if (k.key.scale == "minor" && pc == (k.key.tonic + 11) % 12) return 6;  // raised leading tone
    return -1;
}

std::string romanOf(const KeyCtx& k, const Parsed& p) {
    int d = degreeOf(k, p.root);
    std::string prefix;
    if (d < 0) {
        // chromatic root: name it relative to the nearest scale degree above (flat) or below (sharp)
        int up = degreeOf(k, (p.root + 1) % 12), down = degreeOf(k, (p.root + 11) % 12);
        if (up >= 0) {
            d = up;
            prefix = "b";
        } else if (down >= 0) {
            d = down;
            prefix = "#";
        } else {
            return "?";
        }
    }
    std::string n = kNumerals[static_cast<std::size_t>(d)];
    if (p.minorTriad || p.dim) n = lower(n);
    if (p.dim) n += "o";
    if (p.aug) n += "+";
    if (p.seventh) n += "7";
    return prefix + n;
}

std::string functionOfDegree(int d) {
    if (d == 0 || d == 2 || d == 5) return "tonic";
    if (d == 1 || d == 3) return "predominant";
    return "dominant";  // 4, 6
}

bool isDiatonic(const KeyCtx& k, const Parsed& p) {
    return std::all_of(p.pcs.begin(), p.pcs.end(), [&](int pc) { return k.allowed.count(pc) > 0; });
}

// Diatonic triad on the scale degree nearest to `pc` (ties downward), as a chord symbol.
std::string nearestDiatonic(const KeyCtx& k, int pc) {
    int best = -1, bestDist = 99;
    for (int off : {0, -1, 1, -2, 2}) {
        const int d = degreeOf(k, ((pc + off) % 12 + 12) % 12);
        if (d >= 0 && std::abs(off) < bestDist) {
            best = d;
            bestDist = std::abs(off);
        }
        if (best >= 0) break;
    }
    if (best < 0) best = 0;
    const auto& s = k.scalePcs;
    const int r = s[static_cast<std::size_t>(best)];
    const int t = s[static_cast<std::size_t>((best + 2) % s.size())], f = s[static_cast<std::size_t>((best + 4) % s.size())];
    const int third = ((t - r) % 12 + 12) % 12, fifth = ((f - r) % 12 + 12) % 12;
    std::string q = third == 3 ? (fifth == 6 ? "dim" : "m") : (fifth == 8 ? "aug" : "");
    auto c = theory::makeChord(r, q);
    return c.ok() ? c.value().symbol(k.flats) : theory::spellPitchClass(r, k.flats);
}

std::string tonicSymbol(const KeyCtx& k) {
    auto c = theory::makeChord(k.key.tonic, k.minor ? "m" : "");
    return c.ok() ? c.value().symbol(k.flats) : theory::spellPitchClass(k.key.tonic, k.flats);
}

std::string cadenceBetween(const Parsed& pa, int da, int db) {
    const bool dominantPrev = (da == 4 && pa.majorTriad) || (da == 6 && pa.dim);
    if (dominantPrev && db == 0) return "authentic";
    if (da == 3 && db == 0) return "plagal";
    if (da == 4 && pa.majorTriad && db == 5) return "deceptive";
    if (db == 4) return "half";
    return "none";
}

}  // namespace

std::string findingSeverityName(FindingSeverity s) {
    switch (s) {
        case FindingSeverity::Info: return "info";
        case FindingSeverity::Warning: return "warning";
        case FindingSeverity::Error: return "error";
    }
    return "info";
}

TheoryReview reviewHarmony(const Snapshot& snapshot, const TheoryOptions& options, const RoleContext& ctx) {
    TheoryReview rv;
    rv.provenance.role = kMusicTheoristRole;
    const Composition& c = snapshot.project.score;
    const mgl::Document& plan = snapshot.project.plan;

    // key in force per chord: the MGL realization when it matches the score, else score key + key changes
    std::map<Tick, KeySignature> spanKey;
    if (auto tl = mgl::buildTimeline(plan); tl.ok()) {
        auto real = mgl::realizeHarmony(plan, *tl.timeline);
        for (const auto& sp : real.spans) {
            if (!sp.key.tonic.empty()) {
                auto pc = theory::pitchClassFromName(sp.key.tonic);
                if (pc.ok()) spanKey[sp.start] = KeySignature{pc.value(), sp.key.mode};
            }
        }
    }
    auto keyAt = [&](const ChordEvent& ev, int bar0) {
        if (auto it = spanKey.find(ev.start); it != spanKey.end()) return it->second;
        KeySignature k = c.key;
        for (const auto& kc : c.keyChanges)
            if (kc.bar <= bar0) k = kc.key;
        return k;
    };
    auto sectionAt = [&](int bar0) -> const Section* {
        for (const auto& s : c.sections)
            if (bar0 >= s.startBar && bar0 < s.startBar + s.bars) return &s;
        return nullptr;
    };
    bool openEnding = false;
    std::string openEndingId;
    for (const auto& k : snapshot.constraints)
        if ((k.kind == ConstraintKind::Harmony || k.kind == ConstraintKind::Narrative) && lower(k.value).find("open ending") != std::string::npos) {
            openEnding = true;
            openEndingId = k.id;
        }

    const std::size_t n = c.chords.size();
    std::vector<Parsed> parsed(n);
    std::vector<KeyCtx> keys;
    std::vector<int> degrees(n, -1);
    keys.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const ChordEvent& ev = c.chords[i];
        const int bar0 = c.timeMap.tickToBar(ev.start).bar;
        keys.push_back(keyCtx(keyAt(ev, bar0)));
        parsed[i] = parseEvent(ev);
        ChordAnalysis a;
        a.index = i;
        a.bar = bar0 + 1;
        a.chord = ev.symbol;
        a.key = keys[i].text;
        const Section* s = sectionAt(bar0);
        a.section = s ? s->label : "";
        a.diatonic = isDiatonic(keys[i], parsed[i]);
        a.roman = romanOf(keys[i], parsed[i]);
        degrees[i] = a.diatonic ? degreeOf(keys[i], parsed[i].root) : -1;
        a.function = a.diatonic ? functionOfDegree(degrees[i]) : "chromatic";
        rv.chords.push_back(a);
    }

    auto add = [&](TheoryFinding f) {
        if (rv.findings.size() >= options.maxFindings) {
            rv.truncated = true;
            return;
        }
        if (f.locked) {
            f.suggestion.clear();
            f.explanation += " The chord is locked, so no change is proposed.";
        }
        rv.findings.push_back(std::move(f));
    };
    auto base = [&](std::size_t i, std::string code, FindingSeverity sev) {
        TheoryFinding f;
        f.code = std::move(code);
        f.severity = sev;
        f.bar = rv.chords[i].bar;
        f.chordIndex = i;
        f.chord = rv.chords[i].chord;
        f.roman = rv.chords[i].roman;
        f.function = rv.chords[i].function;
        f.section = rv.chords[i].section;
        f.key = rv.chords[i].key;
        f.locked = c.chords[i].locked;
        return f;
    };
    auto where = [&](std::size_t i) {
        return "Bar " + std::to_string(rv.chords[i].bar) + (rv.chords[i].section.empty() ? "" : " (" + rv.chords[i].section + ")") + ": " + rv.chords[i].chord;
    };

    // 1. diatonic membership and exceptions
    for (std::size_t i = 0; i < n; ++i) {
        if (rv.chords[i].diatonic) continue;
        const KeyCtx& k = keys[i];
        const Parsed& p = parsed[i];
        // secondary dominant: major triad / dominant seventh a fifth above a diatonic non-tonic degree
        if (p.majorTriad && !(p.seventh && std::find(p.pcs.begin(), p.pcs.end(), (p.root + 11) % 12) != p.pcs.end())) {
            const int targetPc = (p.root + 5) % 12;
            const int td = degreeOf(k, targetPc);
            if (td > 0) {
                // target numeral in the case of its diatonic triad (minor third -> lowercase)
                const int tThird = ((k.scalePcs[static_cast<std::size_t>((td + 2) % k.scalePcs.size())] - k.scalePcs[static_cast<std::size_t>(td)]) % 12 + 12) % 12;
                const std::string numeral = kNumerals[static_cast<std::size_t>(td)];
                const std::string target = tThird == 3 ? lower(numeral) : numeral;
                const bool resolves = i + 1 < n && parsed[i + 1].root == targetPc;
                TheoryFinding f = base(i, resolves ? "theory.secondary_dominant" : "theory.unresolved_secondary", resolves ? FindingSeverity::Info : FindingSeverity::Warning);
                f.roman = std::string(p.seventh ? "V7/" : "V/") + target;
                f.function = "dominant";
                rv.chords[i].roman = f.roman;
                rv.chords[i].function = "dominant";
                if (resolves) {
                    f.exception = true;
                    f.exceptionReason = "secondary dominant resolving to its target";
                    f.explanation = where(i) + " is " + f.roman + " in " + k.text + ", a chromatic secondary dominant that resolves to " + rv.chords[i + 1].chord +
                                    " in bar " + std::to_string(rv.chords[i + 1].bar) + "; an intentional exception to the diatonic set.";
                } else {
                    f.suggestion = nearestDiatonic(k, p.root);
                    f.explanation = where(i) + " is " + f.roman + " in " + k.text + " but does not resolve to its target; consider " + f.suggestion +
                                    " or follow it with the target chord.";
                }
                add(f);
                continue;
            }
        }
        // modal mixture
        if (std::all_of(p.pcs.begin(), p.pcs.end(), [&](int pc) { return k.parallel.count(pc) > 0 || k.allowed.count(pc) > 0; })) {
            TheoryFinding f = base(i, "theory.borrowed_chord", FindingSeverity::Info);
            f.exception = true;
            f.exceptionReason = std::string("modal mixture from the parallel ") + (k.minor ? "major" : "minor");
            f.explanation = where(i) + " (" + f.roman + ") is borrowed from the parallel " + (k.minor ? "major" : "minor") + " of " + k.text +
                            "; modal mixture is an accepted colour, kept as an explained exception.";
            add(f);
            continue;
        }
        TheoryFinding f = base(i, "theory.non_diatonic", FindingSeverity::Warning);
        f.suggestion = nearestDiatonic(k, p.root);
        f.explanation = where(i) + " (" + f.roman + ") lies outside " + k.text + " and is neither a resolving secondary dominant nor a borrowed chord; the nearest diatonic chord is " +
                        f.suggestion + ".";
        add(f);
    }

    // 2. functional grammar: dominant to predominant retrogression
    for (std::size_t i = 0; i + 1 < n; ++i) {
        if (degrees[i] < 0 || degrees[i + 1] < 0) continue;
        if (rv.chords[i].function == "dominant" && rv.chords[i + 1].function == "predominant" && keys[i].text == keys[i + 1].text) {
            TheoryFinding f = base(i + 1, "theory.retrogression", FindingSeverity::Warning);
            f.suggestion = tonicSymbol(keys[i + 1]);
            f.explanation = where(i + 1) + " (" + rv.chords[i + 1].roman + ", predominant) follows " + rv.chords[i].chord + " (" + rv.chords[i].roman +
                            ", dominant) in bar " + std::to_string(rv.chords[i].bar) +
                            ": a dominant-to-predominant retrogression in common-practice grammar (common in rock styles); resolving to " + f.suggestion + " restores the tonic.";
            add(f);
        }
    }

    // 3. static harmony
    for (std::size_t i = 0; i < n;) {
        std::size_t j = i;
        while (j + 1 < n && c.chords[j + 1].symbol == c.chords[i].symbol) ++j;
        const int lastBar = c.timeMap.tickToBar(std::max<Tick>(c.chords[j].start, c.chords[j].start + c.chords[j].duration - 1)).bar + 1;
        const int span = lastBar - rv.chords[i].bar + 1;
        if (span > options.staticBars) {
            TheoryFinding f = base(i, "theory.static_harmony", FindingSeverity::Info);
            f.explanation = where(i) + " is held for " + std::to_string(span) + " bars (bars " + std::to_string(rv.chords[i].bar) + "-" + std::to_string(lastBar) +
                            "); intentional in drone or modal styles, otherwise consider a change of harmony.";
            add(f);
        }
        i = j + 1;
    }

    // 4. section-end cadences against the plan's cadence goals
    for (const auto& s : c.sections) {
        std::size_t last = n;
        for (std::size_t i = 0; i < n; ++i) {
            const int b0 = rv.chords[i].bar - 1;
            if (b0 >= s.startBar && b0 < s.startBar + s.bars) last = i;
        }
        if (last == n || last == 0) continue;
        const std::string cad = degrees[last - 1] >= 0 && degrees[last] >= 0 && keys[last].text == keys[last - 1].text
                                    ? cadenceBetween(parsed[last - 1], degrees[last - 1], degrees[last])
                                    : "none";
        std::string goal;
        std::string harmonyName;
        for (const auto& st : plan.sections)
            if (st.name == s.label && st.harmony) harmonyName = *st.harmony;
        if (harmonyName.empty() && !plan.harmonies.empty()) harmonyName = "main";
        int progressionBars = 0;
        for (const auto& h : plan.harmonies)
            if (h.name == harmonyName) {
                progressionBars = static_cast<int>(mgl::expandHarmonyBars(h).size());
                for (const auto& g : h.cadences)
                    if (!g.bar || *g.bar == progressionBars) goal = g.type;
            }
        TheoryFinding f = base(last, "theory.cadence", FindingSeverity::Info);
        f.explanation = "Section " + s.label + " ends in bar " + std::to_string(rv.chords[last].bar) + " with " + rv.chords[last - 1].chord + " -> " + rv.chords[last].chord + " (" +
                        rv.chords[last - 1].roman + " -> " + rv.chords[last].roman + "): " + (cad == "none" ? "no cadence" : "a " + cad + " cadence") + ".";
        if (!goal.empty() && goal != cad) {
            f.code = "theory.cadence_goal_missed";
            f.severity = FindingSeverity::Warning;
            const int endsAt = progressionBars > 0 ? ((s.bars - 1) % progressionBars) + 1 : 0;
            f.explanation += " The plan's harmony " + harmonyName + " sets a " + goal + " cadence at its bar " + std::to_string(progressionBars) + ", but the " +
                             std::to_string(s.bars) + "-bar section ends on bar " + std::to_string(endsAt) + " of the " + std::to_string(progressionBars) +
                             "-bar progression; make the section a multiple of " + std::to_string(progressionBars) + " bars or move the goal.";
        }
        add(f);
    }

    // 5. tonal target: the final chord
    if (n > 0 && options.expectTonicEnding) {
        const std::size_t i = n - 1;
        const bool tonic = degrees[i] == 0;
        TheoryFinding f = base(i, tonic ? "theory.tonal_target_met" : "theory.tonal_target", tonic ? FindingSeverity::Info : FindingSeverity::Warning);
        if (tonic) {
            f.explanation = where(i) + " closes the piece on the tonic of " + keys[i].text + ".";
        } else if (openEnding) {
            f.exception = true;
            f.exceptionReason = "intentional open ending (constraint " + openEndingId + ")";
            f.explanation = where(i) + " (" + rv.chords[i].roman + ") ends the piece away from the tonic of " + keys[i].text + "; constraint " + openEndingId +
                            " asks for an open ending, so this is an explained exception.";
        } else {
            f.suggestion = tonicSymbol(keys[i]);
            f.explanation = where(i) + " (" + rv.chords[i].roman + ") ends the piece away from the tonic of " + keys[i].text + "; ending on " + f.suggestion +
                            " meets the tonal target.";
        }
        add(f);
    }

    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const TheoryFinding& a, const TheoryFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.chordIndex != b.chordIndex) return a.chordIndex < b.chordIndex;
        return a.code < b.code;
    });
    for (const auto& f : rv.findings) {
        if (f.severity == FindingSeverity::Warning) ++rv.warnings;
        if (f.severity == FindingSeverity::Error) ++rv.errors;
        if (f.exception) ++rv.exceptions;
    }
    const std::string key0 = n > 0 ? keys[0].text : keyCtx(c.key).text;
    rv.summary = "Reviewed " + std::to_string(n) + " chords in " + key0 + ": " + std::to_string(rv.warnings) + " warnings, " + std::to_string(rv.exceptions) +
                 " explained exceptions, " + std::to_string(rv.findings.size()) + " findings in total.";

    // optional commentary over the symbolic findings only
    if (ctx.provider) {
        Json brief = Json::object();
        brief["key"] = key0;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            const auto& f = rv.findings[i];
            Json o = Json::object();
            o["code"] = f.code;
            o["bar"] = f.bar;
            o["chord"] = f.chord;
            o["roman"] = f.roman;
            o["severity"] = findingSeverityName(f.severity);
            o["exception"] = f.exception;
            fs.push(o);
        }
        brief["findings"] = fs;
        ai::StructuredRequest req;
        req.model = ctx.model;
        req.system = "You are the music theorist role of an offline-first MIDI composition tool. Write a short commentary (at most 600 characters) on the "
                     "harmony findings given as JSON. Answer with one JSON object only: {\"commentary\": string}. Do not mention artists or existing songs.";
        req.turns = {{"user", brief.dump()}};
        Json schema = Json::object();
        schema["type"] = "object";
        Json props = Json::object();
        Json cs = Json::object();
        cs["type"] = "string";
        cs["maxLength"] = 600;
        props["commentary"] = cs;
        schema["properties"] = props;
        Json reqd = Json::array();
        reqd.push("commentary");
        schema["required"] = reqd;
        schema["additionalProperties"] = false;
        req.outputSchema = schema;
        req.maxTokens = ctx.budget.roleOutputLimit > 0 ? ctx.budget.maxOutputTokens : std::min(ctx.budget.maxOutputTokens, 400);  // MG-1313: a saved role limit replaces the default
        const ProviderAnswer ans = askProvider(*ctx.provider, std::move(req), ctx.budget, rv.provenance, ctx.tools.get());
        std::string why;
        if (!ans.ok) {
            why = ans.failure;
        } else {
            const Json& t = ans.data["commentary"];
            const std::string s = t.isString() ? t.asString() : std::string();
            const std::string l = lower(s);
            if (s.empty() || s.size() > 600 || !mgl::isValidUtf8(s) || std::any_of(s.begin(), s.end(), [](char ch) { return static_cast<unsigned char>(ch) < 0x20 && ch != '\n'; }))
                why = "invalid commentary";
            else if (l.find("in the style of") != std::string::npos || l.find("sounds like") != std::string::npos)
                why = "commentary references an artist or song";
            else
                rv.commentary = s;
        }
        if (!why.empty()) {
            rv.provenance.source = ProvenanceSource::Offline;
            rv.provenance.fallbackReason = why;
        }
    }
    return rv;
}

std::optional<ChangeRequest> theoristProposal(const TheoryReview& review, const Snapshot& snapshot) {
    const Composition& c = snapshot.project.score;
    const mgl::Document& plan = snapshot.project.plan;
    auto tl = mgl::buildTimeline(plan);
    if (!tl.ok()) return std::nullopt;
    const auto real = mgl::realizeHarmony(plan, *tl.timeline);
    std::map<Tick, const mgl::ChordSpan*> byStart;
    for (const auto& sp : real.spans) byStart[sp.start] = &sp;
    // harmony bars with any locked occurrence are never revised
    std::set<std::pair<std::string, int>> lockedBars;
    for (const auto& ev : c.chords)
        if (ev.locked)
            if (auto it = byStart.find(ev.start); it != byStart.end()) lockedBars.insert({it->second->harmony, it->second->harmonyBar});
    std::map<std::pair<std::string, int>, std::vector<std::string>> revised;
    std::vector<std::string> reasons;
    for (const auto& f : review.findings) {
        if (f.suggestion.empty() || f.locked || f.chordIndex >= c.chords.size()) continue;
        auto it = byStart.find(c.chords[f.chordIndex].start);
        if (it == byStart.end()) continue;
        const mgl::ChordSpan& sp = *it->second;
        const auto key = std::make_pair(sp.harmony, sp.harmonyBar);
        if (lockedBars.count(key)) continue;
        if (!revised.count(key)) {
            for (const auto& h : plan.harmonies)
                if (h.name == sp.harmony) {
                    auto bars = mgl::expandHarmonyBars(h);
                    if (sp.harmonyBar >= 1 && sp.harmonyBar <= static_cast<int>(bars.size())) revised[key] = bars[static_cast<std::size_t>(sp.harmonyBar - 1)];
                }
            if (!revised.count(key)) continue;
        }
        auto& items = revised[key];
        auto pos = std::find(items.begin(), items.end(), sp.text);
        if (pos == items.end()) continue;
        *pos = f.suggestion;
        reasons.push_back(f.code + " bar " + std::to_string(f.bar) + " " + f.chord + "->" + f.suggestion);
    }
    if (revised.empty()) return std::nullopt;
    ChangeRequest r = requestOn(snapshot, kMusicTheoristRole, ChangeKind::Transaction);
    for (const auto& [key, chords] : revised) {
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::ReviseChord;
        op.harmony = key.first;
        op.bar = key.second;
        op.chords = chords;
        r.transaction.ops.push_back(op);
    }
    std::string why = "music theorist: revise " + std::to_string(r.transaction.ops.size()) + " harmony bar(s) (every repetition of each bar changes): ";
    for (std::size_t i = 0; i < reasons.size(); ++i) why += (i ? "; " : "") + reasons[i];
    if (why.size() > 2000) why.resize(2000);
    r.rationale = why;
    return r;
}

Json theoryReviewToJson(const TheoryReview& r) {
    Json j = Json::object();
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["warnings"] = r.warnings;
    j["errors"] = r.errors;
    j["exceptions"] = r.exceptions;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["chord_index"] = static_cast<std::uint64_t>(f.chordIndex);
        o["chord"] = f.chord;
        o["roman"] = f.roman;
        o["function"] = f.function;
        o["section"] = f.section;
        o["key"] = f.key;
        o["explanation"] = f.explanation;
        o["exception"] = f.exception;
        o["exception_reason"] = f.exceptionReason;
        o["suggestion"] = f.suggestion;
        o["locked"] = f.locked;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

}  // namespace mg::orch
