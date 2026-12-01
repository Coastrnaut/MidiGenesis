// MG-487 payload inspector dialog. See payload_inspector.h.
#include "payload_inspector.h"

#include <QCheckBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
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
    lay->addLayout(buttons);
    setTabOrder(text_, shareTitle_);
    setTabOrder(shareTitle_, shareTracks_);
    setTabOrder(shareTracks_, cancelButton_);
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
    sendButton_->setEnabled(preview_.decision.allowed && !preview_.body.isEmpty());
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
