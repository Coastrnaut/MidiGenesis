// MG-3684: the industrial lead-lane map reader (analysis/lead_map.h) on planted maps, and the embedded map: 200 titles,
// LEAD for 196, unknown for 009, 049, 070 and 170, and the same sha256 as its resources/MANIFEST.json row.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/analysis/lead_map.h"

namespace {

namespace an = mg::analysis;

#define LM_CHECK(x) do { if (!(x)) { std::printf("lead_map_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

const std::string kHash(64, 'a');

std::string row(const std::string& title, const std::string& lane, const std::string& hash = kHash, const std::string& reason = "r") {
    return title + "\t" + lane + "\t" + hash + "\t" + reason + "\n";
}

int reader() {
    const std::string head = std::string(an::kLeadMapHeader) + "\n";
    auto ok = an::readLeadMap(head + row("001", "LEAD") + row("002", "unknown"));
    LM_CHECK(ok.ok() && ok.value().entries.size() == 2);
    LM_CHECK(an::findLead(ok.value(), "001")->lane == "LEAD" && an::findLead(ok.value(), "001")->known());
    LM_CHECK(!an::findLead(ok.value(), "002")->known() && an::findLead(ok.value(), "002")->lane.empty());
    LM_CHECK(an::findLead(ok.value(), "003") == nullptr);
    auto crlf = an::readLeadMap("title\tlane\tsource_sha256\treason\r\n001\tLEAD\t" + kHash + "\tr\r\n");
    LM_CHECK(crlf.ok() && crlf.value().sha256 == an::readLeadMap(head + row("001", "LEAD")).value().sha256);  // CR ignored
    for (const std::string& bad : {head + row("001", "LEAD") + row("001", "LEAD"),  // duplicate
                                   head + row("1", "LEAD"), head + row("0001", "LEAD"), head + row("00a", "LEAD"),
                                   head + row("001", ""), head + row("001", "LE-AD"),
                                   head + row("001", "LEAD", std::string(63, 'a')), head + row("001", "LEAD", std::string(64, 'A')),
                                   head + row("001", "LEAD", kHash, ""), head + "001\tLEAD\n",
                                   "title\tlane\n" + row("001", "LEAD"), head, head + row("001", "LEAD").substr(0, 70), std::string()}) {
        auto r = an::readLeadMap(bad);
        LM_CHECK(!r.ok() && r.error().code == "lead_map.format");
    }
    return 0;
}

int embedded(const std::string& manifestPath) {
    auto map = an::industrialLeadMap();
    LM_CHECK(map.ok());
    const auto& m = map.value();
    LM_CHECK(m.id == "factory.leadmap.industrial");
    LM_CHECK(m.entries.size() == 200);
    int lead = 0, unknown = 0;
    for (std::size_t i = 0; i < m.entries.size(); ++i) {
        char t[4];
        std::snprintf(t, sizeof t, "%03d", static_cast<int>(i + 1));
        LM_CHECK(m.entries[i].title == t);  // one row per title, in order
        if (m.entries[i].lane == "LEAD") ++lead;
        if (!m.entries[i].known()) ++unknown;
    }
    LM_CHECK(lead == 196 && unknown == 4);
    for (const char* t : {"009", "049", "070", "170"}) LM_CHECK(!an::findLead(m, t)->known());
    std::ifstream in(manifestPath, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string manifest = ss.str();
    const auto at = manifest.find("\"factory.leadmap.industrial\"");
    LM_CHECK(at != std::string::npos);
    const auto line = manifest.substr(at, manifest.find('}', at) - at);
    LM_CHECK(line.find("\"sha256\": \"" + m.sha256 + "\"") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(lead_map_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "reader") failed = reader();
    if (wanted == "embedded" && argc > 2) failed = embedded(argv[2]);
    if (failed == 0) std::printf("lead_map_check %s: OK\n", wanted.c_str());
    return failed;
}
