// MG-256 generator browser (offscreen, written before the implementation): search/filter equals the headless query,
// keyboard-only find -> preview -> keep A/B -> compare -> apply -> undo, lock refusal, MIDI export equal to the
// headless preview, pinned seeds persisted in the settings file, accessible names on every interactive control and
// the "Generators" dock. Oracles: mg_core calls (findStrategies, previewStrategy, applyPipeline) on the same inputs.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QLineEdit>
#include <QScopeGuard>
#include <QSemaphore>
#include <QSettings>
#include <QSpinBox>
#include <QTableView>
#include <QTemporaryDir>
#include <QTextBrowser>
#include <QScrollArea>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include "generator_browser.h"
#include "mainwindow.h"
#include "midigenesis/generators/strategy_browser.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition fixture() {
    Composition c;
    const gen::Context fx = gen::catalogFixtureContext();
    c.title = "Browser study";
    c.timeMap = fx.timeMap;
    c.key = fx.key;
    c.chords = fx.chords;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track lead; lead.id = c.allocateId(); lead.role = TrackRole::Lead; lead.name = "Lead";
    for (int bar = 0; bar < 8; ++bar) { Note n; n.id = c.allocateId(); n.start = bar * 1920; n.duration = 960; n.pitch = 72; n.velocity = 90; n.locked = bar == 1; lead.notes.push_back(n); }
    Track bass; bass.id = c.allocateId(); bass.role = TrackRole::Bass; bass.name = "Bass"; bass.channel = 1; bass.locked = true;
    Note b; b.id = c.allocateId(); b.start = 0; b.duration = 1920; b.pitch = 38; b.velocity = 90; bass.notes.push_back(b);
    c.tracks = {lead, bass};
    return c;
}
std::string dump(const Composition& c) { return toJson(c).dump(); }
QStringList modelIds(const QAbstractItemModel* m) {
    QStringList out;
    for (int r = 0; r < m->rowCount(); ++r) out << m->data(m->index(r, 0)).toString();
    return out;
}
QStringList headlessIds(const gen::StrategyQuery& q) {
    QStringList out;
    for (const auto& s : gen::findStrategies(gen::GeneratorRegistry::builtin(), q)) out << QString::fromStdString(s.id);
    return out;
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
}  // namespace

class TestGeneratorBrowser : public QObject {
    Q_OBJECT
private slots:
    void searchAndFiltersMatchHeadlessQuery();
    void keyboardPreviewCompareApplyUndo();
    void lockedTargetRefusedAndExport();
    void pinnedSeedsPersist();
    void accessibleNamesAndDock();
    void cancelledPreviewResultDropped();
    void closeDuringPreview();
    void guardShowsAndNeverActs();
};

// MG-1544: an engine that stands still at seed 1 until the test lets it go; every other seed is computed at once.
struct SlowEngine {
    QSemaphore begun, mayFinish;
    std::atomic<int> calls{0};
    std::atomic<bool> inWindow{false};
    GeneratorBrowserPanel::PreviewFunction function() {
        return [this](const gen::PreviewRequest& r, const gen::Context& c) {
            ++calls;
            if (QThread::currentThread() == QCoreApplication::instance()->thread()) inWindow = true;
            if (r.seed == 1) {
                begun.release();
                mayFinish.acquire();
            }
            return gen::previewStrategy(r, c);
        };
    }
};

void TestGeneratorBrowser::searchAndFiltersMatchHeadlessQuery() {
    QTemporaryDir d;
    StudioDocument doc;
    GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
    auto* search = p.findChild<QLineEdit*>("generatorSearch");
    auto* role = p.findChild<QComboBox*>("generatorRole");
    auto* category = p.findChild<QComboBox*>("generatorCategory");
    auto* policy = p.findChild<QComboBox*>("generatorSeedPolicy");
    QVERIFY(search && role && category && policy);
    QCOMPARE(p.strategyModel()->rowCount(), static_cast<int>(gen::GeneratorRegistry::builtin().list(false).size()));
    QTest::keyClicks(search, "euclid");
    role->setCurrentIndex(role->findData(QString("drums")));
    gen::StrategyQuery q;
    q.text = "euclid";
    q.role = TrackRole::Drums;
    QCOMPARE(modelIds(p.strategyModel()), headlessIds(q));
    QVERIFY(p.strategyModel()->rowCount() > 0);
    QVERIFY(p.lastFilterMs() < 100.0);  // SC-005
    search->clear();
    role->setCurrentIndex(0);
    category->setCurrentIndex(category->findData(QString("bass")));
    policy->setCurrentIndex(policy->findData(QString("independent")));
    gen::StrategyQuery q2;
    q2.category = "bass";
    q2.seedPolicy = gen::SeedPolicy::Independent;
    QCOMPARE(modelIds(p.strategyModel()), headlessIds(q2));
    // Category + text, and role + seed policy (SC-001: five queries in total including the empty result).
    policy->setCurrentIndex(0);
    category->setCurrentIndex(category->findData(QString("melody")));
    QTest::keyClicks(search, "contour");
    gen::StrategyQuery q3;
    q3.text = "contour";
    q3.category = "melody";
    QCOMPARE(modelIds(p.strategyModel()), headlessIds(q3));
    QVERIFY(p.strategyModel()->rowCount() > 0);
    search->clear();
    category->setCurrentIndex(0);
    role->setCurrentIndex(role->findData(QString("lead")));
    policy->setCurrentIndex(policy->findData(QString("open")));
    gen::StrategyQuery q4;
    q4.role = TrackRole::Lead;
    q4.seedPolicy = gen::SeedPolicy::Open;
    QCOMPARE(modelIds(p.strategyModel()), headlessIds(q4));
    QVERIFY(p.strategyModel()->rowCount() > 0);
    role->setCurrentIndex(0);
    policy->setCurrentIndex(0);
    QTest::keyClicks(search, "zzzz_no_match");
    QCOMPARE(p.strategyModel()->rowCount(), 0);
    QVERIFY(p.statusText().contains("No strategy"));
    // Details of a selection.
    search->clear();
    QVERIFY(p.selectStrategy("bass_pedal"));
    const QString details = p.findChild<QTextBrowser*>("generatorDetails")->toPlainText();
    const auto info = gen::GeneratorRegistry::builtin().info("bass_pedal").value();
    QVERIFY(details.contains(QString::fromStdString(info.description)));
    QVERIFY(details.contains(QString::fromStdString(info.provenance)));
    QVERIFY(details.contains(QString::fromStdString(gen::seedPolicyName(info.seedPolicy))));
    if (info.seedPolicy != gen::SeedPolicy::Open) QVERIFY(details.contains(QString::fromStdString(info.seedPolicyReason)));
}

void TestGeneratorBrowser::keyboardPreviewCompareApplyUndo() {
    QTemporaryDir d;
    StudioDocument doc;
    doc.setComposition(fixture(), "fixture");
    const std::string original = dump(doc.comp());
    GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
    p.resize(900, 700);
    p.show();
    QVERIFY(QTest::qWaitForWindowExposed(&p));
    p.activateWindow();
    QTRY_VERIFY(p.isActiveWindow());
    auto* search = p.findChild<QLineEdit*>("generatorSearch");
    auto* table = p.findChild<QTableView*>("generatorTable");
    auto* seed = p.findChild<QSpinBox*>("generatorSeed");
    QVERIFY(search && table && seed);
    // Ctrl+F focuses search; type; Tab-free selection with arrow keys; Enter previews.
    QTest::keyClick(&p, Qt::Key_F, Qt::ControlModifier);
    QTRY_VERIFY(search->hasFocus());
    QTest::keyClicks(search, "contour_arch");
    QCOMPARE(p.strategyModel()->rowCount(), 1);
    table->setFocus();
    QTest::keyClick(table, Qt::Key_Home);
    QCOMPARE(p.selectedStrategy(), QString("contour_arch"));
    seed->setValue(3);
    QTest::keyClick(table, Qt::Key_Return);
    QTRY_VERIFY(p.currentPreview().has_value());  // MG-1544: computed beside the window
    QCOMPARE(dump(doc.comp()), original);  // preview never changes the document
    // Oracle: the same request headlessly.
    const gen::PreviewRequest req = p.currentRequest();
    QCOMPARE(req.seed, std::uint64_t(3));
    auto headless = gen::previewStrategy(req, gen::contextFromComposition(doc.comp()));
    QVERIFY(headless.ok());
    QCOMPARE(p.currentPreview()->fingerprint, headless.value().fingerprint);
    QVERIFY(p.statusText().contains(QString::fromStdString(headless.value().fingerprint).left(12)));
    // Keep A (Alt+K), new seed, preview, keep B (Alt+B), compare.
    QTest::keyClick(&p, Qt::Key_K, Qt::AltModifier);
    QVERIFY2(p.statusText().contains("candidate A"), qPrintable(p.statusText()));
    seed->setValue(4);
    QTest::keyClick(&p, Qt::Key_P, Qt::AltModifier);
    QTRY_VERIFY(p.currentPreview().has_value());
    QVERIFY(p.currentPreview()->fingerprint != headless.value().fingerprint);
    QTest::keyClick(&p, Qt::Key_B, Qt::AltModifier);
    QVERIFY(p.compareModel()->rowCount() > 0);
    const auto& diffs = p.compareModel()->differences();
    for (std::size_t i = 1; i < diffs.size(); ++i)
        if (diffs[i].delta && diffs[i - 1].delta) QVERIFY(std::abs(*diffs[i - 1].delta) >= std::abs(*diffs[i].delta));
    QCOMPARE(dump(doc.comp()), original);
    // Apply (Alt+A) to the lead track: one undo step, region notes equal the preview, locked note kept.
    p.setTargetTrack(doc.comp().tracks[0].id);
    const auto preview = *p.currentPreview();
    Composition expect = doc.comp();
    QTest::keyClick(&p, Qt::Key_A, Qt::AltModifier);
    QVERIFY2(dump(doc.comp()) != original, qPrintable(p.statusText()));
    QVERIFY(gen::applyPipeline(expect, preview.pipeline, preview.result).ok());
    QCOMPARE(dump(doc.comp()), dump(expect));
    bool lockedKept = false;
    for (const auto& n : doc.comp().tracks[0].notes) lockedKept = lockedKept || (n.locked && n.start == 1920);
    QVERIFY(lockedKept);
    QVERIFY(doc.canUndo());
    doc.undo();
    QCOMPARE(dump(doc.comp()), original);
    // Reset parameters (Alt+R) restores declared defaults.
    auto* density = p.findChild<QDoubleSpinBox*>("generatorParam_density");
    QVERIFY(density);
    density->setValue(density->minimum());
    QTest::keyClick(&p, Qt::Key_R, Qt::AltModifier);
    gen::ParamSpec spec{};
    const auto archInfo = gen::GeneratorRegistry::builtin().info("contour_arch").value();
    for (const auto& ps : archInfo.params) if (ps.name == "density") spec = ps;
    QVERIFY(spec.name == "density");
    QCOMPARE(density->value(), spec.def);
    QCOMPARE(density->minimum(), spec.min);  // bounded to the declared range
    QCOMPARE(density->maximum(), spec.max);
}

void TestGeneratorBrowser::lockedTargetRefusedAndExport() {
    QTemporaryDir d;
    StudioDocument doc;
    doc.setComposition(fixture(), "fixture");
    const std::string original = dump(doc.comp());
    GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
    QVERIFY(p.selectStrategy("bass_root_fifth"));
    QVERIFY(p.previewNow());
    p.setTargetTrack(doc.comp().tracks[1].id);  // locked bass
    QString err;
    QVERIFY(!p.applyNow(&err));
    QVERIFY(err.contains("locked"));
    QVERIFY(p.statusText().contains("locked"));
    QCOMPARE(dump(doc.comp()), original);
    // Export equals the headless export of the same preview.
    const QString path = d.filePath("preview.mid");
    QVERIFY(p.exportPreview(path, &err));
    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray bytes = f.readAll();
    auto headless = gen::previewStrategy(p.currentRequest(), gen::contextFromComposition(doc.comp()));
    QVERIFY(headless.ok());
    const auto expect = midi::writeSmf(midi::compositionToSmf(gen::previewComposition(headless.value(), doc.comp())));
    QCOMPARE(bytes, QByteArray(reinterpret_cast<const char*>(expect.data()), static_cast<qsizetype>(expect.size())));
    QVERIFY2(!p.statusText().contains("export_report:"), qPrintable(p.statusText()));  // a key a MIDI file can name: nothing to report
    {   // MG-4193: a key a MIDI file cannot name (D dorian) is named in the window's message, as the command line does.
        // Planted: planted-4193-more-writers-silent.patch.
        Composition modal = fixture();
        modal.key = KeySignature{2, "dorian"};
        StudioDocument modalDoc;
        modalDoc.setComposition(modal, "fixture");
        GeneratorBrowserPanel q(&modalDoc, d.filePath("settings2.ini"));
        QVERIFY(q.selectStrategy("bass_root_fifth"));
        QVERIFY(q.previewNow());
        QVERIFY(q.exportPreview(d.filePath("modal.mid"), &err));
        QVERIFY2(q.statusText().contains("export_report: modal.mid items=1") && q.statusText().contains("midi_key_approximated: "), qPrintable(q.statusText()));
    }
    // A percussion preview cannot be applied to a pitched track: typed refusal, document unchanged.
    QVERIFY(p.selectStrategy("drums_rock"));
    p.setTargetTrack(doc.comp().tracks[0].id);
    QVERIFY(p.previewNow());
    QVERIFY(!p.applyNow(&err));
    QVERIFY(err.contains("pipeline.type_mismatch"));
    QCOMPARE(dump(doc.comp()), original);
}

void TestGeneratorBrowser::pinnedSeedsPersist() {
    QTemporaryDir d;
    const QString settings = d.filePath("settings.ini");
    StudioDocument doc;
    {
        GeneratorBrowserPanel p(&doc, settings);
        QVERIFY(p.selectStrategy("contour_wave"));
        p.findChild<QSpinBox*>("generatorSeed")->setValue(77);
        p.findChild<QCheckBox*>("generatorPinSeed")->setChecked(true);
        QCOMPARE(p.pins().at("contour_wave"), std::uint64_t(77));
        QVERIFY(p.selectStrategy("contour_arch"));
        QVERIFY(!p.findChild<QCheckBox*>("generatorPinSeed")->isChecked());
    }
    GeneratorBrowserPanel q(&doc, settings);
    QCOMPARE(q.pins().at("contour_wave"), std::uint64_t(77));
    QVERIFY(q.selectStrategy("contour_wave"));
    QCOMPARE(q.findChild<QSpinBox*>("generatorSeed")->value(), 77);
    QVERIFY(q.findChild<QCheckBox*>("generatorPinSeed")->isChecked());
    // Unpinning removes it.
    q.findChild<QCheckBox*>("generatorPinSeed")->setChecked(false);
    QVERIFY(q.pins().count("contour_wave") == 0);
    GeneratorBrowserPanel r(&doc, settings);
    QVERIFY(r.pins().empty());
    // Malformed pins in the settings file: ignored with a status message, never applied.
    {
        QSettings st(settings, QSettings::IniFormat);
        st.setValue("generators/pins", R"({"schema":"midigenesis.pins","version":1,"pins":{"no_such_strategy":3}})");
        st.sync();
    }
    GeneratorBrowserPanel s(&doc, settings);
    QVERIFY(s.pins().empty());
    QVERIFY2(s.statusText().contains("Pinned seeds ignored") && s.statusText().contains("pins.unknown_strategy"), qPrintable(s.statusText()));
    // Without a selection there is nothing to preview; Apply and Export stay disabled.
    QVERIFY(s.selectedStrategy().isEmpty());
    QVERIFY(!s.previewNow());
    QVERIFY(!s.findChild<QAbstractButton*>("generatorApply")->isEnabled());
    QVERIFY(!s.findChild<QAbstractButton*>("generatorExport")->isEnabled());
    QString err;
    QVERIFY(!s.applyNow(&err));
    QVERIFY(!err.isEmpty());
}

void TestGeneratorBrowser::accessibleNamesAndDock() {
    QTemporaryDir d;
    StudioDocument doc;
    doc.setComposition(fixture(), "fixture");
    GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
    QVERIFY(p.selectStrategy("contour_arch"));
    QVERIFY(p.previewNow());
    p.show();
    int named = 0;
    for (QWidget* c : p.findChildren<QWidget*>()) {
        const bool interactive = qobject_cast<QAbstractButton*>(c) || qobject_cast<QLineEdit*>(c) || qobject_cast<QAbstractSpinBox*>(c) ||
                                 qobject_cast<QComboBox*>(c) || qobject_cast<QAbstractItemView*>(c);
        if (!interactive || c->objectName().startsWith("qt_") || c->inherits("QScrollBar") || qobject_cast<QAbstractSpinBox*>(c->parentWidget()) ||
            qobject_cast<QComboBox*>(c->parentWidget()) || (qobject_cast<QAbstractItemView*>(c) && qobject_cast<QComboBox*>(c->parentWidget()->parentWidget())))
            continue;
        QVERIFY2(!c->accessibleName().isEmpty(), (c->metaObject()->className() + QString(" ") + c->objectName()).toUtf8().constData());
        ++named;
    }
    QVERIFY(named >= 20);
    for (QTableView* t : p.findChildren<QTableView*>())
        for (QAbstractButton* b : t->findChildren<QAbstractButton*>(QString(), Qt::FindDirectChildrenOnly))
            if (b->inherits("QTableCornerButton")) QVERIFY(!b->accessibleName().isEmpty());
    // Every action button names its keyboard shortcut (label and accessible description) and takes Tab focus.
#ifndef Q_OS_MACOS
    for (const char* name : {"generatorPreview", "generatorKeepA", "generatorKeepB", "generatorApply", "generatorExport", "generatorResetParams"}) {
        auto* b = p.findChild<QAbstractButton*>(name);
        QVERIFY2(b && b->text().contains("Alt+") && b->accessibleDescription().contains("Alt+"), name);
        QVERIFY2(b->focusPolicy() & Qt::TabFocus, name);
    }
#else
    // MAC-TEST-022: the description uses native key text, which on macOS is the symbol form (for example ⌥P).
    const std::pair<const char*, Qt::Key> buttonKeys[] = {{"generatorPreview", Qt::Key_P}, {"generatorKeepA", Qt::Key_K},
                                                          {"generatorKeepB", Qt::Key_B},   {"generatorApply", Qt::Key_A},
                                                          {"generatorExport", Qt::Key_X},  {"generatorResetParams", Qt::Key_R}};
    for (const auto& [name, key] : buttonKeys) {
        auto* b = p.findChild<QAbstractButton*>(name);
        QVERIFY2(b && b->accessibleDescription().contains(QKeySequence(Qt::ALT | key).toString(QKeySequence::NativeText)), name);
        QVERIFY2(b->focusPolicy() & Qt::TabFocus, name);
    }
#endif
    QTemporaryDir d2;
    MainWindow w(opts(d2));
    auto* dock = w.findChild<QDockWidget*>("dockGenerators");
    QVERIFY(dock != nullptr);
    QVERIFY(w.generatorBrowser() != nullptr);
    QCOMPARE(qobject_cast<QScrollArea*>(dock->widget())->widget(), static_cast<QWidget*>(w.generatorBrowser()));  // MG-534: panels sit in a scroll area
    QVERIFY(!dock->accessibleName().isEmpty());
}

// MG-1544 AC-1: Stop, another strategy or a newer preview while a slow one runs. Its late result is never shown.
void TestGeneratorBrowser::cancelledPreviewResultDropped() {
    enum class Way { Stop, OtherStrategy, NewPreview };
    for (const Way way : {Way::Stop, Way::OtherStrategy, Way::NewPreview}) {
        QTemporaryDir d;
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        const std::string original = dump(doc.comp());
        SlowEngine engine;
        GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
        p.setPreviewFunction(engine.function());
        const auto letGo = qScopeGuard([&engine] { engine.mayFinish.release(3); });  // a failed check must not leave the panel waiting
        auto* preview = p.findChild<QAbstractButton*>("generatorPreview");
        auto* stop = p.findChild<QAbstractButton*>("generatorStop");
        auto* apply = p.findChild<QAbstractButton*>("generatorApply");
        auto* seed = p.findChild<QSpinBox*>("generatorSeed");
        QVERIFY(preview && stop && apply && seed);
        QVERIFY(!stop->accessibleName().isEmpty() && (stop->focusPolicy() & Qt::TabFocus));
        QVERIFY(p.selectStrategy("contour_arch"));
        seed->setValue(1);
        QVERIFY(!stop->isEnabled());
        preview->click();  // returns although the engine stands still
        QVERIFY(engine.begun.tryAcquire(1, 10000));
        QVERIFY(p.previewRunning() && stop->isEnabled() && !apply->isEnabled());
        QVERIFY2(p.statusText().contains("Previewing contour_arch"), qPrintable(p.statusText()));

        if (way == Way::Stop) stop->click();
        if (way == Way::OtherStrategy) QVERIFY(p.selectStrategy("contour_wave"));
        if (way == Way::NewPreview) {
            seed->setValue(2);
            preview->click();
        } else {
            QVERIFY2(p.statusText().contains("Preview discarded"), qPrintable(p.statusText()));
            QVERIFY(!p.previewRunning() && !stop->isEnabled());
        }
        const QString said = p.statusText();
        engine.mayFinish.release();
        if (way == Way::NewPreview) {
            QTRY_VERIFY(p.currentPreview().has_value());
            QCOMPARE(p.currentPreview()->request.seed, std::uint64_t(2));
        }
        QTest::qWait(300);  // time for the late result to arrive
        if (way == Way::NewPreview) {
            QCOMPARE(p.currentPreview()->request.seed, std::uint64_t(2));
        } else {
            QVERIFY(!p.currentPreview().has_value());
            QCOMPARE(p.statusText(), said);
            QVERIFY(!apply->isEnabled());
            // The worker computes one preview after another, so this one is done after the late result was handed over.
            seed->setValue(3);
            QVERIFY(p.previewNow());
            QCOMPARE(p.currentPreview()->request.seed, std::uint64_t(3));
            QCOMPARE(p.currentPreview()->request.strategy, p.selectedStrategy().toStdString());
            QVERIFY(apply->isEnabled());
        }
        QCOMPARE(engine.calls.load(), 2);
        QVERIFY(!engine.inWindow.load());
        QCOMPARE(dump(doc.comp()), original);
    }
    // A preview that was given up before the engine began it is not computed.
    StudioDocument doc;
    doc.setComposition(fixture(), "fixture");
    QTemporaryDir d;
    SlowEngine engine;
    GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
    p.setPreviewFunction(engine.function());
    const auto letGo = qScopeGuard([&engine] { engine.mayFinish.release(3); });  // a failed check must not leave the panel waiting
    QVERIFY(p.selectStrategy("contour_arch"));
    auto* seed = p.findChild<QSpinBox*>("generatorSeed");
    seed->setValue(1);
    QVERIFY(p.startPreview());
    QVERIFY(engine.begun.tryAcquire(1, 10000));
    seed->setValue(2);
    QVERIFY(p.startPreview());
    seed->setValue(3);
    QVERIFY(p.startPreview());
    engine.mayFinish.release();
    QTRY_VERIFY(p.currentPreview().has_value());
    QCOMPARE(p.currentPreview()->request.seed, std::uint64_t(3));
    QCOMPARE(engine.calls.load(), 2);  // seeds 1 and 3
}

// MG-1544: the panel is closed while the engine works and another preview waits.
void TestGeneratorBrowser::closeDuringPreview() {
    QTemporaryDir d;
    StudioDocument doc;
    doc.setComposition(fixture(), "fixture");
    const std::string original = dump(doc.comp());
    SlowEngine engine;
    auto p = std::make_unique<GeneratorBrowserPanel>(&doc, d.filePath("settings.ini"));
    p->setPreviewFunction(engine.function());
    const auto letGo = qScopeGuard([&engine] { engine.mayFinish.release(3); });  // a failed check must not leave the panel waiting
    QVERIFY(p->selectStrategy("contour_arch"));
    p->findChild<QSpinBox*>("generatorSeed")->setValue(1);
    QVERIFY(p->startPreview());
    QVERIFY(engine.begun.tryAcquire(1, 10000));
    p->findChild<QSpinBox*>("generatorSeed")->setValue(2);
    QVERIFY(p->startPreview());
    std::thread later([&] {  // closing waits for the engine, so another thread lets it go
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        engine.mayFinish.release();
    });
    p.reset();
    later.join();
    QTest::qWait(100);  // a result handed over while closing must not reach the closed panel
    QCOMPARE(engine.calls.load(), 1);
    QCOMPARE(dump(doc.comp()), original);
}

// MG-1544 W-008: a stuck bass line is named with the reason and the change; preview, document and applied notes stay as
// the engine made them. A moving line, another role and an engine that holds its note on purpose get no note.
void TestGeneratorBrowser::guardShowsAndNeverActs() {
    QTemporaryDir d;
    StudioDocument doc;
    Composition c = fixture();
    c.tracks[1].locked = false;
    doc.setComposition(c, "fixture");
    const std::string original = dump(doc.comp());
    GeneratorBrowserPanel p(&doc, d.filePath("settings.ini"));
    const gen::Context context = gen::contextFromComposition(doc.comp());
    gen::PreviewRequest request;
    request.strategy = "bass_root_fifth";
    request.role = TrackRole::Bass;
    const auto made = gen::previewStrategy(request, context);
    QVERIFY(made.ok());
    gen::StrategyPreview stuck = made.value();
    for (Note& n : stuck.notes) n.pitch = 38;  // D2 in all 8 bars

    p.setPreviewFunction([stuck](const gen::PreviewRequest&, const gen::Context&) { return Result<gen::StrategyPreview>(stuck); });
    QVERIFY(p.selectStrategy("bass_root_fifth"));
    QVERIFY(p.previewNow());
    const QString note = p.guardNoteText();
    QVERIFY2(note.contains("nothing was changed") && note.contains("from bar 1 it stays on D2 for more than 4 bars"), qPrintable(note));
    QVERIFY2(note.contains("bar 3: D2 becomes"), qPrintable(note));
    QVERIFY(p.currentPreview()->notes == stuck.notes);
    QCOMPARE(dump(doc.comp()), original);
    const QStringList buttons = [&] {
        QStringList names;
        for (auto* b : p.findChildren<QAbstractButton*>()) names << b->objectName();
        return names;
    }();
    QVERIFY(buttons.filter("uard").isEmpty());  // it informs only

    QVERIFY(p.selectStrategy("bass_pedal"));  // another strategy: the note was not about it
    QVERIFY(p.guardNoteText().isEmpty());
    QVERIFY(p.selectStrategy("bass_root_fifth"));
    QVERIFY(p.previewNow());
    QCOMPARE(p.guardNoteText(), note);

    gen::StrategyPreview other = stuck;
    other.role = TrackRole::Lead;
    QVERIFY(GeneratorBrowserPanel::guardNote(other, context).isEmpty());
    other = stuck;
    other.request.strategy = "bass_pedal";
    QVERIFY(GeneratorBrowserPanel::guardNote(other, context).isEmpty());
    other = stuck;
    for (std::size_t i = 0; i < other.notes.size(); ++i) other.notes[i].pitch = i % 2 ? 38 : 45;
    QVERIFY(GeneratorBrowserPanel::guardNote(other, context).isEmpty());

    // The next preview without a finding takes the note away.
    p.setPreviewFunction([other](const gen::PreviewRequest&, const gen::Context&) { return Result<gen::StrategyPreview>(other); });
    QVERIFY(p.previewNow());
    QVERIFY(p.guardNoteText().isEmpty());
    QCOMPARE(dump(doc.comp()), original);
}

MG_QTEST_MAIN(test_generator_browser, TestGeneratorBrowser)
#include "test_generator_browser.moc"
