// MG-3829: core.prompt_voicing_text. VOICING shapes the chords since MG-1518, so the newest version of every text an AI reads before it
// writes a plan must not say that it changes nothing, and every text registered before keeps its version, bytes and hash. Reads texts
// only: Qt-free, offline, no provider call.
#include "mg_test_main.h"
#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/hash.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"

using namespace mg;
using namespace mg::orch;

#define PV_CHECK(x) do { if (!(x)) { std::printf("prompt_voicing_text_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Corrected {
    const char* id;
    int older, newer;
    const char* olderHash;
};
const Corrected kCorrected[] = {
    {"plan.system", 2, 4, "675f49586b41180f7045c757a2bd396bf7a7811419ded0674bbf8f9b69c7ae17"},
    {"plan.system", 3, 5, "d8d71f15eed309a9f54149f6ab36262041650dc05dc328abed695b501c7c76e3"},
    {"songwriter.guide", 1, 2, "e7b3109021899f937ef478b51b9ae3120f02bba8c1d7f8647d6f9acbc3e04151"},
    {"mgl.reference.songwriting", 1, 2, "3037ce480695aaa82e712dee5f4fe6e1a759d290652fe4229d6814e88d3ee552"},
    {"songwriter.role.form_specialist", 1, 2, "e306f70ab2a002452913d79077deee5a6098cb72c4b077d421c8eeac737d734e"},
};

// The 38 texts registered before MG-3829, as one hash over the lines "<id> v<version> <sha256>"; core.prompt_kit names the text that moved.
constexpr std::size_t kOlderTexts = 38;
constexpr const char* kOlderTextsSha256 = "28791f7e5d00fdaf97891b9a39888dbfe95fde75cd415ddca0d7e28ad939760c";

bool contains(const std::string& s, const std::string& x) { return s.find(x) != std::string::npos; }

// Sentences with their white space made single; an ellipsis ("ENERGY ... TO") and a dot inside a word do not end one, a blank line and a
// new list item do.
std::vector<std::string> sentences(const std::string& text) {
    std::vector<std::string> out(1);
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        const bool space = std::isspace(static_cast<unsigned char>(c)) != 0;
        if (!space) {
            out.back() += c;
            continue;
        }
        const bool newItem = c == '\n' && i + 1 < text.size() && (text[i + 1] == '\n' || text[i + 1] == '-' || text[i + 1] == '#');
        const std::string& s = out.back();
        const bool ends = s.size() >= 2 && s.back() == '.' && s[s.size() - 2] != '.' && s[s.size() - 2] != ' ';
        if (newItem || ends) out.emplace_back();
        else if (!s.empty() && s.back() != ' ') out.back() += ' ';
    }
    return out;
}

// The first sentence that says VOICING changes nothing, or "" (contract specs/3829-.../contracts/prompt-versions.md).
std::string voicingDenied(const std::string& text) {
    for (const auto& s : sentences(text)) {
        if (!contains(s, "VOICING")) continue;
        for (const char* claim : {"not rely", "not generated", "not realised", "changes no note", "not change", "recorded"})
            if (contains(s, claim)) return s;
    }
    return {};
}

}  // namespace

MG_TEST_MAIN(prompt_voicing_text_check) {
    // The check itself finds each old sentence.
    for (const auto& c : kCorrected) PV_CHECK(!voicingDenied(findPrompt(c.id, c.older)->text).empty());
    PV_CHECK(!voicingDenied("- Loops. VOICING changes no note (warning `x.y`, as\n  for others). FOLLOW is recorded.").empty());
    PV_CHECK(voicingDenied("- VOICING OPEN shapes chords. FOLLOW is recorded only.").empty());

    // Corrected: the newest version of every registered text, the reference, and the complete texts of versions 5 to 7.
    bool ok = true;
    const auto expectRight = [&ok](const std::string& name, const std::string& text) {
        const std::string wrong = voicingDenied(text);
        if (wrong.empty()) return;
        std::printf("prompt_voicing_text_check: %s still says: %s\n", name.c_str(), wrong.c_str());
        ok = false;
    };
    for (const auto& e : promptCatalogue())
        if (findPrompt(e.id) == &e) expectRight(e.id + " v" + std::to_string(e.version), e.text);
    for (const auto& ref : {mgl::modelReference(), mgl::modelReferenceLintClean()}) {
        expectRight("the MGL reference", ref);
        PV_CHECK(contains(ref, "VOICING CLOSE|OPEN|DROP2|DROP3|SPREAD shapes chords"));
    }
    for (int v : {kPlanPromptVersionKitVoicing, kPlanPromptVersionGuideVoicing, kPlanPromptVersionRangesVoicing}) {
        PV_CHECK(isPlanPromptVersion(v));
        const std::string text = composedPlanSystemPrompt(v);
        expectRight("plan prompt version " + std::to_string(v), text);
        PV_CHECK(text != composedPlanSystemPrompt(v - 3));
        PV_CHECK(contains(text, v == kPlanPromptVersionRangesVoicing ? mgl::modelReferenceLintClean() : mgl::modelReference()));
        PlanPromptOptions options;
        options.version = v;
        PV_CHECK(llmPlanRequest(defaultPlanDraft(), "m", 4096, {}, options).system == text);
    }
    for (const auto& role : songwriterGuideRoles()) expectRight(role, roleCommentarySystem("Part", role));
    PV_CHECK(ok);
    PV_CHECK(composedPlanSystemPrompt(kPlanPromptVersionGuideVoicing).size() <= 13600);  // FR-006, the limit of core.songwriter_guide

    // FR-005: the older text with the one word put back is the older text.
    for (const auto& c : kCorrected) {
        const std::string older = findPrompt(c.id, c.older)->text;
        std::string back = findPrompt(c.id, c.newer)->text;
        const auto at = older.find(", VOICING");
        PV_CHECK(at != std::string::npos && back != older);
        back.insert(at, ", VOICING");
        PV_CHECK(back == older);
    }

    // Unchanged: every text registered before, and the version that is sent without a choice.
    for (const auto& c : kCorrected) PV_CHECK(findPrompt(c.id, c.older)->hash() == c.olderHash);
    std::string lines;
    std::size_t count = 0;
    for (const auto& e : promptCatalogue()) {
        bool isNew = e.id.starts_with("song.spec.") || e.id.starts_with("plan.from_spec.")  // MG-3790: registered later
                     || e.id == "plan.grammar"                                               // MG-2709: registered later
                     || contains(e.labSource + e.purpose, "MG-3950");                        // registered later
        for (const auto& c : kCorrected) isNew = isNew || (e.id == c.id && e.version == c.newer);
        if (isNew) continue;
        ++count;
        lines += e.id + " v" + std::to_string(e.version) + " " + e.hash() + "\n";
    }
    if (count != kOlderTexts || sha256Hex(lines) != kOlderTextsSha256)
        std::printf("prompt_voicing_text_check: %zu older texts, sha256 %s\n", count, sha256Hex(lines).c_str());
    PV_CHECK(count == kOlderTexts && sha256Hex(lines) == kOlderTextsSha256);
    PV_CHECK(PlanPromptOptions{}.version == kPlanPromptVersionKit);

    for (const auto& c : kCorrected)
        std::printf("prompt_voicing_text_check: %s v%d %s -> v%d %s\n", c.id, c.older, c.olderHash, c.newer, findPrompt(c.id, c.newer)->hash().c_str());
    std::printf("prompt_voicing_text_check: OK\n");
    return 0;
}
