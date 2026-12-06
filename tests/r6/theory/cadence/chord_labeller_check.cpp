// MG-753 (R6-217) core.r6_theory_chord_labeller (spec US3; SC-004). Written from the frozen theory definitions, the
// MG-725 notes and label files and the MG-753 spec only (independence rule B5).
//   1. the 62 unambiguous development-split spans (merged chord-map penultimate and final span at the phrase end of the
//      31 dev cadence passages), labelled with the construction key, give the planted roman (100%, no exception list;
//      includes we-11f's final span under the appoggiatura);
//   2. every planted span of ambiguous-spans.json gives its expected status, roman and reason (FR-008), including the
//      cadential six-four (I), the inverted viio7 and the passing-tone controls (I, IV, V);
//   3. weights are integer ticks per pitch class in order 0..11 and labelling is deterministic.
// Usage: r6_theory_chord_labeller_check <dev fixture dir> <songs dir> <cadence test dir>
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "cadence_support.h"

namespace {
using namespace mg;
using namespace mg::theory;
using namespace mg::cadtest;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

struct MSpan {
    Tick start, end;
    std::string roman;
    std::vector<int> pcs;
};

// Frozen §2 same-chord merge of the declared chord map (consecutive, contiguous, same roman, same pitch classes).
std::vector<MSpan> merged(const Composition& c) {
    std::vector<MSpan> out;
    for (const auto& ch : c.chords) {
        std::vector<int> pcs;
        for (int p : ch.pitchClasses) pcs.push_back(((p % 12) + 12) % 12);
        std::sort(pcs.begin(), pcs.end());
        if (!out.empty() && out.back().end == ch.start && out.back().roman == ch.roman && out.back().pcs == pcs) {
            out.back().end = ch.start + ch.duration;
            continue;
        }
        out.push_back({ch.start, ch.start + ch.duration, ch.roman, pcs});
    }
    return out;
}

std::string statusName(SpanLabel::Status s) {
    return s == SpanLabel::Status::Labelled ? "labelled" : s == SpanLabel::Status::Unknown ? "unknown" : "unlabelled";
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_chord_labeller_check, int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: r6_theory_chord_labeller_check <dev dir> <songs dir> <cadence test dir>\n");
        return 2;
    }
    const fs::path dev = argv[1], cadDir = argv[3];

    // 1. unambiguous development-split spans.
    std::vector<std::string> errors;
    const auto passages = cadencePassages(dev, errors);
    for (const auto& e : errors) fail(e);
    std::size_t spans = 0, correct = 0;
    std::map<std::string, std::pair<std::size_t, std::size_t>> perTexture;
    for (const auto& p : passages) {
        const auto ms = merged(p.comp);
        for (Tick tf : p.phraseEnds) {
            const MSpan* pen = nullptr;
            const MSpan* fin = nullptr;
            for (const auto& s : ms) {
                if (s.end == tf) pen = &s;
                if (s.start == tf) fin = &s;
            }
            EXPECT(pen && fin, p.id + ": no merged penultimate/final span at the phrase end");
            if (!pen || !fin) continue;
            for (const MSpan* s : {pen, fin}) {
                const SpanLabel l = labelSpan(p.comp, s->start, s->end, p.constructionKey, p.voiceOrder);
                ++spans;
                ++perTexture[p.texture].first;
                if (l.status == SpanLabel::Status::Labelled && l.roman == s->roman) {
                    ++correct;
                    ++perTexture[p.texture].second;
                } else {
                    fail(p.id + " span [" + std::to_string(s->start) + ", " + std::to_string(s->end) + "): planted " + s->roman +
                         ", labeller " + statusName(l.status) + " " + l.roman + " " + l.reason + " " + toJson(l).dump());
                }
                // Determinism and integer weights.
                const SpanLabel again = labelSpan(p.comp, s->start, s->end, p.constructionKey, p.voiceOrder);
                EXPECT(toJson(l).dump() == toJson(again).dump(), p.id + ": labelling not deterministic");
                long long sum = 0;
                for (auto w : l.weights) {
                    EXPECT(w >= 0, p.id + ": negative weight");
                    sum += w;
                }
                EXPECT(sum > 0, p.id + ": zero weights on a sounding span");
                EXPECT(toJson(l)["weights"].size() == 12, p.id + ": weights not 12 entries");
            }
        }
    }
    EXPECT(spans == 62, "expected 62 unambiguous dev spans, found " + std::to_string(spans));
    EXPECT(correct == spans, "unambiguous spans: " + std::to_string(correct) + "/" + std::to_string(spans));

    // we-11f: the final span under the appoggiatura D5 is still I (spec US3 scenario 5).
    for (const auto& p : passages)
        if (p.id == "we-11f") {
            const SpanLabel l = labelSpan(p.comp, 1920, 3840, p.constructionKey, p.voiceOrder);
            EXPECT(l.status == SpanLabel::Status::Labelled && l.roman == "I", "we-11f final span is not I: " + toJson(l).dump());
        }

    // 2. planted ambiguous spans.
    auto aj = readJson(cadDir / "ambiguous-spans.json");
    EXPECT(aj.has_value(), "ambiguous-spans.json missing or not JSON");
    std::size_t planted = 0, plantedOk = 0;
    std::map<std::string, std::size_t> perReason;
    if (aj) {
        for (const auto& s : (*aj)["spans"].asArray()) {
            const std::string id = s["id"].asString();
            std::vector<VoiceIn> voices;
            for (const auto& v : s["voices"].asArray()) voices.push_back({v.asString(), {}});
            for (const auto& n : s["notes"].asArray())
                for (auto& v : voices)
                    if (v.name == n["voice"].asString())
                        v.notes.push_back({n["tick"].asInt(), n["dur"].asInt(), static_cast<int>(n["pitch"].asInt())});
            const int tonic = static_cast<int>(s["key"]["tonic_pc"].asInt());
            const bool minor = s["key"]["mode"].asString() == "minor";
            const Composition c = buildComposition(voices, {}, tonic, minor);
            const KeySignature key{tonic, minor ? "minor" : "major"};
            const auto& sp = s["span"].asArray();
            const SpanLabel l = labelSpan(c, sp[0].asInt(), sp[1].asInt(), key, declaredOrder(c));
            const Json& ex = s["expected"];
            const bool ok = statusName(l.status) == ex["status"].asString() &&
                            (ex["roman"].isNull() ? l.roman.empty() : l.roman == ex["roman"].asString()) &&
                            (ex["reason"].isNull() ? l.reason.empty() : l.reason == ex["reason"].asString());
            ++planted;
            if (ok) {
                ++plantedOk;
                ++perReason[ex["reason"].isNull() ? ex["status"].asString() : ex["reason"].asString()];
            } else {
                fail("planted span " + id + ": expected " + ex.dump() + ", got " + toJson(l).dump());
            }
        }
    }
    for (const char* r : {"empty", "no_template", "low_coverage", "tie", "unknown"})
        EXPECT(perReason[r] >= 1, std::string("no passing planted span for ") + r);
    EXPECT(planted >= 11, "fewer than 11 planted spans");

    if (failures) {
        std::printf("r6_theory_chord_labeller_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_theory_chord_labeller_check: OK dev_spans=%zu/%zu (chorale=%zu/%zu pop=%zu/%zu worked_example=%zu/%zu) "
                "planted=%zu/%zu\n",
                correct, spans, perTexture["chorale"].second, perTexture["chorale"].first, perTexture["pop"].second,
                perTexture["pop"].first, perTexture["worked_example"].second, perTexture["worked_example"].first, plantedOk,
                planted);
    return 0;
}
