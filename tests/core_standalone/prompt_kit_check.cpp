// MG-625 prompt kit (Qt-free). The catalogue is versioned and every text hash is pinned here; a change to a prompt
// text must change its pin in this file and be recorded in .autonomy/evidence/MG-625/README.md. Also covers strict
// rendering, the avoid list, chord slots, the critic MGL-diff request and checker, the album bible / track list /
// pairwise judge builders, and the melody hook request with chords per beat (scripted mock providers only: nothing is
// sent over any network and no result describes a real model).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/melody_specialist.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

#define PK_CHECK(x) do { if (!(x)) { std::printf("prompt_kit_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Pin {
    const char* id;
    int version;
    const char* hash;
};
// SHA-256 of each catalogue text (UTF-8). Pinned after the texts were written (MG-625); v1 texts reproduce earlier
// product prompts byte for byte.
const Pin kPins[] = {
    {"album.bible.repair", 1, "77e87dda0f1420f6d06e7d52e538f6bb75c60a48fe2c266c4cc9a17304453993"},
    {"album.bible.system", 1, "4dee5fd3d1843be4c67754dd4f7ce89ead8ec785108287de765a1ecea8e6658c"},
    {"album.bible.user", 1, "157745a39fa9b868bfb33d3513e0df57f159bd3a7343690612c52ead8c658daf"},
    {"album.tracklist.repair", 1, "5a30458932cc5c8456b28be24b0abde903dff73e7eee500913802d319afb3368"},
    {"album.tracklist.system", 1, "3a054c8e10c99fba1c2f1f0e2be327b77b1bc739cce922433f946c61a67179c3"},
    {"album.tracklist.user", 1, "53ab5b28c2d418ec8c023390c4d72303abefae362cec750665bbce3ca940c9a2"},
    {"critic.mgl_diff.repair", 1, "fe0b87e108cfeb702ea89c62244b5e87a28cd629d5110610940ce2484a6f3be0"},
    {"critic.mgl_diff.system", 1, "494a900c8825ae96e8135f0a17b9d78414c1479b1edd8af829562e8bcd2947b5"},
    {"critic.mgl_diff.user", 1, "009e569759533d96f5fffb35baeefcb2dde8becf22cf4846be6390b739a72703"},
    {"judge.pairwise.format_repair", 1, "ecbaca6ea8389e738b15212ddb7ceda6cd3769182cec66e6489595f84b16d524"},
    {"judge.pairwise.system", 1, "e25c131160fa0717b59d0ea6183f71b8fcc8d6ae1ecec28c138d3a88d5b0f43e"},
    {"judge.pairwise.user", 1, "0177a657ae44a6323935443f92cf4eaa1cdf795dc68ebb32febc705bec0e76f1"},
    {"melody.hooks.system", 1, "456d055be199263bd743cb41a4eef4a9aba7fb02cb3802fce8aeb17d856441ba"},
    {"melody.hooks.system", 2, "7963bc861dfca0427617ca0072f4e73d9a1178a161713e8ac587b9cfad31a718"},
    {"melody.hooks.user", 2, "0bfcf911aad532655620961baeb24d49fe344ec50f568d1f35a8f49ad76bf003"},
    {"plan.channels", 1, "0b66899d0c3396227f5847baf362a3198093e0998ef255241dd44c96bdd13e98"},
    {"plan.detail", 1, "170aa3d56873f2acfe08aea7d30f0f65728fe27496a5562ae5363fec516f18d3"},
    // MG-2709: header of the optional grammar reference (new; no earlier pin changed).
    {"plan.grammar", 1, "ce85541eff98e7be5490b79591d927d216067920572566705eea16e52debea4b"},
    {"plan.layers", 1, "f0721d871bedec8a371fc389d0b33fb03bba6f5bb6dbffb0396b456441a01bda"},
    {"plan.lessons", 1, "961d606b33a1262d5549d8d2af2dfe033a4df7ba75b892bc759fedeb001363eb"},
    {"plan.names.user", 1, "9e7bd0b8bd7c72b8fe9785a3775d549c7f75ab4f3cb7c33de47341040b451f5b"},
    // MG-3793: role ranges and engine minimums, opt-in (new; no earlier pin changed).
    {"plan.ranges", 1, "5d31add42befd04c9944cb73bb26fe29cc12daacb443eda102844af701c570e2"},
    {"plan.outline", 1, "69a91ff61032c555a0a606ce133b464182017616768f213b6416379ffc925081"},
    {"plan.repair", 1, "31d64cba3b4c771aed5dc704e213185de5c58856656b486c00c1e955f5ef1edf"},
    {"plan.repair", 2, "dec69b6852861a8af1d4af58bad63cc710cca98c041a7f39d7c166013334980c"},
    // MG-1964: the repair turn with the hard/soft conflict set and the rejected plan (new; no earlier pin changed).
    {"plan.repair", 3, "79e027606aa39d9fcba6de37bdf13d068f0dab809860b33500b516ac7d6b2cb7"},
    {"plan.system", 1, "89179adc288f70af44bec5c387f99a6ceed1a7e37768f8c367db680a3e5b82d9"},
    {"plan.system", 2, "675f49586b41180f7045c757a2bd396bf7a7811419ded0674bbf8f9b69c7ae17"},
    // MG-628 songwriter guide entries (new; no earlier pin changed): .autonomy/evidence/MG-628/README.md.
    {"mgl.reference.songwriting", 1, "3037ce480695aaa82e712dee5f4fe6e1a759d290652fe4229d6814e88d3ee552"},
    {"plan.system", 3, "d8d71f15eed309a9f54149f6ab36262041650dc05dc328abed695b501c7c76e3"},
    {"plan.tuning", 1, "c03fa58385389d49c059620812473e82dd42b2961f2258a7b906c04982df8995"},
    {"role.commentary.system", 1, "4f19ae45f11ab80d8f7500a5a9c14849d2d900e3a41d1c9c07e9a05d9782d1d4"},
    {"role.commentary.system", 2, "e4b135076cffb2594fd1c2bd36fcce832975e89905ccb36b78a6dfc3d3f56304"},
    {"songwriter.guide", 1, "e7b3109021899f937ef478b51b9ae3120f02bba8c1d7f8647d6f9acbc3e04151"},
    {"songwriter.role.bass_specialist", 1, "b407554918eec8b17e985643a37feed2218cc3d6f90f9bfcf1f84af2bf37eeec"},
    {"songwriter.role.form_specialist", 1, "e306f70ab2a002452913d79077deee5a6098cb72c4b077d421c8eeac737d734e"},
    {"songwriter.role.melody_specialist", 1, "4ee461112a5aee857e7ab8fb3ac5ade611021d20599dd6202f8c278cb5e73033"},
    {"songwriter.role.orchestrator", 1, "9e561fe5496ec22e57749420d8d795e769f19530622dd9a4937eacf5110b4107"},
    {"songwriter.role.rhythm_specialist", 1, "73c5417206e274989c75e7d1caeddafecdd9becf7803893bf38898be18655434"},
    // MG-3829: VOICING no longer among the statements without effect (new; no earlier pin changed).
    {"mgl.reference.songwriting", 2, "84e5081c3767b8ee93e88745b578c69e7c3684a41032d3792e75e74de9f58eb6"},
    {"plan.system", 4, "ff052e1201393263bfb6dc5efb8709c3c44d142e9b847bb82c1a61ff4b47ba22"},
    {"plan.system", 5, "9d4c3d4ac8d073120e21a807b9c27827a4be31863a49813f88ebad5e3f9cc40e"},
    {"songwriter.guide", 2, "9c0a21129326046efc85f800d08cea1f811cbcefdda9e8ee62759b6fbe68e790"},
    {"songwriter.role.form_specialist", 2, "f8b8a1e0831dc66a3e8c6f062bb175c829ee608b2b36c2a33af5415813dce0f9"},
    // MG-3950: the directions that change the notes are no longer called without effect (new; no earlier pin changed).
    {"mgl.reference.songwriting", 3, "2f14b8c730df71fa6c53f338e716b4890bdb6c88ad58101efbd31f8b8cf4b436"},
    {"plan.from_spec.system", 2, "2a127a9698323f4f515dd1c7b98c5cf95339843a4652192cbed07e291dc3d7a2"},
    {"plan.system", 6, "9dbda46f71907a3c292fb6dc8e2dc1f80b3e3d2328c83ef71d26e10f0658fa31"},
    {"plan.system", 7, "f5013751180d86cc6a2860213de3fa1942eca2287ff948686835d750fcbf05a1"},
    {"songwriter.guide", 3, "5487850b9a696db0e80633467f304ba56c06a5f2220f24f6eee3d31360dec1c3"},
    {"songwriter.role.form_specialist", 3, "42d21b51645e902c157e0397623f130022f3a6fcd6ef8f85abb447e3fcaae259"},
    {"songwriter.role.melody_specialist", 2, "77abde890f8245dfb019fae27736089f43ab42dc0cb5a2905d2b77b8de880e65"},
    // MG-3790: a song spec before the plan, and the plan from it (new; no earlier pin changed).
    {"plan.from_spec.repair", 1, "becc29b85a039fb37d3ecc140806dbc469ca3d3661c85e231a73bb6b7559bf5f"},
    {"plan.from_spec.system", 1, "5d86c59adaea2f048262e36cde942d3386f3110ae3470fb2ab25ffd22d8c6b3e"},
    {"plan.from_spec.user", 1, "34e19ebb8e105183bece0cc13f9dcf14dc83b2e2deef296daa04c2ace5f8626a"},
    {"song.spec.repair", 1, "ed892ed25030a063bee6c01fe6e4b73d3359349fdd15b6521093da175980778d"},
    {"song.spec.system", 1, "90463627c1726ed7d921edbceb6755a7b42067acff62bb0e6536309ca54e0ae0"},
    {"song.spec.user", 1, "e412f5b8009561ca3991363e5544632f30a2722b5b1917ea84e944f1de71be6a"},
};

bool contains(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }

ai::StructuredResponse okText(std::string t) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(t);
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.reported = true;
    r.usage.inputTokens = 100;
    r.usage.outputTokens = 50;
    return r;
}

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Lantern\"\nKEY D_MINOR\nTEMPO 92\nMETER 4/4\n"
    "SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.5; HARMONY verse }\n"
    "HARMONY verse { Dm | Bb | F | C }\n"
    "TRACK BASS { ENGINE tresillo_bass; ROLE BASS; REGISTER E1..G2 }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..C5 }\n"
    "TRACK LEAD { ENGINE contour_flat; ROLE LEAD; REGISTER D5..D6 }\n";

Json diffReply(const std::string& changesJson, const std::string& rev = "rev-7") {
    return Json::parse(std::string("{\"schema\":\"mg.critic.mgl_diff/1\",\"base_revision\":\"") + rev + "\",\"changes\":" + changesJson + "}").take();
}

}  // namespace

MG_TEST_MAIN(prompt_kit_check) {
    int scenarios = 0;

    // ---- catalogue: ids, versions, sources, pinned hashes ----
    {
        const auto& cat = promptCatalogue();
        PK_CHECK(cat.size() == sizeof(kPins) / sizeof(kPins[0]));
        std::set<std::pair<std::string, int>> seen;
        for (const auto& e : cat) {
            PK_CHECK(seen.insert({e.id, e.version}).second);
            PK_CHECK(!e.purpose.empty() && !e.labSource.empty() && !e.text.empty());
            if (contains(e.labSource, "docs/lab/prompt-kit/"))
                PK_CHECK(e.labSource.starts_with("90c2e89a08d7945bcba692b70bf5f1eff6b5137e:docs/lab/prompt-kit/"));
            PK_CHECK(e.hash().size() == 64);
            // project-authored texts only: no URLs, user paths or key-shaped text
            PK_CHECK(!contains(e.text, "http://") && !contains(e.text, "https://") && !contains(e.text, "C:\\") && !contains(e.text, "sk-ant-"));
            // MG-628: fragments inserted into whole prompts (part excerpts, reference rules) and the historical MG-206 commentary
            // text are exempt; every whole prompt they appear in states it.
            const bool fragment = contains(e.id, "songwriter.role.") || e.id == "mgl.reference.songwriting" ||
                                  (e.id == "role.commentary.system" && e.version == 1);
            PK_CHECK(fragment || contains(e.text, "original") || contains(e.id, "repair") || contains(e.id, ".user") || contains(e.id, "judge"));
        }
        // The pins that a catalogue does not keep, by name.
        const auto moved = [](const std::vector<PromptEntry>& entries) {
            std::vector<std::string> names;
            for (const auto& p : kPins) {
                const auto e = std::find_if(entries.begin(), entries.end(), [&](const PromptEntry& x) { return x.id == p.id && x.version == p.version; });
                if (e != entries.end() && e->hash() == p.hash) continue;
                names.push_back(std::string(p.id) + " v" + std::to_string(p.version));
                std::printf("prompt_kit_check: pin %s = %s\n", names.back().c_str(), e == entries.end() ? "missing" : e->hash().c_str());
            }
            return names;
        };
        PK_CHECK(moved(cat).empty());
        // MG-3950, planted: one word of plan.system version 2 changed; the check names that text.
        {
            auto edited = cat;
            const auto e = std::find_if(edited.begin(), edited.end(), [](const PromptEntry& x) { return x.id == "plan.system" && x.version == 2; });
            PK_CHECK(e != edited.end() && contains(e->text, "do not rely on"));
            e->text.replace(e->text.find("do not rely on"), 14, "do rely on");
            PK_CHECK(moved(edited) == std::vector<std::string>{"plan.system v2"});
        }
        PK_CHECK(findPrompt("plan.system")->version == 7);  // newest (MG-3950; the planner default stays 2)
        PK_CHECK(PlanPromptOptions{}.version == kPlanPromptVersionKit && kPlanPromptVersionKit == 2);
        PK_CHECK(findPrompt("plan.system", 1)->labSource == "MG-593");
        PK_CHECK(findPrompt("plan.system", 2)->labSource == "90c2e89a08d7945bcba692b70bf5f1eff6b5137e:docs/lab/prompt-kit/04-s1-mgl-plan.md");
        PK_CHECK(findPrompt("nope") == nullptr && findPrompt("plan.system", 9) == nullptr);
        // MG-1018 (refactor group F07-AC03): the strict lookup refuses an unknown id or version with orch.prompt.unknown, no text.
        {
            const auto unknownId = requirePrompt("nope");
            const auto unknownVersion = requirePrompt("plan.system", 9);
            PK_CHECK(!unknownId.ok() && unknownId.error().code == "orch.prompt.unknown" && contains(unknownId.error().message, "nope vnewest"));
            PK_CHECK(!unknownVersion.ok() && unknownVersion.error().code == "orch.prompt.unknown" && contains(unknownVersion.error().message, "plan.system v9"));
            const auto rendered = renderPromptById("nope", 1, {});
            PK_CHECK(!rendered.ok() && rendered.error().code == "orch.prompt.unknown");
            const auto known = requirePrompt("plan.system", 2);
            PK_CHECK(known.ok() && known.value() == findPrompt("plan.system", 2));
        }
        const Json j = promptCatalogueJson();
        PK_CHECK(j.isArray() && j.size() == cat.size() && j.asArray()[0]["hash"].asString().size() == 64);
        ++scenarios;
    }

    // ---- kit plan prompt states the rules ----
    {
        const std::string t = findPrompt("plan.system", 2)->text;
        for (const char* must : {"HARMONY", "BASS", "REGISTER", "8 to 16 bars", "multiple of 4", "E1", "24 semitones", "LEAD",
                                 "cpx_contrary_motion", "vl_register_aware", "vl_contrary_outer", "cnf_fugal_exposition", "expect_phrase_arch",
                                 "FOLLOW", "VARIATION", "VOICING", "never imitate"})
            PK_CHECK(contains(t, must));
        PK_CHECK(planAvoidEngines().size() == 5 && planUnrealisedConstructs().size() >= 4);
        for (const auto& e : planAvoidEngines()) PK_CHECK(contains(t, e));
        const std::string r = findPrompt("plan.repair", 2)->text;
        PK_CHECK(contains(r, "{{FAILED_CHECKS}}") && contains(r, "{{LINT_REPORT}}") && contains(r, "required"));
        ++scenarios;
    }

    // ---- strict rendering ----
    {
        PromptEntry e{"t.x", 1, "test", "MG-625", "Hello {{NAME}}, key {{KEY}}.", };
        PK_CHECK((promptPlaceholders(e.text) == std::vector<std::string>{"KEY", "NAME"}));
        auto ok = renderPrompt(e, {{"NAME", "{{KEY}}"}, {"KEY", "D minor"}});
        PK_CHECK(ok.ok() && ok.value() == "Hello {{KEY}}, key D minor.");  // values are never re-expanded
        auto missing = renderPrompt(e, {{"NAME", "x"}});
        PK_CHECK(!missing.ok() && missing.error().code == "orch.prompt.missing_value" && contains(missing.error().message, "KEY"));
        auto unknown = renderPrompt(e, {{"NAME", "x"}, {"KEY", "y"}, {"TEMPO", "90"}});
        PK_CHECK(!unknown.ok() && unknown.error().code == "orch.prompt.unknown_value" && contains(unknown.error().message, "TEMPO"));
        ++scenarios;
    }

    // ---- chord slots ----
    {
        PK_CHECK(isStrongBeat(1, 4) && isStrongBeat(3, 4) && !isStrongBeat(2, 4) && !isStrongBeat(4, 4));
        PK_CHECK(isStrongBeat(1, 3) && !isStrongBeat(3, 3));
        const std::vector<MelodyChordSlot> slots = {{1, 1, "Am", {9, 0, 4}}, {1, 2, "Am", {9, 0, 4}}, {1, 3, "F", {5, 9, 0}}};
        const std::string s = formatChordSlots(slots, 4);
        PK_CHECK(contains(s, "bar 1 beat 1 (strong): Am (A C E)") && contains(s, "bar 1 beat 2: Am (A C E)") && contains(s, "bar 1 beat 3 (strong): F (F A C)"));
        PK_CHECK(contains(formatChordSlots({{2, 1, "Bb", {10, 2, 5}}}, 4, true), "Bb (Bb D F)"));
        ++scenarios;
    }

    // ---- critic MGL diff request and checker ----
    {
        const std::vector<CriticFact> facts = {{"F1", "register_collisions 0.39 (band <= 0.2): PAD/LEAD", true},
                                               {"F2", "section_contrast 0.31 (band >= 0.2)", false}};
        auto req = criticDiffRequest(kPlan, "rev-7", facts, {"TRACK BASS"}, "m", 800);
        PK_CHECK(contains(req.system, "mg.critic.mgl_diff/1") && contains(req.system, "TRACK BASS") && contains(req.system, "at most 3"));
        PK_CHECK(contains(req.turns.at(0).text, "F1 ! register_collisions") && contains(req.turns.at(0).text, "rev-7") && contains(req.turns.at(0).text, "TRACK PAD"));
        PK_CHECK(req.outputSchema.has_value() && req.maxTokens == 800);
        {  // the schema must be in the subset providers accept for constrained decoding (MG-642 real run: maxItems -> HTTP 400)
            const auto rep = ai::checkProviderSchema(*req.outputSchema);
            for (const auto& pr : rep.problems) std::printf("prompt_kit_check: schema problem %s\n", pr.c_str());
            PK_CHECK(rep.ok);
        }

        auto good = checkCriticDiff(diffReply(R"([{"op":"replace","statement":"TRACK PAD","new":"TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER G5..G6 }","evidence":["F1"],"expected":"register_collisions 0.39 -> <= 0.2"}])"),
                                    kPlan, "rev-7", facts, {"TRACK BASS"});
        PK_CHECK(good.ok && good.changes.size() == 1 && good.changes[0].statement == "TRACK PAD" && good.changes[0].evidence == std::vector<std::string>{"F1"});
        auto empty = checkCriticDiff(diffReply("[]"), kPlan, "rev-7", facts, {});
        PK_CHECK(empty.ok && empty.changes.empty());
        auto inBand = checkCriticDiff(diffReply(R"([{"op":"remove","statement":"TRACK LEAD","evidence":["F2"],"expected":"x"}])"), kPlan, "rev-7", facts, {});
        PK_CHECK(!inBand.ok && contains(inBand.reasons.at(0), "F2"));
        auto unknownFact = checkCriticDiff(diffReply(R"([{"op":"remove","statement":"TRACK LEAD","evidence":["F9"],"expected":"x"}])"), kPlan, "rev-7", facts, {});
        PK_CHECK(!unknownFact.ok);
        auto noEvidence = checkCriticDiff(diffReply(R"([{"op":"remove","statement":"TRACK LEAD","evidence":[],"expected":"x"}])"), kPlan, "rev-7", facts, {});
        PK_CHECK(!noEvidence.ok);
        auto locked = checkCriticDiff(diffReply(R"([{"op":"replace","statement":"TRACK BASS","new":"TRACK BASS { ENGINE tresillo_bass; ROLE BASS; REGISTER F1..A2 }","evidence":["F1"],"expected":"x"}])"),
                                      kPlan, "rev-7", facts, {"TRACK BASS"});
        PK_CHECK(!locked.ok && contains(locked.reasons.at(0), "locked"));
        auto missingStmt = checkCriticDiff(diffReply(R"([{"op":"replace","statement":"TRACK STABS","new":"TRACK STABS { ROLE PIANO }","evidence":["F1"],"expected":"x"}])"),
                                           kPlan, "rev-7", facts, {});
        PK_CHECK(!missingStmt.ok);
        auto wrongKey = checkCriticDiff(diffReply(R"([{"op":"replace","statement":"TRACK PAD","new":"TRACK LEAD { ROLE LEAD }","evidence":["F1"],"expected":"x"}])"),
                                        kPlan, "rev-7", facts, {});
        PK_CHECK(!wrongKey.ok);
        auto addExisting = checkCriticDiff(diffReply(R"([{"op":"add","statement":"TRACK PAD","new":"TRACK PAD { ROLE PAD }","evidence":["F1"],"expected":"x"}])"),
                                           kPlan, "rev-7", facts, {});
        PK_CHECK(!addExisting.ok);
        auto addNew = checkCriticDiff(diffReply(R"([{"op":"add","statement":"TRACK KEYS","new":"TRACK KEYS { ENGINE pad_voice_led; ROLE PIANO; REGISTER C4..C6 }","evidence":["F1"],"expected":"x"}])"),
                                      kPlan, "rev-7", facts, {});
        PK_CHECK(addNew.ok);
        auto badKeyword = checkCriticDiff(diffReply(R"([{"op":"replace","statement":"TEMPO 92","new":"TEMPO 120","evidence":["F1"],"expected":"x"}])"), kPlan, "rev-7", facts, {});
        PK_CHECK(!badKeyword.ok);
        auto staleRev = checkCriticDiff(diffReply("[]", "rev-6"), kPlan, "rev-7", facts, {});
        PK_CHECK(!staleRev.ok);
        auto tooMany = checkCriticDiff(diffReply(R"([{"op":"remove","statement":"TRACK LEAD","evidence":["F1"],"expected":"x"},{"op":"remove","statement":"TRACK PAD","evidence":["F1"],"expected":"x"},{"op":"remove","statement":"SECTION VERSE","evidence":["F1"],"expected":"x"},{"op":"remove","statement":"HARMONY verse","evidence":["F1"],"expected":"x"}])"),
                                     kPlan, "rev-7", facts, {});
        PK_CHECK(!tooMany.ok);
        auto badShape = checkCriticDiff(Json::parse(R"({"commentary":"prose"})").take(), kPlan, "rev-7", facts, {});
        PK_CHECK(!badShape.ok);
        auto badOp = checkCriticDiff(diffReply(R"([{"op":"rewrite","statement":"TRACK PAD","new":"TRACK PAD { ROLE PAD }","evidence":["F1"],"expected":"x"}])"), kPlan, "rev-7", facts, {});
        PK_CHECK(!badOp.ok);
        ++scenarios;
    }

    // ---- album bible, track list, judge builders ----
    {
        auto b = albumBibleRequest("A four-track night drive EP", 4, "warm, distant", "m");
        PK_CHECK(b.system == findPrompt("album.bible.system")->text && contains(b.system, "mg.album.bible/1") && contains(b.system, "E1"));
        PK_CHECK(contains(b.turns.at(0).text, "A four-track night drive EP") && contains(b.turns.at(0).text, "4") && contains(b.turns.at(0).text, "warm, distant"));
        PK_CHECK(b.model == "m" && b.maxTokens == 2048);
        auto t = trackListRequest("{\"schema\":\"mg.album.bible/1\"}", "pop_vcvcbc: I4 V8 P4 C8 V8 P4 C8 B8 C8 O4", "m");
        PK_CHECK(contains(t.system, "alternates") && contains(t.system, "mg.album.track_list/1") && contains(t.turns.at(0).text, "pop_vcvcbc"));
        auto runs = pairwiseJudgeRequests("lofi study beat", "FACTS-A gate pass", "FACTS-B gate fail", 42, "m");
        PK_CHECK(!runs[0].swapped && runs[1].swapped);
        const std::string u0 = runs[0].request.turns.at(0).text, u1 = runs[1].request.turns.at(0).text;
        PK_CHECK(u0.find("FACTS-A") < u0.find("FACTS-B") && u1.find("FACTS-B") < u1.find("FACTS-A"));
        std::set<std::string> labels = {runs[0].firstLabel, runs[0].secondLabel, runs[1].firstLabel, runs[1].secondLabel};
        PK_CHECK(labels.size() == 4);  // fresh labels per run
        for (const auto& l : labels) PK_CHECK(l.size() == 2 && l != "AB" && contains(u0 + u1, "Version " + l));
        PK_CHECK(contains(runs[0].request.system, "have not heard") && contains(runs[0].request.system, "mg.judge.pairwise/1"));
        auto again = pairwiseJudgeRequests("lofi study beat", "FACTS-A gate pass", "FACTS-B gate fail", 42, "m");
        PK_CHECK(again[0].firstLabel == runs[0].firstLabel && again[1].secondLabel == runs[1].secondLabel);  // deterministic per seed
        ++scenarios;
    }

    // ---- melody hooks with chords per beat (scripted provider) ----
    {
        MelodyRequest r;
        r.key = KeySignature{};  // C major
        r.low = 60;
        r.high = 81;
        r.bars = 1;
        r.candidates = 4;
        r.chords = {{1, 1, "C", {0, 4, 7}}, {1, 2, "C", {0, 4, 7}}, {1, 3, "F", {5, 9, 0}}, {1, 4, "F", {5, 9, 0}}};
        // degrees 0 2 5 4 -> C E A G: beat 1 C over C (tone), beat 3 A over F (tone)
        ai::ScriptedModelProvider good("scripted-melody", ai::claudeCapabilities(), {okText(R"({"hooks":[{"degrees":[0,2,5,4],"rhythm":["1/4","1/4","1/4","1/4"]}]})")});
        RoleContext ctx;
        ctx.provider = &good;
        auto res = generateHooks(r, ctx);
        PK_CHECK(res.ok());
        PK_CHECK(contains(good.lastRequest().turns.at(0).text, "bar 1 beat 3 (strong): F (F A C)"));
        PK_CHECK(contains(good.lastRequest().system, "chord tone") && good.lastRequest().system == findPrompt("melody.hooks.system", 2)->text);
        // MG-1018: the mock request carries only prompt text, no key-shaped value
        PK_CHECK(!contains(good.lastRequest().system, "sk-ant") && !contains(good.lastRequest().turns.at(0).text, "sk-ant"));
        bool fromProvider = false;
        for (const auto& c : res.candidates) fromProvider = fromProvider || c.source != "offline";
        PK_CHECK(fromProvider);
        // degrees 1 2 3 4 -> D E F G: beat 1 D over C, beat 3 F over F (1 of 2 strong beats = 0.5 < 0.9)
        ai::ScriptedModelProvider bad("scripted-melody", ai::claudeCapabilities(), {okText(R"({"hooks":[{"degrees":[1,2,3,4],"rhythm":["1/4","1/4","1/4","1/4"]}]})")});
        ctx.provider = &bad;
        auto res2 = generateHooks(r, ctx);
        PK_CHECK(res2.ok() && contains(res2.provenance.fallbackReason, "strong-beat chord tones"));
        for (const auto& c : res2.candidates) PK_CHECK(c.source == "offline");
        // without chords: the request says so and the MG-202 shape check is unchanged
        MelodyRequest plain = r;
        plain.chords.clear();
        ai::ScriptedModelProvider p3("scripted-melody", ai::claudeCapabilities(), {okText(R"({"hooks":[{"degrees":[1,2,3,4],"rhythm":["1/4","1/4","1/4","1/4"]}]})")});
        ctx.provider = &p3;
        auto res3 = generateHooks(plain, ctx);
        PK_CHECK(res3.ok() && res3.provenance.fallbackReason.empty() && contains(p3.lastRequest().turns.at(0).text, "not given"));
        ++scenarios;
    }

    std::printf("prompt_kit_check: %d scenarios\n", scenarios);
    std::printf("prompt_kit_check: OK\n");
    return 0;
}
