// MG-171 network consent dialog.
#include "consentdialog.h"

#include "accessible_naming.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

namespace mg::gui {

ConsentDialog::ConsentDialog(const qt::ConsentRequest& request, QWidget* parent) : QDialog(parent) {
    setObjectName("consentDialog");
    setWindowTitle(tr("Allow network use?"));
    setAccessibleName(tr("Network consent"));
    auto* lay = new QVBoxLayout(this);
    auto* intro = new QLabel(tr("MidiGenesis works offline. This action would send data to a model provider over the network. "
                                "Nothing is sent unless you choose Allow."), this);
    intro->setWordWrap(true);
    lay->addWidget(intro);
    summary_ = new QLabel(qt::describeConsentRequest(request), this);
    summary_->setObjectName("consentSummary");
    summary_->setAccessibleName(tr("What would be sent and where"));
    summary_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    summary_->setWordWrap(true);
    lay->addWidget(summary_);
    session_ = new QRadioButton(tr("Allow for this session only"), this);
    session_->setObjectName("consentSession");
    session_->setAccessibleName(tr("Allow for this session only"));
    persistent_ = new QRadioButton(tr("Always allow for this destination and model (you can revoke it later)"), this);
    persistent_->setObjectName("consentPersistent");
    persistent_->setAccessibleName(tr("Always allow for this destination and model"));
    session_->setChecked(true);
    auto* group = new QButtonGroup(this);
    group->addButton(session_);
    group->addButton(persistent_);
    lay->addWidget(session_);
    lay->addWidget(persistent_);
    auto* row = new QHBoxLayout();
    deny_ = new QPushButton(tr("Do not allow"), this);
    deny_->setObjectName("consentDeny");
    deny_->setAccessibleName(tr("Do not allow network use"));
    allow_ = new QPushButton(tr("Allow"), this);
    allow_->setObjectName("consentAllow");
    allow_->setAccessibleName(tr("Allow network use"));
    allow_->setAutoDefault(false);
    deny_->setDefault(true);  // Enter never grants consent
    row->addStretch();
    row->addWidget(deny_);
    row->addWidget(allow_);
    lay->addLayout(row);
    connect(allow_, &QPushButton::clicked, this, &ConsentDialog::allow);
    connect(deny_, &QPushButton::clicked, this, &ConsentDialog::deny);
    exposeLabelTextTree(this);  // MG-529: the summary is spoken with its content (the caption becomes the description)
}

QString ConsentDialog::summaryText() const { return summary_->text(); }

void ConsentDialog::allow() {
    scope_ = persistent_->isChecked() ? qt::ConsentScope::Persistent : qt::ConsentScope::Session;
    accept();
}

void ConsentDialog::deny() {
    scope_ = qt::ConsentScope::None;
    reject();
}

qt::ConsentScope requestConsent(qt::ConsentStore& store, const qt::ConsentRequest& request, QWidget* parent) {
    if (const auto existing = store.grantFor(request); existing != qt::ConsentScope::None) return existing;
    ConsentDialog dlg(request, parent);
    dlg.exec();
    const auto scope = dlg.chosenScope();
    if (scope != qt::ConsentScope::None) store.grant(request, scope);
    return scope;
}

}  // namespace mg::gui
