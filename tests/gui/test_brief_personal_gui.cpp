// MG-3450 (test_brief_personal_gui): personal details in the Brief window's sentence, offscreen, through a recording mock
// transport (never a real model; nothing leaves the process). Keep sends the prepared text byte for byte and covers the
// Write of the same sentence; Sanitise sends only placeholder changes and shows them; Edit and Cancel send nothing and
// keep the sentence; a clean sentence asks nothing; the default question box has its accessible name, Cancel as the
// default and the Escape answer. The status line never holds the words found. All details are made up.
#include "mg_test_main.h"
#include <QApplication>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QtTest>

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
        r.failureCode = "test.recorded";
        r.failureText = "recorded only";
        return r;
    }
    void cancel() override {}
    std::vector<std::string> texts;
};

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Song() { svc.emplace(ws::WorkspaceService::create(store, "Personal details window").take()); }
};

bool noWords(const QString& status) {
    return !status.contains("Maren") && !status.contains("Holloway") && !status.contains("chemotherapy");
}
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
};

MG_QTEST_MAIN(test_brief_personal_gui, TestBriefPersonalGui)
#include "test_brief_personal_gui.moc"
