// MG-552 task success harness framework (see harness.h). Scripted automation of the UI; not a usability result.
#include "harness.h"

#include <QAbstractItemView>
#include <QAction>
#include <QComboBox>
#include <QApplication>
#include <QProgressDialog>
#include <QDeadlineTimer>
#include <QDialog>
#include <QDir>
#include <QMenu>
#include <QMenuBar>
#include <QNetworkAccessManager>
#include <QtTest>
#include <chrono>
#include <map>

#include "ai_answer_box.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/credentials.h"

namespace mg::harness {

namespace {

class CountingCredentialStore : public qt::CredentialStore {
public:
    // MG-606: a keeping store (Journey::keepCredentials) holds what is written in memory for the run, so a connection
    // that stores a fake key can read it back; the default store stays empty (MG-553 oracles unchanged).
    explicit CountingCredentialStore(bool keep = false) : keep_(keep) {}
    std::optional<QString> read(const QString& target) const override {
        ++reads;
        if (!keep_) return std::nullopt;
        auto it = items_.find(target);
        return it == items_.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& target, const QString& secret) override {
        ++writes;
        if (!keep_) return false;
        items_[target] = secret;
        return true;
    }
    Result<bool> remove(const QString& target) override { return keep_ && items_.erase(target) > 0; }
    QString backendName() const override {
        return keep_ ? QStringLiteral("task harness memory store (kept for the run, counting)") : QStringLiteral("task harness memory store (empty, counting)");
    }
    mutable int reads = 0;
    int writes = 0;
    std::size_t size() const { return items_.size(); }

private:
    bool keep_ = false;
    std::map<QString, QString> items_;
};

QString clean(QString s) {
    s.remove(QLatin1Char('&'));
    return s.simplified();
}

// Finds the chain of menus from a menu-bar title down to the menu that holds `a`.
bool menuChain(QMenu* m, QAction* a, std::vector<QMenu*>& chain) {
    chain.push_back(m);
    for (QAction* x : m->actions()) {
        if (x == a) return true;
        if (x->menu() && menuChain(x->menu(), a, chain)) return true;
    }
    chain.pop_back();
    return false;
}

}  // namespace

int noteCount(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += static_cast<int>(t.notes.size());
    return n;
}

std::string songJson(const Composition& c) { return mg::toJson(c).dump(); }

Composition sampleSong(std::uint64_t seed) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8,chorus:8,outro:4";
    r.seed = seed;
    auto c = gen::composeSong(r);
    return c ? c.value() : Composition{};
}

bool setupSong(Harness& h, std::uint64_t seed, const QString& label) {
    Composition c = sampleSong(seed);
    if (c.tracks.empty()) return false;
    h.doc()->setComposition(c, label);
    QString why;
    return h.doc()->flushAutosave(&why) && !h.doc()->hasPendingEdits();
}

QJsonObject countsJson(const Counts& c, int primary, int steps) {
    QJsonObject o{{"clicks", c.clicks}, {"key_chords", c.keyChords}, {"keystrokes", c.keystrokes}, {"typed_chars", c.typedChars},
                  {"dialogs", c.dialogs}};
    if (primary >= 0) o["primary"] = primary;
    if (steps >= 0) o["steps"] = steps;
    return o;
}

QJsonObject toJson(const RunRecord& r) {
    QJsonArray steps, oracles;
    Counts t;
    int primary = 0;
    for (const auto& s : r.steps) {
        QJsonObject o{{"id", s.id}, {"method", s.method}, {"primary", s.primary}, {"counts", countsJson(s.counts)},
                      {"outcome", s.outcome}, {"detail", s.detail}};
        if (s.outcome == QLatin1String("gap")) {
            o["missing"] = s.missing;
            o["owner"] = s.owner;
        }
        steps.append(o);
        t.clicks += s.counts.clicks;
        t.keyChords += s.counts.keyChords;
        t.keystrokes += s.counts.keystrokes;
        t.typedChars += s.counts.typedChars;
        t.dialogs += s.counts.dialogs;
        primary += s.primary ? 1 : 0;
    }
    for (const auto& o : r.oracles) oracles.append(QJsonObject{{"name", o.name}, {"ok", o.ok}, {"detail", o.detail}});
    QJsonArray acceptance;
    for (const auto& a : r.acceptance) acceptance.append(QJsonObject{{"condition", a.condition}, {"status", a.status}, {"evidence", a.evidence}});
    return {{"index", r.index},
            {"acceptance", acceptance},
            {"outcome", r.outcome},
            {"elapsed_ms", r.elapsedMs ? QJsonValue(*r.elapsedMs) : QJsonValue()},
            {"totals", countsJson(t, primary, static_cast<int>(r.steps.size()))},
            {"steps", steps},
            {"oracles", oracles},
            {"errors", QJsonArray::fromStringList(r.errors)}};
}

Harness::Harness() {
    poll_.setInterval(5);
    connect(&poll_, &QTimer::timeout, this, [this] { pollModal(); });
    poll_.start();
    qApp->installEventFilter(this);
}

Harness::~Harness() {
    qApp->removeEventFilter(this);
    mw_.reset();
}

gui::MainWindow::Options Harness::options(bool withWorkspace) const {
    gui::MainWindow::Options o;
    o.settingsFile = tmp_->filePath(QStringLiteral("settings.ini"));
    o.journalPath = tmp_->filePath(QStringLiteral("recovery.mgj"));
    o.libraryPath = tmp_->filePath(QStringLiteral("library.sqlite"));
    o.extensionDir = tmp_->filePath(QStringLiteral("extensions"));
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = credentials_ ? credentials_ : std::make_shared<CountingCredentialStore>();
    // Ruling 623: no target of its own. The store is this run's memory store, and the Models panel reads the key from the record that a
    // pasted key is stored under (the studio's Claude target), as in the studio; a name of its own hid that key from the paying account.
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = withWorkspace ? songFolder() : QString();  // empty: the default first launch (legacy song)
    return o;
}

QString Harness::runFolder() const { return tmp_ ? tmp_->path() : QString(); }
QString Harness::songFolder() const { return tmp_ ? tmp_->filePath(QStringLiteral("song")) : QString(); }
gui::StudioDocument* Harness::doc() const { return mw_ ? mw_->document() : nullptr; }

int Harness::credentialReads() const {
    auto* c = dynamic_cast<CountingCredentialStore*>(credentials_.get());
    return c ? c->reads : -1;
}

int Harness::credentialWrites() const {
    auto* c = dynamic_cast<CountingCredentialStore*>(credentials_.get());
    return c ? c->writes : -1;
}

int Harness::credentialsHeld() const {
    auto* c = dynamic_cast<CountingCredentialStore*>(credentials_.get());
    return c ? static_cast<int>(c->size()) : -1;
}

void Harness::acceptance(const QString& condition, const QString& status, const QString& evidence) {
    if (!run_) return;
    run_->acceptance.push_back({condition, status, evidence});
    if (status == QLatin1String("not_met")) oracle(QStringLiteral("acceptance %1").arg(condition), false, evidence);  // fails the run
}

gui::MainWindow& Harness::openStudio(bool withWorkspace) {
    mw_ = std::make_unique<gui::MainWindow>(options(withWorkspace));
    mw_->setRecoveryDecider([] { return false; });
    mw_->setCloseDecider([] { return 2; });  // a refused close is visible as an oracle failure, never silent
    mw_->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::None; });
    mw_->resize(1440, 900);
    mw_->show();  // offscreen platform only (checked in main)
    mw_->activateWindow();
    (void)QTest::qWaitForWindowActive(mw_.get(), 2000);
    settle();
    return *mw_;
}

void Harness::closeStudio() {
    if (!mw_) return;
    if (!mw_->findChildren<QNetworkAccessManager*>().isEmpty() && run_) oracle(QStringLiteral("no network object"), false, QStringLiteral("a network object exists at close"));
    for (auto* box : mw_->findChildren<gui::AiAnswerBox*>())  // MG-5293: a scripted answer that nothing used may go
        box->setQuestionRunner([](const QString&) { return true; });
    if (mw_->isVisible()) mw_->close();  // a journey may already have closed it (Ctrl+Q)
    settle();
    mw_.reset();
    settle();
}

void Harness::settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

// ------------------------------------------------------------------ steps
StepRecord* Harness::open() {
    if (!cur_ || cur_->closed) return nullptr;
    return cur_;
}

void Harness::closeOpen() {
    if (StepRecord* s = open()) {
        s->outcome = QStringLiteral("ok");
        s->closed = true;
    }
}

void Harness::step(const char* id, const char* method, bool primary) {
    if (!run_ || inSetup_) qFatal("step() outside the timed part of a journey");
    closeOpen();
    if (!timing_) {
        timer_.start();
        timing_ = true;
    }
    run_->steps.push_back({});
    cur_ = &run_->steps.back();
    cur_->id = QString::fromLatin1(id);
    cur_->method = QString::fromLatin1(method);
    cur_->primary = primary;
}

void Harness::ok(const QString& detail) {
    if (StepRecord* s = open()) {
        s->outcome = QStringLiteral("ok");
        s->detail = detail;
        s->closed = true;
    }
}

void Harness::error(const QString& detail) {
    if (!run_) return;
    if (StepRecord* s = open()) {
        s->outcome = QStringLiteral("error");
        s->detail = detail;
        s->closed = true;
    } else if (!run_->steps.empty()) {
        StepRecord& last = run_->steps.back();
        last.outcome = QStringLiteral("error");
        last.detail = last.detail.isEmpty() ? detail : last.detail + QStringLiteral("; ") + detail;
    }
    run_->errors << detail;
}

void Harness::refusedExpected(const QString& detail) {
    if (StepRecord* s = open()) {
        s->outcome = QStringLiteral("refused_expected");
        s->detail = detail;
        s->closed = true;
    }
}

void Harness::gap(const char* id, const QString& missing, const char* owner) {
    step(id, "gap", false);
    cur_->outcome = QStringLiteral("gap");
    cur_->missing = missing;
    cur_->owner = QString::fromLatin1(owner);
    cur_->detail = QStringLiteral("not reachable in the Studio 2.0 shell on this build; not performed and not faked");
    cur_->closed = true;
}

// ------------------------------------------------------------------ input (QTest)
void Harness::click(QWidget* w, QPoint p) {
    if (!w) {
        error(QStringLiteral("click target missing"));
        return;
    }
    if (p.x() < 0) p = w->rect().center();
    if (StepRecord* s = open()) s->counts.clicks += 1;
    QTest::mouseClick(w, Qt::LeftButton, Qt::NoModifier, p);
    settle();
}

void Harness::chord(QWidget* w, int key, Qt::KeyboardModifiers mods) {
    reactivate();
    if (!w) w = keyTarget();
    int k = 1;
    for (auto m : {Qt::ControlModifier, Qt::AltModifier, Qt::ShiftModifier}) k += mods.testFlag(m) ? 1 : 0;
    if (StepRecord* s = open()) {
        s->counts.keyChords += 1;
        s->counts.keystrokes += k;
    }
    QTest::keyClick(w, static_cast<Qt::Key>(key), mods);
    settle();
}

void Harness::type(QWidget* w, const QString& text) {
    int k = 0;
    for (QChar ch : text) k += ch.isUpper() ? 2 : 1;  // Shift is its own keystroke (S431)
    if (StepRecord* s = open()) {
        s->counts.typedChars += static_cast<int>(text.size());
        s->counts.keystrokes += k;
    }
    QTest::keyClicks(w, text);
    settle();
}

bool Harness::menu(const char* actionObjectName) {
    QAction* a = mw_ ? mw_->findChild<QAction*>(QString::fromLatin1(actionObjectName)) : nullptr;
    if (!a) {
        error(QStringLiteral("menu action %1 missing").arg(QString::fromLatin1(actionObjectName)));
        return false;
    }
    std::vector<QMenu*> chain;
    QMenuBar* bar = mw_->menuBar();
    for (QAction* top : bar->actions())
        if (top->menu() && menuChain(top->menu(), a, chain)) break;
    if (chain.empty()) {
        error(QStringLiteral("action %1 is not in the menu bar").arg(QString::fromLatin1(actionObjectName)));
        return false;
    }
    click(bar, bar->actionGeometry(chain.front()->menuAction()).center());
    if (!waitFor([&] { return chain.front()->isVisible(); }, 2000, QStringLiteral("menu %1 to open").arg(clean(chain.front()->title()))))
        return false;
    for (std::size_t i = 1; i < chain.size(); ++i) {
        QMenu* parent = chain[i - 1];
        click(parent, parent->actionGeometry(chain[i]->menuAction()).center());
        if (!waitFor([&] { return chain[i]->isVisible(); }, 2000, QStringLiteral("submenu %1 to open").arg(clean(chain[i]->title()))))
            return false;
    }
    if (!a->isEnabled()) {
        error(QStringLiteral("menu item %1 is disabled").arg(clean(a->text())));
        for (auto it = chain.rbegin(); it != chain.rend(); ++it) (*it)->close();
        return false;
    }
    click(chain.back(), chain.back()->actionGeometry(a).center());
    return true;
}

bool Harness::chooseInCombo(QComboBox* box, int index) {
    if (!box || index < 0 || index >= box->count()) {
        error(QStringLiteral("list entry %1 not available").arg(index));
        return false;
    }
    click(box);
    QAbstractItemView* view = box->view();
    if (!waitFor([view] { return view->isVisible(); }, 2000, QStringLiteral("the list to open"))) return false;
    // Keyboard in the open list: Home or End, then Down to the entry, Return (all counted).
    const bool last = index == box->count() - 1 && index > 0;
    chord(view, last ? Qt::Key_End : Qt::Key_Home);
    for (int i = 0; !last && i < index; ++i) chord(view, Qt::Key_Down);
    chord(view, Qt::Key_Return);
    if (!waitFor([view] { return !view->isVisible(); }, 2000, QStringLiteral("the list to close"))) return false;
    return box->currentIndex() == index;
}

void Harness::reactivate() {
    // The offscreen platform does not hand activation back to the main window when a modal dialog or popup closes (a
    // desktop window manager does); without an active window no shortcut matches. Restored here; not counted.
    if (!mw_ || QApplication::activeModalWidget() || QApplication::activePopupWidget() || QApplication::activeWindow()) return;
    mw_->activateWindow();
    (void)QTest::qWaitForWindowActive(mw_.get(), 1000);
}

QWidget* Harness::keyTarget() {
    reactivate();
    if (QWidget* p = QApplication::activePopupWidget()) return p;
    if (QWidget* f = QApplication::focusWidget()) return f;
    return mw_.get();
}

void Harness::expectDialog(std::function<void(QWidget*)> handler, const QString& name) { handlers_.push_back({std::move(handler), name}); }

void Harness::ownDialog(QWidget* w) {
    for (Own& o : own_)
        if (w && !o.known && o.name == w->objectName()) o = {o.name, w, true};
}

void Harness::pollModal() {
    QWidget* w = QApplication::activeModalWidget();
    if (!w || inHandler_ || inSetup_ || w == lastModal_.data()) return;  // setup handles its own dialogs (MG-606)
    // A progress dialog (e.g. "Opening song workspace") is shown only when work outlasts its minimum duration, which
    // depends on host load; it asks nothing of the person, so it is neither a step nor an unexpected dialog.
    if (qobject_cast<QProgressDialog*>(w)) return;
    lastModal_ = w;
    // MG-606: a dialog already handled in this run that comes back to the front (the dialog over it closed) is known,
    // not a new dialog: no handler is consumed and nothing is counted.
    for (const auto& known : handledModals_)
        if (known.data() == w) return;
    handledModals_.push_back(w);
    ownDialog(w);
    bool named = false;
    for (const Own& o : own_) {
        if (o.widget == w) return;
        named = named || o.name == w->objectName();
    }
    if (named || handlers_.empty() || (!handlers_.front().name.isEmpty() && handlers_.front().name != w->objectName())) {
        error(QStringLiteral("unexpected dialog %1 '%2'").arg(QString::fromLatin1(w->metaObject()->className()), w->windowTitle()));
        if (auto* d = qobject_cast<QDialog*>(w)) d->done(QDialog::Rejected);
        return;
    }
    auto h = std::move(handlers_.front().run);
    handlers_.pop_front();
    inHandler_ = true;
    h(w);
    inHandler_ = false;
}

bool Harness::eventFilter(QObject* o, QEvent* e) {
    if (e->type() == QEvent::Show && run_ && !inSetup_) {
        auto* d = qobject_cast<QDialog*>(o);
        if (d && d->isWindow())
            if (StepRecord* s = open()) s->counts.dialogs += 1;
    }
    return false;
}

bool Harness::waitFor(const std::function<bool()>& pred, int ms, const QString& what) {
    QDeadlineTimer dl(ms);
    while (!pred()) {
        if (dl.hasExpired()) {
            error(QStringLiteral("timed out after %1 ms waiting for %2").arg(ms).arg(what));
            return false;
        }
        QTest::qWait(5);
    }
    return true;
}

bool Harness::waitCommitted(int ms) {
    QDeadlineTimer dl(ms);
    while (doc() && doc()->hasPendingEdits()) {
        if (dl.hasExpired()) return false;
        QTest::qWait(10);
    }
    return doc() != nullptr;
}

void Harness::oracle(const QString& name, bool okay, const QString& detail) {
    if (run_) run_->oracles.push_back({name, okay, detail});
}

bool Harness::failed() const {
    if (!run_) return false;
    for (const auto& s : run_->steps)
        if (s.outcome == QLatin1String("error")) return true;
    for (const auto& o : run_->oracles)
        if (!o.ok) return true;
    return false;
}

// ------------------------------------------------------------------ runner
RunRecord Harness::runJourney(const Journey& j, int index, bool timed) {
    RunRecord rec;
    rec.index = index;
    run_ = &rec;
    cur_ = nullptr;
    timing_ = false;
    handlers_.clear();
    own_.clear();
    lastModal_.clear();
    handledModals_.clear();
    tmp_ = std::make_unique<QTemporaryDir>();
    QDir().mkpath(tmp_->filePath(QStringLiteral("manifests")));
    QDir().mkpath(tmp_->filePath(QStringLiteral("out")));
    credentials_ = std::make_shared<CountingCredentialStore>(j.keepCredentials);
    inSetup_ = true;
    if (j.launch != Launch::Timed) {
        openStudio(j.launch == Launch::Workspace);
        if (j.launch == Launch::Workspace && (!doc() || !doc()->attached()))
            rec.errors << QStringLiteral("the studio did not attach the song workspace");
    }
    if (j.setup) j.setup(*this);
    inSetup_ = false;
    if (rec.errors.isEmpty()) j.run(*this);
    closeOpen();
    const double elapsed = timing_ ? static_cast<double>(timer_.nsecsElapsed()) / 1e6 : 0.0;
    if (mw_) oracle(QStringLiteral("no network object"), mw_->findChildren<QNetworkAccessManager*>().isEmpty());
    if (!handlers_.empty()) error(QStringLiteral("%1 expected dialog(s) never opened").arg(handlers_.size()));
    for (auto& s : rec.steps)
        if (s.outcome.isEmpty()) s.outcome = QStringLiteral("ok");
    if (!rec.errors.isEmpty() && rec.steps.empty()) rec.steps.push_back({QStringLiteral("setup"), QStringLiteral("setup"), QStringLiteral("error"),
                                                                          rec.errors.join(QStringLiteral("; ")), {}, {}, false, {}, true});
    if (rec.oracles.empty()) oracle(QStringLiteral("journey oracle ran"), false, QStringLiteral("no oracle recorded"));
    bool gapSeen = false;
    for (const auto& s : rec.steps) gapSeen = gapSeen || s.outcome == QLatin1String("gap");
    rec.outcome = failed() ? QStringLiteral("failed") : gapSeen ? QStringLiteral("completed_with_gaps") : QStringLiteral("completed");
    if (timed && timing_) rec.elapsedMs = elapsed;
    inSetup_ = true;  // closing is not part of the journey
    closeStudio();
    inSetup_ = false;
    run_ = nullptr;
    cur_ = nullptr;
    tmp_.reset();
    return rec;
}

}  // namespace mg::harness
