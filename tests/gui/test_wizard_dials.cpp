// MG-2791 (R8-518) backlog.r8_518.ac01: the composition wizard's Complexity and Creativity sliders change the song made
// offline. At 50 / 50 the request and the song are those of the request built without the sliders (MG-108's route).
// Complexity 90 gives more notes than 50 and 50 more than 10; Creativity 10 and 90 give other songs, 40 and 60 the same
// one. MG-2989: both sliders rest on their stops and say in words what they change. Planted: request() without the sliders fails here. Offscreen; no model, no network.
#include "mg_test_main.h"
#include <QLabel>
#include <QPlainTextEdit>
#include <QSlider>
#include <QSpinBox>
#include <QComboBox>
#include <QtTest>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/song.h"
#include "panels.h"

using namespace mg;
using namespace mg::gui;

class TestWizardDials : public QObject {
    Q_OBJECT
private slots:
    void slidersChangeTheSong();
    void slidersSnapAndShowRange();
};

namespace {
std::string song(const gen::ComposeRequest& r) {
    auto c = gen::composeSong(r);
    return c.ok() ? toJson(c.value()).dump() : std::string("error ") + c.error().message;
}
std::size_t notes(const gen::ComposeRequest& r) {
    auto c = gen::composeSong(r);
    std::size_t n = 0;
    if (c.ok())
        for (const auto& t : c.value().tracks) n += t.notes.size();
    return n;
}
}  // namespace

void TestWizardDials::slidersChangeTheSong() {
    CompositionWizard w;
    // the default length (180 s): later sections repeat the kind of earlier ones
    const auto at = [&](int complexity, int creativity) {
        w.complexitySlider()->setValue(complexity);
        w.creativitySlider()->setValue(creativity);
        return w.request();
    };
    // MG-108's route, built here without the sliders
    ai::ConstraintSet c;
    c.genre = w.genreBox()->currentData().toString().toStdString();
    c.tempo = w.tempoBox()->value();
    c.key = KeySignature{w.keyBox()->currentData().toInt(), w.scaleBox()->currentData().toString().toStdString()};
    c.durationSeconds = w.durationBox()->value();
    auto plan = ai::planFromConstraints(c, w.seed());
    QVERIFY(plan.ok());
    gen::ComposeRequest before = ai::requestFromPlan(plan.value(), w.seed());
    before.title = "Untitled";
    const gen::ComposeRequest middle = at(50, 50);
    const std::string middleSong = song(middle);
    QCOMPARE(middleSong, song(before));  // SC-001: byte-identical at the defaults
    QVERIFY(!middle.shareLabelMaterial && !middle.reuseTheme);

    // Complexity: busier and sparser, energies within 0..1
    const auto busy = at(90, 50), sparse = at(10, 50);
    const std::size_t nb = notes(busy), nm = notes(middle), ns = notes(sparse);
    QVERIFY2(nb > nm && nm > ns, qPrintable(QString("notes at 90/50/10: %1 %2 %3").arg(nb).arg(nm).arg(ns)));
    for (const auto& s : busy.sections) QVERIFY(s.energy >= 0.0 && s.energy <= 1.0);
    for (const auto& s : at(100, 50).sections) QVERIFY(s.energy >= 0.0 && s.energy <= 1.0);
    for (const auto& s : at(0, 50).sections) QVERIFY(s.energy >= 0.0 && s.energy <= 1.0);

    // Creativity: restating below 31, a freer lead above 69, nothing in between. Pop repeats its verses and choruses
    // (the default genre has no section kind twice, so restating changes nothing there; spec edge case).
    w.genreBox()->setCurrentIndex(w.genreBox()->findData(QString("pop")));
    QVERIFY(w.genreBox()->currentData().toString() == "pop");
    const std::string popMiddle = song(at(50, 50));
    const auto plain = at(50, 10), free = at(50, 90);
    QVERIFY(plain.shareLabelMaterial && plain.reuseTheme);
    QVERIFY(song(plain) != popMiddle);
    const auto lead = free.roleParams.find(TrackRole::Lead);
    QVERIFY(lead != free.roleParams.end() && lead->second.at("chord_snap") == 0.0);
    QVERIFY(song(free) != popMiddle);
    QCOMPARE(song(at(50, 40)), popMiddle);
    QCOMPARE(song(at(50, 60)), popMiddle);

    // the sliders say what they change
    QVERIFY(w.complexitySlider()->accessibleDescription().contains("busy"));
    QVERIFY(w.creativitySlider()->accessibleDescription().contains("restate"));
}

void TestWizardDials::slidersSnapAndShowRange() {
    CompositionWizard w;
    w.show();
    QSlider *complexity = w.complexitySlider(), *creativity = w.creativitySlider();
    auto* range = w.findChild<QLabel*>("wizardComplexityRange");
    auto* stop = w.findChild<QLabel*>("wizardCreativityStop");
    QVERIFY(range && stop && range->isVisible() && stop->isVisible());
    QCOMPARE(complexity->value(), 50);
    QCOMPARE(creativity->value(), 50);
    QCOMPARE(stop->text(), QString("As planned"));
    // Creativity: every raw value, then the keys
    for (int v = 0; v <= 100; ++v) {
        creativity->setValue(v);
        QCOMPARE(creativity->value(), v <= 30 ? 30 : v >= 70 ? 70 : 50);
        QCOMPARE(stop->text(), QString(v <= 30 ? "Restate" : v >= 70 ? "Free lead" : "As planned"));
        QVERIFY(creativity->accessibleDescription().endsWith(stop->text()));
    }
    creativity->setValue(50);
    QTest::keyClick(creativity, Qt::Key_Right);
    QCOMPARE(creativity->value(), 70);
    QTest::keyClick(creativity, Qt::Key_PageDown);
    QCOMPARE(creativity->value(), 50);
    QTest::keyClick(creativity, Qt::Key_Left);
    QCOMPARE(creativity->value(), 30);
    QTest::keyClick(creativity, Qt::Key_End);
    QCOMPARE(creativity->value(), 70);
    // Complexity, for every genre: the shown range is the computed one and the words follow the value
    bool someAtFull = false;
    for (int g = 0; g < w.genreBox()->count(); ++g) {
        complexity->setValue(95);
        w.genreBox()->setCurrentIndex(g);
        const auto steps = ai::wizardDialSteps(w.requestBeforeDials());
        QVERIFY(steps.hasSections);
        const QString words = QString("Changes the song from %1 to %2").arg(complexity->minimum()).arg(complexity->maximum());
        QVERIFY2(range->text().startsWith(words), qPrintable(range->text()));
        QVERIFY(complexity->accessibleDescription().endsWith(range->text()));
        for (int v = 0; v <= 100; ++v) {
            complexity->setValue(v);
            QVERIFY(ai::checkWizardDialState(steps, complexity->value(), creativity->value(), complexity->minimum(), complexity->maximum()).empty());
            int full = 0;
            const auto sections = w.request().sections;
            for (const auto& s : sections) full += s.energy >= 1.0;
            const QString some = QString("%1 of %2 sections are at full energy").arg(full).arg(sections.size());
            QCOMPARE(range->text().contains(some), full > 0 && full < int(sections.size()));
            someAtFull = someAtFull || range->text().contains(some);
        }
    }
    QVERIFY(someAtFull);
    complexity->setValue(50);
    QTest::keyClick(complexity, Qt::Key_Right);
    QCOMPARE(complexity->value(), 55);
    QTest::keyClick(complexity, Qt::Key_Home);
    QCOMPARE(complexity->value(), complexity->minimum());
    // a value from the prompt between two stops is told once
    w.promptEdit()->setPlainText("experimental techno");
    w.applyPrompt();
    QCOMPARE(creativity->value(), 70);
    QCOMPARE(stop->text(), QString("Free lead (set from the prompt: 85, nearest stop 70)"));
    creativity->setValue(50);
    QCOMPARE(stop->text(), QString("As planned"));
}

MG_QTEST_MAIN(test_wizard_dials, TestWizardDials)
#include "test_wizard_dials.moc"
