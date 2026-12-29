// MG-171 consent dialog: shows destination, data categories, model, limits and cost; nothing is granted without
// an explicit "Allow"; "Do not allow" is the default; every control is named for assistive technology.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QCryptographicHash>
#include <QRadioButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "connect_claude_dialog.h"
#include "consentdialog.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::qt;

namespace {
ConsentRequest sample() {
    ConsentRequest r;
    r.providerName = "claude@api.anthropic.com";
    r.destination = "https://api.anthropic.com:443";
    r.dataCategories = defaultDataCategories();
    r.model = "user-selected-model";
    r.maxOutputTokensPerRequest = 2048;
    r.maxRequestsPerSession = 20;
    r.costNote = "Billed per token by the provider to your account";
    return r;
}

// The words of the consent window in the order a person reads them.
QString windowWords(const ConsentRequest& r) {
    ConsentDialog d(r);
    QStringList words{d.windowTitle()};
    for (int i = 0; i < d.layout()->count(); ++i) {
        QWidget* w = d.layout()->itemAt(i)->widget();
        if (auto* l = qobject_cast<QLabel*>(w)) words << l->text();
        if (auto* b = qobject_cast<QAbstractButton*>(w)) words << b->text();
    }
    for (const char* name : {"consentDeny", "consentAllow"}) words << d.findChild<QPushButton*>(name)->text();
    return words.join('\n');
}

// The request as the studio makes it from the person's settings.
ConsentRequest requestFor(ProviderChoice provider, const QString& endpoint) {
    ProviderSettings p;
    p.provider = provider;
    if (provider == ProviderChoice::LocalCompatible) p.localEndpoint = endpoint;
    p.localModel = p.claudeModel = "the-model";
    p.limits.maxOutputTokens = 2048;
    p.limits.maxRequestsPerSession = 20;
    ConsentRequest r = consentRequestFor(p);
    if (!r.otherComputer) r.localServerLogNote.clear();  // depends on the server of this computer
    return r;
}

const QString kIntro = QStringLiteral(
    "Allow network use?\n"
    "MidiGenesis works offline. This action would send data to a model provider over the network. Nothing is sent unless you choose Allow.\n");
const QString kData = QStringLiteral(
    "Data sent: Your request text (prompt); A symbolic summary of the composition (sections, chords, notes; no audio); "
    "Names and schemas of the MidiGenesis tools the model may call");
const QString kLocalPlan = QStringLiteral(
    "; Also: the whole MGL plan as written, with its title, comments and track names (up to 48000 characters), and up to 12 measured "
    "facts about the song, each time you run \"studio critique s5a\" on the command line; your user and computer name, file paths, "
    "e-mail addresses and key-like secrets are replaced first (names under 3 characters and general account names such as root or "
    "user are kept); the command asks for up to 4096 output tokens each time, and the limits set in the studio window do not apply "
    "to it");
// MG-2528: a new tool of a role changes this text too.
const QString kPartsAndTools = QStringLiteral(
    "\nParts a request can have: instructions for the model; your messages and the model's earlier answers; the names and descriptions of "
    "tools; the model's tool calls and what the tools answer about the song; the limit of output tokens; a reasoning setting; the form or "
    "grammar the answer must have"
    "\nTools the model can be offered (many jobs offer none): "
    "arrangement.sections, arrangement.templates, arrangement.transition, chart.check, chart.format_preview, "
    "chart.from_score, chart.patch, chart.read, engines.search, evaluate.critique_support, generator.arpeggio, "
    "generator.bass, generator.chords, generator.describe, generator.drums, generator.melody, guide.read, harmony.cadence, "
    "harmony.modulation, harmony.progression, harmony.substitute, harmony.voicing, lane.info, melody.constrained, "
    "melody.counterpoint, melody.motif, melody.phrase, melody.vary, metrics.catalog, mgl.format, mgl.grammar, "
    "mgl.validate, rhythm.accent, rhythm.drums, rhythm.fill, rhythm.groove, rhythm.polyrhythm, song.check_draft, "
    "song.harmony, song.history, song.metrics, song.motifs, song.notes, song.plan, song.propose, song.propose_change, "
    "song.read, song.sections, song.summary");
const QString kLimits = QStringLiteral("\nA song with a part marked private is never sent.\nLimits: up to 2048 output tokens per request, 20 requests per song count\n");
const QString kChoices = QStringLiteral(
    "\nAllow for this session only\nAlways allow for this destination and model (you can revoke it later)\nDo not allow\nAllow");
}  // namespace

class TestConsentDialog : public QObject {
    Q_OBJECT
private slots:
    void showsEverythingAndDefaultsToDeny();
    void showsThePartsAndToolsOfARequest();
    void allowSessionAndPersistent();
    void denyGrantsNothing();
    void requestConsentRecordsOnlyAffirmativeChoice();
    void accessibleNames();
    void providerTextsKeepTheirNumbers_data();
    void providerTextsKeepTheirNumbers();
    void anEarlierYesIsAskedAgainAndCountsForOneKindOnly();
    void importedYesCountsForTheFirstText();
};

void TestConsentDialog::showsEverythingAndDefaultsToDeny() {
    ConsentDialog d(sample());
    const QString s = d.summaryText();
    for (const QString& part : {QString("https://api.anthropic.com:443"), QString("claude@api.anthropic.com"), QString("user-selected-model"),
                                QString("2048"), QString("20 requests"), QString("Billed per token")})
        QVERIFY2(s.contains(part), qPrintable(part));
    for (const auto& c : defaultDataCategories()) QVERIFY(s.contains(c));
    QCOMPARE(d.chosenScope(), ConsentScope::None);
    auto* deny = d.findChild<QPushButton*>("consentDeny");
    auto* allow = d.findChild<QPushButton*>("consentAllow");
    QVERIFY(deny && allow);
    QVERIFY(deny->isDefault());
    QVERIFY(!allow->isDefault());
    QVERIFY(d.findChild<QRadioButton*>("consentSession")->isChecked());
}

// MG-2528 AC-1: the dialog of a real provider configuration names the parts and every tool a request can offer.
void TestConsentDialog::showsThePartsAndToolsOfARequest() {
    ProviderSettings ps;
    ps.provider = ProviderChoice::Claude;
    ps.claudeModel = "claude-test-model";
    ConsentRequest r = consentRequestFor(ps);
    const auto tools = mg::orch::everyRoleToolName();
    QVERIFY(tools.size() > 10);
    ConsentDialog d(r);
    for (const char* part : {"instructions for the model", "what the tools answer about the song", "limit of output tokens"})
        QVERIFY2(d.summaryText().contains(part), part);
    for (const auto& t : tools) QVERIFY2(d.summaryText().contains(QString::fromStdString(t)), t.c_str());
    r.outboundFields.clear();  // planted: the dialog before MG-2528
    QVERIFY(!ConsentDialog(r).summaryText().contains(QString::fromStdString(tools.front())));
}

void TestConsentDialog::allowSessionAndPersistent() {
    ConsentDialog a(sample());
    a.findChild<QPushButton*>("consentAllow")->click();
    QCOMPARE(a.chosenScope(), ConsentScope::Session);
    QCOMPARE(a.result(), int(QDialog::Accepted));
    ConsentDialog b(sample());
    b.findChild<QRadioButton*>("consentPersistent")->setChecked(true);
    b.findChild<QPushButton*>("consentAllow")->click();
    QCOMPARE(b.chosenScope(), ConsentScope::Persistent);
}

void TestConsentDialog::denyGrantsNothing() {
    ConsentDialog d(sample());
    d.findChild<QRadioButton*>("consentPersistent")->setChecked(true);
    d.findChild<QPushButton*>("consentDeny")->click();
    QCOMPARE(d.chosenScope(), ConsentScope::None);
    QCOMPARE(d.result(), int(QDialog::Rejected));
    ConsentDialog e(sample());
    e.reject();  // closing the window (Esc) is a refusal
    QCOMPARE(e.chosenScope(), ConsentScope::None);
}

void TestConsentDialog::requestConsentRecordsOnlyAffirmativeChoice() {
    QTemporaryDir dir;
    ConsentStore store(dir.filePath("c.ini"));
    const auto req = sample();
    QTimer::singleShot(0, [] {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (auto* d = qobject_cast<ConsentDialog*>(w)) d->deny();
    });
    QCOMPARE(requestConsent(store, req), ConsentScope::None);
    QCOMPARE(store.grantFor(req), ConsentScope::None);
    QTimer::singleShot(0, [] {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (auto* d = qobject_cast<ConsentDialog*>(w)) d->allow();
    });
    QCOMPARE(requestConsent(store, req), ConsentScope::Session);
    QCOMPARE(store.grantFor(req), ConsentScope::Session);
    QCOMPARE(requestConsent(store, req), ConsentScope::Session);  // existing grant: no second prompt
}

void TestConsentDialog::accessibleNames() {
    ConsentDialog d(sample());
    int named = 0;
    for (auto* b : d.findChildren<QAbstractButton*>()) {
        QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName()));
        ++named;
    }
    QCOMPARE(named, 4);
    // MG-529: the summary is spoken with its content; its caption is the accessible description.
    auto* summary = d.findChild<QLabel*>("consentSummary");
    QVERIFY(!summary->accessibleDescription().isEmpty());
    QVERIFY(summary->accessibleName().isEmpty() && !summary->text().isEmpty());
}

// MG-4437: every text whose yes is stored for a provider, beside its number. The test has its own copy of the words.
void TestConsentDialog::providerTextsKeepTheirNumbers_data() {
    QTest::addColumn<QString>("shown");
    QTest::addColumn<int>("number");
    QTest::addColumn<QString>("known");
    QTest::addColumn<int>("knownNumber");
    QTest::addColumn<QString>("constant");

    const auto claude = requestFor(ProviderChoice::Claude, {});
    QTest::newRow("Claude API") << windowWords(claude) << claude.textVersion
        << kIntro + "Destination: https://api.anthropic.com:443\nProvider: claude@api.anthropic.com\nModel: the-model\n" + kData + kPartsAndTools + kLimits +
               "Cost: Billed by the provider per token to your account; MidiGenesis does not estimate the cost" + kChoices
        << 4 << "kConsentTextVersion";

    const auto remote = requestFor(ProviderChoice::LocalCompatible, "https://llm.example.org/v1");
    QTest::newRow("approved server on another computer") << windowWords(remote) << remote.textVersion
        << kIntro + "Destination: https://llm.example.org:443\nProvider: openai-compatible@llm.example.org\nModel: the-model\n" + kData + kPartsAndTools + kLimits +
               "Cost: Runs on a server you operate; any cost is yours" + kChoices
        << 4 << "kConsentTextVersion";

    const auto local = requestFor(ProviderChoice::LocalCompatible, "http://127.0.0.1:1234/v1");
    QTest::newRow("server on this computer") << windowWords(local) << local.textVersion
        << kIntro + "Destination: http://127.0.0.1:1234\nProvider: openai-compatible@127.0.0.1:1234\nModel: the-model\n" + kData + kLocalPlan + kPartsAndTools + kLimits +
               "Cost: Runs on a server you operate; any cost is yours" + kChoices
        << 5 << "kLocalConsentTextVersion";

    const auto network = requestFor(ProviderChoice::LocalCompatible, "http://192.168.77.5:1234/v1");
    QTest::newRow("server on the local network") << windowWords(network) << network.textVersion
        << kIntro + "Destination: http://192.168.77.5:1234\nWhere: another computer on your local network (192.168.77.5:1234)\n"
                    "Sent unencrypted over your local network: other devices on it could read it.\n"
                    "Provider: openai-compatible@192.168.77.5:1234\nModel: the-model\n" + kData + kLocalPlan + kPartsAndTools + kLimits +
               "Cost: Runs on a server you operate; any cost is yours\nLocal server log: The server on that computer may keep its own prompt "
               "log; MidiGenesis cannot check its settings." + kChoices
        << 3 << "kLanConsentTextVersion";

    QTest::newRow("Connect Claude") << ConnectClaudeDialog::consentStatement() << mg::ws::kConsentTextVersion
        << QStringLiteral("Connect sends this key to the official Claude API (api.anthropic.com, secure connection) to check it and to list the "
                          "models it can use; MidiGenesis then picks the newest Opus model, or the model pinned in the settings. After connecting, "
                          "your prompts and the musical context you choose are sent to Claude only when you ask for AI work. Anthropic bills that "
                          "use to your account. The key is kept only in Windows Credential Manager, never in settings, projects or logs. Pressing "
                          "Connect allows this; you can disconnect or revoke consent later.")
        << 4 << "kConsentTextVersion";
}

void TestConsentDialog::providerTextsKeepTheirNumbers() {
    QFETCH(QString, shown);
    QFETCH(int, number);
    QFETCH(QString, known);
    QFETCH(int, knownNumber);
    QFETCH(QString, constant);
    const QString what = QStringLiteral("The text of this consent is not the one that number %1 stands for. A change of a consent text is the owner's "
                                        "decision. Raise %2 (consent_store.h) to a number that no text has had, so that everybody is asked "
                                        "again, and put the new text with its new number into this table.\nShown:\n%3").arg(knownNumber).arg(constant, shown);
    QVERIFY2(shown == known && number == knownNumber, qPrintable(what));
}

// MG-2528: the texts name the parts and the tools since numbers 3, 4 and 5; a yes to a shorter text does not count for them. A yes
// for one kind of recipient does not count for another, whatever the numbers are.
void TestConsentDialog::anEarlierYesIsAskedAgainAndCountsForOneKindOnly() {
    const std::vector<ConsentRequest> kinds{
        requestFor(ProviderChoice::Claude, {}), requestFor(ProviderChoice::LocalCompatible, "https://llm.example.org/v1"),
        requestFor(ProviderChoice::LocalCompatible, "http://127.0.0.1:1234/v1"),
        requestFor(ProviderChoice::LocalCompatible, "http://192.168.77.5:1234/v1")};
    for (const auto& r : kinds) {
        QTemporaryDir dir;
        ConsentStore store(dir.filePath("c.ini"));
        for (int number : {1, 2}) {
            ConsentRequest earlier = r;
            earlier.textVersion = number;
            store.grant(earlier, ConsentScope::Persistent);
            QCOMPARE(store.grantFor(earlier), ConsentScope::Persistent);
            QVERIFY2(store.grantFor(r) == ConsentScope::None, qPrintable(r.destination));
        }
        store.grant(r, ConsentScope::Persistent);  // MG-4342: the new sentence and the parts of MG-2528 share a number: asked once
        QVERIFY2(store.grantFor(r) == ConsentScope::Persistent, qPrintable(r.destination));
        ConsentRequest highest = r;
        highest.textVersion = 1000;
        store.grant(highest, ConsentScope::Persistent);
        for (const auto& other : kinds)
            QVERIFY2(store.grantFor(other) == (&other == &r ? ConsentScope::Persistent : ConsentScope::None),
                     qPrintable(r.destination + " / " + other.destination));
    }
}

// MG-4437: a yes from the settings of a very old version was given for the first text, whatever today's number is.
void TestConsentDialog::importedYesCountsForTheFirstText() {
    QTemporaryDir dir;
    const auto r = requestFor(ProviderChoice::Claude, {});
    const QString key = consentKey(r);
    {
        QSettings s(dir.filePath("c.ini"), QSettings::IniFormat);
        s.setValue("consent/" + QString::fromLatin1(QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha256).toHex().left(32)), key);
    }
    ConsentStore store(dir.filePath("c.ini"));
    ConsentRequest first = r, second = r;
    first.textVersion = 1;
    second.textVersion = 2;
    QCOMPARE(store.grantFor(first), ConsentScope::Persistent);
    QCOMPARE(store.grantFor(second), ConsentScope::None);
}

MG_QTEST_MAIN(test_consent_dialog, TestConsentDialog)
#include "test_consent_dialog.moc"
