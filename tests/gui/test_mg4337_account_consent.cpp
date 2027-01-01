// MG-4337 (specs/4337-mg-4337-api-consent-names-the-account): the song's consent for the AI verbs over the Claude API belongs to one
// account and key. The person sends from the panel, answers the program's own question, and changes the account in the AI
// settings, the Models panel, the Provider studio and the key file. One named test per slot, backlog.mg_4337.* in tests/qt/CMakeLists.txt.
// The accounts and keys are invented; a MOCK behind the real chain notes whose key each request carries. Nothing is sent.
#include "mg_test_main.h"

#include <QApplication>
#include <QComboBox>
#include <QDirIterator>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QTimer>
#include <QtTest>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

#include "../support/studio_accounts.h"
#include "ai_answer_box.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "ai_verb_panel.h"
#include "ai_verb_transport.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/workspace/consent_withdrawals.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
const QString kStoredName = QStringLiteral("Windows Credential Manager key");
const QString kChanged = QStringLiteral("the Claude account changed; nothing was sent; prepare the change again");

QByteArray bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QString keyFileText(const QString& name, const QString& owner) { return name + "\n" + keyOf(owner) + "\n"; }

// The stored key is another one from a certain reading on, as when it is replaced while a request is being prepared.
class ChangingStore : public AccountStore {
public:
    std::optional<QString> read(const QString& t) const override {
        const auto key = AccountStore::read(t);
        if (left == 0 && key) return keyOf(kPasted);
        if (left > 0) --left;
        return key;
    }
    mutable std::atomic<int> left{-1};  // -1: it doesn't change
};

// The window, and the person who answers the question for a song.
struct Person {
    StudioWindow s;
    Start start;
    StudioAiConnection* conn = nullptr;
    ws::MemoryWorkspaceStore songs;
    std::optional<ws::WorkspaceService> song;
    std::unique_ptr<AiVerbPanel> panel;
    QTimer answers;
    QStringList questions, said;
    bool yes = true;
    std::function<void()> whileAsked;  // once, while the question is open

    Person() {
        song.emplace(ws::WorkspaceService::create(songs, "account").take());
        QObject::connect(&answers, &QTimer::timeout, &answers, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            if (!box->text().startsWith("Allow the Claude API for the song ")) {  // another message of the window: closed, and seen in a failure
                said << "another box: " + box->text();
                box->reject();
                return;
            }
            questions << box->text();
            if (const auto f = std::exchange(whileAsked, {})) f();
            box->button(yes ? QMessageBox::Yes : QMessageBox::No)->click();
        });
        answers.start(20);
    }
    ~Person() { closeWindow(); }

    void open(const QString& chosen, KeyFile file = KeyFile::TwoAccounts) {
        start.file = file;
        start.chosen = chosen;
        start.paidAddress = true;
        start.maxCost = 5.0;
        s.open(start);
        if (QTest::currentTestFailed()) return;
        conn = findStudioAiConnection(s.w.get());
        QVERIFY(conn);
    }
    void closeWindow() {
        panel.reset();
        conn = nullptr;
        if (s.w) s.w->close();
        s.w.reset();
    }
    QString prepare() {
        if (const QString why = conn->buildVerbApiRoute(); !why.isEmpty()) return why;
        const auto way = currentVerbTransport();
        if (!way) return QStringLiteral("no way to send");
        panel = std::make_unique<AiVerbPanel>(*song, "main");
        panel->answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
        panel->setTransport(way);
        panel->setVerb(ai::verbs::Verb::Create);
        panel->setSentence("a funk song at 100 BPM");
        return panel->prepare() ? QString() : panel->statusText();
    }
    // Presses Send. Gives whose key went out, "nobody" when nothing was sent.
    QString pressSend() {
        const int before = s.requests.count();
        (void)panel->confirmSend();
        if (!QTest::qWaitFor([this] { return !panel->busy(); }, 20000)) return QStringLiteral("still running");
        said << panel->statusText();
        const QStringList after = s.requests.list();
        return after.size() == before ? QStringLiteral("nobody") : after.size() == before + 1 ? after.last() : QStringLiteral("sent twice");
    }
    QString send() {
        const QString why = prepare();
        return why.isEmpty() ? pressSend() : why;
    }
    QStringList consentFiles() const {
        QStringList out;
        for (QDirIterator it(s.d.filePath("claude-api"), {"consent.json"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) out << it.next();
        return out;
    }
    QByteArray consent() const { return consentFiles().size() == 1 ? bytesOf(consentFiles()[0]) : QByteArray(); }
    // Every record that a request leaves: the calls and the amounts put aside for them (FR-007: calls, costs and rights; rights are
    // consent()). The verbs' outcomes.jsonl is not one of them: a refused press writes its one outcome there since MG-4133, with no call.
    QByteArray records() const {
        QStringList files;
        for (QDirIterator it(s.d.filePath("claude-api"), {"calls.jsonl", "budget-journal.jsonl"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();)
            files << it.next();
        files.sort();
        QByteArray all;
        for (const QString& f : files) all += f.toUtf8() + "\n" + bytesOf(f);
        return all;
    }
    bool loadKeyFile(const QString& name, const QString& text) {
        QFile f(s.d.filePath(name));
        if (!f.open(QIODevice::WriteOnly) || f.write(text.toLatin1()) != text.size()) return false;
        f.close();
        return s.w->models()->loadKeyFile(f.fileName());
    }
    // The five ways to change the account.
    bool change(const QString& way) {
        if (way == "replace key") {
            auto* wiring = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring");
            if (!wiring) return false;
            wiring->setDetectRunner([](const qt::LocalDetectOptions&, const std::atomic<bool>&) { return qt::LocalDetectResult{}; });
            AiSettingsPage* page = wiring->openAiSettings();
            page->findChild<QLineEdit*>("aiKeyInput")->setText(keyOf(kPasted));
            page->findChild<QPushButton*>("aiKeyReplace")->click();
            return page->findChild<QLabel*>("aiKeyStatus")->text().contains("from now on");
        }
        if (way == "models panel") return s.w->models()->switchAccount(kBob);
        if (way == "provider studio") {
            auto* list = s.w->providerStudio()->findChild<QComboBox*>("studioAccounts");
            const int row = list->findData(kBob);
            if (row < 0) return false;
            list->setCurrentIndex(row);
            s.w->providerStudio()->findChild<QPushButton*>("studioSwitchAccount")->click();
            return s.w->models()->providerSettings().selectedAccount == kBob;
        }
        if (way == "other key file") return loadKeyFile("employer.txt", keyFileText(kBob, kBob));
        return loadKeyFile("my-accounts.txt", keyFileText(kAna, kPasted));  // a new key for the same address
    }
};

// The whole question, with the name in its place. The test has its own copy of the words.
bool isQuestionFor(const QString& text, const QString& name) {
    return QRegularExpression("^Allow the Claude API for the song \"[^\"]+\"\\?\n\nModel: claude-test-model\nKey: " + QRegularExpression::escape(name) +
                              "\nCost limit: 5\\.0000 USD\nWorst case of this request: 0\\.\\d{4} USD\n\nEach request is shown before it is sent\\. "
                              "Nothing is sent again by itself\\. A song with a part marked private is never sent\\.$")
        .match(text)
        .hasMatch();
}
}  // namespace

class TestMg4337AccountConsent : public QObject {
    Q_OBJECT
private slots:
    void init() { ws::ConsentWithdrawals::forgetAllForTest(); }
    void anotherAccountAsks_data();
    void anotherAccountAsks();
    void changedWhileAsked();
    void changedDuringTheSend();
    void questionNamesTheAccount_data();
    void questionNamesTheAccount();
    void noKeyAndNoNameStored();
    void sameAccountNotAsked();
};

// US1, FR-003, SC-001: after each way to change the account the question comes before anything is sent.
void TestMg4337AccountConsent::anotherAccountAsks_data() {
    QTest::addColumn<QString>("payer");
    QTest::addColumn<QString>("name");
    QTest::newRow("replace key") << kPasted << kStoredName;
    QTest::newRow("models panel") << kBob << kBob;
    QTest::newRow("provider studio") << kBob << kBob;
    QTest::newRow("other key file") << kBob << kBob;
    QTest::newRow("new key for the same address") << kPasted << kAna;
}
void TestMg4337AccountConsent::anotherAccountAsks() {
    QFETCH(QString, payer);
    QFETCH(QString, name);
    Person p;
    p.open(QString());  // the first account of the key file: Ana
    if (QTest::currentTestFailed()) return;
    QCOMPARE(p.send(), kAna);
    QCOMPARE(p.questions.size(), 1);
    QCOMPARE(p.send(), kAna);
    QCOMPARE(p.questions.size(), 1);
    const QByteArray first = p.consent(), records = p.records();
    QVERIFY(!first.isEmpty());

    QVERIFY(p.change(QString::fromLatin1(QTest::currentDataTag())));
    p.yes = false;
    int sentWhileAsked = -1;
    p.whileAsked = [&] { sentWhileAsked = p.s.requests.count(); };
    QCOMPARE(p.send(), QStringLiteral("nobody"));
    QCOMPARE(sentWhileAsked, 2);
    QCOMPARE(p.questions.size(), 2);
    QVERIFY2(isQuestionFor(p.questions.last(), name), qPrintable(p.questions.last()));
    QCOMPARE(p.consent(), first);  // the yes for the first account stays
    QCOMPARE(p.records(), records);

    p.yes = true;
    QCOMPARE(p.send(), payer);
    QCOMPARE(p.questions.size(), 3);
    QCOMPARE(p.send(), payer);
    QCOMPARE(p.questions.size(), 3);
}

// US1, FR-005: the account changes while the question is open. The yes counts for the account that was named, and nothing is sent.
void TestMg4337AccountConsent::changedWhileAsked() {
    Person p;
    p.open(kAna);
    if (QTest::currentTestFailed()) return;
    const QByteArray records = p.records();
    p.whileAsked = [&] { (void)p.s.w->models()->switchAccount(kBob); };
    QCOMPARE(p.send(), QStringLiteral("nobody"));
    QCOMPARE(p.questions.size(), 1);
    QVERIFY2(isQuestionFor(p.questions[0], kAna), qPrintable(p.questions[0]));
    QVERIFY2(p.said.last().contains(kChanged), qPrintable(p.said.last()));
    QCOMPARE(p.records(), records);

    p.yes = false;
    QCOMPARE(p.send(), QStringLiteral("nobody"));  // no yes for the second account came out of it
    QCOMPARE(p.questions.size(), 2);
    QVERIFY(p.s.w->models()->switchAccount(kAna));
    QCOMPARE(p.send(), kAna);
    QCOMPARE(p.questions.size(), 2);

    // Prepared with the first account, sent with the second: the question names the one that would pay now.
    QCOMPARE(p.prepare(), QString());
    QVERIFY(p.s.w->models()->switchAccount(kBob));
    QCOMPARE(p.pressSend(), QStringLiteral("nobody"));
    QCOMPARE(p.questions.size(), 3);
    QVERIFY2(isQuestionFor(p.questions.last(), kBob), qPrintable(p.questions.last()));
}

// US1, FR-005: the stored key is replaced at any moment of a send. The key that goes out is the one that has the consent, or none goes.
void TestMg4337AccountConsent::changedDuringTheSend() {
    Person p;
    auto store = std::make_shared<ChangingStore>();
    p.s.keys = store;
    p.open(kCredentialManager);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(p.send(), kStored);
    p.yes = false;
    int sent = 0, refused = 0;
    for (int readings = 0; readings < 12; ++readings) {
        QCOMPARE(p.prepare(), QString());
        const QByteArray records = p.records();
        const auto asked = p.questions.size();
        store->left = readings;
        const QString payer = p.pressSend();
        store->left = -1;
        QVERIFY2(payer == kStored || payer == QStringLiteral("nobody"), qPrintable(QString("changed after %1 readings, paid by %2").arg(readings).arg(payer)));
        if (payer == kStored) {
            ++sent;
            continue;
        }
        QCOMPARE(p.records(), records);
        if (p.questions.size() > asked) continue;  // changed before the check: the question came
        ++refused;
        QVERIFY2(p.said.last().contains(kChanged), qPrintable(p.said.last()));
    }
    QVERIFY2(sent > 0 && refused > 0, qPrintable(QString("sent %1, refused %2").arg(sent).arg(refused)));
}

// US2, FR-001, FR-002, SC-002: the name that the window shows. Every other word is that of today.
void TestMg4337AccountConsent::questionNamesTheAccount_data() {
    QTest::addColumn<QString>("chosen");
    QTest::addColumn<QString>("name");
    QTest::newRow("first account of the key file") << kAna << kAna;
    QTest::newRow("second account of the key file") << kBob << kBob;
    QTest::newRow("stored key") << kCredentialManager << kStoredName;
}
void TestMg4337AccountConsent::questionNamesTheAccount() {
    QFETCH(QString, chosen);
    QFETCH(QString, name);
    Person p;
    p.open(chosen);
    if (QTest::currentTestFailed()) return;
    p.yes = false;
    QCOMPARE(p.send(), QStringLiteral("nobody"));
    QCOMPARE(p.questions.size(), 1);
    QVERIFY2(isQuestionFor(p.questions[0], name), qPrintable(p.questions[0]));
    auto* list = p.s.w->providerStudio()->findChild<QComboBox*>("studioAccounts");
    p.s.w->providerStudio()->refresh();
    QVERIFY2(list->currentText().startsWith(name), qPrintable(list->currentText()));  // the same name as in the window's list
    QVERIFY(currentVerbTransport()->label().contains("(key studio)"));
}

// US2, FR-006, FR-007, SC-004: no file of the AI verbs and no message holds a key or an account's name.
void TestMg4337AccountConsent::noKeyAndNoNameStored() {
    Person p;
    p.open(kAna);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(p.send(), kAna);
    for (const QString& who : {kBob, kCredentialManager}) {
        QVERIFY(p.s.w->models()->switchAccount(who));
        QCOMPARE(p.send(), who == kBob ? kBob : kStored);
        const auto consent = Json::parse(p.consent().toStdString());
        QVERIFY(consent.ok());
        QCOMPARE(int(consent.value()["account_salt"].asString().size()), 32);
        QCOMPARE(int(consent.value()["account_sha256"].asString().size()), 64);
        QCOMPARE(QString::fromStdString(consent.value()["key_label"].asString()), QStringLiteral("studio"));
    }
    p.whileAsked = [&] { (void)p.s.w->models()->switchAccount(kBob); };
    QVERIFY(p.s.w->models()->switchAccount(kAna));
    QCOMPARE(p.send(), QStringLiteral("nobody"));
    QCOMPARE(p.questions.size(), 4);
    for (const QString& text : p.said + p.questions) QVERIFY2(!text.contains("sk-ant"), "a key is shown");
    for (const QString& text : p.said) QVERIFY2(!text.contains(kAna) && !text.contains(kBob) && !text.contains(kStoredName), qPrintable(text));
    p.closeWindow();

    int files = 0;
    for (QDirIterator it(p.s.d.path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) {
        const QString path = it.next();
        if (path == p.s.keyFile()) continue;  // the person's own file
        const QByteArray text = bytesOf(path);
        ++files;
        for (const QByteArray& form : {QByteArray("sk-ant-api03-"), QString("sk-ant-api03-").toUtf8().toBase64().left(16)})
            QVERIFY2(!text.contains(form), qPrintable("a key is in " + path));
        if (path == p.s.ini()) continue;  // the chosen account is a setting, as before
        for (const QString& name : {kAna, kBob, kStoredName}) QVERIFY2(!text.contains(name.toUtf8()), qPrintable("an account's name is in " + path));
    }
    QVERIFY(files > 3);
}

// US3, FR-004, FR-009, SC-003: the same account is not asked twice, and the cost limit counts for all accounts together.
void TestMg4337AccountConsent::sameAccountNotAsked() {
    Person p;
    p.open(kAna);
    if (QTest::currentTestFailed()) return;
    for (int i = 0; i < 3; ++i) QCOMPARE(p.send(), kAna);
    p.closeWindow();
    ws::ConsentWithdrawals::forgetAllForTest();  // as after a restart: only what is stored is left
    p.open(kAna);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(p.send(), kAna);
    QVERIFY(p.s.w->models()->switchAccount(kBob));
    QVERIFY(p.s.w->models()->switchAccount(kAna));
    QCOMPARE(p.send(), kAna);
    QCOMPARE(p.questions.size(), 1);

    // Ana's five requests cost 0.030 USD. With room for one more request and 0.015 USD, Bob's is refused; with 0.060 USD it goes.
    const auto worst = QRegularExpression("Worst case of this request: (0\\.\\d{4}) USD").match(p.questions[0]);
    QVERIFY2(worst.hasMatch(), qPrintable(p.questions[0]));
    QVERIFY(p.s.w->models()->switchAccount(kBob));
    p.start.maxCost = worst.captured(1).toDouble() + 0.015;
    p.s.setLimits(p.start);
    QCOMPARE(p.send(), QStringLiteral("nobody"));
    p.start.maxCost = worst.captured(1).toDouble() + 0.060;
    p.s.setLimits(p.start);
    QCOMPARE(p.send(), kBob);
}

MG_QTEST_MAIN(test_mg4337_account_consent, TestMg4337AccountConsent)
#include "test_mg4337_account_consent.moc"
