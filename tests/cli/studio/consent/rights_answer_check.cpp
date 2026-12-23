// MG-1290: the person's answer about the rights to imported material is kept apart from the permission to send.
//   rights_answer_check <provider fixtures dir> <scratch dir>
// Studio CLI and consent store in process, in-memory songs, a scratch store file (never the person's own store), no
// network. Two planted faults must be caught: a view that reads a send grant as the rights answer, and a writer that
// asks but drops the answer. The studio window's half is tests/gui/test_send_rights.cpp.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)
#define CHECK(x) CHECK_MSG(x, "")

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

using Songs = std::map<std::string, std::shared_ptr<ws::MemoryWorkspaceStore>>;

// A new song; with a source it is marked as an import marks it.
std::shared_ptr<ws::MemoryWorkspaceStore> newSong(const std::string& source) {
    auto store = std::make_shared<ws::MemoryWorkspaceStore>();
    auto song = ws::WorkspaceService::create(*store, "rights check");
    if (!song.ok()) return nullptr;
    if (source.empty()) return store;
    auto head = song.value().snapshot("main");
    if (!head.ok()) return nullptr;
    mg::Composition c = head.value().envelope.score;
    c.metadata[mg::kSourceKey] = source;
    auto envelope = ws::envelopeFromScore(c);
    if (!envelope.ok()) return nullptr;
    ws::ChangeRequest req{"main", head.value().token.str(), envelope.value(), ws::ChangeKind::ManualEdit, "mark", "mark", {}};
    if (!song.value().commit(req, ws::Actor::user()).ok()) return nullptr;
    return store;
}

struct RunOut {
    int code = -1;
    std::string text;
    Json env;
    std::string errCode() const { return env["error"]["code"].asString(); }
    const Json& result() const { return env["result"]; }
};

RunOut run(const std::shared_ptr<Songs>& songs, std::vector<std::string> args) {
    st::Host host;
    host.program = "rights_answer_check";
    host.openProject = [songs](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        st::ProjectAccess a;
        a.store = songs->at(dir);
        return a;
    };
    std::ostringstream out, err;
    std::istringstream in;
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    RunOut r;
    r.code = st::run(args, host, out, err, in);
    r.text = "exit " + std::to_string(r.code) + " " + out.str().substr(0, 900) + " " + err.str().substr(0, 300);
    if (auto j = Json::parse(out.str()); j.ok()) r.env = j.value();
    return r;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

bool anyScopeRecorded(const Json& view) {
    for (const auto& c : view["consents"].asArray())
        if (c["recorded"].asBool()) return true;
    return false;
}

// The rule the view must follow: with a send scope and no answer, rights reads "not_answered".
bool sendScopeIsNotAnAnswer(const Json& view) { return anyScopeRecorded(view) && view["rights"]["answer"].asString() == "not_answered"; }

// The planted view (F1): it takes a recorded send scope for proof of rights.
Json viewWithSendScopeAsProof(Json view) {
    if (anyScopeRecorded(view)) view["rights"]["answer"] = "yes";
    return view;
}

using Writer = std::function<mg::Status(ws::ConsentStoreFile&, ws::WorkspaceService&, bool)>;

// Writes an answer, opens the store again from disk and reads it back.
bool answerSurvives(const Writer& write, const fs::path& path, ws::WorkspaceService& song, bool yes) {
    {
        ws::ConsentStoreFile store(path);
        if (!write(store, song, yes).ok()) return false;
    }
    auto back = ws::findRightsAnswer(ws::ConsentStoreFile(path), song, "smf-import");
    return back.ok() && back.value() && back.value()->yes == yes;
}

}  // namespace

MG_TEST_MAIN_ARGS(rights_answer_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path dir = fs::path(argv[argc - 1]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    const fs::path path = dir / "consent-store.json";
#ifdef _WIN32
    _putenv_s("MIDIGENESIS_CONSENT_STORE", path.string().c_str());
#else
    setenv("MIDIGENESIS_CONSENT_STORE", path.string().c_str(), 1);
#endif
    auto songs = std::make_shared<Songs>();
    (*songs)["imported"] = newSong("smf-import");
    (*songs)["again"] = newSong("smf-import");  // the same file imported as another project
    (*songs)["text"] = newSong("song-text-import");
    (*songs)["own"] = newSong("");
    for (const auto& [name, store] : *songs) CHECK_MSG(store, name);
    const auto rights = [&](const std::string& song, std::vector<std::string> more) {
        std::vector<std::string> a{"consent", "rights", "--project", song};
        a.insert(a.end(), more.begin(), more.end());
        return run(songs, a);
    };
    const auto show = [&](const std::string& song) { return run(songs, {"consent", "show", "--project", song}); };

    // A send scope is not an answer about the rights.
    auto r = run(songs, {"consent", "record", "--project", "imported", "--scope", "mock", "--i-agree"});
    CHECK_MSG(r.code == 0, r.text);
    const std::string grantsOnly = readFile(path);
    CHECK(grantsOnly.find("rights_answers") == std::string::npos);  // a store without an answer keeps its old form
    r = show("imported");
    CHECK_MSG(r.code == 0 && r.result()["rights"]["imported"].asBool() && r.result()["rights"]["origin"].asString() == "smf-import", r.text);
    CHECK_MSG(sendScopeIsNotAnAnswer(r.result()), r.text);
    CHECK(!sendScopeIsNotAnAnswer(viewWithSendScopeAsProof(r.result())));  // planted fault F1 is caught
    CHECK(readFile(path) == grantsOnly);                                  // reading changes nothing in the file

    // No, then yes: each is read back from the file, and the grants stay as they were.
    const std::string grants = Json::parse(grantsOnly).value()["grants"].dump();
    for (const std::string answer : {"no", "yes"}) {
        r = rights("imported", {"--answer", answer});
        CHECK_MSG(r.code == 0 && r.result()["outcome"].asString() == "recorded" && r.result()["answer"].asString() == answer, r.text);
        r = show("imported");
        CHECK_MSG(r.result()["rights"]["answer"].asString() == answer && r.result()["rights"]["actor"].asString() == "cli", r.text);
        const Json file = Json::parse(readFile(path)).value();
        CHECK(file["rights_answers"].asArray().size() == 1);  // replaced, not added
        CHECK_MSG(file["grants"].dump() == grants, file.dump());
        for (const auto& [key, value] : file["rights_answers"].asArray()[0].asObject())
            CHECK_MSG(key == "project" || key == "anchor" || key == "origin" || key == "answer" || key == "statement" || key == "actor" || key == "recorded_at", key);
    }

    // A yes about the rights allows no send.
    r = rights("text", {"--answer", "yes"});
    CHECK_MSG(r.code == 0 && r.result()["origin"].asString() == "song-text-import", r.text);
    r = show("text");
    CHECK_MSG(r.result()["rights"]["answer"].asString() == "yes" && !anyScopeRecorded(r.result()) && r.result()["provider_grants"].asArray().empty(), r.text);

    // Another project of the same file inherits nothing.
    r = show("again");
    CHECK_MSG(r.result()["rights"]["answer"].asString() == "not_answered", r.text);

    // The person's own song has no question; wrong options and dry runs write nothing.
    const std::string before = readFile(path);
    r = rights("own", {"--answer", "yes"});
    CHECK_MSG(r.code == 7 && r.errCode() == "studio.rights.not_imported", r.text);
    r = show("own");
    CHECK_MSG(!r.result()["rights"]["imported"].asBool() && r.result()["rights"]["answer"].isNull(), r.text);
    r = rights("imported", {});
    CHECK_MSG(r.code == 2, r.text);
    r = rights("imported", {"--answer", "yes", "--clear"});
    CHECK_MSG(r.code == 2, r.text);
    r = rights("imported", {"--answer", "no", "--dry-run"});
    CHECK_MSG(r.code == 0 && r.result()["outcome"].asString() == "would_record", r.text);
    r = rights("imported", {"--clear", "--dry-run"});
    CHECK_MSG(r.code == 0 && r.result()["outcome"].asString() == "would_clear", r.text);
    CHECK(readFile(path) == before);

    // Taking back every send consent keeps the answers; clearing an answer removes that answer only.
    CHECK(ws::ConsentStoreFile(path).revokeAll().ok());
    r = show("imported");
    CHECK_MSG(!anyScopeRecorded(r.result()) && r.result()["rights"]["answer"].asString() == "yes", r.text);
    r = rights("imported", {"--clear"});
    CHECK_MSG(r.code == 0 && r.result()["outcome"].asString() == "cleared", r.text);
    CHECK(show("imported").result()["rights"]["answer"].asString() == "not_answered");
    CHECK(show("text").result()["rights"]["answer"].asString() == "yes");

    // Store level: an answer survives reopening; a writer that drops it (planted fault F2) is caught.
    auto song = ws::WorkspaceService::open(*songs->at("imported")).take();
    const ws::UtcTime at = ws::parseUtc("2026-12-22T10:00:00.000Z").value();
    const Writer real = [&](ws::ConsentStoreFile& s, ws::WorkspaceService& w, bool yes) { return ws::recordRightsAnswer(s, w, "smf-import", yes, "studio", at); };
    const Writer drops = [](ws::ConsentStoreFile&, ws::WorkspaceService&, bool) { return mg::okStatus(); };
    CHECK(!answerSurvives(drops, path, song, false));
    CHECK(answerSurvives(real, path, song, false));
    CHECK(!answerSurvives(drops, path, song, true));
    CHECK(answerSurvives(real, path, song, true));
    ws::ConsentStoreFile store(path);
    CHECK(ws::recordRightsAnswer(store, song, "", true, "cli", at).error().code == "ws.consent.not_imported");

    // A damaged store: the answer is refused, reported, and the file is left as it is.
    {
        std::ofstream o(path, std::ios::binary);
        o << "{not json";
    }
    r = rights("imported", {"--answer", "no"});
    CHECK_MSG(r.code != 0 && r.errCode() == "studio.consent.store_damaged", r.text);
    CHECK(show("imported").code != 0);
    CHECK(readFile(path) == "{not json");
    std::printf("rights_answer_check: OK\n");
    return 0;
}
