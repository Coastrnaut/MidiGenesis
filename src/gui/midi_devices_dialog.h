#pragma once
// MG-521 "MIDI devices" dialog (Transport > MIDI devices...): choose the MIDI input device or None. Choosing an entry
// opens it through qt::MidiInputService; nothing is opened by showing the dialog, and the remembered device (per-user
// settings) is only preselected. Status and activity labels never take focus; the status label's text is its spoken name
// (MG-529 label policy) and a change is announced with a NameChanged event. Received MIDI is shown as activity only, never written to the song.
#include <QDialog>
#include <functional>

#include "midigenesis/qt/midi_devices.h"

class QComboBox;
class QLabel;
class QPushButton;

namespace mg::gui {

class MidiDevicesDialog : public QDialog {
    Q_OBJECT
public:
    using RememberedFn = std::function<QString()>;
    MidiDevicesDialog(qt::MidiInputService* input, RememberedFn rememberedInput, QWidget* parent = nullptr);
    void refresh();  // re-lists devices (the only place that enumerates)

private:
    void chooseIndex(int index);
    void syncSelection();
    void updateStatus();
    qt::MidiInputService* input_;
    RememberedFn remembered_;
    QComboBox* inputCombo_;
    QPushButton* refresh_;
    QLabel* status_;
    QLabel* activity_;
    bool updating_ = false;
    bool empty_ = false;
};

}  // namespace mg::gui
