// MG-3031 backlog.mg3031.ac01_attempt_take_links (Qt-free): over a planted factory song folder, every attempt gets
// exactly one of a take link (attempt-N/song.mid with the post record's sha256) or one no-output reason (not posted,
// not built with the post reasons, missing, differs, unreadable); a built take the judge held keeps its link; stray
// folders are ignored; damaged takes make the history not clean; reading changes no file.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_takes.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
namespace fs = std::filesystem;
namespace fp = mg::orch::factory;

void writeFile(const fs::path& p, const std::string& bytes) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << bytes;
}

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

// A post.json as `factory post` writes it (only the fields the take history reads, plus kind/state).
void post(const fs::path& song, int n, bool built, const std::string& midiSha, const std::string& reasonCode, const std::string& kind = "first") {
    mg::Json r = mg::Json::object();
    r["schema"] = "mg.factory.post/1";
    r["attempt"] = n;
    r["kind"] = kind;
    r["built"] = built;
    mg::Json out = mg::Json::object();
    if (built) out["midi"] = midiSha;
    r["outputs"] = out;
    mg::Json reasons = mg::Json::array();
    if (!reasonCode.empty()) {
        mg::Json x = mg::Json::object();
        x["code"] = reasonCode;
        reasons.push(x);
    }
    r["reasons"] = reasons;
    r["state"] = reasons.asArray().empty() ? "ready" : "held";
    writeFile(song / ("attempt-" + std::to_string(n)) / "post.json", r.dump(1));
}

std::map<std::string, std::string> snapshot(const fs::path& dir) {
    std::map<std::string, std::string> m;
    for (const auto& e : fs::recursive_directory_iterator(dir))
        if (e.is_regular_file()) m[mg::pathToGenericUtf8(fs::relative(e.path(), dir))] = readAll(e.path());
    return m;
}

bool oneOf(const fp::TakeEntry& t) { return t.path.has_value() != t.reason.has_value() && t.path.has_value() == t.sha256.has_value(); }

int run() {
    mgtest::ScopedTempDir tmp("mg3031_");
    CHECK(!tmp.path().empty());
    const fs::path song = tmp.path() / "007";
    const std::string midiA = std::string("MThd\0\0\0\6\0\1\0\1\1\xE0", 14) + "take-one";
    const std::string midiB = std::string("MThd\0\0\0\6\0\1\0\1\1\xE0", 14) + "take-five";
    const std::string midiC = std::string("MThd\0\0\0\6\0\1\0\1\1\xE0", 14) + "take-six";
    // 1 built and ready; 2 not built (chart check); 3 not posted; 4 built but the take was removed; 5 built, bytes changed;
    // 6 built and held by the judge (keeps its link); 7 unreadable record; plus stray folders.
    post(song, 1, true, mg::sha256Hex(midiA), "");
    writeFile(song / "attempt-1" / "song.mid", midiA);
    post(song, 2, false, "", "factory.check.error", "repair");
    writeFile(song / "attempt-3" / "reply.txt", "an interrupted post");
    post(song, 4, true, mg::sha256Hex(midiA), "");
    post(song, 5, true, mg::sha256Hex(midiB), "");
    writeFile(song / "attempt-5" / "song.mid", midiB + " ");
    post(song, 6, true, mg::sha256Hex(midiC), "factory.likeness.riff");
    writeFile(song / "attempt-6" / "song.mid", midiC);
    writeFile(song / "attempt-7" / "post.json", "{not json");
    fs::create_directories(song / "attempt-x");
    fs::create_directories(song / "attempt-08");
    writeFile(song / "record.json", "{}");
    const auto before = snapshot(song);

    auto h = fp::takeHistory(mg::pathToUtf8(song));
    CHECK(h.ok());
    const auto& a = h.value().attempts;
    CHECK(a.size() == 7);
    for (std::size_t i = 0; i < a.size(); ++i) {
        CHECK(a[i].attempt == static_cast<int>(i) + 1);
        CHECK(oneOf(a[i]));  // AC: a link or a reason, never both, never neither
    }
    CHECK(a[0].path == std::string("attempt-1/song.mid") && a[0].sha256 == mg::sha256Hex(midiA) && a[0].details.empty());
    CHECK(a[1].reason == std::string(fp::kTakeNotBuilt) && a[1].details.size() == 1 && a[1].details[0] == "factory.check.error" && a[1].kind == "repair");
    CHECK(a[2].reason == std::string(fp::kTakeNotPosted));
    CHECK(a[3].reason == std::string(fp::kTakeMissing));
    CHECK(a[4].reason == std::string(fp::kTakeDiffers));
    CHECK(a[5].path == std::string("attempt-6/song.mid") && a[5].state == "held" && a[5].details.size() == 1);
    CHECK(a[6].reason == std::string(fp::kTakeUnreadable));
    CHECK(!h.value().clean);
    const mg::Json j = h.value().toJson("007");
    CHECK(j["schema"].asString() == fp::kTakesSchema && !j["clean"].asBool() && j["attempts"].asArray().size() == 7);
    CHECK(j["attempts"].asArray()[0]["take"]["path"].asString() == "attempt-1/song.mid" && j["attempts"].asArray()[0]["reason"].isNull());
    CHECK(snapshot(song) == before);  // read only

    // Honest no-output reasons alone keep the history clean; an empty folder is clean; a non-folder is refused.
    const fs::path honest = tmp.path() / "008";
    post(honest, 1, false, "", "factory.reply.no_chart");
    writeFile(honest / "attempt-2" / "reply.txt", "x");
    auto hh = fp::takeHistory(mg::pathToUtf8(honest));
    CHECK(hh.ok() && hh.value().clean && hh.value().attempts.size() == 2);
    fs::create_directories(tmp.path() / "empty");
    auto he = fp::takeHistory(mg::pathToUtf8(tmp.path() / "empty"));
    CHECK(he.ok() && he.value().clean && he.value().attempts.empty());
    auto bad = fp::takeHistory(mg::pathToUtf8(song / "record.json"));
    CHECK(!bad.ok() && bad.error().code == "factory.io");
    std::printf("mg3031_take_history ac01: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg3031_take_history) { return run(); }
