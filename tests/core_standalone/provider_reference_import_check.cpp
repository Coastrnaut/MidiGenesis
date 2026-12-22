// MG-3308: what every importer does with a stored provider profile reference (residual near MG-483).
//   matrix  - 7 reference inputs x 3 readers (reference list, stored provider choice, new-song draft), each cell a fixed
//             outcome; accepted ids byte-identical; no refusal repeats a secret-like value.
//   resolve - an accepted reference resolves to the profile with exactly its id or to the missing-profile message; a
//             planted resolver that matches by kind is caught by the same oracle.
// Made-up providers and hosts only; no key, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/json.h"

using namespace mg;
using namespace mg::composer;

namespace {

int g_fail = 0;
#define PR_CHECK(c)                                                         \
    do {                                                                    \
        if (!(c)) {                                                         \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++g_fail;                                                       \
        }                                                                   \
    } while (0)

constexpr const char* kOrigin = "https://models.example.invalid";
constexpr const char* kSecretText = "sk-ant-api03-FAKEFAKEFAKEFAKEFAKEFAKEFAKEFAKE";
constexpr const char* kSecretValue = "fake-value-31337";

ai::ProfileReference madeUp(const std::string& model) {
    ai::ProfileReference r;
    r.kind = ai::ProviderKind::LocalCompatible;
    r.origin = kOrigin;
    r.model = model;
    r.id = ai::deriveProfileId(r.kind, r.origin, r.model);
    return r;
}

struct Input {
    std::string name;
    Json reference;
    std::string id;  // the stored id (for the byte-identical check)
};

std::vector<Input> inputs() {
    std::vector<Input> v;
    const ai::ProfileReference valid = madeUp("fake-model-1");
    v.push_back({"valid", ai::referenceToJson(valid), valid.id});
    const ai::ProfileReference unknown = madeUp("fake-model-unconfigured");
    v.push_back({"unknown_id", ai::referenceToJson(unknown), unknown.id});
    Json tampered = ai::referenceToJson(valid);
    tampered["id"] = std::string("pp_0000000000000000");
    v.push_back({"tampered_id", tampered, "pp_0000000000000000"});
    Json secretField = ai::referenceToJson(valid);
    secretField["api_key"] = std::string(kSecretValue);
    v.push_back({"secret_field", secretField, valid.id});
    ai::ProfileReference secretModel = madeUp(kSecretText);
    v.push_back({"secret_text", ai::referenceToJson(secretModel), secretModel.id});
    Json wrongType = ai::referenceToJson(valid);
    wrongType["kind"] = static_cast<std::int64_t>(7);
    v.push_back({"wrong_type", wrongType, valid.id});
    Json extra = ai::referenceToJson(valid);
    extra["note"] = std::string("a field from a newer version");
    v.push_back({"extra_key", extra, valid.id});
    return v;
}

// The fixed outcomes of research R2: list, choice, draft.
struct Expected {
    const char* list;
    const char* choice;
    const char* draft;
};
Expected expectedFor(const std::string& input) {
    if (input == "tampered_id") return {"profile.id", "composer.provider.reference", "profile.id"};
    if (input == "secret_field") return {"profile.secret_field", "composer.provider.reference", "profile.secret_field"};
    if (input == "secret_text") return {"profile.secret", "composer.provider.reference", "profile.secret"};
    if (input == "wrong_type") return {"profile.json", "composer.provider.reference", "profile.json"};
    return {"ok", "ok", "ok"};
}

QuickStartDraft sampleDraft() {
    QuickStartDraft d;
    d.title = "Made-up morning";
    d.brief.prompt = "A bright made-up test song";
    d.brief.tempo = 100;
    d.parent = "songs";
    d.provider = madeUp("fake-model-1");
    return d;
}

std::string withProvider(const std::string& wrapperText, const char* key, const Json& reference) {
    auto j = Json::parse(wrapperText);
    if (!j.ok()) return {};
    Json o = j.value();
    o[key] = reference;
    return o.dump();
}

struct Outcome {
    std::string code;  // "ok" or the error code
    std::string message;
    std::string id;
};
template <class T>
Outcome outcomeOf(const Result<T>& r, const std::function<std::string(const T&)>& idOf) {
    if (r.ok()) return {"ok", "", idOf(r.value())};
    return {r.error().code, r.error().message, ""};
}

bool cell(const char* reader, const Input& in, const Outcome& got, const char* expected) {
    std::printf("cell %s %s: %s\n", reader, in.name.c_str(), got.code.c_str());
    bool ok = got.code == expected;
    if (ok && got.code == "ok") ok = got.id == in.id;  // byte-identical id
    if (got.message.find(kSecretText) != std::string::npos || got.message.find(kSecretValue) != std::string::npos) ok = false;
    if (!ok) std::fprintf(stderr, "cell %s %s: expected %s, got %s (%s)\n", reader, in.name.c_str(), expected, got.code.c_str(), got.message.c_str());
    return ok;
}

int matrix() {
    int cells = 0, good = 0;
    const std::string draftText = quickStartToText(sampleDraft());
    const std::string choiceText = providerChoiceText(madeUp("fake-model-1"));
    for (const Input& in : inputs()) {
        const Expected e = expectedFor(in.name);
        Json list = Json::array();
        list.push(in.reference);
        auto l = ai::referencesFromJson(list);
        Outcome lo = l.ok() ? Outcome{"ok", "", l.value().size() == 1 ? l.value()[0].id : ""} : Outcome{l.error().code, l.error().message, ""};
        auto c = parseProviderChoice(withProvider(choiceText, "reference", in.reference));
        Outcome co = outcomeOf<ai::ProfileReference>(c, [](const ai::ProfileReference& r) { return r.id; });
        auto d = parseQuickStart(withProvider(draftText, "provider", in.reference));
        Outcome dout = outcomeOf<QuickStartDraft>(d, [](const QuickStartDraft& x) { return x.provider.id; });
        for (bool b : {cell("list", in, lo, e.list), cell("choice", in, co, e.choice), cell("draft", in, dout, e.draft)}) {
            ++cells;
            if (b) ++good;
        }
    }
    PR_CHECK(cells == 21 && good == 21);
    // a list with one bad member is refused as a whole
    {
        const auto in = inputs();
        Json list = Json::array();
        list.push(in[0].reference);
        list.push(in[2].reference);
        PR_CHECK(!ai::referencesFromJson(list).ok());
    }
    // a draft whose provider is missing or not an object
    {
        auto j = Json::parse(draftText);
        PR_CHECK(j.ok());
        Json o = j.value();
        o["provider"] = std::string("pp_0000000000000000");
        auto d = parseQuickStart(o.dump());
        PR_CHECK(!d.ok() && d.error().code == "composer.quickstart.field");
    }
    std::printf("matrix: %d of %d cells as fixed\n", good, cells);
    return g_fail == 0 ? 0 : 1;
}

using Resolver = std::function<Result<ai::ProviderProfile>(const ai::ProfileReference&, const ai::ProviderProfileRegistry&)>;

// The oracle: the exact profile when configured, else the missing-profile message; never another profile.
bool noSubstitution(const Resolver& resolve, const ai::ProfileReference& ref, const ai::ProviderProfileRegistry& reg) {
    auto r = resolve(ref, reg);
    if (reg.find(ref.id)) return r.ok() && r.value().id == ref.id;
    if (r.ok()) return false;
    const std::string& m = r.error().message;
    return r.error().code == "composer.provider.missing" && m == ai::describeMissingProfile(ref) && m.find(ref.origin) != std::string::npos &&
           m.find(ref.model) != std::string::npos;
}

int resolveMode() {
    const ai::ProfileReference configured = madeUp("fake-model-1");
    const ai::ProfileReference unconfigured = madeUp("fake-model-unconfigured");
    ai::ProviderProfileRegistry withIt;
    PR_CHECK(withIt.add(ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, kOrigin, "fake-model-1", {}, "Made-up A").value()).ok());
    ai::ProviderProfileRegistry otherOnly;
    PR_CHECK(otherOnly.add(ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, kOrigin, "fake-model-2", {}, "Made-up B").value()).ok());
    const Resolver real = [](const ai::ProfileReference& r, const ai::ProviderProfileRegistry& g) { return resolveProvider(r, g); };
    // every reference the readers accepted, through the real resolver
    for (const Input& in : inputs()) {
        auto ref = ai::referenceFromJson(in.reference);
        if (!ref.ok()) continue;
        for (const ai::ProviderProfileRegistry* g : {&withIt, &otherOnly}) PR_CHECK(noSubstitution(real, ref.value(), *g));
    }
    PR_CHECK(noSubstitution(real, configured, withIt));
    PR_CHECK(noSubstitution(real, configured, otherOnly));
    PR_CHECK(noSubstitution(real, unconfigured, withIt));
    // resolveReferences agrees: the configured one resolved with the same id, the other missing with the same message
    {
        auto res = ai::resolveReferences({configured, unconfigured}, withIt);
        PR_CHECK(res.resolved.size() == 1 && res.resolved[0].id == configured.id);
        PR_CHECK(res.missing.size() == 1 && res.missing[0].reference.id == unconfigured.id &&
                 res.missing[0].message == ai::describeMissingProfile(unconfigured));
        auto none = ai::resolveReferences({configured}, otherOnly);
        PR_CHECK(none.resolved.empty() && none.missing.size() == 1);
    }
    // the built-in offline profile always resolves
    PR_CHECK(noSubstitution(real, ai::referenceTo(ai::offlineProviderProfile()), otherOnly));
    // planted: a resolver that falls back to the first profile of the same kind
    const Resolver planted = [](const ai::ProfileReference& r, const ai::ProviderProfileRegistry& g) -> Result<ai::ProviderProfile> {
        for (const auto& p : g.all())
            if (p.kind == r.kind) return p;
        return Result<ai::ProviderProfile>::fail("composer.provider.missing", ai::describeMissingProfile(r));
    };
    const bool caught = !noSubstitution(planted, configured, otherOnly);
    PR_CHECK(caught);
    if (caught) std::printf("planted caught: kind match\n");
    return g_fail == 0 ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(provider_reference_import_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "matrix") rc = matrix();
    else if (mode == "resolve") rc = resolveMode();
    else std::fprintf(stderr, "usage: provider_reference_import_check matrix|resolve\n");
    if (rc == 0) std::printf("provider_reference_import_check: OK %s\n", mode.c_str());
    return rc;
}
