// ux_inventory: MG-302 baseline UX inventory of the live studio window.
//
//   ux_inventory [--json OUT.json] [--screenshots DIR] [--no-triggers]
//
// Builds the real mg::gui::MainWindow with isolated temporary settings, journal, library and extension folder, an
// in-memory credential store (never Windows Credential Manager), no audio device and no autosave. The window is
// "shown" with Qt::WA_DontShowOnScreen, so nothing appears on the desktop. It writes:
//   --json         menus, actions, docks, dock/central controls, widget-local shortcuts and dialogs. Dialogs are found
//                  live by triggering each menu action (except Quit/Play/Stop) on the offscreen platform: a poller
//                  records and rejects any modal dialog the action opens (QDialog::done, nothing is accepted) and
//                  records/closes new non-modal dialogs. Static dialogs that only panels open are added later by the
//                  source scan of `mg_repo_check ux-inventory`.
//   --screenshots  PNGs rendered by QWidget::grab() of the live widgets (window in three themes, each dock in the
//                  light theme) plus manifest.json labelling each image "actual" with method and platform.
// Exit codes: 0 ok, 1 enumeration error, 2 usage, 3 path leak in output. No network object may exist (exit 1).
#include "mg_test_main.h"
#include <QScrollArea>
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QGroupBox>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPointer>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollBar>
#include <QSet>
#include <QShortcut>
#include <QStyle>
#include <QStyleHints>
#include <QSplitter>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QTimer>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>

#include "accessible_naming.h"
#include "mainwindow.h"

namespace {

using mg::Result;

class MemoryStore : public mg::qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return false; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return QStringLiteral("ux-inventory memory store (empty)"); }
};

QString clean(QString s) {
    s.replace(QStringLiteral("&&"), QStringLiteral("\x01"));
    s.remove(QLatin1Char('&'));
    s.replace(QStringLiteral("\x01"), QStringLiteral("&"));
    return s.simplified();
}

QString mnemonicOf(const QString& s) {
    for (int i = 0; i + 1 < s.size(); ++i) {
        if (s[i] != QLatin1Char('&')) continue;
        if (s[i + 1] == QLatin1Char('&')) { ++i; continue; }
        return s[i + 1].toUpper();
    }
    return {};
}

QString shortClass(const QObject* o) {
    QString c = QString::fromLatin1(o->metaObject()->className());
    const int k = c.lastIndexOf(QStringLiteral("::"));
    return k >= 0 ? c.mid(k + 2) : c;
}

QString areaName(Qt::DockWidgetArea a) {
    switch (a) {
        case Qt::LeftDockWidgetArea: return QStringLiteral("left");
        case Qt::RightDockWidgetArea: return QStringLiteral("right");
        case Qt::TopDockWidgetArea: return QStringLiteral("top");
        case Qt::BottomDockWidgetArea: return QStringLiteral("bottom");
        default: return QStringLiteral("none");
    }
}

QString seqText(const QList<QKeySequence>& ks, QKeySequence::SequenceFormat f) {
    QStringList out;
    for (const auto& k : ks)
        if (!k.isEmpty()) out << k.toString(f);
    return out.join(QStringLiteral(", "));
}

bool isQtInternalName(const QString& n) { return n.isEmpty() || n.startsWith(QStringLiteral("qt_")); }

// Interactive control classification (spec clarification). Returns an empty string for non-controls.
QString controlKind(QWidget* w) {
    if (qobject_cast<QScrollBar*>(w) || qobject_cast<QHeaderView*>(w)) return {};
    if (qobject_cast<QAbstractButton*>(w)) return QStringLiteral("button");
    if (qobject_cast<QComboBox*>(w)) return QStringLiteral("combo");
    if (qobject_cast<QAbstractSpinBox*>(w)) return QStringLiteral("spin");
    if (qobject_cast<QLineEdit*>(w)) return QStringLiteral("line");
    if (qobject_cast<QPlainTextEdit*>(w) || qobject_cast<QTextEdit*>(w)) return QStringLiteral("text");
    if (qobject_cast<QAbstractSlider*>(w)) return QStringLiteral("slider");
    if (qobject_cast<QAbstractItemView*>(w)) return QStringLiteral("view");
    if (qobject_cast<QTabWidget*>(w)) return QStringLiteral("tabs");
    if (qobject_cast<QTabBar*>(w)) return QStringLiteral("tabbar");
    if (auto* g = qobject_cast<QGroupBox*>(w); g && g->isCheckable()) return QStringLiteral("group");
    // Custom painted editors of the studio (timeline, piano roll, plots) are task controls too.
    const QString cls = QString::fromLatin1(w->metaObject()->className());
    if (cls.startsWith(QStringLiteral("mg::gui::")) && w->focusPolicy() != Qt::NoFocus) return QStringLiteral("custom");
    return {};
}

QString controlText(QWidget* w) {
    if (auto* b = qobject_cast<QAbstractButton*>(w)) return clean(b->text());
    if (auto* g = qobject_cast<QGroupBox*>(w)) return clean(g->title());
    if (auto* l = qobject_cast<QLineEdit*>(w)) return l->placeholderText().simplified();  // never the content
    if (auto* p = qobject_cast<QPlainTextEdit*>(w)) return p->placeholderText().simplified();
    if (auto* t = qobject_cast<QTextEdit*>(w)) return t->placeholderText().simplified();
    if (auto* tw = qobject_cast<QTabWidget*>(w)) {
        QStringList tabs;
        for (int i = 0; i < tw->count(); ++i) tabs << clean(tw->tabText(i));
        return tabs.join(QStringLiteral(" | "));
    }
    if (auto* tb = qobject_cast<QTabBar*>(w)) {
        QStringList tabs;
        for (int i = 0; i < tb->count(); ++i) tabs << clean(tb->tabText(i));
        return tabs.join(QStringLiteral(" | "));
    }
    return {};
}

struct Collector {
    QJsonArray controls;
    std::map<QString, std::map<QString, int>> typeCounter;  // owner -> short class -> count
    std::map<QString, QSet<QString>> usedKeys;               // owner -> keys

    QString keyFor(const QString& owner, QWidget* w, const QString& text) {
        const QString cls = shortClass(w);
        int& n = typeCounter[owner][cls];
        ++n;
        QString key;
        if (!isQtInternalName(w->objectName())) key = w->objectName();
        else {
            QString label = text.isEmpty() ? w->accessibleName().simplified() : text;
            label.replace(QLatin1Char('`'), QLatin1Char('\''));
            label.replace(QLatin1Char('|'), QLatin1Char(';'));  // ids stay safe inside Markdown tables
            if (label.size() > 40) label = label.left(40).trimmed();
            key = label.isEmpty() ? QStringLiteral("%1#%2").arg(cls).arg(n) : QStringLiteral("%1:%2").arg(cls, label);
        }
        QString unique = key;
        for (int k = 2; usedKeys[owner].contains(unique); ++k) unique = QStringLiteral("%1~%2").arg(key).arg(k);
        usedKeys[owner].insert(unique);
        return unique;
    }

    void walk(const QString& owner, QWidget* root, QWidget* w) {
        for (QObject* o : w->children()) {
            auto* c = qobject_cast<QWidget*>(o);
            if (c && !c->isWindow()) visit(owner, root, c);  // dialogs parented to a panel are separate windows
        }
    }

    // Records w if it is an interactive control (without descending into its internals), else walks its children.
    void visit(const QString& owner, QWidget* root, QWidget* c) {
        const QString kind = controlKind(c);
        if (kind.isEmpty()) { walk(owner, root, c); return; }
        if (kind == QStringLiteral("tabbar") && qobject_cast<QTabWidget*>(c->parentWidget())) return;  // part of its QTabWidget
        const QString text = controlText(c);
        QJsonObject j;
        j["owner"] = owner;
        j["key"] = keyFor(owner, c, text);
        j["type"] = QString::fromLatin1(c->metaObject()->className());
        j["kind"] = kind;
        j["text"] = text;
        j["tool_tip"] = c->toolTip().simplified();
        j["accessible_name"] = c->accessibleName().simplified();
        j["spoken_name"] = mg::gui::spokenName(c);  // MG-529: the name Qt exposes to assistive technology
        j["has_object_name"] = !isQtInternalName(c->objectName());
        j["has_accessible_name"] = !c->accessibleName().trimmed().isEmpty();
        j["enabled"] = c->isEnabled();
        j["hidden"] = !c->isVisibleTo(root);
        j["focusable"] = c->focusPolicy() != Qt::NoFocus;
        controls.append(j);
        if (kind == QStringLiteral("tabs")) {  // descend into tab pages, not into the tab bar
            auto* tw = qobject_cast<QTabWidget*>(c);
            for (int i = 0; i < tw->count(); ++i) visit(owner, root, tw->widget(i));
        } else if (kind == QStringLiteral("group")) {
            walk(owner, root, c);
        }
    }
};

QJsonArray localShortcuts(QMainWindow* mw, const QSet<QAction*>& menuActions) {
    auto ownerOf = [mw](QObject* o) {
        for (QObject* p = o; p && p != mw; p = p->parent())
            if (auto* d = qobject_cast<QDockWidget*>(p)) return QStringLiteral("dock:%1").arg(d->objectName());
        return QStringLiteral("window");
    };
    QJsonArray out;
    for (auto* s : mw->findChildren<QShortcut*>()) {
        QJsonObject j;
        j["owner"] = ownerOf(s);
        j["kind"] = QStringLiteral("QShortcut");
        j["sequence"] = s->key().toString(QKeySequence::PortableText);
        j["sequence_native"] = s->key().toString(QKeySequence::NativeText);
        const auto ctx = s->context();
        j["context"] = ctx == Qt::WidgetShortcut ? "widget" : ctx == Qt::WidgetWithChildrenShortcut ? "widget-with-children"
                     : ctx == Qt::WindowShortcut ? "window" : "application";
        out.append(j);
    }
    for (auto* a : mw->findChildren<QAction*>()) {
        if (menuActions.contains(a) || a->shortcut().isEmpty() || a->menu()) continue;
        QJsonObject j;
        j["owner"] = ownerOf(a);
        j["kind"] = QStringLiteral("QAction:%1").arg(clean(a->text()));
        j["sequence"] = seqText(a->shortcuts(), QKeySequence::PortableText);
        j["sequence_native"] = seqText(a->shortcuts(), QKeySequence::NativeText);
        j["context"] = "action";
        out.append(j);
    }
    return out;
}

QJsonObject dialogRecord(QWidget* d, const QString& entry) {
    QJsonObject j;
    const QString cls = shortClass(d);
    const bool standard = cls.startsWith(QLatin1Char('Q'));
    const QString title = d->windowTitle().simplified();
    j["name"] = standard ? QStringLiteral("%1:%2").arg(cls, title) : cls;
    j["class"] = QString::fromLatin1(d->metaObject()->className());
    j["title"] = title;
    j["entry"] = entry;
    j["modal"] = d->isModal();
    QJsonArray controls;
    if (!standard) {  // Qt's own standard dialogs are recorded by class and title only
        Collector c;
        c.walk(cls, d, d);
        controls = c.controls;
    }
    j["controls"] = controls;
    return j;
}

bool writeFileAtomic(const QString& path, const QByteArray& data) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(data);
    return f.commit();
}

int fail(const QString& msg, int code = 1) {
    std::fprintf(stderr, "ERROR %s\n", qPrintable(msg));
    return code;
}

}  // namespace

MG_TEST_MAIN_ARGS(ux_inventory, int argc, char** argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);  // headless: Qt widget dialogs, never OS pickers
    QApplication app(argc, argv);
    MG_QTEST_FONT_SETUP  // off Windows: the fixed test font of the GUI tests, so layout-dependent state matches Windows
    QApplication::setApplicationName(QStringLiteral("MidiGenesis UX inventory"));
    QApplication::setOrganizationName(QStringLiteral("MidiGenesis"));
    QString jsonOut, shotDir;
    bool triggers = true;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        const bool hasValue = i + 1 < args.size();
        if (args[i] == QStringLiteral("--json") && hasValue) jsonOut = args[++i];
        else if (args[i] == QStringLiteral("--screenshots") && hasValue) shotDir = args[++i];
        else if (args[i] == QStringLiteral("--no-triggers")) triggers = false;
        else return fail(QStringLiteral("usage: ux_inventory [--json OUT] [--screenshots DIR] [--no-triggers]"), 2);
    }
    if (jsonOut.isEmpty() && shotDir.isEmpty()) return fail(QStringLiteral("nothing to do (--json and/or --screenshots)"), 2);
    const QString platform = QGuiApplication::platformName();
    if (triggers && platform != QStringLiteral("offscreen")) triggers = false;  // never pop dialogs on a real desktop

    // A dev key in the environment would change provider panel state; the inventory must not depend on it.
    qunsetenv(mg::qt::kDevKeyEnvironmentVariable);

    QTemporaryDir tmp;
    if (!tmp.isValid()) return fail(QStringLiteral("cannot create a temporary directory"));
    QDir(tmp.path()).mkpath(QStringLiteral("extensions"));
    mg::gui::MainWindow::Options o;
    o.settingsFile = tmp.filePath(QStringLiteral("settings.ini"));
    o.journalPath = tmp.filePath(QStringLiteral("recovery.mgj"));
    o.libraryPath = tmp.filePath(QStringLiteral("library.sqlite"));
    o.extensionDir = tmp.filePath(QStringLiteral("extensions"));
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = QStringLiteral("MidiGenesis/ux-inventory");

    QJsonObject root;
    QJsonArray dialogs;
    QJsonArray shots;
    {
        mg::gui::MainWindow mw(o);
        mw.setRecoveryDecider([] { return false; });
        mw.setCloseDecider([] { return 1; });
        mw.setConsentPrompter([](const mg::qt::ConsentRequest&) { return mg::qt::ConsentScope::None; });

        // Dock open state as constructed, before any layout pass.
        std::map<QString, bool> openState;
        const auto docks = mw.findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly);
        for (auto* d : docks) openState[d->objectName()] = !d->isHidden();

        mw.setAttribute(Qt::WA_DontShowOnScreen);
        mw.show();
        QApplication::processEvents();

        if (!mw.findChildren<QNetworkAccessManager*>().isEmpty())
            return fail(QStringLiteral("network object present in the studio window"));

        // Window
        QJsonObject win;
        win["objectName"] = mw.objectName();
        win["title"] = QStringLiteral("MidiGenesis Studio");  // the title gains the song name once a song is loaded
        win["accessibleName"] = mw.accessibleName();
        QJsonArray central;
        Collector centralC;
        if (auto* split = qobject_cast<QSplitter*>(mw.centralWidget())) {
            for (int i = 0; i < split->count(); ++i) central.append(shortClass(split->widget(i)));
            centralC.visit(QStringLiteral("central"), mw.centralWidget(), mw.centralWidget());
        }
        win["central"] = central;
        root["window"] = win;
        root["platform"] = platform;
        root["qt_version"] = QString::fromLatin1(qVersion());  // shortcut texts differ between Qt releases

        // Menus and actions
        QJsonArray menus, actions;
        QSet<QAction*> menuActions;
        QString menuError;
        std::function<void(QMenu*, const QString&)> walkMenu = [&](QMenu* m, const QString& path) {
            QJsonArray ids;
            for (QAction* a : m->actions()) {
                if (a->isSeparator()) continue;
                menuActions.insert(a);
                if (a->menu()) { walkMenu(a->menu(), path + QLatin1Char('/') + clean(a->text())); continue; }
                if (a->objectName().isEmpty()) return void(std::fprintf(stderr, "ERROR action without objectName in %s\n", qPrintable(path)));
                QJsonObject j;
                j["objectName"] = a->objectName();
                j["menu"] = path;
                j["text"] = clean(a->text());
                j["mnemonic"] = mnemonicOf(a->text());
                j["shortcut"] = seqText(a->shortcuts(), QKeySequence::PortableText);
                j["shortcut_native"] = seqText(a->shortcuts(), QKeySequence::NativeText);
                j["checkable"] = a->isCheckable();
                j["status_tip"] = a->statusTip().simplified();
                actions.append(j);
                ids.append(a->objectName());
            }
            QJsonObject mj;
            mj["title"] = path;
            mj["mnemonic"] = mnemonicOf(m->title());
            mj["actions"] = ids;
            menus.append(mj);
        };
        for (QAction* top : mw.menuBar()->actions())
            if (top->menu()) walkMenu(top->menu(), clean(top->menu()->title()));
        if (!menuError.isEmpty()) return fail(menuError);
        root["menus"] = menus;
        root["actions"] = actions;

        // Docks and their controls
        QJsonArray dockArr;
        Collector dockC;
        for (auto* d : docks) {
            QJsonObject j;
            j["objectName"] = d->objectName();
            j["title"] = d->windowTitle();
            j["accessible_name"] = d->accessibleName();
            j["area"] = areaName(mw.dockWidgetArea(d));
            QStringList group;
            for (auto* t : mw.tabifiedDockWidgets(d)) group << t->objectName();
            group.sort();
            j["tab_group"] = QJsonArray::fromStringList(group);
            j["visible"] = openState[d->objectName()];
            j["raised"] = d->isVisible() && !d->visibleRegion().isEmpty();
            // MG-534: panels sit in a frameless scroll area inside their dock; the panel is the scroll area's widget.
            QWidget* panel = d->widget();
            if (auto* sa = qobject_cast<QScrollArea*>(panel); sa && sa->widget()) panel = sa->widget();
            j["panel_type"] = panel ? QString::fromLatin1(panel->metaObject()->className()) : QString();
            j["closable"] = d->features().testFlag(QDockWidget::DockWidgetClosable);
            j["floatable"] = d->features().testFlag(QDockWidget::DockWidgetFloatable);
            dockArr.append(j);
            if (panel) dockC.visit(d->objectName(), panel, panel);
        }
        root["docks"] = dockArr;
        QJsonArray allControls = centralC.controls;
        for (const auto& c : dockC.controls) allControls.append(c);
        root["controls"] = allControls;
        root["local_shortcuts"] = localShortcuts(&mw, menuActions);

        // Screenshots (before triggers change any state)
        if (!shotDir.isEmpty()) {
            QDir().mkpath(shotDir);
            const QString method = QStringLiteral("QWidget::grab() of the live widget; window shown with WA_DontShowOnScreen (not on the desktop)");
            auto save = [&](QWidget* w, const QString& subject, const QString& theme, const QString& base) -> bool {
                QApplication::processEvents();
                const QPixmap pm = w->grab();
                if (pm.isNull()) return false;
                const QString file = QStringLiteral("%1-%2.png").arg(base, platform);
                const QString path = QDir(shotDir).filePath(file);
                if (!pm.save(path, "PNG")) return false;
                QFile f(path);
                if (!f.open(QIODevice::ReadOnly)) return false;
                const QByteArray bytes = f.readAll();
                QJsonObject m;
                m["file"] = file;
                m["label"] = QStringLiteral("actual");
                m["method"] = method;
                m["platform"] = platform;
                m["app_theme"] = theme;  // MainWindow::applyTheme palette; the platform style may still follow the OS scheme
                const auto scheme = QGuiApplication::styleHints()->colorScheme();
                m["system_color_scheme"] = scheme == Qt::ColorScheme::Dark ? "dark" : scheme == Qt::ColorScheme::Light ? "light" : "unknown";
                m["style"] = QApplication::style() ? QApplication::style()->name() : QString();
                m["subject"] = subject;
                m["width"] = pm.width();
                m["height"] = pm.height();
                m["device_pixel_ratio"] = pm.devicePixelRatio();
                m["bytes"] = static_cast<double>(bytes.size());
                m["sha256"] = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
                shots.append(m);
                return true;
            };
            for (const QString& theme : {QStringLiteral("light"), QStringLiteral("dark"), QStringLiteral("high-contrast")}) {
                mw.applyTheme(theme);
                if (!save(&mw, QStringLiteral("window"), theme, QStringLiteral("window-%1").arg(theme)))
                    return fail(QStringLiteral("cannot capture the main window (%1)").arg(theme));
            }
            mw.applyTheme(QStringLiteral("light"));
            for (auto* d : docks) {
                d->show();
                d->raise();
                if (!save(d, QStringLiteral("dock:%1").arg(d->objectName()), QStringLiteral("light"), QStringLiteral("dock-%1").arg(d->objectName())))
                    return fail(QStringLiteral("cannot capture dock %1").arg(d->objectName()));
            }
            QJsonDocument doc(shots);
            if (!writeFileAtomic(QDir(shotDir).filePath(QStringLiteral("manifest.json")), doc.toJson(QJsonDocument::Indented)))
                return fail(QStringLiteral("cannot write the screenshot manifest"));
        }

        // Dialogs reachable from menu actions (offscreen only).
        if (triggers) {
            QSet<QWidget*> before;
            for (auto* w : QApplication::topLevelWidgets()) before.insert(w);
            QString currentEntry;
            QSet<QWidget*> handled;
            QTimer poll;
            poll.setInterval(20);
            QObject::connect(&poll, &QTimer::timeout, [&] {
                QWidget* m = QApplication::activeModalWidget();
                if (!m) return;
                if (!handled.contains(m)) {
                    // MAC-TEST-026 D (fix round F5): forget a handled dialog once it is destroyed. The static QFileDialog
                    // getters delete their dialog after exec(), and the allocator may hand the next dialog the same
                    // address (seen on macOS: "Export production MIDI into" right after "Export production bundle
                    // into" was taken for the old pointer and never recorded). Windows recorded both; unchanged there.
                    handled.insert(m);
                    QObject::connect(m, &QObject::destroyed, &poll, [&handled, m] { handled.remove(m); });
                    dialogs.append(dialogRecord(m, currentEntry));
                }
                if (auto* dlg = qobject_cast<QDialog*>(m)) dlg->done(QDialog::Rejected);
                else m->close();
            });
            poll.start();
            QTimer watchdog;
            watchdog.setSingleShot(true);
            QObject::connect(&watchdog, &QTimer::timeout, [] {
                std::fprintf(stderr, "ERROR watchdog: a dialog could not be dismissed\n");
                std::fflush(stderr);
                std::_Exit(1);
            });
            const QSet<QString> skip{QStringLiteral("actionQuit"), QStringLiteral("actionPlay"), QStringLiteral("actionStop")};
            for (const auto& a : actions) {
                const QString name = a.toObject()["objectName"].toString();
                if (skip.contains(name)) continue;
                auto* act = mw.findChild<QAction*>(name);
                if (!act) return fail(QStringLiteral("action %1 not found").arg(name));
                currentEntry = QStringLiteral("action:%1").arg(name);
                watchdog.start(30000);
                act->trigger();
                QApplication::processEvents();
                watchdog.stop();
                for (auto* w : QApplication::topLevelWidgets()) {
                    if (before.contains(w) || handled.contains(w) || !w->isVisible() || !qobject_cast<QDialog*>(w)) continue;
                    handled.insert(w);
                    QObject::connect(w, &QObject::destroyed, &poll, [&handled, w] { handled.remove(w); });
                    dialogs.append(dialogRecord(w, currentEntry));
                    w->close();
                }
            }
            poll.stop();
            if (!mw.findChildren<QNetworkAccessManager*>().isEmpty())
                return fail(QStringLiteral("network object created while triggering actions"));
        }
        root["dialogs"] = dialogs;
        root["dialog_discovery"] = triggers ? QStringLiteral("menu actions triggered on the offscreen platform")
                                            : QStringLiteral("not run (non-offscreen platform or --no-triggers)");
        mw.hide();
    }

    if (!jsonOut.isEmpty()) {
        const QByteArray out = QJsonDocument(root).toJson(QJsonDocument::Indented);
        const QString text = QString::fromUtf8(out);
        const QString tmpPath = QDir::fromNativeSeparators(tmp.path());
        static const QRegularExpression drivePath(QStringLiteral(R"((?<![A-Za-z])[A-Za-z]:[\\/])"));
        for (const QString& line : text.split(QLatin1Char('\n'))) {
            if (line.contains(tmpPath, Qt::CaseInsensitive) || line.contains(QDir::toNativeSeparators(tmp.path()), Qt::CaseInsensitive) ||
                drivePath.match(line).hasMatch() || line.contains(QStringLiteral("\\\\Users\\\\"), Qt::CaseInsensitive)) {
                const QString key = line.section(QLatin1Char('"'), 1, 1);  // name the field, never print the value
                return fail(QStringLiteral("output would contain an absolute path (field \"%1\")").arg(key), 3);
            }
        }
        if (!writeFileAtomic(jsonOut, out)) return fail(QStringLiteral("cannot write %1").arg(jsonOut));
    }
    std::printf("ux_inventory ok: platform=%s screenshots=%lld dialogs=%lld\n", qPrintable(platform),
                static_cast<long long>(shots.size()), static_cast<long long>(dialogs.size()));
    return 0;
}
