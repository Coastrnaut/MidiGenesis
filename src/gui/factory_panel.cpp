// MG-3661 Song factory panel. See factory_panel.h and specs/3661-mg-3661-factory-panel/contracts/panel.md.
#include "factory_panel.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <filesystem>
#include <memory>

#include "midigenesis/ai/brief.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/orchestration/factory_notes.h"
#include "midigenesis/orchestration/factory_prompt.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::gui {

namespace {

constexpr qint64 kMaxFileBytes = 16 * 1024 * 1024;
const char* kAuthorKey = "factory/author";

QString qs(const std::string& s) { return QString::fromStdString(s); }
std::string ss(const QString& s) { return s.toStdString(); }

std::unique_ptr<QSettings> openSettings(const QString& file) {
    return qt::openUserSettings(file);
}

QTableWidget* makeTable(QWidget* parent, const QString& objectName, const QString& accessible, const QStringList& headers) {
    auto* t = new QTableWidget(0, int(headers.size()), parent);
    t->setObjectName(objectName);
    t->setAccessibleName(accessible);
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setTabKeyNavigation(false);  // Tab leaves the table; arrows move inside
    t->horizontalHeader()->setStretchLastSection(true);
    t->verticalHeader()->setVisible(false);
    return t;
}

void setRow(QTableWidget* t, int row, const QStringList& cells) {
    for (int c = 0; c < cells.size(); ++c) t->setItem(row, c, new QTableWidgetItem(cells[c]));
}

QPushButton* makeButton(QWidget* parent, const QString& text, const QString& objectName, const QString& accessible) {
    auto* b = new QPushButton(text, parent);
    b->setObjectName(objectName);
    b->setAccessibleName(accessible);
    return b;
}

template <class W>
W* named(W* w, const QString& objectName, const QString& accessible) {
    w->setObjectName(objectName);
    w->setAccessibleName(accessible);
    return w;
}

QLabel* buddyLabel(QWidget* parent, const QString& text, QWidget* buddy) {
    auto* l = new QLabel(text, parent);
    l->setBuddy(buddy);
    return l;
}

bool readSmall(const QString& path, QByteArray& out, QString& why) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        why = QObject::tr("cannot read %1").arg(path);
        return false;
    }
    if (f.size() > kMaxFileBytes) {
        why = QObject::tr("%1 is over 16 MiB").arg(path);
        return false;
    }
    out = f.readAll();
    return true;
}

bool isMidi(const std::string& p) {
    return p.size() > 4 && (p.compare(p.size() - 4, 4, ".mid") == 0 || p.compare(p.size() - 4, 4, ".MID") == 0);
}

}  // namespace

FactoryPanel::FactoryPanel(QWidget* parent, const QString& settingsFile) : QWidget(parent), settingsFile_(settingsFile) {
    setObjectName(QStringLiteral("factoryPanel"));
    setAccessibleName(tr("Song factory"));
    auto* layout = new QVBoxLayout(this);

    auto* intro = new QLabel(tr("The song factory, as in `midigenesis factory`: the same pools, prompt sheets, runner and records. "
                                "Nothing is sent from here until you approve a recorded plan on the Run page."),
                             this);
    intro->setWordWrap(true);
    intro->setTextFormat(Qt::PlainText);
    layout->addWidget(intro);

    auto* top = new QHBoxLayout();
    runDir_ = named(new QLineEdit(this), QStringLiteral("factoryRunDir"), tr("Run folder"));
    runDir_->setPlaceholderText(tr("a folder for one factory run"));
    top->addWidget(buddyLabel(this, tr("Run fol&der:"), runDir_));
    top->addWidget(runDir_, 1);
    auto* browse = makeButton(this, tr("Bro&wse..."), QStringLiteral("factoryRunDirBrowse"), tr("Choose the run folder"));
    top->addWidget(browse);
    layout->addLayout(top);
    connect(browse, &QPushButton::clicked, this, [this] {
        const QString d = QFileDialog::getExistingDirectory(this, tr("Run folder"), runDir_->text());
        if (!d.isEmpty()) setRunDir(d);
    });
    connect(runDir_, &QLineEdit::editingFinished, this, [this] {
        emit runDirChanged(runDir_->text());
        refreshSongs();
    });

    tabs_ = named(new QTabWidget(this), QStringLiteral("factoryTabs"), tr("Song factory pages"));
    tabs_->addTab(makeBriefsPage(), tr("Briefs"));
    tabs_->addTab(makeSheetsPage(), tr("Sheets"));
    auto* runPlaceholder = new QLabel(tr("The batch runner is not part of this build yet; plan and run with `midigenesis_ws factory`."), this);
    runPlaceholder->setObjectName(QStringLiteral("factoryRunMissing"));
    runPlaceholder->setWordWrap(true);
    tabs_->addTab(runPlaceholder, tr("Run"));
    tabs_->addTab(makeSongsPage(), tr("Songs"));
    layout->addWidget(tabs_, 1);
}

void FactoryPanel::setRunPage(QWidget* page) {
    QWidget* old = tabs_->widget(2);
    tabs_->removeTab(2);
    tabs_->insertTab(2, page, tr("Run"));
    if (old) old->deleteLater();
}

QString FactoryPanel::runDir() const { return runDir_->text(); }

void FactoryPanel::setRunDir(const QString& dir) {
    runDir_->setText(dir);
    emit runDirChanged(dir);
    refreshSongs();
}

QString FactoryPanel::author() const { return author_->text().trimmed(); }

QString FactoryPanel::pickFile(const QString& title, const QString& filter, bool save) {
    if (pickFile_) return pickFile_(title, filter, save);
    return save ? QFileDialog::getSaveFileName(this, title, QString(), filter) : QFileDialog::getOpenFileName(this, title, QString(), filter);
}

void FactoryPanel::post(const QString& text, bool assertive) {
    lastStatus_ = text;
    emit statusPosted(text, assertive);
}

bool FactoryPanel::refuse(const std::string& code, const std::string& message) {
    post(qs(code) + QStringLiteral(": ") + qs(message), true);
    return false;
}

// ---- Briefs ----

QWidget* FactoryPanel::makeBriefsPage() {
    auto* page = new QWidget(this);
    auto* v = new QVBoxLayout(page);
    auto* form = new QFormLayout();
    profile_ = named(new QComboBox(page), QStringLiteral("factoryProfile"), tr("Profile"));
    for (const auto& p : ai::brief::profiles()) profile_->addItem(qs(p.idAtVersion()));
    count_ = named(new QSpinBox(page), QStringLiteral("factoryCount"), tr("Number of briefs"));
    count_->setRange(1, factory::kMaxPoolCount);
    count_->setValue(20);
    seed_ = named(new QLineEdit(QStringLiteral("1"), page), QStringLiteral("factorySeed"), tr("Seed"));
    form->addRow(buddyLabel(page, tr("&Profile:"), profile_), profile_);
    form->addRow(buddyLabel(page, tr("Co&unt:"), count_), count_);
    form->addRow(buddyLabel(page, tr("&Seed:"), seed_), seed_);
    v->addLayout(form);

    auto* buttons = new QHBoxLayout();
    build_ = makeButton(page, tr("&Build pool"), QStringLiteral("factoryBuild"), tr("Build pool"));
    import_ = makeButton(page, tr("&Import TSV pool..."), QStringLiteral("factoryImport"), tr("Import TSV pool"));
    open_ = makeButton(page, tr("&Open pool file..."), QStringLiteral("factoryOpenPool"), tr("Open pool file"));
    check_ = makeButton(page, tr("&Check pool"), QStringLiteral("factoryCheck"), tr("Check pool"));
    save_ = makeButton(page, tr("S&ave pool..."), QStringLiteral("factorySavePool"), tr("Save pool"));
    save_->setEnabled(false);
    check_->setEnabled(false);
    for (auto* b : {build_, import_, open_, check_, save_}) buttons->addWidget(b);
    buttons->addStretch(1);
    v->addLayout(buttons);

    poolState_ = named(new QLabel(tr("No pool yet."), page), QStringLiteral("factoryPoolState"), tr("Pool state"));
    poolState_->setTextFormat(Qt::PlainText);
    poolState_->setWordWrap(true);
    v->addWidget(poolState_);
    poolTable_ = makeTable(page, QStringLiteral("factoryPoolTable"), tr("Briefs"),
                           {tr("Number"), tr("Title"), tr("Tempo"), tr("Metre"), tr("Key"), tr("Family"), tr("sha256")});
    v->addWidget(poolTable_, 2);
    problemList_ = named(new QListWidget(page), QStringLiteral("factoryPoolProblems"), tr("Pool problems"));
    v->addWidget(buddyLabel(page, tr("Pool p&roblems:"), problemList_));
    v->addWidget(problemList_, 1);

    connect(build_, &QPushButton::clicked, this, &FactoryPanel::buildPool);
    connect(import_, &QPushButton::clicked, this, &FactoryPanel::importPool);
    connect(open_, &QPushButton::clicked, this, &FactoryPanel::openPool);
    connect(check_, &QPushButton::clicked, this, &FactoryPanel::checkPool);
    connect(save_, &QPushButton::clicked, this, [this] { (void)savePool(); });
    return page;
}

void FactoryPanel::buildPool() {
    bool ok = false;
    const qulonglong seed = seed_->text().trimmed().toULongLong(&ok);
    if (!ok) {
        refuse("cli.usage", "the seed must be an unsigned 64-bit number");
        return;
    }
    auto p = factory::makePool(ss(profile_->currentText()), count_->value(), seed);
    if (!p) {
        refuse(p.error().code, p.error().message);
        return;
    }
    showPool(factory::poolToJson(p.value()), tr("built"));
}

void FactoryPanel::importPool() {
    const QString path = pickFile(tr("Import TSV pool"), tr("Tab-separated pool (*.tsv *.txt)"), false);
    if (path.isEmpty()) return;
    QByteArray bytes;
    QString why;
    if (!readSmall(path, bytes, why)) {
        refuse("cli.io", ss(why));
        return;
    }
    auto p = factory::importPool(bytes.toStdString(), ss(profile_->currentText()));
    if (!p) {
        refuse(p.error().code, p.error().message);
        return;
    }
    showPool(factory::poolToJson(p.value()), tr("imported"));
}

void FactoryPanel::openPool() {
    const QString path = pickFile(tr("Open pool file"), tr("Pool (*.json)"), false);
    if (path.isEmpty()) return;
    QByteArray bytes;
    QString why;
    if (!readSmall(path, bytes, why)) {
        refuse("cli.io", ss(why));
        return;
    }
    auto j = Json::parse(bytes.toStdString());
    if (!j) {
        refuse("factory.pool", "the file is not JSON: " + j.error().message);
        return;
    }
    showPool(j.value(), tr("opened"));
}

void FactoryPanel::showPool(Json doc, const QString& origin) {
    poolDoc_ = std::move(doc);
    briefs_.clear();
    poolTable_->setRowCount(0);
    briefPick_->clear();
    if (poolDoc_["briefs"].isArray()) {
        for (const auto& bj : poolDoc_["briefs"].asArray()) {
            auto b = factory::briefFromJson(bj);
            if (!b) continue;
            const auto& f = b.value();
            const int row = poolTable_->rowCount();
            poolTable_->insertRow(row);
            setRow(poolTable_, row,
                   {QString::number(f.number), qs(f.title), QString::number(f.tempo), qs(f.metre), qs(f.tonic + " " + f.mode), qs(f.family), qs(f.sha256)});
            briefPick_->addItem(QStringLiteral("%1  %2").arg(f.number).arg(qs(f.title)));
            briefs_.push_back(f);
        }
    }
    check_->setEnabled(true);
    checkPool();
    post(tr("Pool %1: %2 briefs; %3.").arg(origin).arg(briefs_.size()).arg(poolChecked_ ? tr("checked, no problems") : tr("%n problem(s)", nullptr, int(problems_.size()))),
         !poolChecked_);
}

void FactoryPanel::checkPool() {
    problems_ = factory::checkPool(poolDoc_);
    problemList_->clear();
    for (const auto& p : problems_)
        problemList_->addItem(p.number > 0 ? tr("brief %1: %2 %3").arg(p.number).arg(qs(p.code), qs(p.detail)) : qs(p.code) + QStringLiteral(" ") + qs(p.detail));
    poolChecked_ = problems_.empty() && !poolDoc_.isNull();
    save_->setEnabled(poolChecked_);
    poolState_->setText(poolChecked_ ? tr("Checked: %1 briefs, no problems; sha256 %2.").arg(briefs_.size()).arg(qs(poolDoc_["sha256"].asString()))
                                     : tr("Not checked: %n problem(s). A pool with problems cannot be saved.", nullptr, int(problems_.size())));
    refreshPrompt();
}

bool FactoryPanel::savePool() {
    if (!poolChecked_) return refuse("factory.pool", "check the pool first; a pool with problems is not saved");
    const QString path = pickFile(tr("Save pool"), tr("Pool (*.json)"), true);
    if (path.isEmpty()) return false;
    if (QFile::exists(path)) return refuse("factory.exists", ss(path) + " exists; it is never overwritten");
    QSaveFile f(path);
    const std::string text = poolDoc_.dump(1) + "\n";  // the bytes `midigenesis factory pool` writes
    if (!f.open(QIODevice::WriteOnly) || f.write(text.data(), qint64(text.size())) != qint64(text.size()) || !f.commit())
        return refuse("cli.io", "cannot write " + ss(path));
    post(tr("Pool saved: %1 briefs, sha256 %2, %3.").arg(briefs_.size()).arg(qs(poolDoc_["sha256"].asString()), path));
    return true;
}

// ---- Sheets ----

QWidget* FactoryPanel::makeSheetsPage() {
    auto* page = new QWidget(this);
    auto* v = new QVBoxLayout(page);
    sheets_ = named(new QListWidget(page), QStringLiteral("factorySheets"), tr("Prompt sheets"));
    for (const auto& s : factory::builtinSheets()) sheets_->addItem(qs(s.name()));
    if (sheets_->count() > 0) sheets_->setCurrentRow(0);
    sheets_->setMaximumHeight(120);
    v->addWidget(buddyLabel(page, tr("&Prompt sheets:"), sheets_));
    v->addWidget(sheets_);
    briefPick_ = named(new QComboBox(page), QStringLiteral("factoryBriefPick"), tr("Brief"));
    auto* row = new QHBoxLayout();
    row->addWidget(buddyLabel(page, tr("&Brief:"), briefPick_));
    row->addWidget(briefPick_, 1);
    v->addLayout(row);
    variant_ = named(new QLabel(page), QStringLiteral("factoryVariant"), tr("Twist variant"));
    variant_->setTextFormat(Qt::PlainText);
    variant_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    v->addWidget(variant_);
    prompt_ = named(new QPlainTextEdit(page), QStringLiteral("factoryPrompt"), tr("Outbound prompt (read only)"));
    prompt_->setReadOnly(true);
    prompt_->setTabChangesFocus(true);
    prompt_->setLineWrapMode(QPlainTextEdit::NoWrap);
    v->addWidget(buddyLabel(page, tr("&Outbound prompt (read only; exactly what this sheet sends for the brief):"), prompt_));
    v->addWidget(prompt_, 1);
    connect(sheets_, &QListWidget::currentRowChanged, this, [this](int) { refreshPrompt(); });
    connect(briefPick_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { refreshPrompt(); });
    return page;
}

void FactoryPanel::refreshPrompt() {
    if (!prompt_) return;
    prompt_->clear();
    variant_->clear();
    const int b = briefPick_->currentIndex();
    if (!sheets_->currentItem() || b < 0 || b >= int(briefs_.size())) {
        variant_->setText(tr("Build, import or open a pool to see a prompt."));
        return;
    }
    auto sheet = factory::findSheet(ss(sheets_->currentItem()->text()));
    if (!sheet) {
        variant_->setText(qs(sheet.error().code + ": " + sheet.error().message));
        return;
    }
    auto a = factory::assemblePrompt(sheet.value(), briefs_[std::size_t(b)]);
    if (!a) {
        variant_->setText(qs(a.error().code + ": " + a.error().message));
        return;
    }
    const auto& m = a.value().manifest;
    QString label = tr("Prompt sha256 %1; no twist.").arg(qs(m["sha256"].asString()));
    if (m["variant"].isObject())
        label = tr("Prompt sha256 %1; twist variant %2 (%3, text sha256 %4).")
                    .arg(qs(m["sha256"].asString()), qs(m["variant"]["id"].asString()), qs(m["variant"]["rule"].asString()),
                         qs(m["variant"]["sha256"].asString()));
    variant_->setText(label);
    prompt_->setPlainText(qs(a.value().system.empty() ? a.value().user : a.value().system + "\n\n" + a.value().user));
}

QString FactoryPanel::promptText() const { return prompt_->toPlainText(); }

// ---- Songs ----

QWidget* FactoryPanel::makeSongsPage() {
    auto* page = new QWidget(this);
    auto* v = new QVBoxLayout(page);
    auto* top = new QHBoxLayout();
    author_ = named(new QLineEdit(page), QStringLiteral("factoryAuthor"), tr("Your name"));
    author_->setPlaceholderText(tr("written into your notes and decisions as the person who made them"));
    author_->setText(openSettings(settingsFile_)->value(QLatin1String(kAuthorKey)).toString());
    connect(author_, &QLineEdit::editingFinished, this, [this] { openSettings(settingsFile_)->setValue(QLatin1String(kAuthorKey), author()); });
    top->addWidget(buddyLabel(page, tr("Your na&me:"), author_));
    top->addWidget(author_, 1);
    refresh_ = makeButton(page, tr("&Refresh"), QStringLiteral("factoryRefreshSongs"), tr("Refresh the songs"));
    top->addWidget(refresh_);
    v->addLayout(top);

    songsState_ = named(new QLabel(page), QStringLiteral("factorySongsState"), tr("Songs state"));
    songsState_->setTextFormat(Qt::PlainText);
    songsState_->setWordWrap(true);
    v->addWidget(songsState_);
    songTable_ = makeTable(page, QStringLiteral("factorySongs"), tr("Songs"), {tr("Folder"), tr("Title"), tr("State"), tr("Events"), tr("Check")});
    v->addWidget(songTable_, 2);
    openFolderButton_ = makeButton(page, tr("Open record f&older"), QStringLiteral("factoryOpenFolder"), tr("Open record folder"));
    v->addWidget(openFolderButton_);

    notes_ = named(new QPlainTextEdit(page), QStringLiteral("factoryNotes"), tr("Notes (read only)"));
    notes_->setReadOnly(true);
    notes_->setTabChangesFocus(true);
    v->addWidget(buddyLabel(page, tr("Note&s (read only):"), notes_));
    v->addWidget(notes_, 2);

    auto* listenRow = new QFormLayout();
    listen_ = named(new QPlainTextEdit(page), QStringLiteral("factoryListen"), tr("Listening note"));
    listen_->setTabChangesFocus(true);
    listen_->setMaximumHeight(70);
    listenWhere_ = named(new QLineEdit(page), QStringLiteral("factoryListenWhere"), tr("Where in the song (optional)"));
    addListen_ = makeButton(page, tr("Add &listening note"), QStringLiteral("factoryAddListen"), tr("Add listening note"));
    listenRow->addRow(buddyLabel(page, tr("L&istening note:"), listen_), listen_);
    listenRow->addRow(buddyLabel(page, tr("Where:"), listenWhere_), listenWhere_);
    listenRow->addRow(QString(), addListen_);
    v->addLayout(listenRow);

    auto* decision = new QFormLayout();
    decisionRule_ = named(new QLineEdit(page), QStringLiteral("factoryDecisionRule"), tr("Decision rule"));
    decisionValue_ = named(new QLineEdit(page), QStringLiteral("factoryDecisionValue"), tr("Decision value"));
    decisionReason_ = named(new QLineEdit(page), QStringLiteral("factoryDecisionReason"), tr("Reason"));
    addDecision_ = makeButton(page, tr("Record de&cision"), QStringLiteral("factoryAddDecision"), tr("Record decision"));
    decision->addRow(buddyLabel(page, tr("R&ule:"), decisionRule_), decisionRule_);
    decision->addRow(buddyLabel(page, tr("V&alue:"), decisionValue_), decisionValue_);
    decision->addRow(buddyLabel(page, tr("Reason:"), decisionReason_), decisionReason_);
    decision->addRow(QString(), addDecision_);
    v->addWidget(new QLabel(tr("A run decision (recorded in the run folder's decision log):"), page));
    v->addLayout(decision);

    auto* rb = new QFormLayout();
    rebuildChart_ = named(new QComboBox(page), QStringLiteral("factoryRebuildChart"), tr("Recorded chart"));
    rebuildMidi_ = named(new QComboBox(page), QStringLiteral("factoryRebuildMidi"), tr("MIDI file"));
    rebuildMidi_->setEditable(true);
    rebuildDialect_ = named(new QComboBox(page), QStringLiteral("factoryRebuildDialect"), tr("Chart dialect"));
    rebuildDialect_->addItems({QStringLiteral("funk"), QStringLiteral("industrial")});
    rebuildReason_ = named(new QLineEdit(page), QStringLiteral("factoryRebuildReason"), tr("Rebuild reason"));
    rebuild_ = makeButton(page, tr("Re&build MIDI"), QStringLiteral("factoryRebuild"), tr("Rebuild MIDI"));
    rb->addRow(buddyLabel(page, tr("Chart:"), rebuildChart_), rebuildChart_);
    rb->addRow(buddyLabel(page, tr("MIDI:"), rebuildMidi_), rebuildMidi_);
    rb->addRow(buddyLabel(page, tr("Dialect:"), rebuildDialect_), rebuildDialect_);
    rb->addRow(buddyLabel(page, tr("Rebuild reason:"), rebuildReason_), rebuildReason_);
    rb->addRow(QString(), rebuild_);
    v->addLayout(rb);

    picks_ = named(new QListWidget(page), QStringLiteral("factoryPicks"), tr("Play-first picks"));
    picks_->setMaximumHeight(110);
    v->addWidget(buddyLabel(page, tr("Pla&y-first picks (read only):"), picks_));
    v->addWidget(picks_);

    connect(refresh_, &QPushButton::clicked, this, &FactoryPanel::refreshSongs);
    connect(songTable_, &QTableWidget::itemSelectionChanged, this, &FactoryPanel::songSelected);
    connect(openFolderButton_, &QPushButton::clicked, this, &FactoryPanel::openSongFolder);
    connect(addListen_, &QPushButton::clicked, this, [this] { (void)addListeningNote(); });
    connect(addDecision_, &QPushButton::clicked, this, [this] { (void)recordDecision(); });
    connect(rebuild_, &QPushButton::clicked, this, [this] { (void)rebuildMidi(); });
    refreshSongs();
    return page;
}

void FactoryPanel::refreshSongs() {
    if (!songTable_) return;
    const int keep = currentSong();
    const std::string keepRel = keep >= 0 ? songs_[std::size_t(keep)].rel : std::string();
    songs_ = runDir_->text().isEmpty() ? std::vector<factory::SongRow>{} : factory::listSongs(ss(runDir_->text()));
    songTable_->setRowCount(0);
    int select = -1;
    for (const auto& s : songs_) {
        const int row = songTable_->rowCount();
        songTable_->insertRow(row);
        QString check = s.problems.empty() ? tr("clean") : qs(s.problems.front().code) + (s.problems.size() > 1 ? tr(" (+%1)").arg(s.problems.size() - 1) : QString());
        if (s.severalReplies) check += tr("; from several replies");  // MG-3912 FR-031: the words of the index note
        if (s.filledRows.size() == 1) check += tr("; 1 drum row filled with rests");  // MG-4253
        else if (!s.filledRows.empty()) check += tr("; %1 drum rows filled with rests").arg(s.filledRows.size());
        if (s.ignoredMarks.size() == 1) check += tr("; 1 kind of mark with no effect");  // MG-4188
        else if (!s.ignoredMarks.empty()) check += tr("; %1 kinds of marks with no effect").arg(s.ignoredMarks.size());
        setRow(songTable_, row, {qs(s.rel), qs(s.title), qs(s.state), QString::number(s.events), check});
        if (s.rel == keepRel) select = row;
    }
    songsState_->setText(runDir_->text().isEmpty() ? tr("Choose a run folder to see its songs.")
                         : songs_.empty()          ? tr("No song records in this folder.")
                                                   : tr("%n song record(s).", nullptr, int(songs_.size())));
    picks_->clear();
    if (!runDir_->text().isEmpty()) {
        auto p = factory::readPicks(ss(runDir_->text()));
        if (p) {
            for (const auto& k : p.value()) picks_->addItem(tr("%1. cell %2: %3").arg(k.order).arg(k.cell).arg(qs(k.file)));
        } else {
            picks_->addItem(p.error().code == "factory.picks_missing" ? tr("No play-first picks yet.") : qs(p.error().code + ": " + p.error().message));
        }
    }
    if (select >= 0) songTable_->selectRow(select);
    else if (!songs_.empty()) songTable_->selectRow(0);
    songSelected();
}

int FactoryPanel::currentSong() const {
    if (!songTable_) return -1;
    const auto rows = songTable_->selectionModel() ? songTable_->selectionModel()->selectedRows() : QModelIndexList{};
    if (rows.isEmpty()) return -1;
    const int r = rows.front().row();
    return r >= 0 && r < int(songs_.size()) ? r : -1;
}

void FactoryPanel::songSelected() {
    const int i = currentSong();
    const bool have = i >= 0;
    const bool clean = have && songs_[std::size_t(i)].problems.empty();
    openFolderButton_->setEnabled(have);
    addListen_->setEnabled(clean);
    rebuild_->setEnabled(clean);
    addDecision_->setEnabled(!runDir_->text().isEmpty());
    notes_->clear();
    rebuildChart_->clear();
    rebuildMidi_->clear();
    if (!have) return;
    const auto& s = songs_[std::size_t(i)];
    for (const auto& f : s.files) (isMidi(f) ? rebuildMidi_ : rebuildChart_)->addItem(qs(f));
    if (rebuildMidi_->count() == 0) rebuildMidi_->setEditText(QStringLiteral("song.mid"));
    if (!s.problems.empty()) {
        QString t = tr("This record does not check clean; only Open record folder is offered.\n");
        for (const auto& p : s.problems) t += qs(p.code) + QStringLiteral(": ") + qs(p.detail) + QLatin1Char('\n');
        notes_->setPlainText(t);
        return;
    }
    const std::string dir = (std::filesystem::path(ss(runDir_->text())) / s.rel).lexically_normal().string();
    auto n = factory::renderNotes(dir);
    QString text = n ? qs(n.value()) : qs(n.error().code + ": " + n.error().message);
    for (const auto& r : s.filledRows)  // MG-4253: the notes list the remarks of the scores; a ready song or a rebuild shows them here
        if (!text.contains(qs(r))) text += QLatin1Char('\n') + qs(r);
    // MG-4188: marks and options of the chart that had no effect. The notes text names them by code alone and is compared with
    // the stored notes file, so the sentence is put in here, where a person reads it.
    for (const auto& r : s.ignoredMarks) {
        const QString line = QStringLiteral("\n  - ") + qs(r) + QLatin1Char('\n'), said = markSentence(r);
        if (text.contains(line)) text.replace(line, QStringLiteral("\n  - ") + said + QLatin1Char('\n'));
        else text += QLatin1Char('\n') + said;
    }
    notes_->setPlainText(text);
}

QString FactoryPanel::markSentence(const std::string& remark) {
    return tr("Mark with no effect: %1. %2").arg(qs(remark), qs(chart::unplayedControlSentence(remark.substr(0, remark.find(": ")))));
}

QString FactoryPanel::notesText() const { return notes_->toPlainText(); }

void FactoryPanel::openSongFolder() {
    const int i = currentSong();
    if (i < 0) return;
    const QString dir = QString::fromStdString((std::filesystem::path(ss(runDir_->text())) / songs_[std::size_t(i)].rel).lexically_normal().string());
    if (openFolder_) openFolder_(dir);
    else QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    post(tr("Opened %1.").arg(dir));
}

bool FactoryPanel::addListeningNote() {
    const int i = currentSong();
    if (i < 0) return refuse("factory.song", "choose a song first");
    if (!songs_[std::size_t(i)].problems.empty()) return refuse("factory.record", "this record does not check clean");
    if (author().isEmpty()) return refuse("factory.author", "type your name first; notes name the person who wrote them");
    const std::string text = ss(listen_->toPlainText().trimmed());
    if (text.empty()) return refuse("factory.listen", "the listening note is empty");
    const std::string dir = (std::filesystem::path(ss(runDir_->text())) / songs_[std::size_t(i)].rel).lexically_normal().string();
    factory::EventInput e;
    e.kind = "listen";
    e.authorKind = "person";
    e.author = ss(author());
    e.reason = "listened";
    Json payload = Json::object();
    payload["text"] = text;
    if (!listenWhere_->text().trimmed().isEmpty()) payload["where"] = ss(listenWhere_->text().trimmed());
    e.data = payload;
    auto r = factory::appendEvent(dir, e);
    if (!r) return refuse(r.error().code, r.error().message);
    const QString rel = qs(songs_[std::size_t(i)].rel);
    auto w = factory::writeNotes(dir);
    listen_->clear();
    listenWhere_->clear();
    refreshSongs();
    if (!w) return refuse(w.error().code, "the note is recorded, but notes.txt was not written: " + w.error().message);
    post(tr("Listening note recorded for %1 (event %2); notes.txt updated.").arg(rel).arg(r.value()["seq"].asInt()));
    return true;
}

bool FactoryPanel::recordDecision() {
    if (runDir_->text().isEmpty()) return refuse("factory.run", "choose a run folder first");
    if (author().isEmpty()) return refuse("factory.author", "type your name first; decisions name the person who made them");
    const std::string rule = ss(decisionRule_->text().trimmed());
    const std::string value = ss(decisionValue_->text().trimmed());
    const std::string reason = ss(decisionReason_->text().trimmed());
    if (rule.empty() || value.empty() || reason.empty()) return refuse("factory.decision", "a decision needs a rule, a value and a reason");
    factory::EventInput e;
    e.kind = "decision";
    e.authorKind = "person";
    e.author = ss(author());
    e.reason = reason;
    Json payload = Json::object();
    payload["rule"] = rule;
    payload["value"] = value;  // as text, the same as `factory decision add --value`
    e.data = payload;
    auto r = factory::appendDecision(ss(runDir_->text()), e);
    if (!r) return refuse(r.error().code, r.error().message);
    decisionRule_->clear();
    decisionValue_->clear();
    decisionReason_->clear();
    post(tr("Decision %1 recorded: %2 = %3.").arg(r.value()["seq"].asInt()).arg(qs(rule), qs(value)));
    return true;
}

bool FactoryPanel::rebuildMidi() {
    const int i = currentSong();
    if (i < 0) return refuse("factory.song", "choose a song first");
    if (!songs_[std::size_t(i)].problems.empty()) return refuse("factory.record", "this record does not check clean");
    if (author().isEmpty()) return refuse("factory.author", "type your name first");
    const std::string reason = ss(rebuildReason_->text().trimmed());
    if (reason.empty()) return refuse("factory.rebuild", "a rebuild needs a reason");
    if (rebuildChart_->currentText().isEmpty()) return refuse("factory.rebuild_chart", "this song has no recorded chart");
    const std::string dir = (std::filesystem::path(ss(runDir_->text())) / songs_[std::size_t(i)].rel).lexically_normal().string();
    factory::RebuildInput in;
    in.chart = ss(rebuildChart_->currentText());
    in.midi = ss(rebuildMidi_->currentText().trimmed());
    in.dialect = ss(rebuildDialect_->currentText());
    in.builder = chart::kTimingRules;
    in.event.authorKind = "person";
    in.event.author = ss(author());
    in.event.reason = reason;
    auto r = factory::rebuildMidi(dir, in);
    if (!r) return refuse(r.error().code, r.error().message);
    rebuildReason_->clear();
    refreshSongs();
    QString done = tr("Rebuild: %1 %2, sha256 %3.").arg(qs(in.midi), r.value().changed ? tr("changed") : tr("unchanged"), qs(r.value().after));
    for (const auto& row : r.value().filledRows) done += tr(" Warning: %1.").arg(qs(row));  // MG-4253: the notes field keeps them
    for (const auto& u : r.value().unplayed) done += QLatin1Char(' ') + markSentence(u);  // MG-4188
    post(done);
    return true;
}

}  // namespace mg::gui
