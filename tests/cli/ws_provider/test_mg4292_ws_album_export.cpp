// MG-4292: `midigenesis_ws album export` names each muted part of each track's song, as `studio album export` does
// (specs/4292-mg-4292-muted-part-named-everywhere). An album track is made from an MGL plan; the person mutes its BASS
// (track 2) on the track's branch.
//   text     `muted_part: one: track 2 'BASS' is muted in the song but is in the MIDI files with its N notes, so it plays
//            there` stands just before the "exported" line; `--json` has it in `muted_parts`;
//   files    01-*.mid is byte for byte the one written before the mute, and manifest.json names no muted part;
//   unmuted  before the mute there is no line and no field.
// Planted fault "silent": C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-ws-album-silent.patch makes it fail.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg;

namespace {

const char* kAlbum = R"({"schema": "mg.album/1", "title": "Muted album", "concept": "one track with a muted part",
 "bible": {"motifs": [], "harmonic_signature": "i-iv-V-i", "palette": [], "tempo_band": {"min": 60, "max": 140}, "keys": ["A minor"]},
 "tracks": [{"id": "one", "title": "Trio study", "key": "A minor", "tempo": 100, "energy": 0.5, "slot": "unassigned"}]})";

const char* kTrio = R"(MGL 1
COMPOSITION "Trio study"
TEMPO 100
KEY A_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | iv | V | i }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER A1..A2 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

struct Out {
    int code = -1;
    std::string out, err;
    std::string all() const { return "exit " + std::to_string(code) + ": " + out + err; }
};

Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

std::string write(QTemporaryDir& d, const QString& name, const char* text) {
    QFile f(d.filePath(name));
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write(text);
    return d.filePath(name).toStdString();
}

QByteArray slurp(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// The bytes of the one .mid file of an exported album folder; empty when there is not exactly one.
QByteArray onlyMidi(const QString& folder) {
    const QStringList files = QDir(folder).entryList({QStringLiteral("*.mid")}, QDir::Files);
    return files.size() == 1 ? slurp(folder + QLatin1Char('/') + files.front()) : QByteArray();
}

// Mutes BASS (track 2) on `branch`, as the person does in the studio; the number of its notes, or 0 when it failed.
std::size_t muteBass(const std::string& dir, const std::string& branch) {
    auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
    if (!store.ok()) return 0;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return 0;
    auto head = svc->snapshot(branch);
    if (!head.ok()) return 0;
    Composition edited = head->envelope.score;
    if (edited.tracks.size() < 2 || edited.tracks[1].name != "BASS") return 0;
    edited.tracks[1].muted = true;
    auto env = ws::applyManualEdit(head->envelope, edited, "mute BASS");
    if (!env.ok()) return 0;
    ws::ChangeRequest change;
    change.branch = branch;
    change.baseToken = head->token.str();
    change.proposed = env.value();
    change.reason = "mute BASS";
    if (!svc->commit(change, ws::hostActor(ws::Host::Cli)).ok()) return 0;
    return edited.tracks[1].notes.size();
}

}  // namespace

class TestMg4292WsAlbumExport : public QObject {
    Q_OBJECT
private slots:
    void namesTheMutedPart() {
        QTemporaryDir d;
        const std::string dir = d.filePath("album").toStdString();
        QCOMPARE(runWs({"create", dir, "--title", "Muted album"}).code, 0);
        const Out set = runWs({"album", "set", dir, "--file", write(d, "album.json", kAlbum), "--json"});
        QVERIFY2(set.code == 0, set.all().c_str());
        const auto answer = Json::parse(set.out);
        QVERIFY2(answer.ok(), set.out.c_str());
        const std::string token = answer.value()["revision"]["token"].asString();
        const Out add = runWs({"album", "add-track", dir, "--mgl", write(d, "trio.mgl", kTrio), "--id", "one", "--base", token});
        QVERIFY2(add.code == 0, add.all().c_str());

        const Out plain = runWs({"album", "export", dir, "--out", d.filePath("plain").toStdString()});
        QVERIFY2(plain.code == 0 && plain.out.find("muted") == std::string::npos, plain.all().c_str());
        const Out plainJson = runWs({"album", "export", dir, "--out", d.filePath("plain-json").toStdString(), "--json"});
        QVERIFY2(plainJson.code == 0 && plainJson.out.find("muted") == std::string::npos, plainJson.all().c_str());

        const std::size_t notes = muteBass(dir, "album-one");
        QVERIFY(notes > 1);
        const std::string line =
            "one: track 2 'BASS' is muted in the song but is in the MIDI files with its " + std::to_string(notes) + " notes, so it plays there";
        const Out text = runWs({"album", "export", dir, "--out", d.filePath("muted").toStdString()});
        QVERIFY2(text.code == 0 && text.out.find("muted_part: " + line + "\nexported 1 track(s)") == 0, text.all().c_str());
        const Out json = runWs({"album", "export", dir, "--out", d.filePath("muted-json").toStdString(), "--json"});
        const auto parsed = Json::parse(json.out);
        QVERIFY2(json.code == 0 && parsed.ok(), json.all().c_str());
        const Json& muted = parsed.value()["muted_parts"];
        QVERIFY2(muted.isArray() && muted.size() == 1 && muted.asArray().front().asString() == line, json.all().c_str());

        const QByteArray before = onlyMidi(d.filePath("plain"));
        QVERIFY(!before.isEmpty());
        QCOMPARE(onlyMidi(d.filePath("muted")), before);
        const QByteArray manifest = slurp(d.filePath("muted/manifest.json"));
        QVERIFY(!manifest.isEmpty() && !manifest.contains("is muted in the song"));
    }
};

MG_QTEST_GUILESS_MAIN(mg4292_ws_album_export, TestMg4292WsAlbumExport)
#include "test_mg4292_ws_album_export.moc"
