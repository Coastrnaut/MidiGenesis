// MG-447 brief panel (offscreen, real SQLite workspace in a temporary folder): spoken names on every control; typing
// and field edits never emit planRequested and never touch the transport counters (no request on typing); edits only
// mark the workspace draft dirty; Plan song stores the brief first - the slot receiving planRequested re-reads the
// workspace and finds the identical text and hash; invalid fields, the legacy (no workspace) document and a read-only
// second instance refuse with nothing emitted; the brief is restored after reopening the workspace.
#include "mg_test_main.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTextCursor>
#include <QtTest>

#include "accessible_naming.h"
#include "brief_panel.h"
#include "document.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::gui;

namespace {
template <class T>
T* child(QWidget& w, const char* name) {
    T* c = w.findChild<T*>(QString::fromLatin1(name));
    if (!c) qFatal("missing child %s", name);
    return c;
}
bool sameCounters(const mg::qt::TransportCounters& a, const mg::qt::TransportCounters& b) {
    return a.attempts == b.attempts && a.hostLookups == b.hostLookups && a.networkObjects == b.networkObjects;
}
std::optional<std::string> storedBrief(StudioDocument& doc) {
    auto d = ws::latestDrafts(*doc.workspaceService(), doc.bridge()->branch());
    if (!d.ok()) return std::nullopt;
    return d.value().get(composer::kBriefDraftKey);
}
}  // namespace

class TestBriefPanel : public QObject {
    Q_OBJECT
private slots:
    void namesAndKeyboard() {
        StudioDocument doc;
        BriefPanel panel(&doc);
        panel.show();
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        for (QWidget* w : panel.findChildren<QWidget*>()) {
            if (qobject_cast<QPlainTextEdit*>(w) || qobject_cast<QLineEdit*>(w) || qobject_cast<QComboBox*>(w) ||
                qobject_cast<QAbstractSpinBox*>(w) || qobject_cast<QPushButton*>(w)) {
                if (qobject_cast<QLineEdit*>(w) && qobject_cast<QAbstractSpinBox*>(w->parentWidget())) continue;
                if (qobject_cast<QLineEdit*>(w) && qobject_cast<QComboBox*>(w->parentWidget())) continue;
                QVERIFY2(w->focusPolicy() & Qt::TabFocus, qPrintable(w->objectName()));
            }
        }
    }

    void typingSendsNothing() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "Brief").ok());
        BriefPanel panel(&doc);
        panel.show();
        int emitted = 0;
        connect(&panel, &BriefPanel::planRequested, this, [&](const composer::BriefTicket&) { ++emitted; });
        const auto counters = mg::qt::transportCounters();
        auto* prompt = child<QPlainTextEdit>(panel, "briefPrompt");
        prompt->setFocus();
        QTest::keyClicks(prompt, QString(200, QLatin1Char('a')) + " slow warm ballad");
        auto* mood = child<QLineEdit>(panel, "briefMood");
        QTest::keyClicks(mood, "hopeful");
        child<QDoubleSpinBox>(panel, "briefTempo")->setValue(72);
        child<QComboBox>(panel, "briefGenre")->setCurrentIndex(1);
        child<QSpinBox>(panel, "briefMeterNumerator")->setValue(6);
        child<QComboBox>(panel, "briefMeterDenominator")->setCurrentText("8");
        child<QDoubleSpinBox>(panel, "briefSeconds")->setValue(180);
        auto* instruments = child<QPlainTextEdit>(panel, "briefInstruments");
        QTest::keyClicks(instruments, "piano");
        QTest::keyClick(instruments, Qt::Key_Return);
        QTest::keyClicks(instruments, "strings");
        QTest::keyClicks(child<QPlainTextEdit>(panel, "briefConstraints"), "no drums in the intro");
        QCOMPARE(emitted, 0);
        QVERIFY(sameCounters(counters, mg::qt::transportCounters()));
        // the edit is a dirty draft, not yet stored by typing
        QVERIFY(doc.draft(composer::kBriefDraftKey).has_value());
        QVERIFY(doc.checkpointView() && doc.checkpointView()->dirty);
        const auto b = panel.brief();
        QCOMPARE(QString::fromStdString(composer::canonicalBriefText(b)), *doc.draft(composer::kBriefDraftKey));
        QVERIFY(b.tempo && *b.tempo == 72.0);
        QVERIFY(b.meter && b.meter->numerator == 6 && b.meter->denominator == 8);
        QCOMPARE(int(b.instruments.size()), 2);
    }

    void planStoresFirst() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "Brief").ok());
        BriefPanel panel(&doc);
        composer::SongBrief b;
        b.prompt = "A slow, warm piano ballad";
        b.genre = "ambient";
        b.tempo = 70;
        b.instruments = {"piano"};
        panel.setBrief(b);
        int emitted = 0;
        bool storedAtReceipt = false;
        connect(&panel, &BriefPanel::planRequested, this, [&](const composer::BriefTicket& t) {
            ++emitted;
            const auto s = storedBrief(doc);
            storedAtReceipt = s && *s == t.text && sha256Hex(*s) == t.hash;
        });
        const auto counters = mg::qt::transportCounters();
        QTest::mouseClick(child<QPushButton>(panel, "briefPlan"), Qt::LeftButton);
        QCOMPARE(emitted, 1);
        QVERIFY(storedAtReceipt);
        QVERIFY(sameCounters(counters, mg::qt::transportCounters()));
        // busy: the action is disabled, no second ticket
        panel.setDispatchBusy(true);
        QVERIFY(!child<QPushButton>(panel, "briefPlan")->isEnabled());
        QVERIFY(!panel.planSong());
        QCOMPARE(emitted, 1);
        panel.setDispatchBusy(false);
        // invalid tempo: refused, nothing emitted, issue shown
        child<QDoubleSpinBox>(panel, "briefTempo")->setValue(10);
        QVERIFY(panel.issueCount() > 0);
        QVERIFY(!panel.planSong());
        QCOMPARE(emitted, 1);
        QVERIFY(panel.statusText().contains("nothing was started"));
    }

    void legacyAndReadOnlyRefuse() {
        {
            StudioDocument legacy;
            BriefPanel panel(&legacy);
            composer::SongBrief b;
            b.prompt = "ballad";
            panel.setBrief(b);
            int emitted = 0;
            connect(&panel, &BriefPanel::planRequested, this, [&](const composer::BriefTicket&) { ++emitted; });
            QVERIFY(!panel.planSong());
            QCOMPARE(emitted, 0);
            QVERIFY(panel.statusText().contains("workspace"));
            composer::SongBrief imitation;
            imitation.prompt = "make it sound like a famous band";
            panel.setBrief(imitation);
            QCOMPARE(panel.issueCount(), 1);  // flagged while editing, text kept as typed
            QCOMPARE(panel.brief().prompt, imitation.prompt);
        }
        QTemporaryDir dir;
        StudioDocument writer;
        QVERIFY(writer.attachWorkspace(dir.path(), "Brief").ok());
        StudioDocument reader;
        QVERIFY(reader.attachWorkspace(dir.path(), "Brief").ok());
        QVERIFY(reader.bridge()->readOnly());
        BriefPanel panel(&reader);
        composer::SongBrief b;
        b.prompt = "ballad";
        panel.setBrief(b);
        int emitted = 0;
        connect(&panel, &BriefPanel::planRequested, this, [&](const composer::BriefTicket&) { ++emitted; });
        QVERIFY(!panel.planSong());
        QCOMPARE(emitted, 0);
        QVERIFY(panel.statusText().contains("not saved"));
    }

    // MG-3948 FR-006: a newly typed text whose readings differ is marked; an opened stored brief keeps its bytes until
    // its text is changed (compared as the widget shows it, with Windows line ends in the stored text).
    void readingMark() {
        StudioDocument doc;
        {
            BriefPanel panel(&doc);
            QTest::keyClicks(child<QPlainTextEdit>(panel, "briefPrompt"), "jazz in C sharp minor");
            QVERIFY(panel.brief().reading == 3);
        }
        {
            BriefPanel panel(&doc);
            QTest::keyClicks(child<QPlainTextEdit>(panel, "briefPrompt"), "jazz in D minor");
            QVERIFY(!panel.brief().reading);  // both readings agree: no mark, the bytes of today
        }
        composer::SongBrief stored;
        stored.prompt = "jazz in C sharp minor\r\nwith a long intro";
        BriefPanel panel(&doc);
        panel.setBrief(stored);
        QVERIFY(!panel.brief().reading);  // opened, not changed: still the earlier reading
        auto* prompt = child<QPlainTextEdit>(panel, "briefPrompt");
        prompt->moveCursor(QTextCursor::End);
        QTest::keyClicks(prompt, " and an outro");
        QVERIFY(panel.brief().reading == 3);  // changed: read as a new request
        composer::SongBrief marked = stored;
        marked.reading = 2;  // the mark of MG-3948 stays as it was stored
        panel.setBrief(marked);
        QVERIFY(panel.brief().reading == 2);  // a marked brief keeps its mark
    }

    // MG-4136, the reader's finding of 22 December: a brief saved with the length field set is marked when its text states a
    // length; reopened and with the field cleared, the plan takes the text's length instead of ignoring it without a word.
    void lengthFieldMark() {
        StudioDocument doc;
        composer::SongBrief saved;
        {
            BriefPanel panel(&doc);
            QTest::keyClicks(child<QPlainTextEdit>(panel, "briefPrompt"), "a calm piano piece, 32 bars");
            child<QDoubleSpinBox>(panel, "briefSeconds")->setValue(60);
            saved = panel.brief();
        }
        QVERIFY(saved.reading == 3);
        QVERIFY(saved.durationSeconds && *saved.durationSeconds == 60);
        BriefPanel reopened(&doc);
        reopened.setBrief(saved);
        child<QDoubleSpinBox>(reopened, "briefSeconds")->setValue(0);
        const composer::SongBrief cleared = reopened.brief();
        QVERIFY(cleared.reading == 3);
        QVERIFY(!cleared.durationSeconds);
        int bars = 0;
        for (const auto& s : composer::planDraftFromBrief(cleared).sections) bars += s.bars;
        QCOMPARE(bars, 32);
    }

    // MG-4134, MG-4136 (the second reader's finding of 22 December): the studio window shows the notes of the text, the
    // default length kept and a refused part, without counting them as issues.
    void textNotesShown() {
        StudioDocument doc;
        {
            BriefPanel panel(&doc);
            QTest::keyClicks(child<QPlainTextEdit>(panel, "briefPrompt"), "Intro: 8 bars, verse: 16 bars");
            const QString shown = child<QLabel>(panel, "briefIssues")->text();
            QVERIFY2(shown.contains(QStringLiteral("Note: the plan keeps the default length, as the text gives no length for the whole song: "
                                                   "\"8 bars\" (a part of the song), \"16 bars\" (a part of the song)")),
                     qPrintable(shown));
            QCOMPARE(panel.issueCount(), 0);
        }
        BriefPanel panel(&doc);
        QTest::keyClicks(child<QPlainTextEdit>(panel, "briefPrompt"), "lo-fi beat without drums, not 140 bpm, 90 bpm");
        const QString shown = child<QLabel>(panel, "briefIssues")->text();
        QVERIFY2(shown.contains(QStringLiteral("Note: \"without drums\" is not understood")), qPrintable(shown));
        QVERIFY2(shown.contains(QStringLiteral("Note: \"not 140 bpm\" is refused, so it is not the tempo")), qPrintable(shown));
        QCOMPARE(panel.issueCount(), 0);
        // MG-3952 (FR-004): an impossible metre is named once, in the whole sentence; a real one is not.
        const QString metreLine = QStringLiteral("Note: metre 0/4 in the text is not used: a metre has 1 to 32 beats");
        BriefPanel metre(&doc);
        QTest::keyClicks(child<QPlainTextEdit>(metre, "briefPrompt"), "a song in 0/4");
        const QString said = child<QLabel>(metre, "briefIssues")->text();
        QVERIFY2(said.split('\n').count(metreLine) == 1 && said.count("0/4") == 1, qPrintable(said));
        QCOMPARE(metre.issueCount(), 0);
        child<QPlainTextEdit>(metre, "briefPrompt")->clear();
        QTest::keyClicks(child<QPlainTextEdit>(metre, "briefPrompt"), "a song in 3/4 with 1/16 hats");
        QVERIFY2(!child<QLabel>(metre, "briefIssues")->text().contains(QStringLiteral("is not used")), qPrintable(child<QLabel>(metre, "briefIssues")->text()));
    }

    // MG-4135 US1/US3: the brief's genre list is "Not set" and then every style of the program's list, in its order; a
    // chosen style that was refused before ("rock") is the brief's genre and has no issue. The planted list (today's ten
    // presets) does not match.
    void genreList() {
        StudioDocument doc;
        BriefPanel panel(&doc);
        auto* genre = child<QComboBox>(panel, "briefGenre");
        const auto sameAs = [&](const std::vector<std::string>& ids) {
            if (genre->count() != static_cast<int>(ids.size()) + 1 || !genre->itemData(0).toString().isEmpty()) return false;
            for (std::size_t i = 0; i < ids.size(); ++i)
                if (genre->itemData(static_cast<int>(i) + 1).toString().toStdString() != ids[i]) return false;
            return true;
        };
        QVERIFY(sameAs(gen::genreProfileIds()));
        QCOMPARE(genre->count(), 60);
        std::vector<std::string> ten;
        for (const auto& p : gen::genrePresets()) ten.push_back(p.id);
        QVERIFY(!sameAs(ten));  // the planted fault: today's list of ten
        genre->setCurrentIndex(genre->findData(QStringLiteral("rock")));
        QCOMPARE(genre->currentText(), QStringLiteral("Rock"));
        const auto b = panel.brief();
        QVERIFY(b.genre && *b.genre == "rock");
        QVERIFY(composer::briefIssues(b).empty());
        composer::SongBrief stored;
        stored.prompt = "a short song";
        stored.genre = "rock";
        panel.setBrief(stored);
        QCOMPARE(genre->currentData().toString(), QStringLiteral("rock"));
    }

    void reopenRestores() {
        QTemporaryDir dir;
        composer::SongBrief b;
        b.prompt = "Bright synth pop with a long build";
        b.genre = "ambient";
        b.mood = "bright";
        b.tempo = 118;
        b.meter = composer::Meter{4, 4};
        b.durationSeconds = 200;
        b.instruments = {"synth", "bass", "drums"};
        b.constraints = {"no vocals"};
        {
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dir.path(), "Brief").ok());
            BriefPanel panel(&doc);
            panel.setBrief(b);
            QVERIFY(doc.checkpointStage().ok());  // what the periodic checkpoint does after 10 s
        }
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "Brief").ok());
        BriefPanel panel(&doc);
        QVERIFY(panel.brief() == b);
        QCOMPARE(child<QDoubleSpinBox>(panel, "briefTempo")->value(), 118.0);
    }
    // MG-4498: a text with something that looks like an API key isn't kept; what was kept before stays.
    void pastedKeyIsNotStored() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "Brief").ok());
        BriefPanel panel(&doc);
        auto* prompt = child<QPlainTextEdit>(panel, "briefPrompt");
        prompt->setPlainText(QStringLiteral("a slow evening song"));
        QVERIFY(doc.checkpointStage().ok());
        QVERIFY(storedBrief(doc).value_or("").find("a slow evening song") != std::string::npos);
        prompt->setPlainText(QStringLiteral("a slow evening song sk-ant-fake0123456789"));  // made up
        QVERIFY(doc.checkpointStage().ok());
        const std::string kept = storedBrief(doc).value_or("");
        QVERIFY2(kept.find("sk-ant") == std::string::npos, kept.c_str());
        QVERIFY(kept.find("a slow evening song") != std::string::npos);
        const auto* issues = child<QLabel>(panel, "briefIssues");
        QVERIFY2(issues->text().contains(QStringLiteral("cannot be kept")), qPrintable(issues->text()));
        QVERIFY(!issues->text().contains(QStringLiteral("sk-ant")));  // the message doesn't repeat it
        QVERIFY(prompt->toPlainText().endsWith(QStringLiteral("sk-ant-fake0123456789")));  // the field stays as typed
        // without the key the brief is kept again, and the notice goes
        prompt->setPlainText(QStringLiteral("a slow evening song in autumn"));
        QVERIFY(!issues->text().contains(QStringLiteral("cannot be kept")));
        QVERIFY(doc.checkpointStage().ok());
        QVERIFY(storedBrief(doc).value_or("").find("in autumn") != std::string::npos);
        // the other text fields too, and a description over the size limit, which has another message
        const QString key = QStringLiteral("sk-ant-fake0123456789");
        const std::string before = storedBrief(doc).value_or("");
        auto refused = [&] { return issues->text().contains(QStringLiteral("cannot be kept")) && doc.checkpointStage().ok() && storedBrief(doc).value_or("") == before; };
        child<QLineEdit>(panel, "briefMood")->setText(key);
        QVERIFY(refused());
        child<QLineEdit>(panel, "briefMood")->clear();
        for (const char* field : {"briefInstruments", "briefConstraints"}) {
            child<QPlainTextEdit>(panel, field)->setPlainText(key);
            QVERIFY2(refused(), field);
            child<QPlainTextEdit>(panel, field)->clear();
        }
        prompt->setPlainText(QStringLiteral("a slow song") + key);  // pasted directly behind a word
        QVERIFY(refused());
        prompt->setPlainText(QStringLiteral("in the style of ") + key);  // the line about an artist would repeat it
        QVERIFY(refused());
        QVERIFY2(!issues->text().contains(key), qPrintable(issues->text()));
        prompt->setPlainText(QString(20000, QLatin1Char('a')) + QLatin1Char(' ') + key);
        QVERIFY(refused());
    }
};

MG_QTEST_MAIN(test_brief_panel, TestBriefPanel)
#include "test_brief_panel.moc"
