// MG-5012 listen.unblind_write_together: `studio listen unblind` puts its two result files in place as one set (Qt-free,
// in process, made-up key and sheets in the given scratch folder only; no listening folder is opened).
//   second fails  the counts file fails when it is put in place: neither file is there afterwards, no working file is
//                 left, the refusal says that no file was changed, and the next run with the same sheet writes both;
//   first fails   the results file fails: the same;
//   earlier kept  with an earlier result in the folder, a failing put-in-place leaves the earlier pair byte for byte
//                 (with --save-as the plain pair is never touched);
//   not a file    a folder with the counts file's name is refused as "not a file", nothing written.
// Usage: unblind_write_check <work dir>. Prints "unblind_write_check: OK".
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/json.h"
#include "studio_core.h"

using mg::Json;
namespace st = mg::studio;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::printf("FAIL %s\n", what.c_str());
    }
}

void put(const fs::path& p, const std::string& bytes) {
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o << bytes;
}
std::string get(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    std::ostringstream s;
    s << i.rdbuf();
    return s.str();
}
std::set<std::string> names(const fs::path& dir) {
    std::set<std::string> out;
    for (const auto& e : fs::directory_iterator(dir)) out.insert(e.path().filename().string());
    return out;
}

constexpr const char* kPacket = "lp1-5012000000000000";

// A made-up built key with one part-A trial and no part B; the limitation text and report table beside it.
fs::path makeKey(const fs::path& dir) {
    fs::create_directories(dir);
    put(dir / "limitation.txt", "made-up limitation text\n");
    put(dir / "report.txt", "made-up report table\n");
    Json h = Json::object();
    h["packet_id"] = kPacket;
    h["limitation_text_file"] = (dir / "limitation.txt").generic_string();
    h["limitation_sha256"] = mg::sha256Hex(get(dir / "limitation.txt"));
    h["report_table_file"] = (dir / "report.txt").generic_string();
    h["report_table_sha256"] = mg::sha256Hex(get(dir / "report.txt"));
    Json t = Json::object();
    t["trial"] = "A01";
    t["file_a"] = "a01-a.wav";
    t["file_b"] = "a01-b.wav";
    t["o_side"] = "A";
    t["code"] = "c01";
    Json key = Json::object();
    key["schema"] = "mg.listen.key/1";
    key["status"] = "built";
    key["header"] = h;
    key["part_a"] = Json::array();
    key["part_a"].push(t);
    key["part_b"] = Json::array();
    put(dir / "key.json", key.dump(1));
    return dir;
}

// A made-up sheet whose only answer is `choice`; returns its path.
fs::path makeSheet(const fs::path& work, const std::string& choice) {
    const fs::path p = work / ("sheet-" + choice + ".csv");
    put(p, std::string("# midigenesis owner listening sheet v2\npacket_id,") + kPacket +
               "\nprovenance,synthetic-test\nsession_start_est,10:00:00\npause_start_est,\npause_end_est,\nsession_end_est,10:05:00\n"
               "part_b_stopped_after,\npart,item,file_a,file_b,choice,rating,time_est,reason\nA,A01,a01-a.wav,a01-b.wav," +
               choice + ",,10:01:00,\n");
    return p;
}

struct Run {
    int code = -1;
    std::string out;
};
Run unblind(const fs::path& key, const fs::path& sheet, const std::vector<std::string>& more = {}) {
    std::vector<std::string> args = {"studio",       "listen", "unblind", "--packet-id", kPacket, "--key-dir", key.generic_string(),
                                     "--sheet",      sheet.generic_string(), "--locked-sha256", mg::sha256Hex(get(sheet)), "--json"};
    args.insert(args.end(), more.begin(), more.end());
    std::ostringstream out, err;
    std::istringstream in;
    st::Host host;
    host.program = "unblind_write_check";
    Run r;
    r.code = st::run(args, host, out, err, in);
    r.out = out.str() + err.str();
    return r;
}

bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

void failingPut(const fs::path& work, const std::string& failing) {
    const fs::path key = makeKey(work / ("fails-" + failing));
    const std::set<std::string> before = names(key);
    const fs::path sheet = makeSheet(work, "A");
    st::setUnblindWriteFaultForTest([failing](const std::string& name) { return name == failing; });
    const Run r = unblind(key, sheet);
    st::setUnblindWriteFaultForTest({});
    expect(r.code != 0 && has(r.out, "listen.io") && has(r.out, "no file was changed"), failing + " fails: refused, no file changed: " + r.out);
    expect(names(key) == before, failing + " fails: neither result file and no working file is left");
    const Run again = unblind(key, sheet);
    expect(again.code == 0 && fs::exists(key / "results.csv") && fs::exists(key / "counts.json"),
           failing + " fails: the next run writes both: " + again.out);
}

}  // namespace

MG_TEST_MAIN_ARGS(unblind_write_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: unblind_write_check <work dir>\n");
        return 2;
    }
    const fs::path work = fs::path(argv[1]) / "unblind_write_check";
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);

    failingPut(work, "counts.json");   // the second file of the set
    failingPut(work, "results.csv");   // the first file of the set

    {   // An earlier result stays byte for byte when a new name's put-in-place fails.
        const fs::path key = makeKey(work / "earlier");
        const Run first = unblind(key, makeSheet(work, "A"));
        expect(first.code == 0, "earlier: the first run: " + first.out);
        const std::string r1 = get(key / "results.csv"), c1 = get(key / "counts.json");
        const std::set<std::string> before = names(key);
        st::setUnblindWriteFaultForTest([](const std::string& name) { return name == "counts-second.json"; });
        const Run r = unblind(key, makeSheet(work, "B"), {"--save-as", "second"});
        st::setUnblindWriteFaultForTest({});
        expect(r.code != 0 && has(r.out, "no file was changed"), "earlier: refused: " + r.out);
        expect(names(key) == before && get(key / "results.csv") == r1 && get(key / "counts.json") == c1,
               "earlier: the first pair is unchanged and nothing new is left");
    }
    {   // A folder with the counts file's name.
        const fs::path key = makeKey(work / "folder");
        fs::create_directory(key / "counts.json");
        const Run r = unblind(key, makeSheet(work, "A"));
        expect(r.code != 0 && has(r.out, "counts.json in the key folder is not a file") && !fs::exists(key / "results.csv"),
               "a folder in the way: " + r.out);
    }
    if (g_failures) {
        std::printf("unblind_write_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("unblind_write_check: OK\n");
    return 0;
}
