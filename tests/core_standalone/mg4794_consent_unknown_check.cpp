// MG-4794 (ruling 650): an update of the consent store keeps what this build doesn't know: whole entries of grants, imports and
// rights_answers that it can't read, members it doesn't know in entries it can read, and other members of the file. A new yes, a new
// answer and a consent taken back remove an unreadable entry for the same thing. Works only in the folder given. Qt-free, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ws;

namespace {
const UtcTime kAt{1766361600000};  // 2025-12-22T00:00:00.000Z

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
void write(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary) << text; }

bool holds(const Json& list, const std::string& entry) {
    const auto wanted = Json::parse(entry);
    for (const auto& e : list.asArray())
        if (wanted.ok() && e.dump() == wanted.value().dump()) return true;
    return false;
}

const std::string kAnchor(32, 'a');
const std::string kPlace(64, 'b');
const std::string kWho = R"("actor":"studio","recorded_at":"2025-12-22T00:00:00.000Z","source":"recorded")";

// Readable, each with members of a later build.
const std::string kSong = R"({"kind":"song","project":"p1","anchor":")" + kAnchor + R"(","scope":"mock","place":")" + kPlace + R"(","file":")" + kPlace +
                          R"(","room":{"floor":2,"names":["x",1.5,null]},)" + kWho + "}";
const std::string kGrant = R"({"kind":"provider","provider":"claude","destination":"https://a","model":"m1","until":"2030",)" + kWho + "}";
// Not readable here: a new kind, a new actor, a refusal, a place, a file and a note in a form of a later build, and no object at all.
const std::string kNewKind = R"({"kind":"folder","place":"C:/songs","file":7,"after":"n-12"})";
const std::string kNo = R"({"kind":"provider","provider":"claude","destination":"https://a","model":"m2","answer":"no","actor":"phone","recorded_at":"later"})";
const std::string kNewPlace = R"({"kind":"song","project":"p1","anchor":")" + kAnchor + R"(","scope":"mock","place":"v2:short","file":"v2:short",)" + kWho + "}";
const std::string kNewAfter = R"({"kind":"provider","provider":"claude","destination":"https://a","model":"m3","after":{"n":4},)" + kWho + "}";
const std::string kImport = R"({"item":"settings:x","imported_at":"2025","place":"here"})";
const std::string kNewImport = R"({"items":["a","b"]})";
const std::string kAnswer = R"({"project":"p1","anchor":")" + kAnchor + R"(","origin":"smf-import","answer":"yes","statement":"s1","actor":"studio",)" +
                            R"("recorded_at":"2025-12-22T00:00:00.000Z","file":"song.mid","after":3})";
const std::string kNewAnswer = R"({"project":"p1","anchor":")" + kAnchor + R"(","origin":"song-text-import","answer":"ask later"})";

std::string storeText() {
    return R"({"schema":")" + std::string(kConsentStoreSchema) + R"(","devices":[{"id":1}],"grants":[)" + kSong + "," + kGrant + "," + kNewKind + "," + kNo + "," +
           kNewPlace + "," + kNewAfter + R"(,"text"],"imports":[)" + kImport + "," + kNewImport + R"(],"rights_answers":[)" + kAnswer + "," + kNewAnswer + "]}";
}

int run(const fs::path& work) {
    const fs::path file = work / "consent-store.json";
    const auto now = [&] { return Json::parse(readAll(file)).value(); };
    const auto fresh = [&] { write(file, storeText()); };
    ConsentStoreFile store(file);

    // An update that concerns none of them, twice: everything is still there with the same content.
    fresh();
    for (const char* model : {"m9", "m8"}) {
        CHECK(store.recordProvider("other", "https://b", model, "cli", kAt).ok());
        const Json j = now();
        for (const auto& e : {kSong, kGrant, kNewKind, kNo, kNewPlace, kNewAfter, std::string("\"text\"")}) CHECK(holds(j["grants"], e));
        for (const auto& e : {kImport, kNewImport}) CHECK(holds(j["imports"], e));
        for (const auto& e : {kAnswer, kNewAnswer}) CHECK(holds(j["rights_answers"], e));
        CHECK(j["devices"].dump() == Json::parse(R"([{"id":1}])").value().dump());
    }
    CHECK(now()["grants"].size() == 9 && now()["imports"].size() == 2 && now()["rights_answers"].size() == 2);

    // What can't be read is no consent, no import mark and no answer.
    CHECK(store.load().value().grants.size() == 4 && store.load().value().imports.size() == 1 && store.load().value().rightsAnswers.size() == 1);
    CHECK(!store.findProvider("claude", "https://a", "m2").value() && !store.findProvider("claude", "https://a", "m3").value());

    // A new yes replaces every entry for the same provider, address and model, with all its fields.
    fresh();
    CHECK(store.recordProvider("claude", "https://a", "m2", "studio", kAt).ok());
    CHECK(store.recordProvider("claude", "https://a", "m1", "studio", kAt).ok());
    CHECK(!holds(now()["grants"], kNo) && !holds(now()["grants"], kGrant) && holds(now()["grants"], kNewAfter) && now()["grants"].size() == 7);
    CHECK(readAll(file).find("until") == std::string::npos);

    // One consent taken back: also the unreadable entry for the same thing, and only that one.
    fresh();
    CHECK(store.revokeProvider("claude", "https://a", "m3", "studio").ok());
    CHECK(!holds(now()["grants"], kNewAfter) && holds(now()["grants"], kNo) && holds(now()["grants"], kNewKind) && holds(now()["grants"], kNewPlace));
    CHECK(store.forgetProvider("claude", "https://a", "m2").ok());
    CHECK(!holds(now()["grants"], kNo) && holds(now()["grants"], kNewKind));

    // All taken back: no grant is left, the import marks, the answers and the rest stay.
    fresh();
    CHECK(store.revokeAll("studio").ok());
    CHECK(now()["grants"].size() == 0 && holds(now()["imports"], kImport) && holds(now()["imports"], kNewImport) && holds(now()["rights_answers"], kAnswer) &&
          holds(now()["rights_answers"], kNewAnswer) && now()["devices"].size() == 1);

    // A new answer, and a cleared one, replace every entry for the same song and source, also an unreadable one.
    MemoryWorkspaceStore db;
    auto song = WorkspaceService::create(db, "song").take();
    fs::remove(file);
    CHECK(recordRightsAnswer(store, song, "smf-import", true, "studio", kAt).ok());
    const auto anchor = songConsentAnchor(song).value();
    CHECK(anchor.has_value());
    const auto later = [&](const char* origin) {
        return R"({"project":")" + song.info().id.str() + R"(","anchor":")" + *anchor + R"(","origin":")" + origin + R"(","answer":"ask later"})";
    };
    const std::string mine = later("smf-import"), otherSource = later("song-text-import");
    for (const bool clear : {false, true}) {
        write(file, R"({"schema":")" + std::string(kConsentStoreSchema) + R"(","grants":[],"imports":[],"rights_answers":[)" + mine + "," + otherSource + "]}");
        CHECK(clear ? clearRightsAnswer(store, song, "smf-import").ok() : recordRightsAnswer(store, song, "smf-import", false, "studio", kAt).ok());
        CHECK(!holds(now()["rights_answers"], mine) && holds(now()["rights_answers"], otherSource) && now()["rights_answers"].size() == (clear ? 1u : 2u));
    }

    // The list of answers in another form than a list: an answer, new or cleared, is refused and the file keeps its bytes; an update of
    // a consent goes on and keeps that form.
    for (const char* form : {R"({"v":2,"list":[1]})", "\"text\"", "7", "null"}) {
        const std::string other = R"({"schema":")" + std::string(kConsentStoreSchema) + R"(","grants":[],"imports":[],"rights_answers":)" + form + "}";
        write(file, other);
        const auto refused = [&](const Status& s) { return !s.ok() && s.error().code == "ws.consent.store_io" && readAll(file) == other; };
        CHECK(refused(recordRightsAnswer(store, song, "smf-import", true, "studio", kAt)));
        CHECK(refused(clearRightsAnswer(store, song, "smf-import")));
        CHECK(!findRightsAnswer(store, song, "smf-import").value());  // it can't be read, so it is no answer
        CHECK(store.recordProvider("claude", "https://a", "m1", "studio", kAt).ok());
        CHECK(now()["rights_answers"].dump() == Json::parse(form).value().dump() && now()["grants"].size() == 1);
    }

    // Without anything unknown the bytes are the same as before this rule.
    const fs::path plain = work / "plain" / "consent-store.json";
    fs::create_directories(plain.parent_path());
    ConsentStoreFile other(plain);
    CHECK(other.recordProvider("claude", "https://a", "m1", "studio", kAt, "recorded", "", kFirstConsentTextVersion).ok());
    const Json known(JsonObject{{"kind", Json("provider")}, {"provider", Json("claude")}, {"destination", Json("https://a")}, {"model", Json("m1")},
                                {"actor", Json("studio")}, {"recorded_at", Json("2025-12-22T00:00:00.000Z")}, {"source", Json("recorded")}});
    const Json whole(JsonObject{{"schema", Json(kConsentStoreSchema)}, {"grants", Json(JsonArray{known})}, {"imports", Json(JsonArray{})}});
    CHECK(readAll(plain) == whole.dump(2) + "\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4794_consent_unknown_check, int argc, char** argv) {
    CHECK(argc >= 2);
    const fs::path work = fs::path(argv[1]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);
    if (run(work)) return 1;
    std::printf("mg4794_consent_unknown_check: OK\n");
    return 0;
}
