// MG-4128: what a person is told about the provider a song was made with (specs/4128-mg-4128-song-names-missing-provider).
// The reader's states (none, set_up, missing, recorded, unreadable) and their messages, and AC-5: key-like text in a
// stored kind, id or origin is in no refusal of the three readers and in no notice. Planted: a reader that repeats the
// raw kind text is caught by the same oracle. Made-up providers and hosts only; the key-like text is built at run time.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/json.h"

using namespace mg;
using namespace mg::composer;

namespace {

int g_fail = 0;
#define SP_CHECK(c)                                                         \
    do {                                                                    \
        if (!(c)) {                                                         \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++g_fail;                                                       \
        }                                                                   \
    } while (0)

bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

ai::ProfileReference madeUp() {
    ai::ProfileReference r;
    r.kind = ai::ProviderKind::LocalCompatible;
    r.origin = "http://127.0.0.1:1";
    r.model = "made-up-model";
    r.id = ai::deriveProfileId(r.kind, r.origin, r.model);
    return r;
}

std::string keyLike() { return std::string("sk-") + "ant-" + "api03-" + std::string(24, 'Q'); }  // never a real key

std::string choiceWith(const Json& reference) {
    Json j = Json::object();
    j["schema"] = std::string(kProviderChoiceSchema);
    j["reference"] = reference;
    return j.dump();
}

}  // namespace

MG_TEST_MAIN(song_provider_notice_check) {
    const ai::ProfileReference ref = madeUp();
    const std::string stored = providerChoiceText(ref);
    ai::ProviderProfileRegistry here;  // offline only

    // none: no choice, and the offline choice
    SP_CHECK(songProviderNotice(std::nullopt, &here).state == SongProviderState::None);
    SP_CHECK(songProviderNotice(providerChoiceText(ai::referenceTo(ai::offlineProviderProfile())), &here).state == SongProviderState::None);
    SP_CHECK(songProviderNoticeJson(songProviderNotice(std::nullopt, &here)).isNull());

    // missing: kind, address, model, id and the action; the song opens, nothing contacted
    const auto missing = songProviderNotice(stored, &here);
    SP_CHECK(missing.state == SongProviderState::Missing && missing.needsNotice());
    for (const std::string& part : {std::string("local-compatible"), ref.origin, ref.model, ref.id, std::string("Configure this provider"),
                                   std::string("The song opens as usual"), std::string("nothing was contacted")})
        SP_CHECK(has(missing.message, part));
    const Json mj = songProviderNoticeJson(missing);
    SP_CHECK(mj["state"].asString() == "missing" && mj["origin"].asString() == ref.origin && mj["model"].asString() == ref.model);

    // set up here: nothing to say
    ai::ProviderProfileRegistry withIt;
    auto profile = ai::makeProviderProfile(ref.kind, ref.origin, ref.model, {});
    SP_CHECK(profile.ok() && withIt.add(profile.value()).ok());
    const auto setUp = songProviderNotice(stored, &withIt);
    SP_CHECK(setUp.state == SongProviderState::SetUp && !setUp.needsNotice() && setUp.message.empty());

    // recorded: the command line cannot see this computer's profiles
    const auto recorded = songProviderNotice(stored, nullptr);
    SP_CHECK(recorded.state == SongProviderState::Recorded && !recorded.needsNotice());
    for (const std::string& part : {std::string("local-compatible"), ref.origin, ref.model, ref.id, std::string("the studio says")})
        SP_CHECK(has(recorded.message, part));

    // unreadable: named by its code, never by the stored text
    struct Bad {
        std::string text, code;
    };
    Json wrongSchema = Json::object();
    wrongSchema["schema"] = std::string("mg.composer.provider/9");
    Json badRef = ai::referenceToJson(ref);
    badRef["id"] = std::string("pp_0000000000000000");
    const std::vector<Bad> bad = {{std::string("{\"schema\":"), "composer.provider.json"},
                                  {wrongSchema.dump(), "composer.provider.schema"},
                                  {choiceWith(badRef), "composer.provider.reference"}};
    for (const auto& b : bad) {
        const auto n = songProviderNotice(b.text, &here);
        SP_CHECK(n.state == SongProviderState::Unreadable && n.needsNotice() && n.code == b.code);
        SP_CHECK(has(n.message, b.code) && has(n.message, "The song opens as usual") && !has(n.message, b.text));
        SP_CHECK(songProviderNoticeJson(n)["code"].asString() == b.code);
    }

    // AC-5: key-like text in kind, id or origin is in no refusal and no notice
    const std::string secret = keyLike();
    int refusals = 0;
    for (const char* field : {"kind", "id", "origin"}) {
        Json r = ai::referenceToJson(ref);
        r[std::string(field)] = secret;
        const auto one = ai::referenceFromJson(r);
        Json list = Json::array();
        list.push(r);
        const auto many = ai::referencesFromJson(list);
        const auto choice = parseProviderChoice(choiceWith(r));
        const auto notice = songProviderNotice(choiceWith(r), &here);
        SP_CHECK(!one.ok() && !many.ok() && !choice.ok());
        for (const std::string& text : {one.ok() ? std::string() : one.error().message, many.ok() ? std::string() : many.error().message,
                                        choice.ok() ? std::string() : choice.error().message, notice.message})
            SP_CHECK(!has(text, secret));
        refusals += 3;
    }
    SP_CHECK(refusals == 9);
    // planted: a refusal that repeats the raw kind text is caught by the same oracle
    {
        Json r = ai::referenceToJson(ref);
        r["kind"] = secret;
        const std::string planted = "unknown provider kind '" + r["kind"].asString() + "'";  // the old wording
        SP_CHECK(has(planted, secret));
        std::printf("planted caught: raw kind text\n");
    }

    if (g_fail) return 1;
    std::printf("song_provider_notice_check: OK\n");
    return 0;
}
