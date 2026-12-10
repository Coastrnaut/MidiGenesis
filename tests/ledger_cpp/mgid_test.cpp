// mg_mgid_test (lead chore 2026-12-09, four-digit MG ids; CTest governance.r8_mgid_unit): planted positive and negative
// cases for the shared id form (tools/ledger/mgid.h) and the plan heading parser (parseSpec) on a scratch plan:
// three- and four-digit ids parse, MG-999 -> MG-1000 is the boundary, ids sort by number, MG-1000 and MG-01000 can
// never both be ids, five digits or non-digits are refused, MG-994..MG-999 are the Round 7 reservation and the plan
// sequence may skip only their unused tail. Standard C++20; the scratch folder is the first argument (removed after).
#include "commands.h"
#include "ledger.h"
#include "mgid.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
namespace id = mgledger::mgid;

int g_total = 0, g_failed = 0;

void expect(const std::string& name, bool ok) {
    ++g_total;
    if (!ok) {
        ++g_failed;
        std::printf("FAIL %s\n", name.c_str());
    }
}

void write(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << text;
}

void idForm() {
    // parse: three digits (zero padded, unchanged) and four digits without a leading zero
    expect("parse MG-001", id::number("MG-001") == 1);
    expect("parse MG-042", id::number("MG-042") == 42);
    expect("parse MG-993", id::number("MG-993") == 993);
    expect("parse MG-999", id::number("MG-999") == 999);
    expect("parse MG-1000", id::number("MG-1000") == 1000);
    expect("parse MG-1234", id::number("MG-1234") == 1234);
    expect("parse MG-9999", id::number("MG-9999") == 9999);
    // refused: non-canonical spellings, five digits, non-digits, short or decorated forms
    for (const char* bad : {"MG-01000", "MG-0100", "MG-0999", "MG-10000", "MG-99999", "MG-1", "MG-12", "MG-1a00",
                            "MG-10O0", "MG-", "MG-+100", "MG- 100", "mg-1000", "MG_1000", "MG-1000 ", " MG-1000",
                            "MG-1000\n", "MG-\xD9\xA1\xD9\xA0\xD9\xA0\xD9\xA0", ""})
        expect(std::string("refuse '") + bad + "'", !id::number(bad) && !id::isCanonical(bad));
    // format is the inverse of number; three-digit padding kept exactly
    expect("format 1", id::format(1) == "MG-001");
    expect("format 99", id::format(99) == "MG-099");
    expect("format 999", id::format(999) == "MG-999");
    expect("format 1000", id::format(1000) == "MG-1000");
    expect("format 9999", id::format(9999) == "MG-9999");
    bool roundTrip = true;
    for (long long n = 0; n <= id::kMaxId; ++n) roundTrip = roundTrip && id::number(id::format(n)) == n;
    expect("format/number round trip MG-000..MG-9999", roundTrip);
    // one spelling per number: MG-1000 vs MG-01000 (and MG-100 vs MG-0100) never collide as ids
    expect("collision MG-1000 vs MG-01000", id::isCanonical("MG-1000") && !id::isCanonical("MG-01000"));
    expect("collision MG-100 vs MG-0100", id::isCanonical("MG-100") && !id::isCanonical("MG-0100"));
    // numeric order: MG-999 < MG-1000 although "MG-1000" < "MG-999" as strings
    expect("string order differs", std::string("MG-1000") < std::string("MG-999"));
    expect("numeric MG-999 < MG-1000", id::less("MG-999", "MG-1000") && !id::less("MG-1000", "MG-999"));
    std::vector<std::string> v = {"MG-1002", "MG-993", "MG-1000", "MG-010", "MG-999", "MG-1001", "MG-01000"};
    std::stable_sort(v.begin(), v.end(), [](const std::string& a, const std::string& b) { return id::less(a, b); });
    expect("numeric sort", v == std::vector<std::string>{"MG-010", "MG-993", "MG-999", "MG-1000", "MG-1001", "MG-1002",
                                                         "MG-01000"});
    // reservation MG-994..MG-999 and the plan successor rule
    for (long long n = 994; n <= 999; ++n) expect("reserved " + id::format(n), id::isReserved(n));
    expect("not reserved 993", !id::isReserved(993));
    expect("not reserved 1000", !id::isReserved(1000));
    expect("successor 1 -> 2", id::planSuccessor(1, 2));
    expect("successor 992 -> 993", id::planSuccessor(992, 993));
    expect("successor 993 -> 1000 (whole reservation skipped)", id::planSuccessor(993, 1000));
    expect("successor 996 -> 1000 (tail skipped)", id::planSuccessor(996, 1000));
    expect("successor 999 -> 1000", id::planSuccessor(999, 1000));
    expect("successor 1000 -> 1001", id::planSuccessor(1000, 1001));
    expect("no successor 992 -> 1000", !id::planSuccessor(992, 1000));
    expect("no successor 1000 -> 1000 (duplicate)", !id::planSuccessor(1000, 1000));
    expect("no successor 1000 -> 1002 (gap)", !id::planSuccessor(1000, 1002));
    expect("no successor 993 -> 1001", !id::planSuccessor(993, 1001));
    expect("no successor 0 -> 1000", !id::planSuccessor(0, 1000));
}

void planParser(const fs::path& scratch) {
    const fs::path root = scratch / "root";
    const fs::path arch = root / "docs" / "lab" / "engineering" / "rounds" / "archive";
    write(arch / "autocreator-round1.md",
          "### Phase \xE2\x80\x94 One\n\n#### MG-001 \xE2\x80\x94 First\n\n"
          "**Dependency:** none. **Spec slug:** mg-001-first. **Scope:** s. **Acceptance:** a.\n");
    write(arch / "autocreator-round2.md", "# nothing\n");
    const std::string em = " \xE2\x80\x94 ";
    const fs::path plan = root / "plan.md";
    write(plan, "### Phase" + em + "Eight\n\n"
                "#### MG-993" + em + "Last three-digit\n\n"
                "**Dependency:** MG-001. **Spec slug:** mg-993-last. **Scope:** s. **Acceptance:** a.\n\n"
                "#### MG-1000" + em + "First four-digit\n\n"
                "**Dependency:** MG-993. **Spec slug:** mg-1000-first-four. **Scope:** s. **Acceptance:** a.\n\n"
                "#### MG-01001" + em + "Leading zero (not an id)\n\n"
                "#### MG-10000" + em + "Five digits (not an id)\n\n"
                "#### MG-1x01" + em + "Not digits (not an id)\n\n"
                "#### MG-1001 - Hyphen instead of em dash (not a heading here)\n\n"
                "#### MG-9999" + em + "Largest\n");
    mgledger::Paths P{root, root / "ledger.json", plan, root / "id-map.json"};
    const auto feats = mgledger::parseSpec(P);
    std::vector<std::string> ids;
    for (const auto& f : feats) ids.push_back(f.id);
    expect("parser ids", ids == std::vector<std::string>{"MG-001", "MG-993", "MG-1000", "MG-9999"});
    const auto it = std::find_if(feats.begin(), feats.end(), [](const auto& f) { return f.id == "MG-1000"; });
    expect("parser MG-1000 entry", it != feats.end() && it->name == "First four-digit" && it->hasPredecessors &&
                                       it->slug == "mg-1000-first-four" && it->predecessors ==
                                           std::vector<std::string>{"MG-993"} && it->phase == "Eight");
    // the span form of the Round 6 amendment notes stays numeric and zero padded
    expect("span MG-998..MG-1001", mgledger::spanIds("MG-998..MG-1001") ==
                                       std::vector<std::string>{"MG-998", "MG-999", "MG-1000", "MG-1001"});
}

// MG-1001: the ledger id helpers use the canonical form (four-digit chore QA notes a and b) and the later-id ordering
// text of the Round 8 plan entries parses to its ids.
void ledgerHelpers() {
    using mgledger::ledgerIdNumber;
    expect("helper MG-042", ledgerIdNumber("MG-042") == 42);
    expect("helper MG-993", ledgerIdNumber("MG-993") == 993);
    expect("helper MG-1000", ledgerIdNumber("MG-1000") == 1000);
    expect("helper refuses MG-0042", ledgerIdNumber("MG-0042") == -1);
    expect("helper refuses MG-01000", ledgerIdNumber("MG-01000") == -1);
    expect("helper refuses MG-10000", ledgerIdNumber("MG-10000") == -1);
    expect("helper refuses MG-42", ledgerIdNumber("MG-42") == -1);
    const std::string k = "Later-id ordering (kept out of the Dependency line): ";
    expect("ordering one id", mgledger::laterIdOrdering("x. " + k + "MG-1005") == std::vector<std::string>{"MG-1005"});
    expect("ordering two ids", mgledger::laterIdOrdering(k + "MG-1005, MG-1006. Next") ==
                                   std::vector<std::string>{"MG-1005", "MG-1006"});
    expect("ordering and form", mgledger::laterIdOrdering(k + "MG-1005 and MG-1006") ==
                                    std::vector<std::string>{"MG-1005", "MG-1006"});
    expect("ordering absent", mgledger::laterIdOrdering("Draft predecessors: MG-1005").empty());
    expect("ordering stops at non-canonical", mgledger::laterIdOrdering(k + "MG-01005").empty());
    expect("soft marker", mgledger::laterIdSoft("Draft predecessors: MG-1078 (soft: x)", "MG-1078"));
    expect("hard marker", !mgledger::laterIdSoft("Draft predecessors: MG-1005 (census)", "MG-1005"));
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: mg_mgid_test <scratch folder>\n");
        return 2;
    }
    const fs::path scratch = fs::path(argv[1]);
    std::error_code ec;
    fs::remove_all(scratch, ec);
    idForm();
    ledgerHelpers();
    try {
        planParser(scratch);
    } catch (const std::exception& e) {
        expect(std::string("plan parser threw: ") + e.what(), false);
    }
    fs::remove_all(scratch, ec);
    if (g_failed) {
        std::printf("mgid_test: %d of %d cases failed\n", g_failed, g_total);
        return 1;
    }
    std::printf("mgid_test: all %d cases pass\n", g_total);
    return 0;
}
