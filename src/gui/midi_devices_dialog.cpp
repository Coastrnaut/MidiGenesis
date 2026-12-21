#include "midi_devices_dialog.h"

#include <QAccessible>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
constexpr int kPlaceholderRole = Qt::UserRole + 1;  // remembered device that is not connected (not selectable)
}

MidiDevicesDialog::MidiDevicesDialog(qt::MidiInputService* input, RememberedFn rememberedInput, QWidget* parent)
    : QDialog(parent), input_(input), remembered_(std::move(rememberedInput)) {
    setObjectName("midiDevicesDialog");
    setWindowTitle(tr("MIDI devices"));
    setAccessibleName(tr("MIDI devices"));
    auto* root = new QVBoxLayout(this);
    root_ = root;
    auto* intro = new QLabel(tr("Choose a MIDI keyboard or controller. Nothing is opened until you choose a device, and "
                                "playing it never records or changes the song."), this);
    intro->setWordWrap(true);
    root->addWidget(intro);
    auto* form = new QFormLayout;
    inputCombo_ = new QComboBox(this);
    inputCombo_->setObjectName("midiInputDevice");
    inputCombo_->setAccessibleName(tr("MIDI input device"));
    auto* inputLabel = new QLabel(tr("MIDI &input:"), this);
    inputLabel->setBuddy(inputCombo_);
    form->addRow(inputLabel, inputCombo_);
    form_ = form;
    root->addLayout(form);
    refresh_ = new QPushButton(tr("&Refresh list"), this);
    refresh_->setObjectName("midiRefresh");
    refresh_->setAccessibleName(tr("Refresh MIDI devices"));
    root->addWidget(refresh_);
    status_ = new QLabel(this);
    status_->setObjectName("midiInputStatus");
    // MG-529 label policy: the live text is the spoken name, the caption is the description.
    status_->setAccessibleDescription(tr("MIDI input status"));
    status_->setFocusPolicy(Qt::NoFocus);
    status_->setWordWrap(true);
    root->addWidget(status_);
    activity_ = new QLabel(tr("No MIDI received yet."), this);
    activity_->setObjectName("midiInputActivity");
    activity_->setAccessibleDescription(tr("MIDI input activity"));
    activity_->setFocusPolicy(Qt::NoFocus);
    root->addWidget(activity_);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    root->addWidget(buttons);

    connect(refresh_, &QPushButton::clicked, this, &MidiDevicesDialog::refresh);
    connect(inputCombo_, &QComboBox::currentIndexChanged, this, [this](int i) { if (!updating_) chooseIndex(i); });
    // activated also fires when the person re-chooses the selected entry (e.g. the remembered device or after a loss).
    connect(inputCombo_, &QComboBox::activated, this, [this](int i) { if (!updating_) chooseIndex(i); });
    connect(input_, &qt::MidiInputService::stateChanged, this, [this] {
        syncSelection();
        updateStatus();
    });
    connect(input_, &qt::MidiInputService::messageReceived, this, [this](const midi::live::ShortMessage& m) {
        activity_->setText(tr("Last received: %1 (%2 messages)").arg(QString::fromStdString(midi::live::describe(m))).arg(input_->messageCount()));
    });
    refresh();
}

void MidiDevicesDialog::attachOutput(qt::MidiOutputService* output, RememberedFn rememberedOutput) {
    if (output_ || !output) return;
    output_ = output;
    rememberedOutput_ = std::move(rememberedOutput);
    outputCombo_ = new QComboBox(this);
    outputCombo_->setObjectName("midiOutputDevice");
    outputCombo_->setAccessibleName(tr("MIDI output device"));
    auto* outputLabel = new QLabel(tr("MIDI &output:"), this);
    outputLabel->setBuddy(outputCombo_);
    form_->addRow(outputLabel, outputCombo_);
    outputStatus_ = new QLabel(this);
    outputStatus_->setObjectName("midiOutputStatus");
    outputStatus_->setAccessibleDescription(tr("MIDI output status"));
    outputStatus_->setFocusPolicy(Qt::NoFocus);
    outputStatus_->setWordWrap(true);
    root_->insertWidget(root_->indexOf(activity_) + 1, outputStatus_);
    auto choose = [this](int i) {
        if (updating_ || i < 0) return;
        const QString name = outputCombo_->itemData(i).toString();
        if (output_->state() == qt::MidiOutputService::State::Connected && output_->deviceName() == name) return;
        if (name.isEmpty() && output_->state() == qt::MidiOutputService::State::Off) return;
        output_->choose(name);  // failures are shown through stateChanged
    };
    connect(outputCombo_, &QComboBox::currentIndexChanged, this, choose);
    connect(outputCombo_, &QComboBox::activated, this, choose);
    connect(output_, &qt::MidiOutputService::stateChanged, this, &MidiDevicesDialog::syncOutput);
    connect(output_, &qt::MidiOutputService::playingChanged, this, &MidiDevicesDialog::syncOutput);
    // MG-2554: Check loopback pairs the chosen output and input; it never opens a device or touches the song.
    check_ = new qt::MidiLoopbackCheck(input_, output_, this);
    checkButton_ = new QPushButton(tr("Check &loopback"), this);
    checkButton_->setObjectName("midiCheckLoopback");
    checkButton_->setToolTip(tr("Send test notes to the output and count what comes back on the input"));
    checkReport_ = new QLabel(this);
    checkReport_->setObjectName("midiLoopbackReport");
    checkReport_->setAccessibleDescription(tr("MIDI loopback check report"));
    checkReport_->setFocusPolicy(Qt::NoFocus);
    checkReport_->setWordWrap(true);
    checkReport_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    root_->insertWidget(root_->indexOf(outputStatus_) + 1, checkButton_);
    root_->insertWidget(root_->indexOf(checkButton_) + 1, checkReport_);
    connect(checkButton_, &QPushButton::clicked, this, [this] {
        auto st = check_->start();
        checkReport_->setText(st ? tr("Checking the loopback...") : QString::fromStdString(st.error().message));
        updateCheckButton();
    });
    connect(check_, &qt::MidiLoopbackCheck::finished, this, [this](const midi::loopback::Report& r) {
        checkReport_->setText(QString::fromStdString(midi::loopback::reportText(r)).trimmed());
        if (QAccessible::isActive()) {
            QAccessibleEvent ev(checkReport_, QAccessible::NameChanged);
            QAccessible::updateAccessibility(&ev);
        }
        updateCheckButton();
    });
    connect(output_, &qt::MidiOutputService::stateChanged, this, &MidiDevicesDialog::updateCheckButton);
    connect(input_, &qt::MidiInputService::stateChanged, this, &MidiDevicesDialog::updateCheckButton);
    updateCheckButton();
    refresh();
}

void MidiDevicesDialog::setRecordingActive(std::function<bool()> fn) {
    if (check_) check_->setRecordingActive(std::move(fn));
}

void MidiDevicesDialog::updateCheckButton() {
    if (!checkButton_) return;
    checkButton_->setEnabled(!check_->running() && output_->state() == qt::MidiOutputService::State::Connected &&
                             input_->state() == qt::MidiInputService::State::Connected);
}

void MidiDevicesDialog::syncOutput() {
    if (!output_) return;
    updating_ = true;
    int target = 0;
    if (output_->state() == qt::MidiOutputService::State::Connected) target = std::max(0, outputCombo_->findData(output_->deviceName()));
    else if (output_->state() == qt::MidiOutputService::State::Off && rememberedOutput_)
        target = std::max(0, outputCombo_->findData(rememberedOutput_()));
    outputCombo_->setCurrentIndex(target);
    updating_ = false;
    const QString text = output_->statusText();
    if (outputStatus_->text() != text) {
        outputStatus_->setText(text);
        if (QAccessible::isActive()) {
            QAccessibleEvent ev(outputStatus_, QAccessible::NameChanged);
            QAccessible::updateAccessibility(&ev);
        }
    }
}

void MidiDevicesDialog::refresh() {
    if (output_) {
        updating_ = true;
        outputCombo_->clear();
        outputCombo_->addItem(tr("None"), QString());
        for (const auto& n : output_->devices()) outputCombo_->addItem(n, n);
        updating_ = false;
        syncOutput();
    }
    updating_ = true;
    inputCombo_->clear();
    inputCombo_->addItem(tr("None"), QString());
    const QStringList names = input_->devices();
    empty_ = names.isEmpty();
    for (const auto& n : names) inputCombo_->addItem(n, n);
    const QString remembered = remembered_ ? remembered_() : QString();
    if (!remembered.isEmpty() && !names.contains(remembered)) {
        inputCombo_->addItem(tr("%1 (not connected)").arg(remembered), remembered);
        const int i = inputCombo_->count() - 1;
        inputCombo_->setItemData(i, true, kPlaceholderRole);
        inputCombo_->setItemData(i, 0, Qt::UserRole - 1);  // disabled (QStandardItemModel flags role)
    }
    updating_ = false;
    syncSelection();
    updateStatus();
}

void MidiDevicesDialog::chooseIndex(int index) {
    if (index < 0) return;
    if (inputCombo_->itemData(index, kPlaceholderRole).toBool()) return;
    const QString name = inputCombo_->itemData(index).toString();
    if (input_->state() == qt::MidiInputService::State::Connected && input_->deviceName() == name) return;
    if (name.isEmpty() && input_->state() == qt::MidiInputService::State::Off) return;
    input_->choose(name);  // failures are shown through stateChanged
}

void MidiDevicesDialog::syncSelection() {
    updating_ = true;
    int target = 0;
    if (input_->state() == qt::MidiInputService::State::Connected) {
        target = std::max(0, inputCombo_->findData(input_->deviceName()));
    } else if (input_->state() == qt::MidiInputService::State::Off) {
        const QString remembered = remembered_ ? remembered_() : QString();
        if (!remembered.isEmpty()) target = std::max(0, inputCombo_->findData(remembered));
    }
    inputCombo_->setCurrentIndex(target);
    updating_ = false;
}

void MidiDevicesDialog::updateStatus() {
    QString text = input_->statusText();
    if (empty_) text += QStringLiteral(". ") + tr("No MIDI input device was found.");
    if (status_->text() == text) return;
    status_->setText(text);
    if (QAccessible::isActive()) {  // announced without moving focus (the label never takes focus)
        QAccessibleEvent ev(status_, QAccessible::NameChanged);
        QAccessible::updateAccessibility(&ev);
    }
}

}  // namespace mg::gui
