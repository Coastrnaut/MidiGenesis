// MG-3823 `studio album stage` on an album in memory: the record it writes (newest and named revision, same bytes twice, key results, hook
// fingerprints, titles), its help against a real record in both directions, and the refusal of paths inside the sealed holdout (made-up
// paths with the folder's name; no such folder is opened). Offline.
#include "mg_test_main.h"

#include <set>

#include "midigenesis/composer/album_stage.h"
#include "midigenesis/workspace/album_store.h"
#include "reports_common.h"

using namespace reports;
using namespace mg;

namespace {

// A song that states one six-note figure in bars 1 and 3.
Composition songOf(const std::string& title, int tonic, double bpm, const std::vector<int>& figure) {
    Composition c;
    c.title = title;
    c.key = {tonic, "major"};
    c.timeMap.setTempo(0, bpm);
    addTrack(c, "Lead", TrackRole::Lead);
    const Tick bar = c.timeMap.ticksPerBar(0);
    for (int b : {0, 2})
        for (std::size_t i = 0; i < figure.size(); ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = b * bar + static_cast<Tick>(i) * bar / 8;
            n.duration = bar / 8;
            n.pitch = 60 + tonic + figure[i];
            c.tracks[0].notes.push_back(n);
        }
    return c;
}

const std::vector<int> kHook{0, 4, 7, 5, 4, 2}, kOther{0, 1, 3, 1, 8, 7};

// Three songs with a version and one without; the joins declare step, dominant and same.
void storeAlbum(Song& song) {
    auto svc = song.service();
    ws::AlbumService albums(svc);
    album::Album a;
    a.title = "Stage";
    a.bible.keys = {"C major", "D major", "E major"};
    for (const auto& [id, key] : {std::pair<const char*, const char*>{"one", "C major"}, {"two", "D major"}, {"three", "E major"}, {"four", "C major"}}) {
        album::Track t;
        t.id = id;
        t.title = std::string("Song ") + id;
        t.key = key;
        t.tempo = 100;
        a.tracks.push_back(t);
    }
    std::string token = albums.commit(a, "", "planned", ws::Actor::user()).value().token();
    const std::vector<Composition> songs{songOf("Song one", 0, 100, kHook), songOf("Song two", 2, 140, kHook), songOf("Another title", 4, 100, kOther)};
    for (std::size_t i = 0; i < songs.size(); ++i) {
        const auto added = albums.addTrack(token, a.tracks[i], ws::envelopeFromScore(songs[i]).value(), "song", ws::Actor::user());
        EXPECT(added.ok(), "a song is added" + (added.ok() ? std::string() : ": " + added.error().message));
        if (!added.ok()) return;
        token = added->album.token();
    }
    album::Album planned = albums.head().value()->album;
    planned.relations = album::RelationPlan{};
    planned.relations->pairs.resize(3);
    planned.relations->pairs[0].key = "step";
    planned.relations->pairs[1].key = "dominant";
    planned.relations->pairs[2].key = "same";
    EXPECT(albums.commit(planned, token, "relations", ws::Actor::user()).ok(), "the relations are stored");
}

// The paths of a value: "a.b", "list[].c". Leaves and the objects and lists on the way.
void collect(const Json& j, const std::string& path, std::set<std::string>& leaves, std::set<std::string>& all) {
    all.insert(path);
    if (j.isObject()) {
        for (const auto& [name, value] : j.asObject()) collect(value, path.empty() ? name : path + "." + name, leaves, all);
    } else if (j.isArray()) {
        for (const Json& x : j.asArray()) collect(x, path + "[]", leaves, all);
    } else {
        leaves.insert(path);
    }
}

// Empty when `help` has a line for every field of `record` and for nothing else, else the first field that differs.
std::string helpDefect(const std::string& help, const Json& record) {
    std::set<std::string> leaves, all, shown;
    collect(record, "", leaves, all);
    std::istringstream in(help.substr(std::min(help.size(), help.find("Fields of the record"))));
    std::string line, meaning;
    std::getline(in, line);
    while (std::getline(in, line) && std::getline(in, meaning)) {
        if (meaning.find_first_not_of(' ') == std::string::npos) return line + " has no meaning";
        shown.insert(line.substr(2));
    }
    for (const auto& f : leaves)
        if (!shown.count(f)) return f + " is not in the help";
    for (const auto& f : shown)
        if (!all.count(f)) return f + " is not in the record";
    return "";
}

void record(const fs::path& dir) {
    Song song(songOf("Main", 0, 120, kHook));
    EXPECT(song.studio({"album", "stage"}).error() == "ws.album.none", "no album, no record");
    storeAlbum(song);
    if (failures) return;
    const std::size_t versions = song.versions(), events = song.events();

    freshFolder(dir);
    const std::string first = (dir / "one.json").generic_string(), second = (dir / "two.json").generic_string();
    Answer r = song.studio({"album", "stage", "--out", first, "--dry-run"});
    EXPECT(r.code == 0 && !fs::exists(first), "a trial run writes nothing: " + r.text());
    r = song.studio({"album", "stage", "--out", first});
    EXPECT(r.code == 0 && r.result()["output"]["written"].asBool(), "written: " + r.text());
    EXPECT(song.studio({"album", "stage", "--out", second}).code == 0 && readFile(first) == readFile(second), "the same bytes twice");
    EXPECT(song.studio({"album", "stage", "--out", first}).error() == "studio.output.exists", "an existing file stays");
    const auto read = album::readStageRecord(readFile(first));
    EXPECT(read.ok(), "the file is read back" + (read.ok() ? std::string() : ": " + read.error().message));
    if (!read.ok()) return;
    EXPECT(album::stageRecordText(read.value()) == readFile(first) && read->version == 3 && read->binarySha256.size() == 64, "one canonical text, with the program's sha256");
    EXPECT(read->albumRevision == r.result()["album"]["token"].asString() && r.result()["album"]["number"].asInt() == 5, "the newest revision");
    EXPECT(Json::parse(readFile(first)).value() == r.result()["record"], "the answer shows the same record");

    // Hooks: the copy is a whole tone higher and faster and has the same fingerprint; the third song has another hook.
    const auto& songs = read->songs;
    EXPECT(songs.size() == 4 && songs[0].realised && songs[0].realised->hooks.size() == 1 && songs[0].realised->hooks[0].size() == 64, "one hook in the first song");
    EXPECT(songs[1].realised->hooks == songs[0].realised->hooks, "the same hook in another key and tempo");
    EXPECT(songs[2].realised->hooks.size() == 1 && songs[2].realised->hooks != songs[0].realised->hooks, "another hook in the third song");
    EXPECT(songs[2].title == "Song three" && songs[2].realised->title == "Another title" && !songs[3].realised, "titles; the fourth song is missing");

    // C to D is a step, D to E is no dominant, the last song is missing.
    const auto key = [&](std::size_t i) { return album::seamKeyOutcome(read.value(), i); };
    EXPECT(key(0) == "holds" && key(1) == "violated" && key(2) == "missing", "key results: " + key(0) + " " + key(1) + " " + key(2));

    // The revision before the relations were declared.
    std::string older;
    {
        auto svc = song.service();
        older = ws::AlbumService(svc).history().value()[3].token();
    }
    r = song.studio({"album", "stage", "--album", older});
    EXPECT(r.code == 0 && r.result()["record"]["album_revision"].asString() == older && r.result()["album"]["number"].asInt() == 4, "a named revision: " + r.text());
    EXPECT(r.result()["record"]["seams"].asArray()[0]["key_outcome"].asString() == "undeclared", "without a relation nothing is judged");
    EXPECT(song.studio({"album", "stage", "--album", "a9-0000"}).code != 0, "an unknown revision is refused");
    EXPECT(song.versions() == versions && song.events() == events, "the project is unchanged");
}

struct Run {
    int code = -1, opened = 0;
    std::string out, err;
};
Run run(std::vector<std::string> args) {
    Run r;
    st::Host host;
    host.program = "midigenesis_ws";
    host.openProject = [&r](const std::string&, bool, bool) -> Result<st::ProjectAccess> {
        ++r.opened;
        return Result<st::ProjectAccess>::fail("ws.store.open", "not a project");
    };
    args.insert(args.begin(), {"studio", "album", "stage"});
    std::ostringstream out, err;
    std::istringstream in;
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    return r;
}

// A record that fills every field.
Json fullRecord() {
    album::Album a;
    a.title = "Full";
    a.bible.keys = {"C major"};
    a.bible.motifs = {{"FIGURE", "MOTIF C4 E4 G4 F4 E4 D4; RHYTHM 1/8 1/8 1/8 1/8 1/8 1/8"}};
    a.bible.palette = {{"lead", 0}};
    for (const char* id : {"one", "two", "three"}) {
        album::Track t;
        t.id = id;
        t.title = id;
        t.key = "C major";
        a.tracks.push_back(t);
    }
    Composition c = songOf("one", 0, 120, kHook);
    const Composition other = songOf("one", 0, 120, kOther);
    // On a track of its own: on one line, the notes across the joins of the figures would be stated twice as well.
    addTrack(c, "Second", TrackRole::Lead);
    for (Note n : other.tracks[0].notes) {
        n.id = c.allocateId();
        c.tracks[1].notes.push_back(n);
    }
    const std::vector<const Composition*> scores{&c, &c, nullptr};
    auto r = album::buildStageRecord(a, "a1-test", std::string(64, 'b'), scores);
    EXPECT(r.ok(), "the full record is built" + (r.ok() ? std::string() : ": " + r.error().message));
    if (!r.ok()) return Json();
    EXPECT(album::addStageFacts(r.value(), a, scores).ok(), "with the facts of version 2");
    // MG-4117: and the song versions of version 3 (one from an earlier bible).
    const std::vector<album::SongSource> sources{{std::string("rev_one"), std::string(64, 'e')}, {std::string("rev_two"), std::nullopt}, {}};
    EXPECT(album::addStageVersions(r.value(), sources, "a2-head").ok(), "with the song versions of version 3");
    EXPECT(r->songs[0].realised->hooks.size() == 1, "a figure of an album motif is no hook: " + std::to_string(r->songs[0].realised->hooks.size()));
    return Json::parse(album::stageRecordText(r.value())).value();
}

void help() {
    const Run h = run({"--help"});
    const Json full = fullRecord();
    EXPECT(h.code == 0 && h.opened == 0 && h.out.find("--out FILE") != std::string::npos, "the help opens nothing");
    EXPECT(helpDefect(h.out, full).empty(), "help and record agree: " + helpDefect(h.out, full));
    // Planted: each line in turn is missing; a line without a field.
    for (const auto& f : album::stageRecordFields()) {
        const std::string line = "  " + f.path + "\n      " + f.meaning + "\n";
        std::string without = h.out;
        const auto at = without.find(line);
        EXPECT(at != std::string::npos, "the help shows " + f.path);
        if (at == std::string::npos) continue;
        without.erase(at, line.size());
        const bool container = f.path == "bible" || f.path == "songs[].realised";
        if (!container) EXPECT(helpDefect(without, full) == f.path + " is not in the help", "a missing line is noticed: " + f.path);
    }
    EXPECT(helpDefect(h.out + "  quality\n      how good it is\n", full) == "quality is not in the record", "a line without a field is noticed");
    const Run catalog = run({"--help", "--json"});
    for (const auto& f : album::stageRecordFields()) EXPECT(catalog.out.find(f.meaning) != std::string::npos, "the catalogue explains " + f.path);
}

void holdout(const fs::path& dir) {
    const std::string sealed = std::string("r6-") + "holdout", backup = std::string("MidiGenesis-") + "holdout-backup";
    const std::string upper = std::string("R6-") + "HOLDOUT";
    for (const std::string& path : {"C:/made-up/out/" + sealed, "C:/made-up/out/" + sealed + "/album", "out/" + sealed + "/album", "./x/../out/" + sealed + "/a",
                                    "C:\\made-up\\out\\" + sealed + "\\album", "C:/made-up/OUT/" + upper + "/album", "C:/made-up/" + backup + "/album"}) {
        const Run project = run({"--project", path});
        EXPECT(project.code == 7 && project.opened == 0 && project.err.find("studio.refused.holdout_path") != std::string::npos, "project refused, unopened: " + path + " " + project.err);
        const Run input = run({"--input", path + "/song.mgl"});
        EXPECT(input.code == 7 && input.err.find("studio.refused.holdout_path") != std::string::npos, "song refused: " + path + " " + input.err);
        const Run out = run({"--project", "p", "--out", path + "/record.json"});
        EXPECT(out.code == 7 && out.opened == 0 && out.err.find("studio.refused.holdout_path") != std::string::npos, "output refused, unopened: " + path + " " + out.err);
    }
    const Run plain = run({"--project", (dir / "holdout-notes").generic_string()});
    EXPECT(plain.opened == 1 && plain.err.find("holdout_path") == std::string::npos, "another folder is opened as usual: " + plain.err);
}

}  // namespace

MG_TEST_MAIN_ARGS(album_stage_command_check, int argc, char** argv) {
    if (argc != 3 || std::string(argv[1]) != "command") {
        std::printf("usage: album_stage_command_check command DIR\n");
        return 2;
    }
    try {
        record(argv[2]);
        help();
        holdout(argv[2]);
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("album_stage_command_check", "command");
}
