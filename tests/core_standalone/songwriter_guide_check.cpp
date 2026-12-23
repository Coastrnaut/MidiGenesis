// MG-628 songwriter guide in role prompts (Qt-free). Pins the full planner system prompts of every version (v1 and v2
// were captured from main 450e5a69 before this feature and must never change: .autonomy/evidence/MG-628/red-phase.log),
// the historical commentary role prompt, the MGL model reference and the new guide entries; checks the avoid list, the
// size budgets, the v3 planner arm (opt-in; default unchanged) and the specialist stage's role prompts. Recording mock
// providers only: nothing is sent over any network and no result describes a real model; no benefit is claimed.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/bass_specialist.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

#define SG_CHECK(x) do { if (!(x)) { std::printf("songwriter_guide_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

// SHA-256 of the full planner system prompt (catalogue text + MGL model reference [+ guide]) per plan prompt version.
// v1 and v2: values from main 450e5a69 before MG-628 (red phase). v3: pinned after the text was written (MG-628).
// Re-pinned after merging MG-617/MG-620/MG-621: they extend the live MGL model reference every version embeds.
// MG-637 re-pin: ENERGY TO / VARIATION / DEVELOPMENT realization changed the model reference text (kModelReferenceSha256);
// the plan.system and guide entries are unchanged. Previous pins: v1 3f74e62871e0a967db2dc51db5391f445a163c011820510a4e2b598537129070,
// v2 40f9ca1dd74d2251ac817a77a83ef4010b49dbc96be095a00b8406d10f83c820, v3 80931bbe6da0213b8f4fc128810f07e25355a7cd5202b4d48b9e21c48a19dda0.
// Paper/code mismatch item 23 re-pin: the model reference now states BPM, harmony LOCK and PATCH CLEAR as
// docs/mgl/grammar.md does, and TENSION/CADENCE as realised (VOICING alone no-effect); plan.system and guide unchanged. MG-637 pins:
// v1 a0ea615542d88ff8796befe01787454908b1a763b1425b766fa80a777913c14d, v2 a87c38237fb777881d292bd8be7bbfb33d7ef75be11490c2638f29845400eb6a,
// v3 41fb70317c44595cf54a87ebf146d5b07924576d2b1b8d1a1d77f6a1b6f7ccdd.
// MG-651 (RP-170 P5, no hash cascades): the pins below hash the composition with the model reference replaced by the
// token @MODEL_REFERENCE@, so a model-reference text edit changes only kModelReferenceSha256 (examples.h, recomputed by
// core.mgl_standalone); the composition order check below still proves the full model reference is embedded. The last
// full-text pins (mismatch item 23 text): v1 5fa0dbee5e61da82552d67bca22ca9372640ad1a87f03733fd13167bf0ec7428,
// v2 839c54cc2f38b49535c45ea56c1b4ed733110af9078ab9efc9e5e3c6f04d4525, v3 123208318ec18583f67d6ca8507652f925c606126deb0e08250d2eb036111ad8.
struct ComposedPin {
    const char* id;
    int version;
    const char* hash;
};
const ComposedPin kComposedPins[] = {
    {"composed.plan.system", 1, "31d066b0d5ff08e80207fe4228cfcecf43cc49830e31afe65afa5aba145417a3"},
    {"composed.plan.system", 2, "3b25ad193fb90d7b4adf863b4f4d78c0564d3025248a31c76fedbdb384ba6ce5"},
    {"composed.plan.system", 3, "6740701bb25dedee8a32d910a994d305c1b409acde6b8cd0d0a67c03050301e6"},
    // MG-3793: v4 embeds the lint-clean reference and the rendered ranges block (both masked: the reference has its own pin, the
    // ranges template its catalogue pin, and its numbers follow the engines; ai.prompt_kit_ranges checks them).
    {"composed.plan.system", 4, "443e5b5363b91738a370f9926beb6db98f7f86fd36e7b64e9da0a82da3d3c8be"},
    // MG-3829: versions 2 to 4 with VOICING right.
    {"composed.plan.system", 5, "b5d55df8b3c082d3a6a1263c5473de6c2308f9c23e660f8899139e5c1128a81b"},
    {"composed.plan.system", 6, "2f30c983a21b4473c0e0548aed8f97850003fecd9704a706f4ff9ecadf149156"},
    {"composed.plan.system", 7, "3bf1fdd56a66ad4d35c9b96ab3355eae88685d5f8aebb55a850e4db11f49756a"},
    // MG-3950: versions 5 to 7 with the directions that change the notes.
    {"composed.plan.system", 8, "ba206c8c0106729e369b0f3fa672e8c42e2606167651a523add57921f17279d6"},
    {"composed.plan.system", 9, "097143923de6ab0bb4d39f4a83e380e88c002ad6cccc8bc3290505aa07486362"},
    {"composed.plan.system", 10, "416f92040959918b86e28ee0edd5cde20337a08aa7e95e7d28b2438be758729a"},
};

// The composed prompt with its (single) embedded model reference replaced by a fixed token.
std::string maskedComposed(const std::string& composed) {
    std::string out = composed;
    const auto mask = [&out](const std::string& text, const char* token) {
        const auto at = out.find(text);
        if (at != std::string::npos) out.replace(at, text.size(), token);
    };
    mask(mgl::modelReference(), "@MODEL_REFERENCE@");
    mask(mgl::modelReferenceLintClean(), "@MODEL_REFERENCE_LINT_CLEAN@");
    mask(planRangesText(), "@PLAN_RANGES@");
    return out;
}

// The commentary system prompt as every specialist built it inline before MG-628 (MG-206 text).
std::string legacyCommentary(const std::string& roleTitle) {
    return "You are the " + roleTitle +
           " role of an offline-first MIDI composition tool. Write a short commentary (at most 600 characters) on the findings given as "
           "JSON. Answer with one JSON object only: {\"commentary\": string}. Do not mention artists or existing songs.";
}

bool contains(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }

PlanDraft baseDraft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Evening song";
    d.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    return d;
}

ai::StructuredRequest planRequest(int version, const std::vector<PlanReason>& repair = {}) {
    PlanPromptOptions o;
    o.version = version;
    return llmPlanRequest(baseDraft(), "m", 4096, repair, o, "lint report text");
}

const char* kSongPlan =
    "MGL 1\nCOMPOSITION \"Guide check\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
    "SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.8 }\n"
    "SECTION OUTRO 8 BARS { TYPE OUTRO; ENERGY 0.3 }\n"
    "HARMONY main { Am | F | C | G }\n"
    "THEME HOOK { MOTIF A4 C5 E5 D5 C5 B4 A4 R; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 }\n"
    "TRACK LEAD { ROLE LEAD; THEME HOOK }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER A3..E5 }\n"
    "TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO }\n";

// Records every request; answers with a short commentary (scripted, not a real model).
class RecordingMock : public ai::ModelProvider {
public:
    std::string name() const override { return "songwriter-guide-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::string all = req.system;
        for (const auto& t : req.turns) all += "\n" + t.text;
        systems.push_back(req.system);
        payloadBytes.push_back(all.size());
        ai::StructuredResponse r;
        r.ok = true;
        r.providerName = name();
        r.isMock = true;
        r.usage = {50, 20, 0, 0, true};
        r.text = R"j({"commentary":"mock commentary (scripted, not a real model)"})j";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::vector<std::string> systems;
    std::vector<std::size_t> payloadBytes;
};

}  // namespace

MG_TEST_MAIN(songwriter_guide_check) {
    int scenarios = 0;

    // ---- FR-007 / SC-002: byte-for-byte reproduction of every planner system prompt version ----
    {
        SG_CHECK(sha256Hex(mgl::modelReference()) == mgl::kModelReferenceSha256);
        if (sha256Hex(mgl::modelReferenceLintClean()) != mgl::kModelReferenceLintCleanSha256)
            std::printf("songwriter_guide_check: lint-clean reference = %s\n", sha256Hex(mgl::modelReferenceLintClean()).c_str());
        bool ok = sha256Hex(mgl::modelReferenceLintClean()) == mgl::kModelReferenceLintCleanSha256;
        for (const auto& p : kComposedPins) {
            const std::string text = composedPlanSystemPrompt(p.version);
            const bool lintClean = p.version == kPlanPromptVersionRanges || p.version == kPlanPromptVersionRangesVoicing || p.version == kPlanPromptVersionRangesDirections;
            const std::string ref = lintClean ? mgl::modelReferenceLintClean() : mgl::modelReference();
            SG_CHECK(text.find(ref) != std::string::npos);  // every version embeds its full reference
            const std::string h = sha256Hex(maskedComposed(text));
            if (h != p.hash) {
                std::printf("songwriter_guide_check: pin %s v%d = %s (%zu bytes)\n", p.id, p.version, h.c_str(), text.size());
                ok = false;
            }
            SG_CHECK(planRequest(p.version).system == text);  // the planner sends exactly the composed text
        }
        SG_CHECK(ok);
        // composition order of v3 (contract): plan v3, guide, model reference, songwriting rules
        const std::string v3 = composedPlanSystemPrompt(3);
        SG_CHECK(v3 == findPrompt("plan.system", 3)->text + "\n\n" + findPrompt("songwriter.guide", 1)->text + "\n\n" + mgl::modelReference() + "\n\n" +
                           findPrompt("mgl.reference.songwriting", 1)->text);
        // v3 keeps every v2 rule line and adds rule 10
        const std::string v2 = findPrompt("plan.system", 2)->text;
        const std::string p3 = findPrompt("plan.system", 3)->text;
        SG_CHECK(p3.size() > v2.size() && contains(p3, "10. The songwriter guide below"));
        SG_CHECK(p3.substr(0, v2.size() - std::string("Use only the constructs of the reference below.").size()) ==
                 v2.substr(0, v2.size() - std::string("Use only the constructs of the reference below.").size()));
        ++scenarios;
    }

    // ---- FR-001 / FR-002 / FR-008: guide content, model-reference rules and the avoid list ----
    {
        const std::string guide = findPrompt("songwriter.guide", 1)->text;
        const std::string rules = findPrompt("mgl.reference.songwriting", 1)->text;
        SG_CHECK(findPrompt("songwriter.guide", 1)->labSource == "docs/lab/songwriter-guide.md");
        for (const auto& e : planAvoidEngines()) SG_CHECK(contains(guide, e) && contains(rules, e));
        for (const auto& c : planUnrealisedConstructs()) SG_CHECK(contains(guide, c) && contains(rules, c));
        // theme length rule
        SG_CHECK(contains(rules, "Theme length") && contains(rules, "exactly its harmony loop") && contains(guide, "exactly as long as the harmony loop"));
        // register layout (measured example and range minimums)
        for (const char* must : {"Register layout", "bass A1..A2", "pad and chords C3..G4", "lead C4..C6", "arpeggio A5..A6", "E1", "24 semitones", "15"})
            SG_CHECK(contains(rules, must));
        for (const char* must : {"60-75%", "strong beats", "REGISTER", "af_*", "24", "E1", "IN INTRO { MUTE }", "original"}) SG_CHECK(contains(guide, must));
        // the guide never carries the lab statement that contradicts the reference (IN <SECTION> { THEME ... } works)
        SG_CHECK(!contains(guide, "cannot switch THEME"));
        for (const auto* id : {"songwriter.guide", "mgl.reference.songwriting"}) {
            const std::string t = findPrompt(id, 1)->text;
            SG_CHECK(!contains(t, "http") && !contains(t, "C:\\") && !contains(t, "sk-ant-") && !contains(t, "in the style of") &&
                     !contains(t, "sounds like") && !contains(t, "{{"));
        }
        ++scenarios;
    }

    // ---- NFR-002 / NFR-003: size budgets ----
    {
        const std::string v3 = composedPlanSystemPrompt(3);
        // 12,000 at MG-628; 12,800 after the album plan model-reference additions (theme overrides, FOLLOW HARMONY): about
        // 3,200 tokens, so system + 4,096 output + a brief still fit an 8,192-token local context. 13,300 after mismatch
        // item 23 (keyword rules, TENSION/CADENCE wording; 13,257 bytes): about 3,310 tokens, about 780 left for the brief.
        // 13,600 after MG-831 (RP-178 F4-04: the pickup_melody example writes its pickup with PATCH on bar 0 and one PICKUP
        // rule line, +289 bytes of model reference): about 3,400 tokens, so system + 4,096 output leaves about 690 for the brief.
        SG_CHECK(v3.size() <= 13600);
        for (const auto& role : songwriterGuideRoles()) {
            const PromptEntry* e = songwriterRoleExcerpt(role);
            SG_CHECK(e != nullptr && e->text.size() <= 700 && e->labSource == "docs/lab/songwriter-guide.md");
        }
        ++scenarios;
    }

    // ---- FR-004: role prompt v1 is the earlier text byte for byte; v2 adds the excerpt ----
    {
        for (const char* title : {"bass specialist", "independent critic", "harmony specialist", "x{{ROLE_GUIDE}}y"})
            SG_CHECK(roleCommentarySystem(title) == legacyCommentary(title));
        SG_CHECK(roleCommentarySystem("music theorist", "music_theorist") == legacyCommentary("music theorist"));  // no excerpt -> v1
        SG_CHECK(roleCommentarySystem("bass specialist", "") == legacyCommentary("bass specialist"));
        SG_CHECK(findPrompt("role.commentary.system")->version == kRolePromptVersionGuide);
        SG_CHECK(findPrompt("role.commentary.system", 1)->labSource == "MG-206");
        SG_CHECK(songwriterGuideRoles().size() == 5);
        for (const auto& role : songwriterGuideRoles()) {
            const std::string s = roleCommentarySystem("Some Title", role);
            SG_CHECK(s != legacyCommentary("Some Title"));
            SG_CHECK(contains(s, "You are the Some Title role") && contains(s, songwriterRoleExcerpt(role)->text) && !contains(s, "{{"));
            SG_CHECK(contains(s, "original") && contains(s, "not goals"));
        }
        SG_CHECK(contains(songwriterRoleExcerpt("melody_specialist")->text, "exactly its harmony loop"));
        SG_CHECK(contains(songwriterRoleExcerpt("bass_specialist")->text, "E1"));
        SG_CHECK(contains(songwriterRoleExcerpt("rhythm_specialist")->text, "IN INTRO { MUTE }"));
        SG_CHECK(contains(songwriterRoleExcerpt("orchestrator")->text, "A5..A6"));
        SG_CHECK(contains(songwriterRoleExcerpt("form_specialist")->text, "af_*"));
        for (const auto& e : planAvoidEngines()) SG_CHECK(contains(songwriterRoleExcerpt("orchestrator")->text, e));
        SG_CHECK(songwriterRoleExcerpt("harmonic_analyst") == nullptr && songwriterRoleExcerpt("") == nullptr);
        ++scenarios;
    }

    // ---- FR-006 / US3: v3 is opt-in; only the system prompt differs between arms; unknown versions are v2 ----
    {
        static_assert(kPlanPromptVersionGuide == 3);
        PlanPromptOptions def;
        SG_CHECK(def.version == kPlanPromptVersionKit);  // default unchanged until the A/B and the owner decide
        const auto a = planRequest(2);
        const auto b = planRequest(3);
        SG_CHECK(a.system == composedPlanSystemPrompt(2) && b.system == composedPlanSystemPrompt(3) && a.system != b.system);
        SG_CHECK(a.turns.size() == 1 && b.turns.size() == 1 && a.turns[0].text == b.turns[0].text);
        SG_CHECK(a.model == b.model && a.maxTokens == b.maxTokens && a.reasoning == b.reasoning);
        SG_CHECK(llmPlanRequestDigest(planRequest(2)) == llmPlanRequestDigest(llmPlanRequest(baseDraft(), "m", 4096, {}, def, "lint report text")));
        // repair turns of v2 and v3 use plan.repair v3 since MG-1964 (check | where | found | required, the conflict set,
        // the rejected plan and the lint report)
        PlanReason reason;
        reason.code = "plan.kit.no_bass";
        reason.where = "plan";
        reason.message = "no BASS track";
        reason.hint = "add a BASS track";
        const auto ra = planRequest(2, {reason});
        const auto rb = planRequest(3, {reason});
        SG_CHECK(ra.turns[0].text == rb.turns[0].text && contains(rb.turns[0].text, "required: add a BASS track") &&
                 contains(rb.turns[0].text, "lint report text"));
        for (int v : {0, kPlanPromptVersionLast + 1, -1, 99}) SG_CHECK(planRequest(v).system == composedPlanSystemPrompt(2) && composedPlanSystemPrompt(v) == composedPlanSystemPrompt(2));
        ++scenarios;
    }

    // ---- FR-005 / SC-003: the specialist stage sends role prompt v2 with the part excerpt ----
    {
        mgl::Project p;
        auto parsed = mgl::parseText(kSongPlan);
        SG_CHECK(parsed.document.has_value());
        p.plan = *parsed.document;
        auto compiled = mgl::compile(p.plan);
        SG_CHECK(compiled.composition.has_value());
        p.score = *compiled.composition;
        const Snapshot snap = buildSnapshot(p, {}, 1, 0);
        int consulted = 0;
        for (const auto& a : assignSpecialists(snap)) {
            RecordingMock mock;
            RoleContext ctx;
            ctx.provider = &mock;
            ctx.model = "mock-model";
            const auto out = runSpecialist(a.role, snap, ctx, 7);
            if (a.track.empty()) {
                SG_CHECK(mock.systems.empty());  // no track: analysis only, no consultation (MG-614)
                continue;
            }
            SG_CHECK(mock.systems.size() == 1);
            const auto* excerpt = songwriterRoleExcerpt(a.role);
            SG_CHECK(excerpt != nullptr);
            SG_CHECK(contains(mock.systems[0], excerpt->text) && !contains(mock.systems[0], "{{"));
            SG_CHECK(mock.payloadBytes[0] <= ctx.budget.maxPromptBytes);           // still inside the default payload budget
            SG_CHECK(out.provenance.fallbackReason.empty());                     // the answer was used, not refused
            ++consulted;
        }
        SG_CHECK(consulted == 5);  // every generation specialist has a track in this song
        ++scenarios;
    }

    // ---- FR-005: callers outside the specialist stage keep the historical v1 text byte for byte ----
    {
        mgl::Project p;
        auto parsed = mgl::parseText(kSongPlan);
        SG_CHECK(parsed.document.has_value());
        p.plan = *parsed.document;
        auto compiled = mgl::compile(p.plan);
        SG_CHECK(compiled.composition.has_value());
        p.score = *compiled.composition;
        const Snapshot snap = buildSnapshot(p, {}, 1, 0);
        RecordingMock mock;
        RoleContext ctx;
        ctx.provider = &mock;
        ctx.model = "mock-model";
        const auto review = analyseBass(snap, {}, ctx);
        SG_CHECK(review.error.empty());
        SG_CHECK(mock.systems.size() == 1 && mock.systems[0] == legacyCommentary("bass specialist"));
        ++scenarios;
    }

    std::printf("songwriter_guide_check: OK (%d scenarios)\n", scenarios);
    return 0;
}
