#include "simple_compose_page.h"

#include <QAction>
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
#include "mainwindow.h"
#include "document.h"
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
    auto* title = new QLabel(tr("Create a song"), this);
    QFont f = title->font();
    f.setPointSizeF(f.pointSizeF() * 1.4);
    f.setBold(true);
    title->setFont(f);
    lay->addWidget(title);
    state_ = new QLabel(this);
    state_->setObjectName(QStringLiteral("simpleState"));
    state_->setWordWrap(true);
    lay->addWidget(state_);

    prompt_ = new QPlainTextEdit(this);
    prompt_->setObjectName(QStringLiteral("simplePrompt"));
    prompt_->setAccessibleName(tr("Describe your song"));
    prompt_->setPlaceholderText(tr("Describe the music in your own words, e.g. 'calm piano in C, about two minutes'"));
    prompt_->setMaximumHeight(110);
    lay->addWidget(prompt_);

    auto* form = new QFormLayout;
    style_ = new QComboBox(this);
    style_->setObjectName(QStringLiteral("simpleStyle"));
    style_->setAccessibleName(tr("Style"));
    style_->addItem(tr("From the description"), QString());
    for (const auto& p : gen::genrePresets()) style_->addItem(QString::fromStdString(p.name), QString::fromStdString(p.id));
    tempo_ = new QSpinBox(this);
    tempo_->setObjectName(QStringLiteral("simpleTempo"));
    tempo_->setAccessibleName(tr("Tempo (BPM)"));
    tempo_->setRange(kTempoUnset, mg::shell::kMaxTempo);
    tempo_->setSpecialValueText(tr("From the description"));
    tempo_->setValue(kTempoUnset);
    length_ = new QSpinBox(this);
    length_->setObjectName(QStringLiteral("simpleLength"));
    length_->setAccessibleName(tr("Length (seconds)"));
    length_->setRange(kLengthUnset, mg::shell::kMaxSeconds);
    length_->setSpecialValueText(tr("From the description"));
    length_->setValue(kLengthUnset);
    key_ = new QComboBox(this);
    key_->setObjectName(QStringLiteral("simpleKey"));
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
    more_ = new QPushButton(tr("More options..."), this);
    more_->setObjectName(QStringLiteral("simpleMoreOptions"));
    more_->setAccessibleName(tr("More composition options"));
    more_->setToolTip(tr("Opens Generate > Compose with every setting, including planning with a model you configured"));
    row->addWidget(create_);
    row->addWidget(cancel_);
    row->addWidget(next_);
    row->addStretch(1);
    row->addWidget(more_);
    lay->addLayout(row);
    progress_ = new QLabel(this);
    progress_->setObjectName(QStringLiteral("simpleProgress"));
    progress_->setWordWrap(true);
    lay->addWidget(progress_);
    save_ = new QLabel(this);
    save_->setObjectName(QStringLiteral("simpleSaveState"));
    save_->setWordWrap(true);
    lay->addWidget(save_);
    lay->addStretch(1);

    poll_ = new QTimer(this);
    poll_->setInterval(150);
    connect(poll_, &QTimer::timeout, this, [this] { refresh(); });
    connect(prompt_, &QPlainTextEdit::textChanged, this, [this] { briefChanged(); });
    connect(style_, &QComboBox::currentIndexChanged, this, [this] { briefChanged(); });
    connect(key_, &QComboBox::currentIndexChanged, this, [this] { briefChanged(); });
    connect(tempo_, &QSpinBox::valueChanged, this, [this] { briefChanged(); });
    connect(length_, &QSpinBox::valueChanged, this, [this] { briefChanged(); });
    connect(create_, &QPushButton::clicked, this, [this] { create(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancelJob(); });
    connect(next_, &QPushButton::clicked, this, [this] { runNext(); });
    connect(more_, &QPushButton::clicked, this, [this] {
        if (auto* a = w_->findChild<QAction*>(QStringLiteral("actionCompose"))) a->trigger();
    });
    connect(w_->jobs(), &JobManager::jobFinished, this, [this](int id, const QString& st) { jobFinished(id, st); });
    connect(w_->document(), &StudioDocument::changed, this, [this] { refresh(); });
    connect(w_->document(), &StudioDocument::saveStateChanged, this, [this] { refresh(); });  // MG-397: committed state
    FocusNavigator::normalizeTabKeys(this);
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
    refresh();
}

bool SimpleComposePage::create() {
    auto s = settings();
    auto req = mg::shell::simpleRequest(prompt_->toPlainText().toStdString(), s);
    if (!req) {
        refusal_ = QString::fromStdString(req.error().message);
        refresh();
        return false;
    }
    const int id = w_->composeAsync(req.value());
    if (auto st = flow_.start(id); !st) {
        refusal_ = QString::fromStdString(st.error().message);
        refresh();
        return false;
    }
    ++seed_;  // Try again gives a different song for the same brief
    refusal_.clear();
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

void SimpleComposePage::runNext() {
    const auto n = flow_.next();
    if (n.id == "create" || n.id == "retry") {
        create();
    } else if (n.id == "listen") {
        if (auto* a = w_->findChild<QAction*>(QStringLiteral("actionPlay"))) a->trigger();
        if (w_->transport()->isPlaying()) flow_.listened();
    } else if (n.id == "edit") {
        if (auto* shellView = w_->studioShell()) shellView->switchTo(mg::shell::Workspace::Edit, mg::shell::CommandSource::Button);
    } else if (n.id == "cancel") {
        cancelJob();
    } else {
        prompt_->setFocus();
    }
    refresh();
}

void SimpleComposePage::refresh() {
    using mg::shell::FlowState;
    const FlowState st = flow_.state();
    state_->setText(refusal_.isEmpty() ? QString::fromStdString(flow_.statusText()) : tr("Not started: %1.").arg(refusal_));
    const bool creating = st == FlowState::Creating;
    create_->setEnabled(!creating && st != FlowState::Empty);
    cancel_->setVisible(creating);
    const auto n = flow_.next();
    const bool showNext = n.id == "listen" || n.id == "edit" || n.id == "retry";
    next_->setVisible(showNext);
    next_->setText(QString::fromStdString(n.label));
    next_->setAccessibleName(QString::fromStdString(n.label));
    next_->setDefault(showNext);
    create_->setDefault(!showNext);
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
    else
        save_->setText(doc->dirty() ? tr("Not saved to a file yet: use File > Save.") : tr("No unsaved changes."));
}

}  // namespace mg::gui
