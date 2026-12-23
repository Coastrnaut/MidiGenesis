// MG-1977 ai.plan_artist_scan: a model plan that names an entry of the owner's deny list (in any letter case) or uses an
// imitation phrase is refused with plan.artist_reference before it is adopted, so nothing is realised from it. Every name
// here is a made-up planted name; no real artist, band or song name is used. Qt-free, offline, nothing is sent.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_artist_scan.h"

using namespace mg;

#define PA_CHECK(x) do { if (!(x)) { std::printf("plan_artist_scan_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

// A plan that passes the plan check today; `extra` is put in as a comment line (line 3) or as the title.
std::string planWith(const std::string& title, const std::string& comment) {
    return "MGL 1\nCOMPOSITION \"" + title + "\"\n// " + comment + "\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\n"
           "SECTION VERSE1 8 BARS { TYPE VERSE; HARMONY main }\nSECTION CHORUS1 8 BARS { TYPE CHORUS; HARMONY main }\n"
           "HARMONY main { Am | F | C | G }\n"
           "TRACK BASS_MAIN { ENGINE tresillo_bass; ROLE BASS; REGISTER E1..G2 }\n"
           "TRACK PAD_MAIN { ENGINE pad_voice_led; ROLE PAD; REGISTER C4..C6 }\n"
           "TRACK LEAD_MAIN { ENGINE contour_flat; ROLE LEAD; REGISTER D5..D6 }\n";
}

orch::PlanDraft draft() {
    composer::SongBrief brief;
    brief.prompt = "A wide night piece.";
    return composer::planDraftFromBrief(brief);
}

orch::LlmPlanCheck check(const std::string& plan, const std::vector<std::string>& list) {
    orch::PlanCheckOptions o;
    o.artistDenyList = list;
    return orch::checkLlmPlanReply(plan, draft(), o);
}

int artistReasons(const orch::LlmPlanCheck& c) {
    int n = 0;
    for (const auto& r : c.reasons) n += r.code == orch::kPlanArtistReferenceCode ? 1 : 0;
    return n;
}

bool holds(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

}  // namespace

MG_TEST_MAIN(plan_artist_scan_check) {
    const std::vector<std::string> list = {"Zorblax Quintet", "Quib Ferro", "Vel"};

    // A clean plan: no artist reason, the same result with and without the list.
    const std::string clean = planWith("Night Piece", "velvet pads over a wide verse");
    const auto plain = check(clean, {});
    const auto listed = check(clean, list);
    PA_CHECK(artistReasons(plain) == 0 && artistReasons(listed) == 0);
    PA_CHECK(plain.ok == listed.ok && plain.reasons.size() == listed.reasons.size());
    PA_CHECK(plain.ok);  // a short entry ("Vel") inside a longer word ("velvet") is not a hit

    // US1: a listed entry in lower case, upper case and with irregular spacing is refused, with its line.
    for (const std::string& written : {std::string("zorblax quintet"), std::string("ZORBLAX QUINTET"), std::string("Zorblax \t  Quintet")}) {
        const auto c = check(planWith("Night Piece", "a nod to " + written + ", (yes)"), list);
        PA_CHECK(!c.ok && artistReasons(c) == 1);
        for (const auto& r : c.reasons)
            if (r.code == orch::kPlanArtistReferenceCode) {
                PA_CHECK(r.where == "line 3");
                PA_CHECK(holds(r.message, written.substr(0, 7)));  // the plan's own words (a tab may be sanitized)
                PA_CHECK(!holds(r.message, "Quib Ferro"));  // no other list entry is written to a reason
            }
    }
    // In the title, too; without the list the same plan passes.
    PA_CHECK(!check(planWith("quib ferro tribute", "ok"), list).ok);
    PA_CHECK(check(planWith("quib ferro tribute", "ok"), {}).ok);

    // US2: imitation phrases refuse the plan with no list; every phrase is found, in any letter case.
    const auto styled = check(planWith("Night Piece", "In The Style Of a planted band"), {});
    PA_CHECK(!styled.ok && artistReasons(styled) == 1);
    for (const auto& r : styled.reasons)
        if (r.code == orch::kPlanArtistReferenceCode) PA_CHECK(holds(r.message, "In The Style Of"));
    for (const auto& phrase : orch::planImitationPhrases()) {
        const auto hits = orch::scanPlanForArtists("x\n// " + phrase + " someone\n", {});
        PA_CHECK(hits.size() == 1 && hits[0].line == 2 && hits[0].phrase);
    }
    PA_CHECK(orch::planImitationPhrases().size() == 6);
    // The fail mode of AC-4: "in the style of" a listed artist gives two hits, both refused.
    const auto both = check(planWith("Night Piece", "in the style of zorblax quintet"), list);
    PA_CHECK(!both.ok && artistReasons(both) == 2);
    // Several hits on several lines: one per hit, in line order.
    const auto hits = orch::scanPlanForArtists("quib ferro\nnothing\nsounds like Vel.\n", list);
    PA_CHECK(hits.size() == 3 && hits[0].line == 1 && !hits[0].phrase && hits[1].line == 3 && hits[1].phrase && hits[2].line == 3 &&
             hits[2].matched == "Vel");
    // Whole words only: "unsounds like" and "Quib Ferros" are not hits.
    PA_CHECK(orch::scanPlanForArtists("unsounds like\nQuib Ferros\n", list).empty());

    // MG-4149: a letter with an accent, a Greek or a Cyrillic letter next to a match belongs to the word, so there is no hit...
    for (const char* longer : {"Vel\xC3\xA9z", "\xC3\x89" "vel", "Vel\xCC\x81", "Vel\xCE\xB1", "\xD0\xBCVel", "Vel\xE1\xBA\xBF"})
        PA_CHECK(orch::scanPlanForArtists(longer, list).empty());
    // ... but curly quotation marks, a long dash, a no-break space, the marks of old printed text and a script without
    // blanks between words end a word.
    for (const char* beside : {"\xE2\x80\x9CVel\xE2\x80\x9D", "\xE2\x80\x94Vel\xE2\x80\x94", "\xC2\xA0Vel\xC2\xA0", "\xC2\xABVel\xC2\xBB",
                               "\xE6\x9B\xB2Vel\xE3\x81\xAE", "\xF0\x9F\x8E\xB5Vel\xF0\x9F\x8E\xB5"}) {
        const auto found = orch::scanPlanForArtists(beside, list);
        PA_CHECK(found.size() == 1 && found[0].matched == "Vel");
    }

    // MG-4149: a name of several words or with an apostrophe is found as a plan may write it, and in the other direction too.
    const std::vector<std::string> marked = {"Zorblax Quintet", "Quib_Ferro", "O'Zorb", "Vel\xE2\x80\x99" "ka Nurn"};
    for (const char* written : {"Zorblax\xC2\xA0Quintet", "SECTION ZORBLAX_QUINTET 8 BARS", "Zorblax _\xC2\xA0 Quintet", "quib ferro", "O\xE2\x80\x99Zorb", "o'zorb",
                                "O\xE2\x80\x98Zorb", "vel'ka_nurn"})
        PA_CHECK(orch::scanPlanForArtists(written, marked).size() == 1);
    for (const char* other : {"Zorblax-Quintet", "ZorblaxQuintet", "OZorb", "Zorblax_", "O\xE2\x80\x9DZorb", "O\xE2\x80"})
        PA_CHECK(orch::scanPlanForArtists(other, marked).empty());
    PA_CHECK(orch::scanPlanForArtists("SECTION A 8 BARS", {"A_"}).empty());  // a name of one character is skipped
    PA_CHECK(orch::scanPlanForArtists("in_the_style_of\nsounds\xC2\xA0like\n", marked).empty());  // the built-in phrases are as before

    // US3: the owner's list text.
    const auto read = orch::artistDenyListFromText("# private\n\n  Zorblax Quintet \r\nQuib Ferro\nX\n");
    PA_CHECK(read == (std::vector<std::string>{"Zorblax Quintet", "Quib Ferro"}));
    PA_CHECK(orch::artistDenyListFromText("").empty());

    std::printf("plan_artist_scan_check: OK\n");
    return 0;
}
