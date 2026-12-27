// MG-3780 (MG-1696 AC-2, AC-4) in the Studio 2.0 shell, offscreen. AC-2: compose jobs that end with injected failure
// codes (one per class of the closed list, plus a code the studio has never seen) each show exactly one class and its
// advice in the status line and as a notice; the class texts differ. Nothing reaches a provider. AC-4: the Simple
// Compose page's adherence card lists exactly the items the real `midigenesis adherence <song> --prompt` CLI marks unmet
// for the same saved song and description, with the same requested and actual values.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QPlainTextEdit>
#include <QProcess>
#include <QSet>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>

#include "mainwindow.h"
#include "notification_area.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/generation_failure.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.autosaveDebounceMs = 0;
    return o;
}
bool waitFor(const std::function<bool()>& f, int ms = 60000) {
    QElapsedTimer t;
    t.start();
    while (!f()) {
        if (t.elapsed() > ms) return false;
        QTest::qWait(10);
    }
    return true;
}
// 120 BPM (the default tempo), declared C major, a C major line over 4 bars.
Composition cMajorSong() {
    Composition c;
    c.title = "Adherence";
    c.key = KeySignature{0, "major"};
    Track t;
    t.id = c.allocateId();
    t.name = "Piano";
    t.role = TrackRole::Piano;
    const int line[] = {60, 64, 67, 72, 65, 69, 72, 67, 71, 74, 79, 60, 64, 67, 60, 48};
    const Tick bar = c.timeMap.barToTick(1);
    for (int b = 0; b < 4; ++b)
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = b * bar + i * bar / 4;
            n.duration = bar / 4;
            n.pitch = line[(b * 4 + i) % 16];
            t.notes.push_back(n);
        }
    c.tracks.push_back(t);
    c.sections = {Section{"a", "verse", 0, 4}};
    return c;
}
std::string valueText(const Json& v) { return v.isString() ? v.asString() : v.isNull() ? std::string("none") : v.dump(); }
}  // namespace

class TestFailureClassCard : public QObject {
    Q_OBJECT
private slots:
    void failureClassAndAdvice();
    void adherenceCardEqualsCli();
    void adherenceCardReadsWholeWords();  // MG-4254
};

void TestFailureClassCard::failureClassAndAdvice() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    auto* hub = w.findChild<NotificationHub*>();
    QVERIFY(hub);
    // One code per class of the closed list, then a code never seen and an empty code.
    const std::vector<std::pair<std::string, std::string>> cases{
        {"provider.timeout", "provider"}, {"ai.verb.context_overflow", "too_long"}, {"plan.key", "brief"},
        {"harmony.infeasible", "brief"}, {"zz.never_seen_before", "generation"}, {"", "generation"}};
    QSet<QString> texts;
    for (const auto& [code, cls] : cases) {
        const int job = w.startComposeJob(QStringLiteral("Compose"), [code](JobContext) -> Result<Composition> {
            return Error{code, "injected failure for the test"};
        });
        QVERIFY(waitFor([&] { return w.jobs()->state(job) != QLatin1String("queued") && w.jobs()->state(job) != QLatin1String("running"); }));
        QVERIFY(waitFor([&] { return w.lastGenerationFailure() == QString::fromStdString(cls); }));
        const auto f = shell::classifyGenerationFailure(code);
        QCOMPARE(QString::fromStdString(f.id), QString::fromStdString(cls));
        const QString text = QString::fromStdString(shell::generationFailureText(f));
        QCOMPARE(w.statusText(), QStringLiteral("Compose failed - ") + text);
        QVERIFY2(hub->center().find("status:" + text.toStdString()), qPrintable(text));
        // exactly one class: no other class label appears in the status line
        int labels = 0;
        for (const auto& c : shell::generationFailureClasses())
            if (w.statusText().contains(QString::fromStdString(c.label))) ++labels;
        QCOMPARE(labels, 1);
        QVERIFY(f.advice == "retry" || f.advice == "shorten" || f.advice == "fix");
        texts.insert(text);
    }
    QCOMPARE(texts.size(), 4);  // four classes, four different texts
    // a successful job clears the class
    const int ok = w.startComposeJob(QStringLiteral("Compose"), [](JobContext) -> Result<Composition> { return cMajorSong(); });
    QVERIFY(waitFor([&] { return w.jobs()->state(ok) == QLatin1String("done"); }));
    QVERIFY(waitFor([&] { return w.lastGenerationFailure().isEmpty(); }));
}

void TestFailureClassCard::adherenceCardEqualsCli() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    auto* prompt = w.findChild<QPlainTextEdit*>(QStringLiteral("simplePrompt"));
    auto* card = w.findChild<QLabel*>(QStringLiteral("simpleAdherenceCard"));
    QVERIFY(prompt && card);
    QCOMPARE(card->accessibleDescription(), QStringLiteral("Adherence card"));
    const QString description = QStringLiteral("fast song in F# minor at 170 BPM");
    prompt->setPlainText(description);
    QVERIFY(card->isHidden());  // the song is empty
    const Composition song = cMajorSong();
    w.document()->setComposition(song, "seed");
    QTRY_VERIFY(!card->isHidden());

    // The CLI on the same song and description.
    const QString path = d.filePath("song.mgproj");
    QVERIFY(saveProject(path.toStdString(), song).ok());
    QProcess p;
    p.start(QStringLiteral(MG_CLI_EXE), {QStringLiteral("adherence"), path, QStringLiteral("--prompt"), description});
    QVERIFY(p.waitForFinished(120000));
    QCOMPARE(p.exitCode(), 0);
    const QByteArray out = p.readAllStandardOutput();
    auto doc = Json::parse(std::string_view(out.constData(), static_cast<std::size_t>(out.size())));
    QVERIFY(doc.ok());
    QStringList expect;
    int checked = 0;
    for (const char* section : {"prompt", "structure"}) {
        if (!doc.value().contains(section)) continue;
        for (const Json& it : doc.value()[section]["items"].asArray()) {
            ++checked;
            if (it["satisfied"].asBool()) continue;
            expect << QString::fromStdString(it["constraint"].asString() + ": asked " + valueText(it["requested"]) + ", got " +
                                             valueText(it["actual"]) + (it["hard"].asBool() ? " (hard)" : ""));
        }
    }
    QVERIFY2(expect.size() >= 2, qPrintable(QString::fromUtf8(out)));  // tempo and key are missed
    QStringList lines = card->text().split(QLatin1Char('\n'));
    QCOMPARE(lines.takeFirst(), QStringLiteral("Not met in this song (%1 of %2 checked items)").arg(expect.size()).arg(checked));
    QCOMPARE(lines, expect);  // the same unmet items, values and order as the CLI; no met item

    prompt->clear();
    QTRY_VERIFY(card->isHidden());  // empty description
}

// MG-4254 (US1 scenario 4): a description typed now is read as a new brief is planned, with whole words: "jazz in C sharp
// minor" asks for no arpeggio part ("arp" inside "sharp" was read before), and the card still lists what the CLI's
// `adherence --prompt` marks unmet. Made-up description, stand-in song.
void TestFailureClassCard::adherenceCardReadsWholeWords() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    auto* prompt = w.findChild<QPlainTextEdit*>(QStringLiteral("simplePrompt"));
    auto* card = w.findChild<QLabel*>(QStringLiteral("simpleAdherenceCard"));
    QVERIFY(prompt && card);
    const QString description = QStringLiteral("jazz in C sharp minor");
    prompt->setPlainText(description);
    const Composition song = cMajorSong();
    w.document()->setComposition(song, "seed");
    QTRY_VERIFY(!card->isHidden());
    QVERIFY2(!card->text().contains(QStringLiteral("instrument:arpeggio")), qPrintable(card->text()));
    const QString path = d.filePath("song.mgproj");
    QVERIFY(saveProject(path.toStdString(), song).ok());
    QProcess p;
    p.start(QStringLiteral(MG_CLI_EXE), {QStringLiteral("adherence"), path, QStringLiteral("--prompt"), description});
    QVERIFY(p.waitForFinished(120000));
    QCOMPARE(p.exitCode(), 0);
    const QByteArray out = p.readAllStandardOutput();
    auto doc = Json::parse(std::string_view(out.constData(), static_cast<std::size_t>(out.size())));
    QVERIFY(doc.ok());
    QCOMPARE(doc.value()["prompt"]["reading"].asInt(), 3);
    QStringList expect;
    for (const Json& it : doc.value()["prompt"]["items"].asArray())
        if (!it["satisfied"].asBool())
            expect << QString::fromStdString(it["constraint"].asString() + ": asked " + valueText(it["requested"]) + ", got " +
                                             valueText(it["actual"]) + (it["hard"].asBool() ? " (hard)" : ""));
    QStringList lines = card->text().split(QLatin1Char('\n'));
    lines.takeFirst();
    QCOMPARE(lines, expect);  // the same unmet items as the CLI
}

MG_QTEST_MAIN(test_failure_class_card, TestFailureClassCard)
#include "test_failure_class_card.moc"
