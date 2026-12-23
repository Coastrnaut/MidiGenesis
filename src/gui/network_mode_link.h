#pragma once
// MG-4279: a refusal of the network mode "Local only" (net.local_only) leads to the setting it names. The button stands under
// the refusal and is shown only while the text names that code. It opens the network mode list of the Models panel, where the
// person decides; it never changes the mode.
#include <QPushButton>

namespace mg::gui {

// Brings the network mode list in front with the keyboard on it: in the Models panel, or in Settings > AI once the panel was
// moved there. An open modal window that holds `from` is closed first (it would keep the list out of reach). False when no
// studio window is open.
bool showNetworkModeSetting(QWidget* from);

class NetworkModeButton : public QPushButton {
    Q_OBJECT
public:
    // The object name is the caller's (one per place, `mg_repo_check ux-gui-inventory`).
    explicit NetworkModeButton(QWidget* parent);
    void follow(const QString& status);  // shown while `status` names net.local_only
};

}  // namespace mg::gui
