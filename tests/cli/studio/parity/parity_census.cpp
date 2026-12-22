// MG-2693 (backlog.r8_420.ac01, ac02; extends MG-732): an independent census of the CLI-GUI seam map. Each set is
// read again from its own source and joined:
//   ac01 <root>: the live studio commands against the CLI reference and the command catalog; the studio action audit
//                has 0 violations and 0 unmapped, and every legacy, MCP and experiment row covered by a studio command
//                names a live one.
//   ac02 <root>: IA actions and dialogs of the catalogue compiled into mg_core, the catalogue file, the parity map and
//                the audit are one set; the live commands equal the map's; the four MG-732 tests are registered once;
//                every dry-run case is a seam command and the seam commands without one are named.
// Each mode also runs in-process plants of its inputs and passes only when every plant is caught; committed files are
// only read. Qt-free, offline. Verification by construction, never claim support.
// Prints "CENSUS ..." lines and "mg2693_parity_census_check <mode>: OK ...".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/shell/ia_catalogue.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;

namespace {

using Names = std::set<std::string>;

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str(), o;
    for (char c : s)
        if (c != '\r') o += c;
    return o;
}

bool loadJson(const fs::path& p, Json& out) {
    auto j = Json::parse(readFile(p));
    if (!j.ok()) {
        std::printf("FAIL cannot parse %s\n", mg::pathToUtf8(p).c_str());
        return false;
    }
    out = j.value();
    return true;
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    for (std::string l; std::getline(in, l);) out.push_back(l);
    return out;
}

// "### studio <name>" headings after "## Commands" (CLI reference).
Names referenceCommands(const std::string& text) {
    Names out;
    bool in = false;
    for (const auto& l : lines(text)) {
        if (l.rfind("## ", 0) == 0) in = l == "## Commands";
        if (in && l.rfind("### studio ", 0) == 0) out.insert(l.substr(11));
    }
    return out;
}

// "## studio <name>" headings (command catalog).
Names catalogCommands(const std::string& text) {
    Names out;
    for (const auto& l : lines(text))
        if (l.rfind("## studio ", 0) == 0) out.insert(l.substr(10));
    return out;
}

Names liveCommands() {
    Names out;
    for (const auto& r : st::builtinRegistry().rows()) out.insert(r.name);
    return out;
}

// Prints and counts every id of `want` missing in `got` (and the reverse); returns the number of differences.
int compare(const std::string& kind, const std::string& a, const Names& want, const std::string& b, const Names& got, bool quiet) {
    int d = 0;
    for (const auto& x : want)
        if (!got.count(x)) {
            ++d;
            if (!quiet) std::printf("CENSUS missing %s %s in %s\n", kind.c_str(), x.c_str(), b.c_str());
        }
    for (const auto& x : got)
        if (!want.count(x)) {
            ++d;
            if (!quiet) std::printf("CENSUS missing %s %s in %s\n", kind.c_str(), x.c_str(), a.c_str());
        }
    return d;
}

void printCount(const std::string& kind, const std::string& source, const Names& s) {
    std::printf("CENSUS %s %s %zu\n", kind.c_str(), source.c_str(), s.size());
}

// ---------------------------------------------------------------- ac01
struct Ac01In {
    std::string reference, catalog;
    Json audit;
};

int ac01Defects(const Ac01In& in, const Names& live, bool quiet) {
    int d = 0;
    const Names ref = referenceCommands(in.reference), cat = catalogCommands(in.catalog);
    if (!quiet) {
        printCount("commands", "registry", live);
        printCount("commands", "reference", ref);
        printCount("commands", "catalog", cat);
    }
    d += compare("command", "registry", live, "reference", ref, quiet);
    d += compare("command", "registry", live, "catalog", cat, quiet);
    const Json& s = in.audit["summary"];
    if (s["violations"].asInt(-1) != 0 || s["unmapped"].asInt(-1) != 0) {
        ++d;
        if (!quiet) std::printf("CENSUS audit violations=%lld unmapped=%lld\n", static_cast<long long>(s["violations"].asInt(-1)),
                                static_cast<long long>(s["unmapped"].asInt(-1)));
    }
    for (const char* section : {"legacy", "mcp", "experiments"}) {
        std::size_t studio = 0;
        for (const auto& r : in.audit[section].asArray()) {
            if (r["coverage"].asString() != "studio") continue;
            ++studio;
            if (!live.count(r["value"].asString())) {
                ++d;
                if (!quiet) std::printf("CENSUS missing audit %s row names '%s', not a live command\n", section, r["value"].asString().c_str());
            }
        }
        if (!quiet) std::printf("CENSUS audit %s studio_rows %zu\n", section, studio);
    }
    return d;
}

int modeAc01(const fs::path& root) {
    Ac01In in;
    in.reference = readFile(root / "tests/resources/generated/reference/cli/cli-reference.md");
    in.catalog = readFile(root / "tests/resources/generated/reference/cli/command-catalog.md");
    if (!loadJson(root / "tests/resources/generated/reference/cli/studio-action-audit.json", in.audit)) return 1;
    const Names live = liveCommands();
    const int d = ac01Defects(in, live, false);
    // Plants: one command heading dropped from the reference; one audit studio row renamed.
    int caught = 0;
    {
        Ac01In p = in;
        const std::string head = "### studio " + *live.begin() + "\n";
        const auto at = p.reference.find(head);
        if (at != std::string::npos) p.reference.erase(at, head.size());
        const bool ok = at != std::string::npos && ac01Defects(p, live, true) > 0;
        std::printf("CENSUS planted reference_drop %s\n", ok ? "caught" : "MISSED");
        caught += ok;
    }
    {
        Ac01In p = in;
        bool renamed = false;
        for (auto& r : p.audit["legacy"].mutArray())
            if (r["coverage"].asString() == "studio") {
                r["value"] = Json("no such command");
                renamed = true;
                break;
            }
        const bool ok = renamed && ac01Defects(p, live, true) > 0;
        std::printf("CENSUS planted audit_rename %s\n", ok ? "caught" : "MISSED");
        caught += ok;
    }
    if (d != 0 || caught != 2) {
        std::printf("FAIL ac01: %d difference(s), %d of 2 plants caught\n", d, caught);
        return 1;
    }
    std::printf("mg2693_parity_census_check ac01: OK commands=%zu planted=2\n", live.size());
    return 0;
}

// ---------------------------------------------------------------- ac02
const char* const kTests[] = {"governance.r6_cli_parity", "cli.r6_parity_execute", "cli.r6_parity_golden", "cli.r6_studio_repeat_identity"};

struct Ac02In {
    Json iaFile, map, audit;
    std::string registration, checkSource;
};

Names iaOfFile(const Json& ia) {
    Names out;
    for (const auto& it : ia["items"].asArray()) {
        const std::string k = it["kind"].asString();
        if (k == "action" || k == "dialog") out.insert(it["id"].asString());
    }
    return out;
}

std::size_t occurrences(const std::string& text, const std::string& needle) {
    std::size_t n = 0;
    for (auto at = text.find(needle); at != std::string::npos; at = text.find(needle, at + needle.size())) ++n;
    return n;
}

int ac02Defects(const Ac02In& in, const Names& compiled, const Names& live, bool quiet, std::size_t* dry = nullptr, std::size_t* noDry = nullptr) {
    int d = 0;
    const Names file = iaOfFile(in.iaFile);
    Names map, audit;
    for (const auto& [k, v] : in.map["ia"].asObject()) map.insert(k);
    for (const auto& r : in.audit["ia"].asArray()) {
        const std::string k = r["kind"].asString();
        if (k == "action" || k == "dialog") audit.insert(r["id"].asString());
    }
    if (!quiet) {
        printCount("ia", "compiled", compiled);
        printCount("ia", "file", file);
        printCount("ia", "map", map);
        printCount("ia", "audit", audit);
    }
    d += compare("ia", "compiled", compiled, "file", file, quiet);
    d += compare("ia", "compiled", compiled, "map", map, quiet);
    d += compare("ia", "compiled", compiled, "audit", audit, quiet);
    Names mapCommands;
    for (const auto& [k, v] : in.map["commands"].asObject()) mapCommands.insert(k);
    if (!quiet) printCount("commands", "map", mapCommands);
    d += compare("command", "registry", live, "map", mapCommands, quiet);
    for (const char* t : kTests) {
        const std::size_t n = occurrences(in.registration, std::string("add_test(NAME ") + t + " ");
        if (!quiet) std::printf("CENSUS test %s %zu\n", t, n);
        if (n != 1) ++d;
    }
    // Dry-run cases: `dry.push_back({"<command>"` in the repeat check.
    Names dryCases;
    const std::string mark = "dry.push_back({\"";
    for (auto at = in.checkSource.find(mark); at != std::string::npos; at = in.checkSource.find(mark, at + 1)) {
        const auto from = at + mark.size();
        const auto to = in.checkSource.find('"', from);
        if (to != std::string::npos) dryCases.insert(in.checkSource.substr(from, to - from));
    }
    Names seam;
    for (const auto& [k, v] : in.map["commands"].asObject())
        if (v["kind"].asString() == "seam") seam.insert(k);
    std::size_t without = 0;
    for (const auto& c : dryCases) {
        if (!quiet) std::printf("CENSUS dry_run %s\n", c.c_str());
        if (!seam.count(c)) {
            ++d;
            if (!quiet) std::printf("CENSUS missing dry-run case %s is not a seam command\n", c.c_str());
        }
    }
    for (const auto& c : seam)
        if (!dryCases.count(c)) {
            ++without;
            if (!quiet) std::printf("CENSUS no_dry_run %s\n", c.c_str());
        }
    if (dryCases.empty()) ++d;
    if (dry) *dry = dryCases.size();
    if (noDry) *noDry = without;
    return d;
}

int modeAc02(const fs::path& root) {
    Ac02In in;
    if (!loadJson(root / "resources/ux/ia-catalogue.json", in.iaFile) || !loadJson(root / "tests/cli/studio/parity/parity-map.json", in.map) ||
        !loadJson(root / "tests/resources/generated/reference/cli/studio-action-audit.json", in.audit))
        return 1;
    in.registration = readFile(root / "tests/cli/studio/parity/parity.cmake");
    in.checkSource = readFile(root / "tests/cli/studio/parity/parity_check.cpp");
    const auto& cat = mg::shell::embeddedIaCatalogue();
    if (!cat.ok()) {
        std::printf("FAIL the compiled IA catalogue does not load\n");
        return 1;
    }
    Names compiled;
    for (const auto& it : cat.value().items)
        if (it.kind == "action" || it.kind == "dialog") compiled.insert(it.id);
    const Names live = liveCommands();
    std::size_t dry = 0, noDry = 0;
    const int d = ac02Defects(in, compiled, live, false, &dry, &noDry);
    int caught = 0;
    {
        Ac02In p = in;
        auto& ia = p.map["ia"].mutObject();
        const bool had = !ia.empty();
        if (had) ia.erase(ia.begin()->first);
        const bool ok = had && ac02Defects(p, compiled, live, true) > 0;
        std::printf("CENSUS planted map_drop_ia %s\n", ok ? "caught" : "MISSED");
        caught += ok;
    }
    {
        Ac02In p = in;
        p.registration += std::string("\nadd_test(NAME ") + kTests[2] + " COMMAND planted)\n";
        const bool ok = ac02Defects(p, compiled, live, true) > 0;
        std::printf("CENSUS planted test_twice %s\n", ok ? "caught" : "MISSED");
        caught += ok;
    }
    if (d != 0 || caught != 2) {
        std::printf("FAIL ac02: %d difference(s), %d of 2 plants caught\n", d, caught);
        return 1;
    }
    std::printf("mg2693_parity_census_check ac02: OK ia=%zu commands=%zu dry_run=%zu no_dry_run=%zu planted=2\n", compiled.size(), live.size(), dry,
                noDry);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2693_parity_census_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (argc == 3 && mode == "ac01") return modeAc01(mg::pathFromUtf8(argv[2]));
    if (argc == 3 && mode == "ac02") return modeAc02(mg::pathFromUtf8(argv[2]));
    std::printf("usage: mg2693_parity_census_check ac01|ac02 <root>\n");
    return 2;
}
