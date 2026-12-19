// MG-1637 (CAP-0229 AC-2, backlog.cap_0229.ac02_licence_declaration_persisted): a reference's licence declaration (who
// declared, the source address and the date) is saved with the song and exported with it. Two declarations recorded by
// the person are read back from the newest version in order, survive a .mgproj save and load, the composition JSON
// round trip and a later note edit, and are listed in the bundle manifest; a song without declarations has none. Every
// refusal (invalid field, stale base, agent, the 65th) stores no version. Qt-free, offline, nothing is fetched.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/export/package.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/reference_licence.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace fs = std::filesystem;

const LicenceDeclaration kFirst{"Folk melody 'The Old Road'", "Public domain (traditional)", "Song author",
                                "https://example.org/old-road", "2026-12-18"};
const LicenceDeclaration kSecond{"Drum loop pack 7", "CC BY 4.0", "Song author", "http://example.net/loops/7", "2024-02-29"};

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
};

std::string token(Song& s) { return s.svc->snapshot("main").take().token.str(); }
std::uint64_t sequence(Song& s) { return s.svc->snapshot("main").take().revision.sequence; }
Composition score(Song& s) { return s.svc->snapshot("main").take().envelope.score; }

int addNotes(Song& s, bool locked) {
    auto person = ws::DocumentBridge::attach(*s.svc).take();
    Composition c = score(s);
    Track t;
    t.id = c.allocateId();
    t.name = "Piano";
    t.locked = locked;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    CHECK(person.edit(c, "add piano").ok());
    return 0;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int checkKeptEverywhere(const fs::path& scratch) {
    Song s;
    s.svc.emplace(ws::WorkspaceService::create(s.store, "licence study").take());
    if (addNotes(s, false)) return 1;
    // Without declarations: no metadata key, no manifest entry.
    CHECK(!score(s).metadata.count(kLicenceMetadataKey));
    CHECK(licenceDeclarationsOf(score(s)).value().empty());
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    bo.includeMusicXml = false;
    {
        auto plain = exporter::exportBundle(score(s), nullptr, (scratch).string(), "plain", bo);
        CHECK(plain.ok());
        const Json m = Json::parse(readFile(fs::path(plain->directory) / "manifest.json")).take();
        CHECK(!m.contains("referenceLicences"));
    }
    // Record two declarations as the person: one version each, read back in order from the newest version.
    const auto before = sequence(s);
    auto one = ws::declareReferenceLicence(*s.svc, "main", token(s), kFirst, ws::Actor::user());
    if (!one.ok()) std::fprintf(stderr, "%s %s\n", one.error().code.c_str(), one.error().message.c_str());
    CHECK(one.ok() && one->sequence == before + 1);
    auto two = ws::declareReferenceLicence(*s.svc, "main", token(s), kSecond, ws::Actor::user());
    CHECK(two.ok() && two->sequence == before + 2);
    const std::vector<LicenceDeclaration> both{kFirst, kSecond};
    CHECK(licenceDeclarationsOf(score(s)).value() == both);
    // The music is unchanged by a declaration.
    CHECK(score(s).tracks.size() == 1 && score(s).tracks[0].notes.size() == 4);
    // .mgproj save and load.
    const fs::path project = scratch / "song.mgproj";
    CHECK(saveProject(project.string(), score(s)).ok());
    auto loaded = loadProject(project.string());
    CHECK(loaded.ok() && licenceDeclarationsOf(loaded.value()).value() == both);
    // Composition JSON (the song text export) round trip.
    auto back = compositionFromJson(Json::parse(toJson(score(s)).dump()).take());
    CHECK(back.ok() && licenceDeclarationsOf(back.value()).value() == both);
    // A later note edit keeps them.
    {
        auto person = ws::DocumentBridge::attach(*s.svc).take();
        Composition c = score(s);
        c.tracks[0].notes[0].pitch = 67;
        CHECK(person.edit(c, "change a note").ok());
        CHECK(licenceDeclarationsOf(score(s)).value() == both);
    }
    // The bundle lists them in its manifest and its composition.json keeps them.
    auto bundle = exporter::exportBundle(score(s), nullptr, scratch.string(), "declared", bo);
    CHECK(bundle.ok());
    const Json manifest = Json::parse(readFile(fs::path(bundle->directory) / "manifest.json")).take();
    CHECK(manifest.contains("referenceLicences") && manifest["referenceLicences"].dump() == licenceDeclarationsJson(both).dump());
    const Json comp = Json::parse(readFile(fs::path(bundle->directory) / "composition.json")).take();
    CHECK(licenceDeclarationsOf(compositionFromJson(comp).take()).value() == both);
    std::printf("manifest: %s\n", manifest["referenceLicences"].dump().c_str());
    return 0;
}

int refusedCode(Song& s, const LicenceDeclaration& d, const std::string& base, const ws::Actor& who, const char* code) {
    const auto before = sequence(s);
    auto r = ws::declareReferenceLicence(*s.svc, "main", base, d, who);
    if (r.ok() || r.error().code != code) {
        std::fprintf(stderr, "expected %s, got %s\n", code, r.ok() ? "ok" : (r.error().code + " " + r.error().message).c_str());
        return 1;
    }
    CHECK(sequence(s) == before);  // nothing stored
    return 0;
}

int checkRefusals() {
    Song s;
    s.svc.emplace(ws::WorkspaceService::create(s.store, "refusals").take());
    if (addNotes(s, true)) return 1;  // a locked track
    const auto field = [&](LicenceDeclaration d) { return refusedCode(s, d, token(s), ws::Actor::user(), "ws.licence.field"); };
    LicenceDeclaration d = kFirst;
    d.reference.clear();
    if (field(d)) return 1;
    d = kFirst; d.reference = std::string(201, 'r');
    if (field(d)) return 1;
    d = kFirst; d.licence = std::string(301, 'l');
    if (field(d)) return 1;
    d = kFirst; d.declaredBy = std::string(101, 'p');
    if (field(d)) return 1;
    d = kFirst; d.declaredBy = "line\nbreak";
    if (field(d)) return 1;
    for (const char* url : {"ftp://example.org/x", "https://example.org/a b", "https://", "example.org", "https:///x"}) {
        d = kFirst; d.url = url;
        if (field(d)) return 1;
    }
    d = kFirst; d.url = "https://example.org/" + std::string(2000, 'x');
    if (field(d)) return 1;
    for (const char* date : {"2026-02-30", "2026-13-01", "2025-02-29", "2026-1-01", "18-12-2026", "2026-00-10"}) {
        d = kFirst; d.date = date;
        if (field(d)) return 1;
    }
    // A stale base, an agent.
    const std::string stale = token(s);
    CHECK(ws::declareReferenceLicence(*s.svc, "main", token(s), kFirst, ws::Actor::user()).ok());
    if (refusedCode(s, kSecond, stale, ws::Actor::user(), "ws.service.stale")) return 1;
    if (refusedCode(s, kSecond, token(s), ws::Actor::agent("arranger"), "ws.licence.not_permitted")) return 1;
    // The locked song accepted the declaration; its lock and notes are unchanged.
    CHECK(score(s).tracks[0].locked && score(s).tracks[0].notes.size() == 4);
    // Up to 64, then full.
    while (licenceDeclarationsOf(score(s)).value().size() < kMaxLicenceDeclarations)
        CHECK(ws::declareReferenceLicence(*s.svc, "main", token(s), kSecond, ws::Actor::user()).ok());
    if (refusedCode(s, kSecond, token(s), ws::Actor::user(), "ws.licence.full")) return 1;
    // A damaged stored value is reported, never guessed; the song itself still opens.
    Composition damaged = score(s);
    damaged.metadata[kLicenceMetadataKey] = "[{\"reference\":1}]";
    auto r = licenceDeclarationsOf(damaged);
    CHECK(!r.ok() && r.error().code == "ws.licence.unreadable");
    damaged.metadata[kLicenceMetadataKey] = "not json";
    CHECK(!licenceDeclarationsOf(damaged).ok());
    CHECK(validateLicenceDeclaration(kSecond).ok());  // 2024-02-29 is a real date
    return 0;
}

}  // namespace

MG_TEST_MAIN(licence_declaration_check) {
    const fs::path scratch = fs::temp_directory_path() /
                             ("mg1637-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    int rc = 1;
    try {
        fs::create_directories(scratch);
        rc = checkKeptEverywhere(scratch) || checkRefusals();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        rc = 1;
    }
    std::error_code ec;
    fs::remove_all(scratch, ec);
    if (rc) return 1;
    std::printf("licence_declaration_check: OK\n");
    return 0;
}
