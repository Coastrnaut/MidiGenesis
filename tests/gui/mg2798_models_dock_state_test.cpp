// MG-2798 (extends MG-117, backlog.r8_525.ac01): the Models dock no longer lists local Qwen as licence blocked. Local Qwen runs
// in a local OpenAI-compatible server (for example LM Studio on loopback), an approved provider; the MG-117 Round 3 dock showed
// a read-only manifest table whose only row was a Qwen candidate marked "blocked: ..." under "License status" (removed with the
// models/ folder on 2026-12-03, 02e3566725). Offscreen, offline: a temporary settings file and an in-memory credential store,
// never the person's own; no request is sent (testConnection is never called), nothing is downloaded.
//   freshDockShowsNoLicenceBlock: every shown text (labels, buttons, choice items, list items, table headers and cells,
//     tooltips) holds no licence-blocked text; the local provider choice is present and enabled; no network object; no
//     model download offered. One approved local-network server is added first so its list entry is read too.
//   gateReasonNeverLicence: the local endpoint gate reason in three states never names a licence; the ready state is empty.
//   plantedFaultsCaught: (a) the MG-117 manifest table with a blocked Qwen row added back and (b) the local provider choice
//     disabled are both rejected by the same oracles.
#include "mg_test_main.h"
#include <cstdio>

#include <QAbstractButton>
#include <QComboBox>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QStandardItemModel>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/qt/credentials.h"
#include "panels.h"

using namespace mg;
using namespace mg::gui;

namespace {
class MemoryStore : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString& t) const override {
        if (!m_.contains(t)) return std::nullopt;
        return m_.value(t);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        m_[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return bool(m_.remove(t)); }
    QString backendName() const override { return "memory"; }

private:
    QHash<QString, QString> m_;
};

QStringList shownTexts(const QWidget* root) {
    QStringList out;
    auto add = [&](const QString& s) {
        if (!s.trimmed().isEmpty()) out << s;
    };
    for (auto* w : root->findChildren<QWidget*>()) add(w->toolTip());
    for (auto* l : root->findChildren<QLabel*>()) add(l->text());
    for (auto* b : root->findChildren<QAbstractButton*>()) add(b->text());
    for (auto* c : root->findChildren<QComboBox*>())
        for (int i = 0; i < c->count(); ++i) add(c->itemText(i));
    for (auto* l : root->findChildren<QListWidget*>())
        for (int i = 0; i < l->count(); ++i) add(l->item(i)->text());
    for (auto* t : root->findChildren<QTableWidget*>()) {
        for (int c = 0; c < t->columnCount(); ++c)
            if (auto* h = t->horizontalHeaderItem(c)) add(h->text());
        for (int r = 0; r < t->rowCount(); ++r)
            for (int c = 0; c < t->columnCount(); ++c)
                if (auto* it = t->item(r, c)) add(it->text());
    }
    return out;
}

// Oracle (spec Clarifications): "blocked" with a licence word or Qwen, or a licence-status header.
QString licenceBlocked(const QStringList& texts) {
    for (const auto& s : texts) {
        const QString l = s.toLower();
        if (l.contains("blocked") && (l.contains("licen") || l.contains("qwen"))) return s;
        if (l.trimmed() == "license status" || l.trimmed() == "licence status") return s;
    }
    return QString();
}

bool localProviderOk(const QWidget* dock) {
    auto* kind = dock->findChild<QComboBox*>("providerKind");
    if (!kind) return false;
    const int i = kind->findData(int(qt::ProviderChoice::LocalCompatible));
    if (i < 0) return false;
    auto* model = qobject_cast<QStandardItemModel*>(kind->model());
    return !model || (model->item(i) && model->item(i)->isEnabled());
}

int networkObjects(const QObject* root) {
    int n = 0;
    for (auto* o : root->findChildren<QObject*>())
        if (o->inherits("QNetworkAccessManager")) ++n;
    return n;
}
}  // namespace

class TestMg2798ModelsDockState : public QObject {
    Q_OBJECT
private slots:
    void freshDockShowsNoLicenceBlock() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        ModelManager m(d.filePath("settings.ini"), nullptr, std::make_shared<MemoryStore>(), "mg2798-test");
        QVERIFY(m.addLocalProfile("192.168.1.20", 1234, "studio computer"));
        const QStringList texts = shownTexts(&m);
        QVERIFY2(texts.size() > 10, "too few texts collected");
        const QString bad = licenceBlocked(texts);
        QVERIFY2(bad.isEmpty(), qPrintable("licence-blocked text shown: " + bad));
        QVERIFY2(localProviderOk(&m), "the local OpenAI-compatible provider choice is missing or disabled");
        QCOMPARE(networkObjects(&m), 0);
        for (const auto& s : texts) {
            const QString l = s.toLower();
            QVERIFY2(!(l.contains("download") && (l.contains("model") || l.contains("weights")) && !l.contains("nothing is downloaded")),
                     qPrintable("a model download is offered: " + s));
        }
    }
    void gateReasonNeverLicence() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        ModelManager m(d.filePath("settings.ini"), nullptr, std::make_shared<MemoryStore>(), "mg2798-test");
        const QString none = m.llmGateReason();
        m.setEndpoint("http://127.0.0.1:1234/v1");
        m.setNetworkMode(qt::NetworkMode::Offline);
        const QString offline = m.llmGateReason();
        m.setNetworkMode(qt::NetworkMode::LocalOnly);
        m.setModelName("local-model");
        const QString ready = m.llmGateReason();
        for (const auto& r : {none, offline, ready}) QVERIFY2(!r.toLower().contains("licen"), qPrintable("licence gate: " + r));
        QVERIFY2(!none.isEmpty() && !offline.isEmpty(), "the unconfigured and offline states must give a reason");
        QVERIFY2(ready.isEmpty(), qPrintable("loopback + local only still gated: " + ready));
        QCOMPARE(networkObjects(&m), 0);
    }
    void plantedFaultsCaught() {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        {
            ModelManager m(d.filePath("a.ini"), nullptr, std::make_shared<MemoryStore>(), "mg2798-test");
            auto* t = new QTableWidget(1, 4, &m);  // the MG-117 manifest table, as built before 02e3566725
            t->setHorizontalHeaderLabels({"Entry", "Kind", "Supported", "License status"});
            t->setItem(0, 0, new QTableWidgetItem("qwen-candidate"));
            t->setItem(0, 1, new QTableWidgetItem("llm"));
            t->setItem(0, 2, new QTableWidgetItem("no (removed)"));
            t->setItem(0, 3, new QTableWidgetItem("blocked: license not approved"));
            const bool caught = !licenceBlocked(shownTexts(&m)).isEmpty();
            std::printf("planted fault (manifest table with blocked Qwen row): %s\n", caught ? "caught" : "MISSED");
            QVERIFY(caught);
        }
        {
            ModelManager m(d.filePath("b.ini"), nullptr, std::make_shared<MemoryStore>(), "mg2798-test");
            auto* kind = m.findChild<QComboBox*>("providerKind");
            QVERIFY(kind);
            auto* model = qobject_cast<QStandardItemModel*>(kind->model());
            QVERIFY(model);
            model->item(kind->findData(int(qt::ProviderChoice::LocalCompatible)))->setEnabled(false);
            const bool caught = !localProviderOk(&m);
            std::printf("planted fault (local provider disabled): %s\n", caught ? "caught" : "MISSED");
            QVERIFY(caught);
        }
    }
};

MG_QTEST_MAIN(mg2798_models_dock_state, TestMg2798ModelsDockState)
#include "mg2798_models_dock_state_test.moc"
