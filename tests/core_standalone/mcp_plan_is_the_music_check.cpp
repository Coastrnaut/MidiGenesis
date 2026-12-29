// MG-4887 Qt-free check: an assistant over MCP hears when a song's plan does not give its notes (AC-1) and when the person has changed
// a plan file that is open (AC-2). One case for each argument; every call goes through the real tool registry, on temporary files.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/core/private_marks.h"
#include "mcp_workspace_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using mgtest::args;
using mgtest::McpWorkspaceFixture;

std::string plan(const std::string& title, int tempo, const std::string& chords) {
    return "MGL 1\nCOMPOSITION \"" + title + "\"\nKEY C_MAJOR\nTEMPO " + std::to_string(tempo) + "\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { " + chords +
           " }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C4..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass; REGISTER C2..C4 }\n";
}
const std::string kBefore = plan("Morning", 96, "C | F | G | C");
const std::string kAfter = plan("Evening", 120, "C | Am | G | C");

std::string patch(const std::string& base, const std::string& op) { return "{\"mgl_patch\":1,\"base_revision\":\"" + base + "\",\"ops\":[" + op + "]}"; }
const char* const kTranspose = R"({"op":"adjust_track","track":"BASS","transpose":12})";
const char* const kLouder = R"({"op":"adjust_track","track":"BASS","velocity_offset":10})";
const char* const kAgain = R"({"op":"regenerate_phrase","track":"LEAD","section":"A","seed":77})";

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

using Notes = std::vector<std::tuple<std::size_t, Tick, Tick, int, int>>;
Notes notesOf(const Composition& c) {
    Notes all;
    for (std::size_t t = 0; t < c.tracks.size(); ++t)
        for (const auto& n : c.tracks[t].notes) all.emplace_back(t, n.start, n.duration, n.pitch, n.velocity);
    std::sort(all.begin(), all.end());
    return all;
}

// A song written over MCP, with one stored edit.
struct Song {
    McpWorkspaceFixture& f;
    std::string session, id, revision;
    Song(McpWorkspaceFixture& fixture, const std::string& sessionId, const std::string& mgl) : f(fixture), session(sessionId) {
        const auto made = f.call("workspace.create_song", args({{"session_id", Json(session)}, {"title", Json("Song")}, {"mgl", Json(mgl)}}));
        if (made.isError) std::fprintf(stderr, "create_song: %s\n", made.text.c_str());
        id = made.structured["song_id"].asString();
        revision = made.structured["revision"].asString();
    }
    bool edit(const char* op) {
        const auto proposed = f.call("workspace.revise_song", args({{"session_id", Json(session)}, {"song_id", Json(id)}, {"base_revision", Json(revision)},
                                                                    {"transaction", Json(patch("r1-ignored", op))}}));
        if (proposed.isError) std::fprintf(stderr, "revise_song: %s\n", proposed.text.c_str());
        const auto stored = f.call("workspace.commit_song", args({{"session_id", Json(session)}, {"song_id", Json(id)}, {"base_revision", Json(revision)},
                                                                  {"proposal_id", proposed.structured["proposal_id"]}}));
        if (stored.isError) std::fprintf(stderr, "commit_song: %s\n", stored.text.c_str());
        revision = stored.structured["revision"].asString();
        return !proposed.isError && !stored.isError;
    }
    mgtest::ToolCall read(std::int64_t from = 0) {
        Json a = args({{"session_id", Json(session)}, {"song_id", Json(id)}});
        if (from) a["notes_from"] = Json(from);
        return f.call("workspace.open_song", a);
    }
    Notes notes() { return notesOf(f.ws()->openSong(session, id).value().score); }
};

std::string newSession(McpWorkspaceFixture& f) { return f.call("workspace.open_session", Json::object()).structured["session_id"].asString(); }

// ---------------- AC-1: the song's text and its music ----------------
int storedEdits() {
    McpWorkspaceFixture f({{"unused.mgl", kBefore}});
    const std::string session = newSession(f);
    for (const char* op : {kTranspose, kLouder, kAgain}) {
        Song song(f, session, kBefore);
        const auto fresh = song.read();
        CHECK(!fresh.isError && fresh.structured["plan_matches"].asBool(false));
        for (const char* field : {"plan_note", "notes_mgl", "notes_mgl_bytes", "notes_next"}) CHECK(!fresh.structured.contains(field));
        const Notes before = song.notes();

        CHECK(song.edit(op));
        const Notes stored = song.notes();
        CHECK(stored != before);
        const auto now = song.read();
        CHECK(!now.isError && !now.structured["plan_matches"].asBool(true));
        CHECK(has(now.structured["plan_note"].asString(), "does not give this song"));
        CHECK(now.structured["mgl"].asString() == fresh.structured["mgl"].asString());  // the plan stays in the answer
        CHECK(now.structured["notes_next"].asInt(0) == -1);

        Song copy(f, session, now.structured["notes_mgl"].asString());
        CHECK(copy.notes() == stored);  // the stored edit is in the text
        CHECK(Song(f, session, now.structured["mgl"].asString()).notes() == before);
    }
    return 0;
}

int longSong() {
    std::string source = "MGL 1\nCOMPOSITION \"Long\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 64 BARS\nHARMONY main { C | F | G | C }\n";
    for (int i = 1; i <= 6; ++i) source += "TRACK ARP" + std::to_string(i) + " { ENGINE arp_up; ROLE arpeggio; REGISTER C4..C6 }\n";
    source += "TRACK BASS { ENGINE bass_root_fifth; ROLE bass; REGISTER C2..C4 }\n";
    McpWorkspaceFixture f({{"unused.mgl", kBefore}});
    const std::string session = newSession(f);
    Song song(f, session, source);
    CHECK(song.edit(kTranspose));
    std::string whole;
    std::int64_t from = 0, bytes = 0;
    int parts = 0;
    while (from >= 0 && parts < 1000) {
        const auto part = song.read(from);
        CHECK(!part.isError);
        const std::string text = part.structured["notes_mgl"].asString();
        CHECK(!text.empty() && text.size() <= 131072);
        whole += text;
        bytes = part.structured["notes_mgl_bytes"].asInt(0);
        from = part.structured["notes_next"].asInt(0);
        ++parts;
    }
    CHECK(parts > 1 && static_cast<std::int64_t>(whole.size()) == bytes);
    CHECK(Song(f, session, whole).notes() == song.notes());
    const auto beyond = song.read(bytes + 5);
    CHECK(!beyond.isError && beyond.structured["notes_mgl"].asString().empty() && beyond.structured["notes_next"].asInt(0) == -1);
    return 0;
}

// ---------------- AC-2: the plan file ----------------
struct File {
    McpWorkspaceFixture f;
    McpWorkspaceFixture::Opened o;
    File() : f({{"morning.mgl", kBefore}}), o(f.open("morning.mgl")) { f.setExportAllowed(true); }
    std::filesystem::path path() const { return f.base() / "root" / "morning.mgl"; }
    void save(const std::string& text) const { std::ofstream(path(), std::ios::binary | std::ios::trunc) << text; }
    Json target(const std::string& candidate = {}) const {
        Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
        if (!candidate.empty()) a["candidate_id"] = Json(candidate);
        return a;
    }
    mgtest::ToolCall open() { return f.call("workspace.open_project", target()); }
    mgtest::ToolCall edit(const std::string& revision, const std::string& candidate = {}) {
        Json a = target(candidate);
        a["patch"] = Json(patch(revision, kTranspose));
        return f.call("edit.apply", a);
    }
    mgtest::ToolCall midi(const std::string& candidate = {}) { return f.call("export.midi", target(candidate)); }
    std::size_t drafts() { return f.ws()->session(o.session)->candidates.size(); }
    // Nothing of the file but the kinds of difference, and never where it is.
    bool quiet(const std::string& text) const { return !has(text, "Evening") && !has(text, "Morning") && !has(text, "morning.mgl") && !has(text, f.base().filename().string()); }
};
std::string notice(const mgtest::ToolCall& r) { return r.structured["plan_notice"].asString(); }
bool changed(const mgtest::ToolCall& r) { return r.isError && has(r.text, "mcp.workspace.file_changed"); }
bool namesAll(const std::string& text) { return has(text, "title, tempo 96 to 120") && has(text, "chords") && has(text, "notes of ") && !has(text, "time signature"); }

int openAgain() {
    File w;
    const auto draft = w.edit(w.o.revision);
    CHECK(!draft.isError && notice(draft).empty());
    const std::string id = draft.structured["candidate_id"].asString();
    const std::string sound = w.midi(id).structured["sha256"].asString();
    CHECK(!sound.empty());

    w.save(kAfter);
    const auto opened = w.open();
    CHECK(!opened.isError);
    CHECK(opened.structured["title"].asString() == "Evening" && opened.structured["revision"].asString() != w.o.revision);
    CHECK(namesAll(notice(opened)) && w.quiet(notice(opened)));

    const auto settled = w.open();
    CHECK(!settled.isError && !settled.structured.contains("plan_notice"));
    CHECK(settled.structured["revision"].asString() == opened.structured["revision"].asString());
    const auto next = w.edit(opened.structured["revision"].asString());
    CHECK(!next.isError && notice(next).empty());

    const auto old = w.midi(id);  // the draft is still there, with its own music, and says so
    CHECK(!old.isError && old.structured["sha256"].asString() == sound);
    CHECK(namesAll(notice(old)));
    return 0;
}

int projectRefused() {
    File w;
    w.save(kAfter);
    const auto edit = w.edit(w.o.revision);
    const auto midi = w.midi();
    const auto summary = w.f.call("score.summary", w.target());
    for (const auto* r : {&edit, &midi, &summary}) {
        CHECK(changed(*r) && namesAll(r->text) && has(r->text, "workspace.open_project") && w.quiet(r->text));
    }
    CHECK(w.drafts() == 0);
    const auto opened = w.open();
    CHECK(!opened.isError && !w.edit(opened.structured["revision"].asString()).isError && !w.midi().isError);
    return 0;
}

int draftTold() {
    File w;
    const auto draft = w.edit(w.o.revision);
    const std::string id = draft.structured["candidate_id"].asString();
    const std::string sound = w.midi(id).structured["sha256"].asString();
    w.save(kAfter);
    const auto midi = w.midi(id);
    CHECK(!midi.isError && midi.structured["sha256"].asString() == sound && namesAll(notice(midi)) && w.quiet(notice(midi)));
    const auto more = w.edit(draft.structured["revision"].asString(), id);
    CHECK(!more.isError && namesAll(notice(more)));
    // A draft of the draft belongs to the earlier file too, also after the project was opened again.
    CHECK(!w.open().isError);
    CHECK(namesAll(notice(w.midi(more.structured["candidate_id"].asString()))));
    for (const char* tool : {"workspace.open_project", "edit.apply", "export.midi"})
        CHECK(w.f.registry().find(tool)->outputSchema["properties"].contains("plan_notice"));
    return 0;
}

int layoutGoneBroken() {
    File w;
    const auto draft = w.edit(w.o.revision);
    const std::string id = draft.structured["candidate_id"].asString();
    const std::string before = w.open().text;

    w.save(kBefore + "\n\n");  // another layout, the same plan
    CHECK(w.open().text == before && !w.midi().isError && notice(w.midi(id)).empty());

    w.save(kAfter);
    CHECK(changed(w.midi()));
    w.save(kBefore);  // changed back
    CHECK(!w.midi().isError && w.open().text == before && notice(w.midi(id)).empty());

    w.save("this is { no plan");
    const auto broken = w.open();
    CHECK(broken.isError && has(broken.text, "mcp.workspace.invalid_plan"));
    CHECK(changed(w.midi()) && has(w.midi().text, "not usable as a plan"));
    CHECK(!w.midi(id).isError && has(notice(w.midi(id)), "not usable as a plan"));

    w.save(withPrivateLine(kAfter));
    const auto open = w.open(), project = w.midi(), candidate = w.midi(id);
    for (const auto* r : {&open, &project, &candidate}) {
        CHECK(r->isError && has(r->text, ai::kPrivateRefusedCode) && !has(r->text, "tempo"));
    }

    std::filesystem::remove(w.path());
    const auto gone = w.midi(), goneDraft = w.midi(id), goneOpen = w.open();
    for (const auto* r : {&gone, &goneDraft, &goneOpen}) CHECK(!r->isError && has(notice(*r), "gone from disk") && w.quiet(notice(*r)));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mcp_plan_is_the_music_check, int argc, char** argv) {
    const std::map<std::string, int (*)()> cases{{"ac01_stored_edits", storedEdits},      {"ac01_long_song", longSong},
                                                 {"ac02_open_again", openAgain},          {"ac02_project_refused", projectRefused},
                                                 {"ac02_draft_told", draftTold},          {"ac02_layout_gone_broken", layoutGoneBroken}};
    const auto it = cases.find(argc > 1 ? argv[1] : "");
    CHECK(it != cases.end());
    const int rc = it->second();
    if (rc == 0) std::printf("mcp_plan_is_the_music_check %s: OK\n", it->first.c_str());
    return rc;
}
