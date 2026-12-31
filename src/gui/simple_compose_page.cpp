#include "simple_compose_page.h"

#include "ai_verb_transport.h"

#include "midigenesis/shell/recovery.h"
#include "midigenesis/shell/adherence_card.h"
#include "midigenesis/shell/song_content.h"

#include <QAccessible>
#include <QDebug>
#include <QAction>
#include <QFileInfo>
#include <QKeyEvent>
#include <QShortcut>
#include <QShowEvent>
#include <QStatusBar>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "focus_traversal.h"
#include "keymap.h"
#include "mainwindow.h"
#include "document.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/theory/theory.h"
#include "studio_shell.h"

namespace mg::gui {

namespace {
constexpr int kTempoUnset = mg::shell::kMinTempo - 1;
constexpr int kLengthUnset = mg::shell::kMinSeconds - 1;
}  // namespace

SimpleComposePage::SimpleComposePage(MainWindow* window, QWidget* parent) : QWidget(parent), w_(window) {
    setObjectName(QStringLiteral("composePage"));
    auto* lay = new QVBoxLayout(this);
#ifdef Q_OS_MACOS
    // MAC-R8-012 (MG-1075/1077 Mac row): the macOS system font makes each of the page's rows taller than on Windows,
    // so with the default 6 px spacing the Create page (AI card, this page, the Develop row with its margins) raised
    // the window minimum to 1280x736 against the required 1280x720. 2 px between rows keeps it inside, while the
    // Develop row keeps its margins (MG-1076 FR-005). Windows and Linux keep the style's spacing.
    lay->setSpacing(2);
#endif
    auto* title = new QLabel(tr("Create a song"), this);
    QFont f = title->font();
    f.setPointSizeF(f.pointSizeF() * 1.4);
    f.setBold(true);
    title->setFont(f);
    lay->addWidget(title);
    // MG-539: how to do it with the keyboard, read with the page (part of its text, not a tooltip).
    guide_ = new QLabel(this);
    guide_->setObjectName(QStringLiteral("simpleKeyboardGuide"));
    guide_->setWordWrap(true);
    guide_->setTextFormat(Qt::PlainText);
    lay->addWidget(guide_);
    state_ = new QLabel(this);
    state_->setObjectName(QStringLiteral("simpleState"));
    state_->setWordWrap(true);
    lay->addWidget(state_);

    prompt_ = new QPlainTextEdit(this);
    prompt_->setObjectName(QStringLiteral("simplePrompt"));
    prompt_->setAccessibleDescription(tr("A few words about the song you want, for example a style, mood or instruments. Ctrl+Enter creates the song."));  // MG-608
    prompt_->setAccessibleName(tr("Describe your song"));
    prompt_->setPlaceholderText(tr("Describe the music in your own words, e.g. 'calm piano in C, about two minutes'"));
    prompt_->setMaximumHeight(110);
    lay->addWidget(prompt_);

    auto* form = new QFormLayout;
    style_ = new QComboBox(this);
    style_->setObjectName(QStringLiteral("simpleStyle"));
    style_->setAccessibleDescription(tr("The musical style the song is composed in."));  // MG-608
    style_->setAccessibleName(tr("Style"));
    style_->addItem(tr("From the description"), QString());
    for (const auto& p : gen::genrePresets()) style_->addItem(QString::fromStdString(p.name), QString::fromStdString(p.id));
    tempo_ = new QSpinBox(this);
    tempo_->setObjectName(QStringLiteral("simpleTempo"));
    tempo_->setAccessibleDescription(tr("Speed of the song in beats per minute."));  // MG-608
    tempo_->setAccessibleName(tr("Tempo (BPM)"));
    tempo_->setRange(kTempoUnset, mg::shell::kMaxTempo);
    tempo_->setSpecialValueText(tr("From the description"));
    tempo_->setValue(kTempoUnset);
    length_ = new QSpinBox(this);
    length_->setObjectName(QStringLiteral("simpleLength"));
    length_->setAccessibleDescription(tr("How long the song should be, in seconds."));  // MG-608
    length_->setAccessibleName(tr("Length (seconds)"));
    length_->setRange(kLengthUnset, mg::shell::kMaxSeconds);
    length_->setSpecialValueText(tr("From the description"));
    length_->setValue(kLengthUnset);
    key_ = new QComboBox(this);
    key_->setObjectName(QStringLiteral("simpleKey"));
    key_->setAccessibleDescription(tr("The key the song is written in."));  // MG-608
    key_->setAccessibleName(tr("Key"));
    key_->addItem(tr("From the description"), -1);
    for (int scale = 0; scale < 2; ++scale)
        for (int pc = 0; pc < 12; ++pc) {
            const KeySignature k{pc, scale ? "minor" : "major"};
            key_->addItem(QString::fromStdString(theory::spellPitchClass(pc, pc == 1 || pc == 3 || pc == 8 || pc == 10 || (scale && pc == 5))) +
                              (scale ? tr(" minor") : tr(" major")),
                          scale * 12 + pc);
        }
    form->addRow(tr("Style"), style_);
    form->addRow(tr("Tempo"), tempo_);
    form->addRow(tr("Length"), length_);
    form->addRow(tr("Key"), key_);
    lay->addLayout(form);

    auto* row = new QHBoxLayout;
    create_ = new QPushButton(tr("Create song"), this);
    create_->setObjectName(QStringLiteral("simpleCreate"));
    create_->setAccessibleName(tr("Create song"));
    create_->setDefault(true);
    cancel_ = new QPushButton(tr("Cancel"), this);
    cancel_->setObjectName(QStringLiteral("simpleCancel"));
    cancel_->setAccessibleName(tr("Cancel creating"));
    next_ = new QPushButton(this);
    next_->setObjectName(QStringLiteral("simpleNext"));
    alt_ = new QPushButton(this);
    alt_->setObjectName(QStringLiteral("simpleAltNext"));
    // MG-1074: created after the next actions so it follows them in the Tab order.
    exportBtn_ = new QPushButton(tr("Export MIDI"), this);
    exportBtn_->setObjectName(QStringLiteral("simpleExportMidi"));
    exportBtn_->setAccessibleName(tr("Export MIDI"));
    exportBtn_->setToolTip(tr("Writes the song as MIDI files into a folder you choose, as File > Export production MIDI does"));
    saveBtn_ = new QPushButton(tr("Save song"), this);
    saveBtn_->setObjectName(QStringLiteral("simpleSave"));
    saveBtn_->setAccessibleName(tr("Save song"));
    saveBtn_->setToolTip(tr("Runs File > Save"));
    more_ = new QPushButton(tr("More options..."), this);
    more_->setObjectName(QStringLiteral("simpleMoreOptions"));
    more_->setAccessibleName(tr("More composition options"));
    more_->setToolTip(tr("Opens Generate > Compose with every setting, including planning with a model you configured"));
    // MG-3660: offline only on the person's choice, after a chosen AI could not be used (no silent fallback).
    offline_ = new QPushButton(tr("Make an offline song instead"), this);
    offline_->setObjectName(QStringLiteral("simpleOfflineInstead"));
    offline_->setAccessibleName(tr("Make an offline song instead"));
    offline_->setToolTip(tr("Makes the song with the offline engines, without any AI"));
    offline_->hide();
    connect(offline_, &QPushButton::clicked, this, [this] { (void)createOffline(); });
    row->addWidget(create_);
    row->addWidget(offline_);
    row->addWidget(cancel_);
    row->addWidget(next_);
    row->addWidget(alt_);
    row->addWidget(exportBtn_);
    row->addWidget(saveBtn_);
    row->addStretch(1);
    row->addWidget(more_);
    // MG-3603 (proof E, FR-001): Brief and Write on the same description; created last so the existing Tab order stays.
    briefBtn_ = new QPushButton(tr("Brief"), this);
    briefBtn_->setObjectName(QStringLiteral("simpleBrief"));
    briefBtn_->setAccessibleName(tr("Read the description into an editable brief"));
    briefBtn_->setToolTip(tr("Shows Band, Feel, Form and Sound from your description in the AI verbs panel; nothing is sent"));
    writeBtn_ = new QPushButton(tr("Write from brief"), this);
    writeBtn_->setObjectName(QStringLiteral("simpleWrite"));
    writeBtn_->setAccessibleName(tr("Write the song from the brief"));
    writeBtn_->setToolTip(tr("Prepares the song from the brief; with no AI connected the local engines write it, announced"));
    row->addWidget(briefBtn_);
    row->addWidget(writeBtn_);
    lay->addLayout(row);
    progress_ = new QLabel(this);
    progress_->setObjectName(QStringLiteral("simpleProgress"));
    progress_->setWordWrap(true);
    lay->addWidget(progress_);
    exportState_ = new QLabel(this);
    exportState_->setObjectName(QStringLiteral("simpleExportState"));
    exportState_->setWordWrap(true);
    lay->addWidget(exportState_);
    save_ = new QLabel(this);
    save_->setObjectName(QStringLiteral("simpleSaveState"));
    save_->setWordWrap(true);
    lay->addWidget(save_);
    // MG-3780 (MG-1696 AC-4): what the song in the window misses from the description, as `adherence --prompt` prints it.
    card_ = new QLabel(this);
    card_->setObjectName(QStringLiteral("simpleAdherenceCard"));
    card_->setAccessibleDescription(tr("Adherence card"));
    card_->setTextFormat(Qt::PlainText);
    card_->setWordWrap(true);
    card_->hide();
    lay->addWidget(card_);
    lay->addStretch(1);

    poll_ = new QTimer(this);
    poll_->setInterval(150);
    connect(poll_, &QTimer::timeout, this, [this] { refresh(); });
    connect(prompt_, &QPlainTextEdit::textChanged, this, [this] {
        offline_->hide();  // MG-3660: the offline choice belongs to the refused text only
        briefChanged();
        updateCard();
    });
    connect(style_, &QComboBox::currentIndexChanged, this, [this] { briefChanged(); });
    connect(key_, &QComboBox::currentIndexChanged, this, [this] { briefChanged(); });
    connect(tempo_, &QSpinBox::valueChanged, this, [this] { briefChanged(); });
    connect(length_, &QSpinBox::valueChanged, this, [this] { briefChanged(); });
    connect(create_, &QPushButton::clicked, this, [this] { create(); });
    connect(briefBtn_, &QPushButton::clicked, this, [this] { (void)proofE(false); });
    connect(writeBtn_, &QPushButton::clicked, this, [this] { (void)proofE(true); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancelJob(); });
    connect(next_, &QPushButton::clicked, this, [this] { runNext(); });
    connect(alt_, &QPushButton::clicked, this, [this] { runAlternative(); });
    connect(exportBtn_, &QPushButton::clicked, this, [this] { (void)exportMidi(); });
    // MG-1074: a page key (not a window-wide shortcut, the MG-527 panel-key pattern): active only while the keyboard is
    // in this page; listed and rebindable in the key map with the page as its scope.
    auto* exportKey = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_X), this);
    exportKey->setContext(Qt::WidgetWithChildrenShortcut);
    exportKey->setProperty("mgKeyId", QStringLiteral("compose.export"));
    exportKey->setProperty("mgKeyLabel", tr("Export MIDI"));
    exportKey->setProperty("mgKeyScope", QStringLiteral("panel:composePage"));
    exportKey->setProperty("mgKeyButton", QVariant::fromValue<QObject*>(exportBtn_));
    connect(exportKey, &QShortcut::activated, this, [this] {
        if (exportBtn_->isVisible() && exportBtn_->isEnabled()) (void)exportMidi();
    });
    connect(saveBtn_, &QPushButton::clicked, this, [this] {
        (void)w_->saveCommand();  // the same command as File > Save
        refresh();
    });
    prompt_->installEventFilter(this);  // MG-539: Ctrl+Enter creates; Enter keeps typing line breaks
    // Space on these buttons presses them: the application-wide ButtonSpaceGuard (MG-541) handles it.
    connect(more_, &QPushButton::clicked, this, [this] {
        if (auto* a = w_->findChild<QAction*>(QStringLiteral("actionCompose"))) a->trigger();
    });
    connect(w_->jobs(), &JobManager::jobFinished, this, [this](int id, const QString& st) { jobFinished(id, st); });
    connect(w_, &MainWindow::keptSongChanged, this, [this] {  // MG-3935: after the end of the job, so it corrects "Song created"
        if (const auto job = w_->keptSongJob()) flow_.kept(*job, w_->keptSongReason().toStdString());
        else flow_.keptUsed();
        refresh();
    });
    // MG-1684: a song emptied after it was created takes back Listen, Open in Edit and Export MIDI (they need notes).
    connect(w_->document(), &StudioDocument::changed, this, [this] {
        bool anyNotes = false;
        for (const auto& t : w_->document()->comp().tracks)
            if (!t.notes.empty()) {
                anyNotes = true;
                break;
            }
        if (!anyNotes) flow_.songEmptied();
    });
    connect(w_->document(), &StudioDocument::changed, this, [this] { refresh(); });
    connect(w_->document(), &StudioDocument::changed, this, [this] { updateCard(); });
    connect(w_->document(), &StudioDocument::saveStateChanged, this, [this] { refresh(); });  // MG-397: committed state
    FocusNavigator::normalizeTabKeys(this);
    refreshGuide();
    briefChanged();
    exposeLabelTextTree(this);
}

mg::shell::SimpleSettings SimpleComposePage::settings() const {
    mg::shell::SimpleSettings s;
    if (const QString g = style_->currentData().toString(); !g.isEmpty()) s.genre = g.toStdString();
    if (tempo_->value() != kTempoUnset) s.tempo = tempo_->value();
    if (length_->value() != kLengthUnset) s.seconds = length_->value();
    if (const int k = key_->currentData().toInt(); k >= 0) s.key = KeySignature{k % 12, k >= 12 ? "minor" : "major"};
    s.seed = seed_;
    return s;
}

void SimpleComposePage::briefChanged() {
    const auto s = settings();
    flow_.setBrief(!prompt_->toPlainText().trimmed().isEmpty(), s.genre || s.tempo || s.seconds || s.key);
    refusal_.clear();
    refusalDetail_.clear();
    refresh();
}

bool SimpleComposePage::proofE(bool write) {
    // MG-3603: the brief editor and its Write live in the AI verbs panel (proof E); the handler shows it there.
    const QString sentence = prompt_->toPlainText().trimmed();
    if (sentence.isEmpty()) {
        showRefusal(mg::shell::RecoveryMessage{"brief.sentence", "The description is empty.", "Describe the song first."}, QString());
        prompt_->setFocus(Qt::OtherFocusReason);
        return false;
    }
    const QString why = proofE_ ? proofE_(sentence, write) : tr("Open or start a song first: the brief needs a song workspace.");
    if (!why.isEmpty()) {
        showRefusal(mg::shell::RecoveryMessage{"brief.no_song", why.toStdString(), "Then press Brief again."}, why);
        prompt_->setFocus(Qt::OtherFocusReason);  // MG-2787: the refused description keeps its text and gets the focus back
        return false;
    }
    return true;
}

bool SimpleComposePage::create() {
    // MG-3589 T010 / MG-3660: an AI chosen (Claude Code or the Claude API) -> the AI verbs panel (its preview before
    // anything is sent); chosen but not available -> a named refusal and an explicit offline button; no AI -> offline.
    offline_->hide();
    if (aiCreate_) probeVerbTransport();  // Create is the person's click
    if (aiCreate_ && currentVerbTransport()) {
        const QString sentence = prompt_->toPlainText().trimmed();
        if (sentence.isEmpty()) {
            showRefusal(mg::shell::RecoveryMessage{"ai.verb.sentence", "The description is empty.", "Describe the song first."}, QString());
            prompt_->setFocus(Qt::OtherFocusReason);
            return false;
        }
        const QString why = aiCreate_(sentence);
        if (!why.isEmpty()) {
            showRefusal(mg::shell::RecoveryMessage{"ai.verb.no_song", why.toStdString(), "Then press Create again."}, why);
            prompt_->setFocus(Qt::OtherFocusReason);  // MG-2787
            return false;
        }
        return true;
    }
    if (aiCreate_ && verbBackendChosen()) {
        const std::string route = chosenVerbRoute();
        const QString who = route == "api" ? tr("The Claude API") : tr("Claude Code");
        QString why = aiUnavailable_ ? aiUnavailable_(route) : QString();
        if (why.isEmpty()) why = route == "api" ? tr("it is not connected") : tr("its program was not found or it is not connected");
        const QString cause = tr("%1 is chosen but cannot be used now: %2. Nothing was sent and no offline song was made.").arg(who, why);
        showRefusal(mg::shell::RecoveryMessage{"ai.backend.unavailable", cause.toStdString(),
                                               tr("Fix it in AI settings, or press Make an offline song instead.").toStdString()},
                    cause);
        offline_->show();
        return false;
    }
    return createOffline();
}

bool SimpleComposePage::createOffline() {
    offline_->hide();
    auto s = settings();
    mg::gen::PresetResolution resolution;
    auto req = mg::shell::simpleRequest(prompt_->toPlainText().toStdString(), s, &resolution);
    if (!req) {
        // MG-1077: the catalogue's cause and action; the typed brief stays and the description gets focus.
        mg::shell::RecoveryFacts facts;
        const std::string& code = req.error().code;
        if (code == "shell.simple.tempo" && s.tempo) facts = {std::to_string(*s.tempo), std::to_string(mg::shell::kMinTempo) + "-" + std::to_string(mg::shell::kMaxTempo), {}};
        if (code == "shell.simple.length" && s.seconds)
            facts = {std::to_string(*s.seconds), std::to_string(mg::shell::kMinSeconds) + "-" + std::to_string(mg::shell::kMaxSeconds), {}};
        if (code == "shell.simple.genre" && s.genre) facts.name = *s.genre;
        showRefusal(mg::shell::recoveryMessage(code, facts), QString::fromStdString(req.error().message));
        prompt_->setFocus(Qt::OtherFocusReason);
        return false;
    }
    const int id = w_->composeAsync(req.value());
    if (id < 0) {  // MG-4499: the status bar names the reason
        const QString why = w_->statusText();
        showRefusal(mg::shell::RecoveryMessage{"compose.refused", why.toStdString(), "Then press Create again."}, why);
        return false;
    }
    if (auto st = flow_.start(id); !st) {
        showRefusal(mg::shell::recoveryMessage(st.error().code), QString::fromStdString(st.error().message));
        return false;
    }
    ++seed_;  // Try again gives a different song for the same brief
    refusal_.clear();
    refusalDetail_.clear();
    exportState_->clear();
    // MG-3660: the page says the song is made offline; a style fallback is announced, never silent.
    presetNote_ = tr("Made offline (no AI). Style: %1.").arg(QString::fromStdString(resolution.announcement));
    poll_->start();
    refresh();
    return true;
}

void SimpleComposePage::cancelJob() {
    if (flow_.state() == mg::shell::FlowState::Creating) w_->jobs()->cancel(flow_.jobId());
}

void SimpleComposePage::jobFinished(int id, const QString& state) {
    flow_.finished(id, state.toStdString(), state.toStdString());
    if (flow_.state() != mg::shell::FlowState::Creating) poll_->stop();
    refresh();
}

// MG-3780: hidden for an empty description or a song with no content (the MG-3782 rule); else the card's lines.
void SimpleComposePage::updateCard() {
    const QString text = prompt_->toPlainText().trimmed();
    const auto& song = w_->document()->comp();
    if (text.isEmpty() || !mg::shell::songHasContent(song)) {
        card_->clear();
        card_->hide();
        return;
    }
    QStringList lines;
    for (const auto& l : mg::shell::adherenceCardLines(mg::shell::adherenceCard(text.toStdString(), song))) lines << QString::fromStdString(l);
    card_->setText(lines.join(QLatin1Char('\n')));
    card_->show();
}

void SimpleComposePage::runNext() { perform(flow_.next().id); }

void SimpleComposePage::runAlternative() {
    const auto n = flow_.next();
    if (!n.altId.empty()) perform(n.altId);
}

void SimpleComposePage::focusDescriptionOnShow() {
    focusOnShow_ = true;
    if (isVisible()) QMetaObject::invokeMethod(this, [this] { showEvent(nullptr); }, Qt::QueuedConnection);
}

void SimpleComposePage::showEvent(QShowEvent* e) {
    if (e) QWidget::showEvent(e);
    if (!focusOnShow_) return;
    // Deferred to the event loop so the window is visible and active when the focus moves.
    QMetaObject::invokeMethod(this, [this] {
        if (!focusOnShow_ || !isVisible()) return;
        focusOnShow_ = false;
        prompt_->setFocus(Qt::OtherFocusReason);
    }, Qt::QueuedConnection);
}

bool SimpleComposePage::eventFilter(QObject* watched, QEvent* e) {
    if (watched == prompt_ && e->type() == QEvent::KeyPress) {
        auto* k = static_cast<QKeyEvent*>(e);
        const bool enter = k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter;
        if (enter && (k->modifiers() & Qt::ControlModifier) && !(k->modifiers() & (Qt::AltModifier | Qt::ShiftModifier))) {
            if (flow_.state() != mg::shell::FlowState::Creating) (void)create();
            return true;  // never a line break
        }
    }
    return QWidget::eventFilter(watched, e);
}

void SimpleComposePage::refreshGuide() {
    if (KeyActionMap* map = w_->keyActionMap(); map && !guideConnected_) {  // the map is built after this page
        guideConnected_ = true;
        connect(map, &KeyActionMap::bindingsChanged, this, [this] { refreshGuide(); });
    }
    auto keyOf = [this](const char* id) {
        KeyActionMap* map = w_->keyActionMap();
        const KeyBinding* b = map ? map->find(QString::fromLatin1(id)) : nullptr;
        return b && !b->key.isEmpty() ? b->key.toString(QKeySequence::NativeText).toStdString() : std::string();
    };
    const auto steps = mg::shell::keyboardGuide(QKeySequence(Qt::CTRL | Qt::Key_Return).toString(QKeySequence::NativeText).replace(
                                                    QStringLiteral("Return"), QStringLiteral("Enter")).toStdString(),
                                                keyOf("actionSave"), keyOf("actionKeyboardReference"), keyOf("compose.export"));
    guide_->setText(QString::fromStdString(mg::shell::guideText(steps)));
}

void SimpleComposePage::showRefusal(const mg::shell::RecoveryMessage& m, const QString& message) {
    refusal_ = QString::fromStdString(mg::shell::recoveryText(m));
    refusalDetail_ = QStringLiteral("%1 (%2: %3)").arg(refusal_, QString::fromStdString(m.code), message);
    qInfo().noquote() << "Compose page refusal:" << refusalDetail_;
    refresh();
}

bool SimpleComposePage::exportMidi() {
    if (flow_.state() == mg::shell::FlowState::Creating) {
        exportState_->setText(tr("Not exported: a song is being created; export once it is done."));
        return false;
    }
    if (!flow_.exportAvailable()) {
        exportState_->setText(tr("Not exported: create a song first."));
        return false;
    }
    const QString folder = exportFolder_ ? exportFolder_() : w_->chooseExportFolder(tr("Export MIDI into"));
    if (folder.isEmpty()) {
        exportState_->setText(tr("Export cancelled; nothing was written."));
        return false;
    }
    const std::string title = w_->document()->comp().title;
    const Status st = w_->exportProductionMidiTo(folder, QString::fromStdString(title));
    if (!st) {
        // MG-1077: the catalogue's cause and action (names only); the code and full message go to the tooltip and log.
        mg::shell::RecoveryFacts facts;
        if (st.error().code == "production.no_parent") facts.name = folder.toStdString();
        if (st.error().code == "production.exists") facts.name = exporter::safeFileName(title);
        const auto m = mg::shell::recoveryMessage(st.error().code, facts);
        const QString text = QString::fromStdString(mg::shell::recoveryText(m));
        const QString detail = QStringLiteral("%1 (%2: %3)").arg(text, QString::fromStdString(st.error().code), QString::fromStdString(st.error().message));
        exportState_->setText(text);
        exportState_->setToolTip(detail);
        exportState_->setAccessibleDescription(detail);
        qInfo().noquote() << "Compose Export MIDI:" << detail;
        return false;
    }
    exportState_->setText(tr("Exported %1 to the folder you chose.").arg(QString::fromStdString(exporter::safeFileName(title) + ".mid")));
    return true;
}

void SimpleComposePage::perform(const std::string& id) {
    if (id == "create" || id == "retry") {
        create();
    } else if (id == "listen") {
        if (auto* a = w_->findChild<QAction*>(QStringLiteral("actionPlay"))) a->trigger();
        if (w_->transport()->isPlaying()) {
            flow_.listened();
        } else {
            // MG-539: listening is optional; say in words that playback did not start and offer the other ways on.
            const QString why = w_->statusBar() ? w_->statusBar()->currentMessage() : QString();
            flow_.playbackUnavailable(why.toStdString());
        }
    } else if (id == "edit") {
        if (auto* shellView = w_->studioShell()) shellView->switchTo(mg::shell::Workspace::Edit, mg::shell::CommandSource::Button);
    } else if (id == "use") {
        (void)w_->useComposedSong();  // its refusal comes back through keptSongChanged
    } else if (id == "cancel") {
        cancelJob();
    } else {
        prompt_->setFocus();
    }
    refresh();
}

void SimpleComposePage::refresh() {
    using mg::shell::FlowState;
    const FlowState st = flow_.state();
    state_->setText(refusal_.isEmpty() ? QString::fromStdString(flow_.statusText()) + (presetNote_.isEmpty() ? QString() : " " + presetNote_)
                                       : refusal_);
    state_->setToolTip(refusalDetail_);
    const bool creating = st == FlowState::Creating;
    create_->setEnabled(!creating && st != FlowState::Empty);
    cancel_->setVisible(creating);
    const auto n = flow_.next();
    const bool showNext = n.id == "listen" || n.id == "edit" || n.id == "retry" || n.id == "use";
    next_->setVisible(showNext);
    next_->setText(QString::fromStdString(n.label));
    next_->setAccessibleName(QString::fromStdString(n.label));
    next_->setDefault(showNext);
    create_->setDefault(!showNext);
    alt_->setVisible(!n.altId.empty());
    exportBtn_->setVisible(flow_.exportAvailable());
    alt_->setText(QString::fromStdString(n.altLabel));
    alt_->setAccessibleName(QString::fromStdString(n.altLabel));
    if (creating) progress_->setText(tr("Job %1: %2.").arg(flow_.jobId()).arg(w_->jobs()->state(flow_.jobId())));
    else if (flow_.jobId() >= 0) progress_->setText(tr("Job %1: %2.").arg(flow_.jobId()).arg(w_->jobs()->state(flow_.jobId())));
    else progress_->setText(tr("No song is being created."));
    StudioDocument* doc = w_->document();
    if (doc->attached())
    {
        // MG-397: read the committed head without storing pending edits (revisionToken() would flush them) and never
        // call unsaved work saved.
        const ws::SaveState saveState = doc->saveView().state;
        const QString head = doc->committedRevisionToken();
        if (doc->workspaceReadOnly())
            save_->setText(tr("This song is open read-only: another window is editing it; nothing here is saved."));
        else if (saveState == ws::SaveState::Failed)
            save_->setText(tr("Save failed; the last saved version is %1. Use Edit > Retry save.").arg(head));
        else if (saveState == ws::SaveState::Pending || saveState == ws::SaveState::Saving)
            save_->setText(tr("Not saved yet; the last saved version is %1.").arg(head));
        else
            save_->setText(tr("Every change is saved as a version in the song workspace (revision %1).").arg(head));
    }
    else if (doc->dirty())
        save_->setText(tr("Not saved to a file yet: use File > Save."));
    else if (!doc->path().isEmpty())
        save_->setText(tr("Saved to %1.").arg(QFileInfo(doc->path()).fileName()));
    else
        save_->setText(tr("No unsaved changes."));
    // MG-539: a changed journey state is announced politely without moving focus (no sound needed).
    if (state_->text() != lastState_) {
        lastState_ = state_->text();
        state_->setAccessibleDescription(refusalDetail_.isEmpty() ? lastState_ : refusalDetail_);
        if (QAccessible::isActive()) {
            QAccessibleAnnouncementEvent ev(state_, lastState_);
            ev.setPoliteness(QAccessible::AnnouncementPoliteness::Polite);
            QAccessible::updateAccessibility(&ev);
        }
    }
}

}  // namespace mg::gui
