// artwork (CTest docs.artwork): MG-403, no copied artwork in the studio. Port of scripts/artwork_check.py
// (MG-836, R6-260) with the same rules, order and messages.
//   sources  no image, icon, cursor, font or Qt resource files under src/ and include/
//   icons    docs/lab/engineering/rounds/round3/design/icons holds exactly the icons named in tokens.json
//            (icons.*.file), each an SVG titled "(MidiGenesis original icon, MG-312)" with a 16x16 view box and only
//            currentColor paint, embedding or linking nothing
// Exit 0 ok ("artwork check: ... 0 defects"), 1 defects (one 'ERROR <rule>: ...' line each), 2 unreadable tokens.
#include <algorithm>
#include <iostream>
#include <regex>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

const std::set<std::string> kBanned = {".png", ".jpg", ".jpeg", ".gif", ".bmp", ".ico", ".cur", ".svg", ".webp",
                                       ".tif", ".tiff", ".ttf", ".otf", ".woff", ".woff2", ".qrc", ".rc", ".icns"};
constexpr const char* kTitle = "(MidiGenesis original icon, MG-312)";
constexpr const char* kTokens = "docs/lab/engineering/rounds/round3/design/tokens.json";
constexpr const char* kIconDir = "docs/lab/engineering/rounds/round3/design/icons";

int run(const Context& ctx) {
    std::vector<std::string> errs;
    int scanned = 0;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        if (rel.rfind("src/", 0) != 0 && rel.rfind("include/", 0) != 0) continue;
        ++scanned;
        if (kBanned.count(asciiLower(pySuffix(rel)))) errs.push_back("ERROR sources: " + rel + " is an artwork or resource file");
    }
    std::string jsonError;
    const auto tokens = readJson(ctx.root / pathFromUtf8(kTokens), &jsonError);
    if (!tokens) {
        std::cout << jsonError << "\n";
        return kExitError;
    }
    std::set<std::string> named;
    const auto& icons = (*tokens)["icons"];
    if (icons.isObject())
        for (const auto& [key, value] : icons.asObject()) {
            (void)key;
            named.insert(value["file"].asString());
        }
    std::set<std::string> present;
    std::error_code ec;
    const fs::path iconDir = ctx.root / pathFromUtf8(kIconDir);
    for (fs::directory_iterator it(iconDir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code ec2;
        if (it->is_regular_file(ec2)) present.insert(utf8(it->path().filename()));
    }
    for (const auto& extra : present)
        if (!named.count(extra)) errs.push_back("ERROR icons: " + extra + " is not a token icon");
    for (const auto& missing : named)
        if (!present.count(missing)) errs.push_back("ERROR icons: " + missing + " named in tokens.json is missing");
    static const std::regex paintRe(R"re((?:fill|stroke)="([^"]*)")re");
    static const std::regex embedRe(R"(<(image|use|script|foreignObject)\b)");
    int icons_ok = 0;
    for (const auto& name : present) {
        if (!named.count(name)) continue;
        ++icons_ok;
        const auto text = readText(iconDir / pathFromUtf8(name)).value_or(std::string());
        if (text.find(kTitle) == std::string::npos)
            errs.push_back("ERROR icons: " + name + " is not titled as a MidiGenesis original MG-312 icon");
        if (text.find("viewBox=\"0 0 16 16\"") == std::string::npos)
            errs.push_back("ERROR icons: " + name + " does not use the 16x16 grid");
        for (std::sregex_iterator m(text.begin(), text.end(), paintRe), end; m != end; ++m) {
            const std::string paint = (*m)[1].str();
            if (paint != "none" && paint != "currentColor")
                errs.push_back("ERROR icons: " + name + " paints with " + paint + " (only currentColor)");
        }
        if (std::regex_search(text, embedRe) || text.find("href") != std::string::npos)
            errs.push_back("ERROR icons: " + name + " embeds or links other content");
    }
    for (const auto& e : errs) std::cout << e << "\n";
    std::cout << "artwork check: " << scanned << " source files scanned, " << icons_ok << " original icons, " << errs.size()
              << " defects\n";
    return errs.empty() ? kExitOk : kExitDefects;
}

// ---- planted cases (artwork_check.py had no negative harness; these are new) ----

const char* kGoodIcon =
    "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 16 16\"><title>Play (MidiGenesis original icon, MG-312)"
    "</title><path d=\"M4 3l9 5-9 5z\" fill=\"currentColor\" stroke=\"none\"/></svg>\n";

std::string swap(std::string s, std::string_view from, std::string_view to) {
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, from.size(), to);
    return s;
}

void selfTest(Cases& c, const Context&) {
    const auto plant = [](TempTree& t) {
        t.write(kTokens, "{\"icons\": {\"play\": {\"file\": \"play.svg\"}}}\n");
        t.write(std::string(kIconDir) + "/play.svg", kGoodIcon);
        t.write("src/gui/view.cpp", "int view();\n");
        t.write("include/midigenesis/view.h", "int view();\n");
    };
    const auto runOn = [](const TempTree& t) {
        Context planted;
        planted.root = t.root();
        return runCaptured(&run, planted);
    };
    {
        TempTree t("art_clean");
        plant(t);
        const auto o = runOn(t);
        c.expect("clean-tree-passes", o.exit == 0 && o.contains("artwork check: 2 source files scanned, 1 original icons, 0 defects"),
                 "clean tree did not pass");
    }
    struct Bad {
        const char* name;
        std::string needle;
        std::function<void(TempTree&)> change;
    };
    const std::string icon = std::string(kIconDir) + "/play.svg";
    const std::vector<Bad> bad = {
        {"image-under-src", "ERROR sources: src/gui/logo.PNG is an artwork or resource file",
         [](TempTree& t) { t.write("src/gui/logo.PNG", "x"); }},
        {"extra-icon", "ERROR icons: stray.svg is not a token icon",
         [](TempTree& t) { t.write(std::string(kIconDir) + "/stray.svg", kGoodIcon); }},
        {"missing-icon", "ERROR icons: stop.svg named in tokens.json is missing",
         [](TempTree& t) {
             t.write(kTokens, "{\"icons\": {\"play\": {\"file\": \"play.svg\"}, \"stop\": {\"file\": \"stop.svg\"}}}\n");
         }},
        {"foreign-paint", "paints with #ff0000 (only currentColor)",
         [icon](TempTree& t) { t.write(icon, swap(kGoodIcon, "fill=\"currentColor\"", "fill=\"#ff0000\"")); }},
        {"wrong-grid", "does not use the 16x16 grid",
         [icon](TempTree& t) { t.write(icon, swap(kGoodIcon, "0 0 16 16", "0 0 24 24")); }},
        {"missing-title", "is not titled as a MidiGenesis original MG-312 icon",
         [icon](TempTree& t) { t.write(icon, swap(kGoodIcon, "(MidiGenesis original icon, MG-312)", "(icon)")); }},
        {"embedded-link", "embeds or links other content",
         [icon](TempTree& t) { t.write(icon, swap(kGoodIcon, "<path", "<use href=\"#x\"/><path")); }},
    };
    for (const auto& b : bad) {
        TempTree t("art_bad");
        plant(t);
        b.change(t);
        const auto o = runOn(t);
        c.expect(b.name, o.exit == 1 && o.contains(b.needle), "expected exit 1 and: " + b.needle);
    }
    {
        TempTree t("art_tokens");
        plant(t);
        t.write(kTokens, "{\"icons\": ");
        c.expect("malformed-tokens-exits-2", runOn(t).exit == 2, "malformed tokens.json did not exit 2");
    }
}

}  // namespace

MG_REPO_CHECK(artwork, "artwork", "MG-403 no copied artwork; token icons are original MG-312 drawings", run, selfTest);

}  // namespace mg::repo_check
