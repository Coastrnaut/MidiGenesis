// Qt-free candidate export check (MG-510): links only mg_core and runs in every preset including core-only.
// A candidate stored with MG-363 and kept as an alternative (MG-507) is exported as MIDI, WAV and a bundle into a fresh
// folder under the test's working directory. The workspace is unchanged (sequence, branches, events, decisions, blobs);
// the manifest names the exact version (id, sequence, content and score hash), the candidate record, the alternative's
// origin and every file with a SHA-256 recomputed independently; the MIDI re-parses to the candidate's notes, the WAV
// parses, the bundle lists exactly three stored entries. No overwrite: a taken name refuses the whole export and leaves
// the existing file byte-identical; a simulated failure removes only this export's files; a free name is suggested.
// Tampering is reported by verification; wrong content identity and bad requests write nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/candidate_export.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::orch;
namespace fs = std::filesystem;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "Export";
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.program = 33;
    for (int b = 0; b < 4; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Counters {
    std::uint64_t sequence = 0;
    std::size_t branches = 0, events = 0, decisions = 0, blobs = 0, bytes = 0;
    bool operator==(const Counters&) const = default;
};
Counters counters(ws::MemoryWorkspaceStore& store) {
    auto rd = store.read();
    return Counters{rd.value()->maxSequence().value(), rd.value()->branches().value().size(), rd.value()->events(1000000).value().size(),
                    rd.value()->decisions(100000).value().size(), rd.value()->blobs().stats().blobs, rd.value()->blobs().stats().bytes};
}

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
std::vector<std::string> listing(const fs::path& dir) {
    std::vector<std::string> out;
    for (const auto& e : fs::directory_iterator(dir)) out.push_back(pathToUtf8(e.path().filename()));
    std::sort(out.begin(), out.end());
    return out;
}

int run() {
    // A fresh folder next to the test (never the user's folders).
    std::random_device rd;
    const fs::path root = fs::current_path() / ("candidate_export_out_" + std::to_string(rd()));
    fs::create_directories(root);
    const std::string dir = pathToUtf8(root);

    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Export");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "seed").ok());
    const auto base = s.snapshot("main").value();
    NotePatch p;
    p.add = {NoteAdd{"Bass", 47, kBar + 960, 240, 90}};
    const auto ing = checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 1, 4, {"Bass"}), p);
    const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    auto cand = storeIngestedCandidate(s, ws::processIdGenerator(), task, CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true},
                                       base, ing, ws::UtcTime{1700000000000});
    CHECK(cand.ok());
    const std::string cr = cand->record.candidateRevision.str(), ch = cand->record.candidateHash;
    CHECK(keepAsAlternative(s, {cand->recordHash, ch}, "Bass lift", "", "", ws::Actor::user()).ok());

    const std::vector<ExportFormat> all{ExportFormat::Midi, ExportFormat::Wav, ExportFormat::Bundle};
    CandidateExportRequest req{cr, ch, dir, "bass lift", all, {}, {}};
    req.audio.tailSeconds = 0.2;

    // ---- refusals write nothing ----
    const Counters c0 = counters(store);
    {
        auto r = req;
        r.expectedHash = std::string(64, 'a');
        CHECK(CODE(exportCandidate(s, r, ws::UtcTime{1}), "ws.promote.hash"));
        r = req;
        r.formats.clear();
        CHECK(CODE(exportCandidate(s, r, ws::UtcTime{1}), "cand.export.request"));
        r = req;
        r.baseName = "";
        CHECK(CODE(exportCandidate(s, r, ws::UtcTime{1}), "cand.export.request"));
        r = req;
        r.directory = pathToUtf8(root / "missing");
        CHECK(CODE(exportCandidate(s, r, ws::UtcTime{1}), "cand.export.folder"));
        CHECK(listing(root).empty());
    }

    // ---- export the candidate ----
    auto ex = exportCandidate(s, req, ws::UtcTime{1700000500000});
    CHECK(ex.ok());
    CHECK(counters(store) == c0);  // the workspace is unchanged
    CHECK((listing(root) == std::vector<std::string>{"bass lift.bundle.zip", "bass lift.manifest.json", "bass lift.mid", "bass lift.wav"}));
    CHECK(ex->revision.str() == cr && ex->contentHash == ch && ex->files.size() == 4 && ex->files.back().kind == "manifest");
    {
        auto j = Json::parse(readAll(root / "bass lift.manifest.json")).value();
        const auto snap = s.snapshotAt(cr).value();
        CHECK(j["schema"].asString() == kCandidateExportSchema);
        CHECK(j["workspace"].asString() == s.info().id.str() && j["revision"].asString() == cr);
        CHECK(static_cast<std::uint64_t>(j["sequence"].asInt()) == snap.revision.sequence);
        CHECK(j["content_hash"].asString() == ch && j["score_hash"].asString() == snap.revision.scoreHash);
        CHECK(j["candidate"].asString() == cr && j["candidate_record"].asString() == cand->recordHash);
        CHECK(j["author"].asString() == "agent:bass_specialist" && j["main_token"].asString() == s.snapshot("main")->token.str());
        CHECK(j["instrument_set"].asString() == audio::kInstrumentSetId);
        CHECK(readAll(root / "bass lift.manifest.json").find(dir) == std::string::npos);  // file names only, no folder
        const auto& files = j["files"].asArray();
        CHECK(files.size() == 3);
        for (const auto& f : files) {
            auto d = sha256File(pathToUtf8(root / pathFromUtf8(f["name"].asString())));
            CHECK(d.ok() && d->first == f["sha256"].asString() && static_cast<std::int64_t>(d->second) == f["bytes"].asInt());
        }
        CHECK(j["bundle_entries"].asArray().size() == 3);
    }
    {
        // MIDI re-parses to the candidate's notes; WAV parses.
        auto bytes = midi::readFileBytes(pathToUtf8(root / "bass lift.mid"));
        CHECK(bytes.ok());
        auto smf = midi::readSmf(bytes.value());
        CHECK(smf.ok());
        midi::ImportReport rep;
        auto back = midi::smfToComposition(smf.value(), rep);
        CHECK(back.ok());
        std::size_t notes = 0;
        for (const auto& t : back->tracks) notes += t.notes.size();
        CHECK(notes == 5);
        const std::string wav = readAll(root / "bass lift.wav");
        auto info = audio::parseWav(std::vector<std::uint8_t>(wav.begin(), wav.end()));
        CHECK(info.ok() && info->sampleRate == 44100 && info->channels == 2 && info->frames > 0);
        auto entries = ws::readContainerDirectory(pathToUtf8(root / "bass lift.bundle.zip"));
        CHECK(entries.ok() && entries->size() == 3);
        for (const auto& e : entries.value()) CHECK(e.method == 0 && e.localMatchesCentral);
    }
    auto ok = verifyExport(pathToUtf8(root / "bass lift.manifest.json"));
    CHECK(ok.ok && ok.problems.empty() && ok.revision == cr && ok.contentHash == ch);

    // ---- no overwrite: the same name again is refused as a whole ----
    {
        const std::string wavBefore = readAll(root / "bass lift.wav");
        const auto names = listing(root);
        CHECK(CODE(exportCandidate(s, req, ws::UtcTime{2}), "cand.export.exists"));
        CHECK(listing(root) == names && readAll(root / "bass lift.wav") == wavBefore);
        CHECK(suggestFreeExportName(dir, "bass lift", all) == "bass lift-2");
        // Only one of the names taken (a foreign file): still refused, the foreign file untouched.
        std::ofstream(root / "other.wav", std::ios::binary) << "foreign";
        auto r = req;
        r.baseName = "other";
        r.formats = {ExportFormat::Wav};
        CHECK(CODE(exportCandidate(s, r, ws::UtcTime{2}), "cand.export.exists"));
        CHECK(readAll(root / "other.wav") == "foreign" && !fs::exists(root / "other.manifest.json"));
    }

    // ---- a failure part-way removes only this export's files ----
    {
        auto r = req;
        r.baseName = "partial";
        r.failAfterFile = "partial.wav";
        const auto names = listing(root);
        CHECK(CODE(exportCandidate(s, r, ws::UtcTime{3}), "cand.export.io"));
        CHECK(listing(root) == names);  // partial.mid and partial.wav were removed again; nothing else touched
    }

    // ---- the alternative and main export with their own identities ----
    {
        CandidateExportRequest alt{"Bass lift", ch, dir, "alternative", {ExportFormat::Midi}, {}, {}};
        auto e = exportCandidate(s, alt, ws::UtcTime{4});
        CHECK(e.ok());
        auto j = Json::parse(readAll(root / "alternative.manifest.json")).value();
        CHECK(j["branch"].asString() == "Bass lift" && j["origin_candidate"].asString() == cr && j["origin_candidate_hash"].asString() == ch);
        const auto mainSnap = s.snapshot("main").value();
        CandidateExportRequest m{"main", mainSnap.revision.envelopeHash, dir, "main song", {ExportFormat::Midi}, {}, {}};
        auto me = exportCandidate(s, m, ws::UtcTime{5});
        CHECK(me.ok());
        auto mj = Json::parse(readAll(root / "main song.manifest.json")).value();
        CHECK(mj["revision"].asString() == mainSnap.revision.id.str() && !mj.contains("candidate"));
        CHECK(counters(store) == c0);
    }

    // ---- unsafe names are sanitized; tampering is detected ----
    {
        CHECK(exportFileNames("../evil", {ExportFormat::Midi}).front().find('/') == std::string::npos);
        std::fstream f(root / "bass lift.mid", std::ios::binary | std::ios::in | std::ios::out);
        f.seekp(20);
        f.put('\x7f');
        f.close();
        auto bad = verifyExport(pathToUtf8(root / "bass lift.manifest.json"));
        CHECK(!bad.ok && bad.problems.size() == 1 && bad.problems.front().find("bass lift.mid") != std::string::npos);
        fs::remove(root / "bass lift.wav");
        bad = verifyExport(pathToUtf8(root / "bass lift.manifest.json"));
        CHECK(!bad.ok && bad.problems.size() == 2);
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    return 0;
}
}  // namespace

MG_TEST_MAIN(candidate_export_core_check) {
    const int rc = run();
    if (rc == 0) std::printf("candidate_export_check: OK\n");
    return rc;
}
