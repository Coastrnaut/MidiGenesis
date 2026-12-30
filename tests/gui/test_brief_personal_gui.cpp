// MG-3450 (test_brief_personal_gui): personal details in the Brief window's sentence, offscreen, through a recording mock
// transport (never a real model; nothing leaves the process). Keep sends the prepared text byte for byte and covers the
// Write of the same sentence; Sanitise sends only placeholder changes and shows them; Edit and Cancel send nothing and
// keep the sentence; a clean sentence asks nothing; the default question box has its accessible name, Cancel as the
// default and the Escape answer. The status line never holds the words found. All details are made up.
#include "mg_test_main.h"
#include <QApplication>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QtTest>

#include <utility>

#include "brief_editor.h"
#include "midigenesis/ai/brief.h"
#include "midigenesis/ai/brief_personal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
namespace pd = mg::ai::personal;

namespace {
const QString kPlanted = QStringLiteral("a funk song at 104 BPM for my sister Maren Holloway, who is recovering from chemotherapy");
const QString kClean = QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break");

class Recording : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Recording mock"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest& req) override {
        texts.push_back(req.text);
        VerbSendResult r;
        if (!answer.empty()) {  // MG-5360: one scripted answer, then recorded only
            r.ok = true;
            r.reply = std::exchange(answer, {});
            return r;
        }
        r.failureCode = "test.recorded";
        r.failureText = "recorded only";
        return r;
    }
    void cancel() override {}
    std::vector<std::string> texts;
    std::string answer;
};

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Song() { svc.emplace(ws::WorkspaceService::create(store, "Personal details window").take()); }
};

bool noWords(const QString& status) {
    return !status.contains("Maren") && !status.contains("Holloway") && !status.contains("chemotherapy");
}

// MG-5360: a brief as an AI could answer it: the sentence is clean unless a case changes it.
ai::brief::Brief aiBrief(const QString& sentence) {
    auto b = ai::brief::localBrief(sentence.toStdString()).take();
    b.intent = "Funk with a long horn break";
    return b;
}
const std::string kDetail = "for my sister Maren Holloway";
const std::string kCleanDetail = "for my sister [a name]";
// One planted detail in one free text of the brief.
struct FreeText {
    const char* name;
    std::string& (*of)(ai::brief::Brief&);
};
const FreeText kFreeTexts[] = {{"intent", [](ai::brief::Brief& b) -> std::string& { return b.intent; }},
                               {"tuning", [](ai::brief::Brief& b) -> std::string& { return b.tuning; }},
                               {"feel", [](ai::brief::Brief& b) -> std::string& { return b.feel; }},
                               {"section", [](ai::brief::Brief& b) -> std::string& { return b.sections.back().name; }},
                               {"role", [](ai::brief::Brief& b) -> std::string& { return b.lanes.back().role; }},
                               {"earlier brief", [](ai::brief::Brief& b) -> std::string& { return b.parent; }}};
}  // namespace

class TestBriefPersonalGui : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { verbTransportSourceSlot() = nullptr; }

    void keepSendsAsWrittenAndCoversWrite() {
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<Recording>();
        panel.setTransport(t);
        int asked = 0;
        QString shown;
        panel.setPersonalChoice([&](const QString& q) {
            ++asked;
            shown = q;
            return pd::Choice::Keep;
        });
        panel.setSentence(kPlanted);
        QVERIFY(panel.prepareAiBrief());
        QCOMPARE(asked, 1);
        QVERIFY(shown.contains("Maren Holloway") && shown.contains("[a name]") && shown.contains("chemotherapy") &&
                shown.contains("[a health detail]") && shown.contains("can miss a detail"));
        const std::string expected = ai::brief::interpreterText(kPlanted.toStdString());
        QCOMPARE(panel.outboundText().toStdString(), expected);
        QVERIFY(noWords(panel.statusText()));
        (void)panel.confirmSend();
        QCOMPARE(t->texts.size(), std::size_t(1));
        QCOMPARE(t->texts[0], expected);
    }

    void keepCoversTheWriteOfTheSameSentence() {
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<Recording>();
        panel.setTransport(t);
        int asked = 0;
        panel.setPersonalChoice([&](const QString&) {
            ++asked;
            return pd::Choice::Keep;
        });
        panel.setSentence(kPlanted);
        QVERIFY(panel.localBrief());
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(panel.write());  // the same open run: the Keep covers this sentence
        QCOMPARE(asked, 1);
        const QString writer = panel.outboundText();
        QVERIFY(writer.contains("Maren Holloway"));
        (void)panel.confirmSend();
        QCOMPARE(t->texts.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(t->texts[0]), writer);
    }

    void sanitiseReplacesOnlyTheFlaggedWords() {
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<Recording>();
        panel.setTransport(t);
        panel.setPersonalChoice([](const QString&) { return pd::Choice::Sanitise; });
        panel.setSentence(kPlanted);
        QVERIFY(panel.prepareAiBrief());
        const std::string original = kPlanted.toStdString();
        const std::string clean = pd::sanitise(original, pd::scan(original));
        QCOMPARE(clean, std::string("a funk song at 104 BPM for my sister [a name], who is recovering from [a health detail]"));
        QCOMPARE(panel.outboundText().toStdString(), ai::brief::interpreterText(clean));
        (void)panel.confirmSend();
        QCOMPARE(t->texts.size(), std::size_t(1));
        QCOMPARE(t->texts[0], ai::brief::interpreterText(clean));
    }

    void editAndCancelSendNothing() {
        for (pd::Choice c : {pd::Choice::Edit, pd::Choice::Cancel}) {
            Song s;
            ProofEPanel panel(*s.svc);
            auto t = std::make_shared<Recording>();
            panel.setTransport(t);
            panel.setPersonalChoice([c](const QString&) { return c; });
            panel.setSentence(kPlanted);
            QVERIFY(!panel.prepareAiBrief());
            QVERIFY(panel.outboundText().isEmpty());
            QVERIFY(!panel.confirmSend());
            QVERIFY(t->texts.empty());
            QVERIFY(panel.statusText().contains("Nothing was sent"));
            QVERIFY(noWords(panel.statusText()));
            // The sentence is unchanged: a Keep now sends it as written.
            panel.setPersonalChoice([](const QString&) { return pd::Choice::Keep; });
            QVERIFY(panel.prepareAiBrief());
            QCOMPARE(panel.outboundText().toStdString(), ai::brief::interpreterText(kPlanted.toStdString()));
        }
    }

    void cleanSentenceAsksNothing() {
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<Recording>();
        panel.setTransport(t);
        int asked = 0;
        panel.setPersonalChoice([&](const QString&) {
            ++asked;
            return pd::Choice::Cancel;
        });
        panel.setSentence(kClean);
        QVERIFY(panel.prepareAiBrief());
        QCOMPARE(asked, 0);
        QVERIFY(!panel.statusText().contains("personal"));
        (void)panel.confirmSend();
        QCOMPARE(t->texts.size(), std::size_t(1));
    }

    void defaultBoxCancelsOnEscape() {
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<Recording>();
        panel.setTransport(t);
        panel.setSentence(kPlanted);
        bool seen = false;
        QTimer::singleShot(100, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            seen = box->accessibleName() == QStringLiteral("Personal details in the brief") && box->defaultButton() &&
                   box->defaultButton()->text() == QStringLiteral("Cancel") && box->escapeButton() == box->defaultButton() &&
                   box->buttons().size() == 4;
            QTest::keyClick(box, Qt::Key_Escape);
        });
        QVERIFY(!panel.prepareAiBrief());
        QVERIFY(seen);
        QVERIFY(t->texts.empty());
    }

    // MG-3450 FR-004: Sanitise puts the cleaned sentence in the box; Edit goes to the box with the sentence as it was.
    void sanitiseAndEditShowInTheBox() {
        const std::string original = kPlanted.toStdString();
        const QString clean = QString::fromStdString(pd::sanitise(original, pd::scan(original)));
        Song s;
        ProofEPanel panel(*s.svc);
        panel.setTransport(std::make_shared<Recording>());
        panel.show();
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        auto* box = panel.findChild<QPlainTextEdit*>("proofESentence");
        auto* outbound = panel.findChild<QPlainTextEdit*>("proofEOutbound");
        QVERIFY(box && outbound);
        panel.setSentence(kPlanted);
        outbound->setFocus();
        QVERIFY(!box->hasFocus());
        panel.setPersonalChoice([](const QString&) { return pd::Choice::Edit; });
        QVERIFY(!panel.prepareAiBrief());
        QVERIFY(box->hasFocus());
        QCOMPARE(box->toPlainText(), kPlanted);
        panel.setPersonalChoice([](const QString&) { return pd::Choice::Sanitise; });
        QVERIFY(panel.prepareAiBrief());
        QCOMPARE(box->toPlainText(), clean);
    }

    // MG-3450 FR-004: the writer request takes the cleaned sentence too, in the text shown, in the brief and in the send.
    void sanitiseBeforeWrite() {
        const std::string original = kPlanted.toStdString();
        const std::string clean = pd::sanitise(original, pd::scan(original));
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<Recording>();
        panel.setTransport(t);
        int asked = 0;
        panel.setPersonalChoice([&asked](const QString&) {
            ++asked;
            return pd::Choice::Sanitise;
        });
        panel.setSentence(kPlanted);
        QVERIFY(panel.localBrief());
        QVERIFY(panel.write());
        QCOMPARE(asked, 1);
        QCOMPARE(panel.editor()->brief().sentence, clean);
        QCOMPARE(panel.editor()->brief().intent, ai::brief::localBrief(clean).value().intent);  // MG-5360
        const QString writer = panel.outboundText();
        QVERIFY(writer.contains("[a name]") && writer.contains("[a health detail]"));
        QVERIFY(noWords(writer));
        QVERIFY(panel.write());  // MG-5360: the cleaned brief brings no second question and the same request
        QCOMPARE(asked, 1);
        QCOMPARE(panel.outboundText(), writer);
        (void)panel.confirmSend();
        QCOMPARE(t->texts.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(t->texts[0]), writer);
    }

    // MG-5360 FR-001 to FR-006: a detail that stands only in one other free text brings the question once; Cancel prepares
    // nothing, Keep sends the brief as written, Sanitise replaces the flagged words there and nothing else.
    void questionLooksAtEveryText() {
        for (const FreeText& f : kFreeTexts) {
            for (pd::Choice c : {pd::Choice::Cancel, pd::Choice::Keep, pd::Choice::Sanitise}) {
                Song s;
                ProofEPanel panel(*s.svc);
                auto t = std::make_shared<Recording>();
                panel.setTransport(t);
                int asked = 0;
                QString shown;
                panel.setPersonalChoice([&](const QString& q) {
                    ++asked;
                    shown = q;
                    return c;
                });
                auto planted = aiBrief(kClean), clean = planted;
                f.of(planted) = kDetail;
                f.of(clean) = kCleanDetail;
                panel.editor()->setBrief(planted);
                QCOMPARE(panel.write(), c != pd::Choice::Cancel);
                QVERIFY2(asked == 1, f.name);
                QVERIFY2(shown.count("Maren Holloway") == 1, f.name);
                QVERIFY(noWords(panel.statusText()));
                QVERIFY(t->texts.empty());
                if (c == pd::Choice::Cancel) {
                    QVERIFY(panel.outboundText().isEmpty());
                    QCOMPARE(ai::brief::briefHash(panel.editor()->brief()), ai::brief::briefHash(planted));
                    continue;
                }
                const auto& expected = c == pd::Choice::Keep ? planted : clean;
                QCOMPARE(ai::brief::briefJson(panel.editor()->brief()), ai::brief::briefJson(expected));
                QVERIFY(panel.outboundText().contains(QString::fromStdString(ai::brief::writerBriefBlock(expected))));
                QVERIFY2(noWords(panel.outboundText()) == (c == pd::Choice::Sanitise), f.name);
                QVERIFY(panel.write());
                QVERIFY2(asked == 1, f.name);
                const QString writer = panel.outboundText();
                (void)panel.confirmSend();
                QCOMPARE(t->texts.size(), std::size_t(1));
                QCOMPARE(QString::fromStdString(t->texts[0]), writer);
            }
        }
    }

    // MG-5360 FR-002, FR-004: an AI's brief that repeats the details, also a name without a cue word and a part of a name.
    void sanitiseReachesEveryText() {
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<Recording>();
        panel.setTransport(t);
        QString shown;
        panel.setPersonalChoice([&](const QString& q) {
            shown = q;
            return pd::Choice::Sanitise;
        });
        auto b = aiBrief(kPlanted);
        b.intent = "Song for Maren Holloway after chemotherapy";
        b.sections.front().name = "Maren's intro";
        b.feel = "warm, as Holloway likes it";
        b.lanes.front().role = "voice of Maren";
        b.tuning = "standard (chemotherapy)";
        panel.editor()->setBrief(b);
        QVERIFY(panel.write());
        QCOMPARE(shown.count("chemotherapy"), 1);
        const auto got = panel.editor()->brief();
        QCOMPARE(got.intent, std::string("Song for [a name] after [a health detail]"));
        QCOMPARE(got.sections.front().name, std::string("[a name]'s intro"));
        QCOMPARE(got.feel, std::string("warm, as [a name] likes it"));
        QCOMPARE(got.lanes.front().role, std::string("voice of [a name]"));
        QCOMPARE(got.tuning, std::string("standard ([a health detail])"));
        QVERIFY(noWords(panel.outboundText()));
        (void)panel.confirmSend();
        QCOMPARE(t->texts.size(), std::size_t(1));
        QVERIFY(noWords(QString::fromStdString(t->texts[0])));
    }

    // MG-5360 SC-001 on the way over the AI: Sanitise at the AI brief also replaces the name where it stands again without a
    // cue word, so neither the AI brief's request nor the writer request holds it, and Write has nothing left to ask.
    void sanitiseAtTheAiBriefTakesRepeats() {
        const QString sentence = QStringLiteral("a funk song at 104 BPM for my sister Maren Holloway, Maren loves horns, Holloway too");
        const std::string clean = "a funk song at 104 BPM for my sister [a name], [a name] loves horns, [a name] too";
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<Recording>();
        panel.setTransport(t);
        int asked = 0;
        panel.setPersonalChoice([&asked](const QString&) {
            ++asked;
            return pd::Choice::Sanitise;
        });
        panel.setSentence(sentence);
        QVERIFY(panel.prepareAiBrief());
        QCOMPARE(panel.outboundText().toStdString(), ai::brief::interpreterText(clean));
        QCOMPARE(panel.findChild<QPlainTextEdit*>("proofESentence")->toPlainText().toStdString(), clean);
        t->answer = ai::brief::briefJson(ai::brief::localBrief(clean).value());
        QVERIFY(panel.confirmSend());
        QCOMPARE(panel.editor()->brief().sentence, clean);
        QVERIFY(panel.write());
        QCOMPARE(asked, 1);
        QVERIFY(noWords(panel.outboundText()));
        (void)panel.confirmSend();
        QCOMPARE(t->texts.size(), std::size_t(2));
        for (const auto& text : t->texts) QVERIFY(noWords(QString::fromStdString(text)));
    }

    // MG-5360 FR-008: the sentence holds no detail. Edit goes to the section names when they hold all of them; for a text
    // without a field here it says how to go on. The brief stays as it is.
    void editNamesTheBrief() {
        Song s;
        ProofEPanel panel(*s.svc);
        panel.setTransport(std::make_shared<Recording>());
        panel.setPersonalChoice([](const QString&) { return pd::Choice::Edit; });
        panel.show();
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        auto* sections = panel.findChild<QLineEdit*>("briefSections");
        QVERIFY(sections);
        auto* sentence = panel.findChild<QPlainTextEdit*>("proofESentence");
        QVERIFY(sentence);
        for (const FreeText& f : kFreeTexts) {
            const bool section = f.name == std::string("section");
            auto b = aiBrief(kClean);
            f.of(b) = kDetail;
            panel.editor()->setBrief(b);
            (section ? static_cast<QWidget*>(sentence) : sections)->setFocus();
            QVERIFY(!panel.write());
            QCOMPARE(panel.statusText(),
                     section ? QStringLiteral("Nothing was sent. The details are in the section names, not in your sentence. Change them there, then "
                                              "press Write again (1 personal detail: name 1; edit).")
                             : QStringLiteral("Nothing was sent. The details are in a text of the brief that can't be changed here, not in your sentence. "
                                              "Press Write again and choose Sanitise, or press Brief for a new brief from your sentence (1 personal "
                                              "detail: name 1; edit)."));
            QVERIFY(panel.outboundText().isEmpty());
            QVERIFY(section ? sections->hasFocus() : sentence->hasFocus());
            QCOMPARE(ai::brief::briefHash(panel.editor()->brief()), ai::brief::briefHash(b));
        }
    }
};

MG_QTEST_MAIN(test_brief_personal_gui, TestBriefPersonalGui)
#include "test_brief_personal_gui.moc"
