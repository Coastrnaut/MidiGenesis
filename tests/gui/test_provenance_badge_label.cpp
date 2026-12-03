// MG-471 provenance badge label (offscreen): every author kind shows its symbol and text in the kind's token colour of
// the light theme, the accessible name is the full badge text, mock and replay labels name no model, and a high-contrast
// palette switches to the high-contrast tokens.
#include "mg_test_main.h"
#include <QtTest>

#include "accessible_naming.h"
#include "midigenesis/orchestration/agent_viz.h"
#include "provenance_badge_label.h"
#include "theme_palette.h"

using namespace mg;
using namespace mg::gui;

class TestProvenanceBadgeLabel : public QObject {
    Q_OBJECT
private slots:
    void everyKind() {
        ProvenanceBadgeLabel label;
        label.show();
        QVERIFY(QTest::qWaitForWindowExposed(&label));
        for (auto k : {orch::AuthorKind::Person, orch::AuthorKind::Claude, orch::AuthorKind::Qwen, orch::AuthorKind::LocalModel,
                       orch::AuthorKind::Algorithmic, orch::AuthorKind::Mock, orch::AuthorKind::Replay, orch::AuthorKind::UnknownProvider,
                       orch::AuthorKind::System}) {
            orch::ProvenanceBadge b;
            b.kind = k;
            if (b.realModel()) b.model = "model-x";
            label.setBadge(b);
            const QString text = QString::fromStdString(b.text());
            QCOMPARE(label.text(), text);
            QCOMPARE(label.accessibleName(), text);
            const auto token = orch::vizCue(orch::authorKindWord(k)).colorToken;
            QCOMPARE(label.badgeColor(), QColor(QString::fromStdString(*orch::vizThemeColor("light", token))));
            if (k == orch::AuthorKind::Mock || k == orch::AuthorKind::Replay) QVERIFY(!label.text().contains("model-x"));
        }
        QVERIFY(namingDefects(&label).isEmpty());
    }

    void highContrastTokens() {
        ProvenanceBadgeLabel label;
        label.setPalette(tokenPalette("high-contrast"));
        orch::ProvenanceBadge b;
        b.kind = orch::AuthorKind::Claude;
        label.setBadge(b);
        const auto token = orch::vizCue("Claude").colorToken;
        QCOMPARE(label.badgeColor(), QColor(QString::fromStdString(*orch::vizThemeColor("high-contrast", token))));
    }
};

MG_QTEST_MAIN(test_provenance_badge_label, TestProvenanceBadgeLabel)
#include "test_provenance_badge_label.moc"
