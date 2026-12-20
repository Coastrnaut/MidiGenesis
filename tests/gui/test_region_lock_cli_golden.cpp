// MG-2107 (backlog.cap_0492c.ac01_region_lock_panel_cli_golden): adding and removing region locks in the Region Lock
// panel and with `studio lock add|remove --kind region` give the same lock state. One song, loaded in a StudioDocument
// (the panel, offscreen) and in an in-memory workspace (the studio CLI, in process); five adds (section, track, chord,
// note, range) by the panel's widgets and by `--scope`, then five removes; after every step the locks are compared as
// `id|scope|start|end|tracks|kinds|reason` lines. Wrong scope combinations are refused with the head unchanged.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QtTest>

#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "document.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "region_lock_panel.h"
#include "studio_core.h"

using namespace mg;
using namespace mg::gui;
namespace st = mg::studio;

namespace {

Composition song() {
    Composition c;
    const char* labels[] = {"verse", "chorus"};
    for (int i = 0; i < 2; ++i) {
        Section s;
        s.label = labels[i];
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "lead" : "bass";
        for (int b = 0; b < 8; ++b) tr.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b - 24 * t, 80});
        c.tracks.push_back(tr);
    }
    ChordEvent ch;
    ch.start = 0;
    ch.duration = 8 * 1920;
    ch.symbol = "C";
    c.chords.push_back(ch);
    return c;
}

QString lines(const Composition& c) {
    auto locks = regionLocksOf(c);
    if (!locks.ok()) return "malformed";
    QString out;
    for (const auto& l : locks.value()) {
        QStringList tracks;
        for (auto id : l.tracks) tracks << QString::number(id);
        out += QString("%1|%2|%3|%4|%5|%6|%7\n")
                   .arg(QString::fromStdString(l.id), QString::fromStdString(l.scope))
                   .arg(l.start)
                   .arg(l.end)
                   .arg(tracks.join(","))
                   .arg(int(l.kinds))
                   .arg(QString::fromStdString(l.reason));
    }
    return out;
}

// The CLI side: one in-memory workspace with the song committed by a person, opened by the studio CLI as project "p".
struct CliSong {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    std::int64_t ms = 1767225600000;
    std::uint64_t state = 0x2107;
    ws::IdGenerator ids{[this] { return ms += 7; },
                        [this](std::uint8_t* out, std::size_t n) {
                            for (std::size_t i = 0; i < n; ++i) {
                                state = state * 6364136223846793005ull + 1442695040888963407ull;
                                out[i] = static_cast<std::uint8_t>(state >> 56);
                            }
                            return true;
                        }};
    ws::WorkspaceService::Clock clock = [this] { return ws::UtcTime{ms += 11}; };
    bool ok = false;

    CliSong() {
        auto svc = ws::WorkspaceService::create(*store, "Region lock golden", ids, clock);
        if (!svc.ok()) return;
        auto bridge = ws::DocumentBridge::attach(svc.value(), "main");
        ok = bridge.ok() && bridge->edit(song(), "fixture").ok();
    }
    ws::Snapshot head() { return ws::WorkspaceService::open(*store, ids, clock).value().snapshot("main").value(); }
    int run(std::vector<std::string> args, std::string* text = nullptr) {
        st::Host h;
        h.program = "test_region_lock_cli_golden";
        auto s = store;
        h.openProject = [s](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
            if (dir != "p") return mg::Error{"ws.cli.not_found", "no such test project"};
            st::ProjectAccess a;
            a.store = s;
            return a;
        };
        args.insert(args.begin(), "studio");
        for (const char* a : {"--project", "p", "--json"}) args.push_back(a);
        std::ostringstream out, err;
        std::istringstream in;
        const int rc = st::run(args, h, out, err, in);
        if (text) *text = out.str() + err.str();
        return rc;
    }
    int add(std::vector<std::string> scopeArgs, std::string* text = nullptr) {
        std::vector<std::string> a = {"lock", "add", "--kind", "region"};
        a.insert(a.end(), scopeArgs.begin(), scopeArgs.end());
        a.insert(a.end(), {"--base-revision", head().revision.id.str()});
        return run(a, text);
    }
};

struct PanelStep {
    int scope, section, start, end, track;
    const char* reason;
    std::vector<std::string> cli;
};

}  // namespace

class TestRegionLockCliGolden : public QObject {
    Q_OBJECT
private slots:
    void panelAndCliGiveTheSameLocks() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        RegionLockPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        CliSong cli;
        QVERIFY(cli.ok);
        const std::string bass = std::to_string(doc.comp().tracks[1].id), lead = std::to_string(doc.comp().tracks[0].id);
        auto* scope = panel.findChild<QComboBox*>("regionLockScope");
        auto* section = panel.findChild<QComboBox*>("regionLockSection");
        auto* start = panel.findChild<QSpinBox*>("regionLockStartBar");
        auto* end = panel.findChild<QSpinBox*>("regionLockEndBar");
        auto* track = panel.findChild<QComboBox*>("regionLockTrack");
        auto* reason = panel.findChild<QLineEdit*>("regionLockReason");
        auto* add = panel.findChild<QPushButton*>("regionLockAdd");
        auto* list = panel.findChild<QListWidget*>("regionLockList");
        auto* remove = panel.findChild<QPushButton*>("regionLockRemove");
        QVERIFY(scope && section && start && end && track && reason && add && list && remove);

        // panel bars N..M (1-based, inclusive) are --start-bar N-1 --end-bar M
        const std::vector<PanelStep> steps = {
            {0, 1, 1, 1, 0, "approved chorus", {"--scope", "section", "--section", "chorus", "--reason", "approved chorus"}},
            {1, 0, 1, 2, 2, "bass intro", {"--scope", "track", "--start-bar", "0", "--end-bar", "2", "--tracks", bass, "--reason", "bass intro"}},
            {2, 0, 3, 4, 0, "harmony", {"--scope", "chord", "--start-bar", "2", "--end-bar", "4", "--reason", "harmony"}},
            {3, 0, 5, 6, 1, "hook notes", {"--scope", "note", "--start-bar", "4", "--end-bar", "6", "--tracks", lead, "--reason", "hook notes"}},
            {4, 0, 7, 8, 1, "lead outro", {"--scope", "range", "--start-bar", "6", "--end-bar", "8", "--tracks", lead, "--reason", "lead outro"}},
        };
        int n = 0;
        for (const auto& s : steps) {
            scope->setCurrentIndex(s.scope);
            section->setCurrentIndex(s.section);
            start->setValue(s.start);
            end->setValue(s.end);
            track->setCurrentIndex(s.track);
            reason->setText(s.reason);
            QTest::mouseClick(add, Qt::LeftButton);
            std::string text;
            QCOMPARE(cli.add(s.cli, &text), 0);
            ++n;
            QCOMPARE(int(regionLocksOf(doc.comp()).value().size()), n);
            QCOMPARE(lines(doc.comp()), lines(cli.head().envelope.score));
        }
        const QString all = lines(doc.comp());
        for (const char* scopeName : {"|section|", "|track|", "|chord|", "|note|", "|range|"}) QVERIFY2(all.contains(scopeName), qPrintable(all));

        for (const char* id : {"rl2", "rl4", "rl1", "rl5", "rl3"}) {
            int row = -1;
            for (int i = 0; i < list->count(); ++i)
                if (list->item(i)->data(Qt::UserRole).toString() == id) row = i;
            QVERIFY2(row >= 0, id);
            list->setCurrentRow(row);
            QTest::mouseClick(remove, Qt::LeftButton);
            std::string text;
            const int rc = cli.run({"lock", "remove", "--kind", "region", "--lock", id, "--allow-lock-override", "--base-revision",
                                    cli.head().revision.id.str()},
                                   &text);
            QVERIFY2(rc == 0, text.c_str());
            QCOMPARE(lines(doc.comp()), lines(cli.head().envelope.score));
        }
        QVERIFY(regionLocksOf(doc.comp()).value().empty());
    }

    void wrongCombinationsAreRefused() {
        CliSong cli;
        QVERIFY(cli.ok);
        const std::string before = cli.head().revision.id.str();
        const std::vector<std::vector<std::string>> bad = {
            {"--scope", "section", "--section", "chorus", "--start-bar", "0", "--end-bar", "2", "--reason", "x"},
            {"--scope", "section", "--section", "chorus", "--tracks", "1", "--reason", "x"},
            {"--scope", "section", "--reason", "x"},
            {"--scope", "track", "--start-bar", "0", "--end-bar", "2", "--reason", "x"},
            {"--scope", "note", "--start-bar", "0", "--end-bar", "2", "--reason", "x"},
            {"--scope", "chord", "--start-bar", "0", "--end-bar", "2", "--tracks", "1", "--reason", "x"},
            {"--scope", "chord", "--start-bar", "0", "--reason", "x"},
            {"--scope", "everything", "--start-bar", "0", "--end-bar", "2", "--reason", "x"},
        };
        for (const auto& b : bad) {
            std::string text;
            const int rc = cli.add(b, &text);
            QVERIFY2(rc != 0, text.c_str());
            QCOMPARE(QString::fromStdString(cli.head().revision.id.str()), QString::fromStdString(before));
        }
        QVERIFY(regionLocksOf(cli.head().envelope.score).value().empty());
    }
};

MG_QTEST_MAIN(test_region_lock_cli_golden, TestRegionLockCliGolden)
#include "test_region_lock_cli_golden.moc"
