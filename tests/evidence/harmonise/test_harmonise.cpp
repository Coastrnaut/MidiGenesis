// MG-1510: evidence.harmonise_families and evidence.harmonise_one_family_refused. Plants an eight-bar melody in C major
// and runs `mg_evidence harmonise-compare` on it. Usage: mg_evidence_harmonise_test CASE WORK-FOLDER
#include "cli.h"
#include "files.h"

#include "midigenesis/midi/smf.h"

#include <iostream>
#include <set>
#include <string>
#include <vector>

using namespace mgevidence;

namespace {

int failures = 0;

void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

std::vector<mg::Note> melodyNotes() {
    // Quarter notes; -1 is a pause. The last bar is one long tonic.
    const int bars[8][4] = {{60, 64, 67, 64}, {62, 65, 69, 65}, {67, 71, 74, 71}, {72, -1, 67, 64},
                            {69, 72, 76, 72}, {65, 69, 72, 69}, {67, 65, 62, 59}, {60, 60, 60, 60}};
    std::vector<mg::Note> notes;
    for (int bar = 0; bar < 8; ++bar)
        for (int beat = 0; beat < 4; ++beat) {
            if (bars[bar][beat] < 0) continue;
            mg::Note n;
            n.start = (bar * 4 + beat) * 480;
            n.duration = 480;
            n.pitch = bars[bar][beat];
            n.velocity = 70 + beat;
            notes.push_back(n);
        }
    return notes;
}

// The song of the tests; `drums` makes the track a drum track, `shift` moves the melody that many bars later.
fs::path plantSong(const fs::path& work, bool drums = false, int shift = 0) {
    mg::Composition song;
    mg::Track lead;
    lead.id = song.allocateId();
    lead.name = "Lead";
    lead.role = drums ? mg::TrackRole::Drums : mg::TrackRole::Lead;
    lead.channel = drums ? 9 : 0;
    for (mg::Note n : melodyNotes()) {
        n.id = song.allocateId();
        n.start += shift * 4 * 480;
        lead.notes.push_back(n);
    }
    song.tracks.push_back(lead);
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(song));
    fs::create_directories(work);
    const fs::path file = work / "melody.mid";
    writeBytes(file, std::string(bytes.begin(), bytes.end()));
    return file;
}

struct Run {
    int exit = 0;
    mg::Json document;
};
Run harmonise(const fs::path& song, const fs::path& out, const std::vector<std::string>& more) {
    std::vector<std::string> words = {"harmonise-compare", "--song", pathToUtf8(song), "--melody-track", "1", "--out", pathToUtf8(out)};
    words.insert(words.end(), more.begin(), more.end());
    words.push_back("--json");
    std::string text, error;
    Run run;
    run.exit = runCli(words, text, error);
    if (const auto document = mg::Json::parse(text); document.ok()) run.document = document.value();
    if (run.exit != 0) std::cout << "exit " << run.exit << ": " << text << error << "\n";
    return run;
}

// The melody of a written file: its first track with notes.
std::vector<mg::Note> melodyOf(const fs::path& file) {
    const std::string bytes = readBytes(file).value_or("");
    const auto smf = mg::midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!smf.ok()) return {};
    mg::midi::ImportReport report;
    const auto song = mg::midi::smfToComposition(smf.value(), report);
    if (!song.ok()) return {};
    for (const auto& track : song.value().tracks)
        if (!track.notes.empty()) return track.notes;
    return {};
}

bool sameNotes(const std::vector<mg::Note>& a, const std::vector<mg::Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].duration != b[i].duration || a[i].pitch != b[i].pitch || a[i].velocity != b[i].velocity)
            return false;
    return true;
}

void families(const fs::path& work) {
    const fs::path song = plantSong(work);
    const Run first = harmonise(song, work / "first", {"--seeds", "4"});
    check(first.exit == 0, "the comparison passes");
    const mg::Json& result = first.document["result"];
    check(result["bars"].asInt() == 8, "eight bars");
    std::set<std::string> withFile;
    for (const auto& row : result["methods"].asArray()) {
        const std::string id = row["id"].asString();
        check(row.contains("fit") != row.contains("refused"), id + " has a fit or a reason");
        if (row.contains("refused")) check(!row["refused"]["code"].asString().empty(), id + " names its reason");
        if (row.contains("fit")) {
            check(row["fit"].asDouble() >= 0.0 && row["fit"].asDouble() <= 1.0, id + " has a fit from 0 to 1");
            check(row["chords"].asArray().size() == 8, id + " lists the chords of eight bars");
        }
        if (!row.contains("file")) continue;
        withFile.insert(row["family"].asString());
        check(sameNotes(melodyOf(work / "first" / row["file"].asString()), melodyNotes()), id + " keeps the melody");
    }
    check(withFile.size() >= 2, "at least two families have a file");

    const Run second = harmonise(song, work / "second", {"--seeds", "4"});
    check(second.exit == 0, "the second run passes");
    for (const auto& entry : fs::directory_iterator(work / "first"))
        check(fileSha256(entry.path()) == fileSha256(work / "second" / entry.path().filename()), "the same bytes twice");
    check(harmonise(song, work / "first", {}).exit == 3, "a folder with files is not written to");
}

void oneFamilyRefused(const fs::path& work) {
    const fs::path song = plantSong(work);
    const Run named = harmonise(song, work / "named", {"--method", "hp_circle_of_fifths", "--method", "hp_descending_thirds"});
    check(named.exit == 7, "methods of one family are refused");
    check(named.document["error"]["code"].asString() == "evidence.harmonise.one_family", "with the right code");
    check(!fs::exists(work / "named"), "and nothing is written");
    // The second family is named, but its only method needs given chords and refuses: again one family is left.
    const Run left = harmonise(song, work / "left", {"--method", "tm_tonicization", "--method", "hp_modal_interchange"});
    check(left.exit == 7, "one family left over is refused");
    check(left.document["error"]["code"].asString() == "evidence.harmonise.one_family", "with the same code");
    check(!fs::exists(work / "left"), "and nothing is written either");
    check(harmonise(song, work / "unknown", {"--method", "no_such_method"}).exit == 2, "an unknown method is an argument error");
    check(harmonise(song, work / "track", {"--melody-track", "2"}).exit == 2, "a missing track is an argument error");
    check(harmonise(plantSong(work / "drums", true), work / "d", {}).exit == 2, "a drum track is an argument error");
    check(harmonise(plantSong(work / "long", false, 60), work / "l", {}).exit == 2, "68 bars are an argument error");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const std::string name = argv[1];
    const fs::path work = pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(work, ec);
    if (name == "families") families(work);
    else if (name == "one_family_refused") oneFamilyRefused(work);
    else return 2;
    if (failures == 0) std::cout << "harmonise " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
