// MG-487 payload inspector dialog. See payload_inspector.h.
#include "payload_inspector.h"

#include <QCheckBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace mg::gui {

PayloadInspectorDialog::PayloadInspectorDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("Payload inspector"));
    setObjectName("payloadInspector");
    summary_ = new QLabel(this);
    summary_->setObjectName("payloadInspectorSummary");
    summary_->setWordWrap(true);
    summary_->setAccessibleName(tr("Where the request goes"));
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("payloadInspectorText");
    text_->setReadOnly(true);
    text_->setTextInteractionFlags(Qt::TextSelectableByKeyboard | Qt::TextSelectableByMouse);
    text_->setFocusPolicy(Qt::StrongFocus);
    text_->setAccessibleName(tr("Exact request that would be sent"));
    text_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    shareTitle_ = new QCheckBox(tr("Share the song title"), this);
    shareTitle_->setObjectName("payloadShareTitle");
    shareTitle_->setAccessibleName(tr("Share the song title"));
    shareTracks_ = new QCheckBox(tr("Share track names"), this);
    shareTracks_->setObjectName("payloadShareTrackNames");
    shareTracks_->setAccessibleName(tr("Share track names"));
    connect(shareTitle_, &QCheckBox::toggled, this, [this] { rerender(); });
    connect(shareTracks_, &QCheckBox::toggled, this, [this] { rerender(); });
    sendButton_ = new QPushButton(tr("Send this payload"), this);
    sendButton_->setObjectName("payloadSend");
    sendButton_->setAccessibleName(tr("Send this payload"));
    cancelButton_ = new QPushButton(tr("Do not send"), this);
    cancelButton_->setObjectName("payloadCancel");
    cancelButton_->setAccessibleName(tr("Do not send"));
    cancelButton_->setDefault(true);  // the safe choice is the default
    connect(sendButton_, &QPushButton::clicked, this, &PayloadInspectorDialog::chooseSend);
    connect(cancelButton_, &QPushButton::clicked, this, &PayloadInspectorDialog::chooseCancel);

    // MG-3941: the bars left out of the request (hidden until a host gives a source).
    excludedTitle_ = new QLabel(tr("Bars left out of this request"), this);
    excludedTitle_->setObjectName("payloadExcludedTitle");
    excludedList_ = new QListWidget(this);
    excludedList_->setObjectName("payloadExcludedBars");
    excludedList_->setAccessibleName(tr("Bars left out of this request"));
    excludedList_->setFocusPolicy(Qt::StrongFocus);
    excludedList_->setMaximumHeight(120);
    excludedTitle_->setBuddy(excludedList_);
    excludedText_ = new QLabel(this);
    excludedText_->setObjectName("payloadExcludedText");
    excludedText_->setWordWrap(true);
    for (QWidget* w : {static_cast<QWidget*>(excludedTitle_), static_cast<QWidget*>(excludedList_), static_cast<QWidget*>(excludedText_)})
        w->setVisible(false);

    auto* toggles = new QHBoxLayout;
    toggles->addWidget(shareTitle_);
    toggles->addWidget(shareTracks_);
    toggles->addStretch();
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(cancelButton_);
    buttons->addWidget(sendButton_);
    auto* lay = new QVBoxLayout(this);
    lay->addWidget(summary_);
    lay->addLayout(toggles);
    lay->addWidget(text_, 1);
    lay->addWidget(excludedTitle_);
    lay->addWidget(excludedList_);
    lay->addWidget(excludedText_);
    lay->addLayout(buttons);
    setTabOrder(text_, shareTitle_);
    setTabOrder(shareTitle_, shareTracks_);
    setTabOrder(shareTracks_, excludedList_);
    setTabOrder(excludedList_, cancelButton_);
    setTabOrder(cancelButton_, sendButton_);
    resize(760, 560);
}

void PayloadInspectorDialog::setRenderer(Renderer r) {
    renderer_ = std::move(r);
    rerender();
}

void PayloadInspectorDialog::setSharing(bool shareTitle, bool shareTrackNames) {
    {
        QSignalBlocker a(shareTitle_), b(shareTracks_);
        shareTitle_->setChecked(shareTitle);
        shareTracks_->setChecked(shareTrackNames);
    }
    rerender();
}

bool PayloadInspectorDialog::shareTitle() const { return shareTitle_->isChecked(); }
bool PayloadInspectorDialog::shareTrackNames() const { return shareTracks_->isChecked(); }
QString PayloadInspectorDialog::previewText() const { return text_->toPlainText(); }

void PayloadInspectorDialog::rerender() {
    if (!renderer_) return;
    preview_ = renderer_(shareTitle(), shareTrackNames());
    text_->setPlainText(qt::renderPayloadPreview(preview_));
    summary_->setText(preview_.decision.allowed
                          ? tr("This exact request goes to %1 (model %2). Fingerprint %3. Only this payload can be sent.")
                                .arg(preview_.destination, preview_.model, preview_.bodySha256.left(16))
                          : tr("This request would be refused before sending: %1").arg(preview_.decision.reason));
    const bool listed = renderExcludedBars();
    sendButton_->setEnabled(listed && preview_.decision.allowed && !preview_.body.isEmpty());
    sendButton_->setToolTip(listed ? QString() : excludedText_->text());
}

void PayloadInspectorDialog::setExcludedBarsSource(ExcludedBarsSource s) {
    excluded_ = std::move(s);
    rerender();
}

bool PayloadInspectorDialog::excludedBarsShown() const { return static_cast<bool>(excluded_); }

QStringList PayloadInspectorDialog::excludedBarRows() const {
    QStringList out;
    for (int i = 0; i < excludedList_->count(); ++i) out << excludedList_->item(i)->text();
    return out;
}

QString PayloadInspectorDialog::excludedBarsText() const { return excludedText_->text(); }

QString PayloadInspectorDialog::excludedBarRowText(const mg::ai::ExcludedBarRow& r) {
    const QString bars = r.firstBar == r.lastBar ? tr("bar %1").arg(r.firstBar) : tr("bars %1-%2").arg(r.firstBar).arg(r.lastBar);
    const QString track = QString::fromStdString(r.track);
    if (r.reason == "private_track") return tr("%1, %2: private track").arg(track, bars);
    if (r.reason == "private_region") return tr("%1, %2: private region").arg(track, bars);
    return tr("%1: outside the selection").arg(bars);
}

bool PayloadInspectorDialog::renderExcludedBars() {
    const bool shown = static_cast<bool>(excluded_);
    for (QWidget* w : {static_cast<QWidget*>(excludedTitle_), static_cast<QWidget*>(excludedList_), static_cast<QWidget*>(excludedText_)})
        w->setVisible(shown);
    excludedList_->clear();
    excludedText_->clear();
    if (!shown) return true;  // FR-008: without a source the dialog is unchanged
    const ExcludedBarsInput in = excluded_(shareTitle(), shareTrackNames());
    QString text;
    bool ok = false;
    if (!in.listing.ok()) {
        text = tr("The bars left out could not be listed: %1").arg(QString::fromStdString(in.listing.error().message));
    } else if (auto check = mg::ai::checkExcludedBars(in.listing.value(), in.context, in.songBars); !check.ok()) {
        text = tr("The list of bars left out does not match this request (%1): nothing can be sent from this preview.")
                   .arg(QString::fromStdString(check.error().code));
    } else {
        const auto& l = in.listing.value();
        for (const auto& r : l.rows) excludedList_->addItem(excludedBarRowText(r));
        text = QString::fromStdString(l.text);
        if (l.rows.empty()) text = tr("No bars are left out of this request.") + QLatin1Char(' ') + text;
        ok = true;
    }
    excludedText_->setText(text);
    excludedList_->setAccessibleDescription(text);
    return ok;
}

void PayloadInspectorDialog::chooseSend() {
    if (!sendButton_->isEnabled()) return;
    send_ = true;
    accept();
}

void PayloadInspectorDialog::chooseCancel() {
    send_ = false;
    reject();
}

}  // namespace mg::gui
