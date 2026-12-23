// send-rights-routes (CTest governance.send_rights_routes and governance.send_rights_routes_selftest; MG-4036,
// specs/4036-mg-4036-rights-every-route/contracts/send-rights-routes.md).
//   mg_repo_check send-rights-routes [--root DIR] [--files LIST] [--self-test]
// Every source file that builds a provider chain (names ProviderChainOptions; src/qt/provider_factory.cpp, which holds the
// common check, and headers excepted) says how an imported song is kept from leaving without the person's confirmation,
// in at least one line
//   // MG-4036 send-rights: <kind>: <reason>
// kind `material`: the file puts the song's material on its requests (it uses `sendrights::` or assigns `.material =`);
// kind `checked-by <path>`: another file asks first (that file exists and uses `sendrights::`);
// kind `no-opened-song`: the way never sends an opened song.
// A marker line with another kind or no reason is a defect too. Text rules cannot prove behaviour: the tests per way
// (test_send_rights_routes, cli.studio_critique.local_qwen, cli.ws_mcp_send_rights) are the behavioural proof.
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr std::string_view kMarker = "// MG-4036 send-rights: ";
constexpr std::string_view kCommonCheck = "src/qt/provider_factory.cpp";

bool contains(std::string_view s, std::string_view part) { return s.find(part) != std::string_view::npos; }
bool endsWith(std::string_view s, std::string_view suffix) {
    return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}
std::string trimmed(std::string_view s) {
    const auto a = s.find_first_not_of(" \t\r");
    if (a == std::string_view::npos) return {};
    const auto b = s.find_last_not_of(" \t\r");
    return std::string(s.substr(a, b - a + 1));
}

bool inScope(std::string_view path) {
    return path.rfind("src/", 0) == 0 && endsWith(path, ".cpp") && path != kCommonCheck;
}

bool usesRule(std::string_view text) { return contains(text, "sendrights::"); }

// Checks one file's text; `exists` and `read` look up the file a checked-by marker names.
template <typename Read>
void checkFile(const std::string& path, const std::string& text, Read read, Reporter& rep, int* routes) {
    if (!contains(text, "ProviderChainOptions")) return;
    ++*routes;
    int n = 0, markers = 0;
    for (const auto& raw : splitLines(text)) {
        ++n;
        const std::string line = trimmed(raw);
        if (line.rfind(kMarker, 0) != 0) continue;
        ++markers;
        const std::string rest = line.substr(kMarker.size());
        const auto colon = rest.find(": ");
        const std::string kind = colon == std::string::npos ? rest : rest.substr(0, colon);
        const std::string reason = colon == std::string::npos ? std::string() : trimmed(rest.substr(colon + 2));
        if (reason.empty()) {
            rep.defect(path, n, "marker without a reason: " + line);
        } else if (kind == "material") {
            if (!usesRule(text) && !contains(text, ".material ="))
                rep.defect(path, n, "marker 'material' but the file never puts the song's material on a request (sendrights:: or .material =)");
        } else if (kind.rfind("checked-by ", 0) == 0) {
            const std::string other = trimmed(kind.substr(11));
            const auto otherText = read(other);
            if (!otherText)
                rep.defect(path, n, "marker 'checked-by' names a missing file: " + other);
            else if (!usesRule(*otherText))
                rep.defect(path, n, "marker 'checked-by " + other + "' but that file never uses sendrights::");
        } else if (kind != "no-opened-song") {
            rep.defect(path, n, "unknown marker kind '" + kind + "' (material, checked-by <path> or no-opened-song)");
        }
    }
    if (markers == 0)
        rep.defect(path, 0, "builds a provider chain (ProviderChainOptions) but holds no '// MG-4036 send-rights:' marker");
}

int run(const Context& ctx) {
    Reporter rep;
    int routes = 0, files = 0;
    auto read = [&](const std::string& rel) { return readText(ctx.root / pathFromUtf8(rel)); };
    for (const auto& path : listFiles(ctx.root, ctx.files)) {
        if (!inScope(path)) continue;
        ++files;
        const auto text = read(path);
        if (!text) {
            rep.defect(path, 0, "cannot be read");
            continue;
        }
        checkFile(path, *text, read, rep, &routes);
    }
    if (rep.count() == 0) std::cout << "send-rights-routes: OK files=" << files << " routes=" << routes << "\n";
    return rep.finish();
}

void selfTest(Cases& cs, const Context&) {
    const std::string chain = "    qt::ProviderChainOptions o;\n";
    const std::string verb = "void ask() { ai::sendrights::checkSend(m, c, h); }\n";
    auto tree = [&](const std::string& tag, const std::vector<std::pair<std::string, std::string>>& files) {
        TempTree t(tag);
        for (const auto& [rel, text] : files) t.write(rel, text);
        Context k;
        k.root = t.root();
        return runCaptured(&run, k);
    };
    const auto ok = tree("srr_clean", {{"src/gui/a.cpp", "// MG-4036 send-rights: material: tags.\n" + chain + "req.material = m;\n"},
                                       {"src/gui/b.cpp", "// MG-4036 send-rights: checked-by src/gui/v.cpp: asks first.\n" + chain},
                                       {"src/gui/c.cpp", "  // MG-4036 send-rights: no-opened-song: a fixed text.\n" + chain},
                                       {"src/gui/v.cpp", verb},
                                       {"src/qt/provider_factory.cpp", chain},
                                       {"src/gui/d.cpp", "no chain here\n"}});
    cs.expect("clean", ok.exit == kExitOk && ok.contains("send-rights-routes: OK files=5 routes=3"));
    const auto none = tree("srr_none", {{"src/gui/a.cpp", chain}});
    cs.expect("no-marker", none.exit == kExitDefects && none.contains("src/gui/a.cpp") && none.contains("holds no"));
    const auto mat = tree("srr_material", {{"src/gui/a.cpp", "// MG-4036 send-rights: material: tags.\n" + chain}});
    cs.expect("material-without-rule", mat.exit == kExitDefects && mat.contains("never puts the song's material"));
    const auto missing = tree("srr_missing", {{"src/gui/b.cpp", "// MG-4036 send-rights: checked-by src/gui/gone.cpp: asks.\n" + chain}});
    cs.expect("checked-by-missing-file", missing.exit == kExitDefects && missing.contains("names a missing file: src/gui/gone.cpp"));
    const auto noRule = tree("srr_norule", {{"src/gui/b.cpp", "// MG-4036 send-rights: checked-by src/gui/v.cpp: asks.\n" + chain},
                                            {"src/gui/v.cpp", "void ask() {}\n"}});
    cs.expect("checked-by-without-rule", noRule.exit == kExitDefects && noRule.contains("never uses sendrights::"));
    const auto kind = tree("srr_kind", {{"src/gui/c.cpp", "// MG-4036 send-rights: trusted: always fine.\n" + chain}});
    cs.expect("unknown-kind", kind.exit == kExitDefects && kind.contains("unknown marker kind 'trusted'"));
    const auto reason = tree("srr_reason", {{"src/gui/c.cpp", "// MG-4036 send-rights: no-opened-song\n" + chain}});
    cs.expect("no-reason", reason.exit == kExitDefects && reason.contains("marker without a reason"));
    cs.expect("scope", inScope("src/gui/a.cpp") && !inScope("src/qt/provider_factory.cpp") && !inScope("include/x.h") &&
                           !inScope("tests/gui/a.cpp") && !inScope("src/gui/a.h"));
}

}  // namespace

MG_REPO_CHECK(send_rights_routes, "send-rights-routes",
              "MG-4036: every file that builds a provider chain says how an imported song is kept from leaving unconfirmed", run,
              selfTest);

}  // namespace mg::repo_check
