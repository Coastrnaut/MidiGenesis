// MG-479 per-role configuration panel (offscreen): spoken names; provider choices described in words (model, kind,
// consent need); the preview names problems and states that only this role changes; Save with Alt+S asks for consent
// for a Claude profile (declined: nothing stored; accepted: version 1 stored with consent recorded); Apply with Alt+A
// reassigns the role's unfinished tasks only; nothing else changes.
#include "mg_test_main.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "midigenesis/workspace/provider_budget.h"
#include "role_config_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestRoleConfigPanel : public QObject {
    Q_OBJECT
private slots:
    void configureByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "roles", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        ai::ProfileCapabilities caps;
        caps.toolUse = true;
        caps.remote = true;
        ai::ProviderProfileRegistry reg;
        auto claude = ai::makeProviderProfile(ai::ProviderKind::Claude, "https://api.anthropic.com", "claude-test-model", caps, "Claude test profile").take();
        QVERIFY(reg.add(claude).ok());

        ws::ProviderBudgetLedger ledger(store, ids);
        ws::BudgetLimitValues limits;
        limits.maxRequests = 10;
        QVERIFY(ledger.openSession("song-roles", limits).ok());
        RoleConfigPanel panel(song, sessions, reg);
        panel.setBudgetLabel("song-roles");
        int prompts = 0;
        bool answer = false;
        panel.setConsentPrompt([&](const QString& statement) {
            ++prompts;
            return statement.contains("Claude test profile") && answer;
        });
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        panel.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.providerTexts().front().startsWith("Offline"));
        QVERIFY(panel.providerTexts().join("|").contains("claude-test-model") && panel.providerTexts().join("|").contains("consent"));

        QVERIFY(panel.selectRole("bass_specialist"));
        QVERIFY2(panel.statusText().contains("nothing is saved for this role. It follows the run."), qPrintable(panel.statusText()));  // MG-1313
        QVERIFY(panel.selectProvider(QString::fromStdString(claude.id)));
        QCOMPARE(panel.configuration().budget.maxRequests, 4);  // MG-1313: 0 would keep the role offline
        QVERIFY(panel.selectProvider(QStringLiteral("offline")));
        QCOMPARE(panel.configuration().budget.maxRequests, 0);
        QVERIFY(panel.selectProvider(QString::fromStdString(claude.id)));
        panel.setBudget(2, 1024);
        panel.setToolsEnabled(true);
        QVERIFY(panel.previewText().contains("Only"));
        QVERIFY(panel.previewText().contains("Consent needed"));

        const std::size_t before = store.read().value()->events(100000).value().size();
        auto* roleBox = panel.findChild<QComboBox*>("roleConfigRole");
        roleBox->setFocus();
        QTest::keyClick(roleBox, Qt::Key_S, Qt::AltModifier);
        QCOMPARE(prompts, 1);
        QVERIFY(panel.statusText().contains("Not saved"));
        QCOMPARE(store.read().value()->events(100000).value().size(), before);

        answer = true;
        QTest::keyClick(roleBox, Qt::Key_S, Qt::AltModifier);
        QCOMPARE(prompts, 2);
        QVERIFY2(panel.statusText().contains("version 1"), qPrintable(panel.statusText()));
        QVERIFY2(panel.statusText().contains("A new run takes these settings."), qPrintable(panel.statusText()));  // MG-1313
        RoleConfigService svc(store, ids);
        auto cur = svc.current("bass_specialist").take();
        QVERIFY(cur && cur->consent.confirmed && cur->config.providerProfile == claude.id);
        QVERIFY(!svc.current("harmony_specialist").take());

        // T014: the saved configuration is shown unchanged; Save is disabled.
        QVERIFY(!panel.findChild<QPushButton*>("roleConfigSave")->isEnabled());
        // T013: on a computer without that profile the panel names it as not configured; nothing is substituted.
        {
            ai::ProviderProfileRegistry empty;
            RoleConfigPanel other(song, sessions, empty);
            QVERIFY(other.selectRole("bass_specialist"));
            QVERIFY2(other.statusText().contains("not configured on this computer"), qPrintable(other.statusText()));
            QVERIFY(!other.findChild<QPushButton*>("roleConfigApply")->isEnabled() || other.statusText().contains(QString::fromStdString(claude.id)));
        }

        // Apply to the session (asks consent again).
        QTest::keyClick(roleBox, Qt::Key_A, Qt::AltModifier);
        QCOMPARE(prompts, 3);
        QVERIFY2(panel.statusText().contains("2") || panel.statusText().contains("3"), qPrintable(panel.statusText()));
        const auto v = sessions.load(sid).take();
        int changed = 0;
        for (const auto& t : v.tasks) {
            if (t.record.role == "bass_specialist") {
                QCOMPARE(t.record.providerProfile, claude.id);
                ++changed;
            } else {
                QCOMPARE(t.record.providerProfile, std::string("offline"));
            }
        }
        QCOMPARE(changed, 3);
    }
};

MG_QTEST_MAIN(test_role_config_panel, TestRoleConfigPanel)
#include "test_role_config_panel.moc"
