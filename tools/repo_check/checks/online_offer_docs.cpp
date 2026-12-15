// online-offer-docs (CTest docs.online_offer_policy; MG-585, MG-853, was
// scripts/online_offer_docs_check.py).
//
// The owner amendment 2026-12-01 replaced "offline is default" with: the studio offers AI generation first, opens no
// outbound connection before the person accepts, records cloud consent, always announces the offline fallback, never
// switches providers automatically and never resends uncertain requests. This check requires those statements in the
// constitution and the privacy, provider operations and AI composer guides, requires the constitution's 2.2.0
// amendment note (the version line moves on with later amendments: 2.3.0 on 2026-12-07), and refuses any remaining "offline is/by default" claim in those files.
//   mg_repo_check online-offer-docs [--root DIR]
// Output: `FAIL: <file>: missing file|missing statement '<s>'|outdated claim '<m>'` per problem, then
// `online offer docs: FAILED (N problems)` (exit 1) or `online offer docs: OK (F files, S statements, 0 outdated
// claims)` (exit 0). Portable standard C++20; no process start, no network.
#include <iostream>
#include <regex>
#include <string>
#include <utility>
#include <vector>

#include "checks/doc_jobs.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kCommon = "offers AI generation first";

const std::vector<std::pair<std::string, std::vector<std::string>>>& required() {
    static const std::vector<std::pair<std::string, std::vector<std::string>>> r = {
        {".specify/memory/constitution.md",
         {kCommon, "before the person accepts", "cloud consent", "always announced", "no automatic switch",
          "uncertain requests", "Amendment 2.2.0 (2026-12-01)"}},
        {"docs/guides/privacy-security.md",
         {kCommon, "before you accept", "always announced", "offline-probe pre-acceptance", "ai/onlineOffer/choice"}},
        // The provider operations reference is folded into this page (owner decision 97, phase 2 wave 1).
        {"docs/guides/ai-composer.md",
         {kCommon, "before the person accepts", "always announced", "switch_refused", "mg::ai::OnlineOfferPolicy",
          "no automatic switch"}},
        {"docs/lab/engineering/release/offline-regression.md",
         {"offline-probe pre-acceptance", "release.offline_pre_acceptance"}},
    };
    return r;
}

// " ".join(text.split())
std::string flatten(std::string_view text) {
    std::string out;
    for (const auto& w : py::split(text)) out += (out.empty() ? "" : " ") + w;
    return out;
}

std::vector<std::string> problems(const fs::path& root) {
    static const std::regex forbidden(R"(offline\s+(is|by)\s+(the\s+)?default|offline[- ]only\s+by\s+default)",
                                      std::regex::ECMAScript | std::regex::icase);
    std::vector<std::string> out;
    for (const auto& [rel, phrases] : required()) {
        const fs::path p = root / pathFromUtf8(rel);
        std::error_code ec;
        bool ok = false;
        const std::string bytes = docjobs::readBytes(p, &ok);
        if (!fs::is_regular_file(p, ec) || !ok) {
            out.push_back(rel + ": missing file");
            continue;
        }
        const std::string flat = flatten(docjobs::universal(bytes));
        for (const auto& phrase : phrases)
            if (flat.find(flatten(phrase)) == std::string::npos) out.push_back(rel + ": missing statement '" + phrase + "'");
        for (std::sregex_iterator it(flat.begin(), flat.end(), forbidden), end; it != end; ++it)
            out.push_back(rel + ": outdated claim '" + it->str() + "'");
    }
    return out;
}

int run(const Context& ctx) {
    const auto probs = problems(ctx.root);
    for (const auto& p : probs) std::cout << "FAIL: " << p << "\n";
    if (!probs.empty()) {
        std::cout << "online offer docs: FAILED (" << probs.size() << " problems)\n";
        return kExitDefects;
    }
    std::size_t statements = 0;
    for (const auto& [rel, phrases] : required()) statements += phrases.size();
    std::cout << "online offer docs: OK (" << required().size() << " files, " << statements
              << " statements, 0 outdated claims)\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context& ctx) {
    TempTree t("online_offer");
    for (const auto& [rel, phrases] : required()) {
        const auto text = docjobs::readBytes(ctx.root / pathFromUtf8(rel));
        docjobs::writeBytes(t.root() / pathFromUtf8(rel), text);
    }
    auto runOn = [&]() {
        Context sub;
        sub.root = t.root();
        return runCaptured(&run, sub);
    };
    c.expect("clean copy passes", runOn().exit == kExitOk);
    const std::string guide = "docs/guides/ai-composer.md";
    const auto original = docjobs::readBytes(ctx.root / pathFromUtf8(guide));
    // Every occurrence goes, also one broken across lines (the check reads the text with whitespace folded).
    docjobs::writeBytes(t.root() / pathFromUtf8(guide), std::regex_replace(original, std::regex(R"(always\s+announced)"), "shown"));
    const auto missing = runOn();
    c.expect("missing statement", missing.exit == kExitDefects &&
                                      missing.contains("FAIL: docs/guides/ai-composer.md: missing statement 'always announced'"));
    docjobs::writeBytes(t.root() / pathFromUtf8(guide), original + "\nOffline is the\n  default.\n");
    const auto outdated = runOn();
    c.expect("outdated claim across a line break",
             outdated.exit == kExitDefects &&
                 outdated.contains("FAIL: docs/guides/ai-composer.md: outdated claim 'Offline is the default'"));
    t.remove(guide);
    const auto gone = runOn();
    c.expect("missing file", gone.exit == kExitDefects && gone.contains("FAIL: docs/guides/ai-composer.md: missing file"));
}

}  // namespace

MG_REPO_CHECK(online_offer_docs, "online-offer-docs", "MG-585: the online-offer default is stated, no offline-default claim",
              run, selfTest);

}  // namespace mg::repo_check
