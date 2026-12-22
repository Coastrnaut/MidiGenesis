#pragma once
// MG-2808: free space and last saved version of the song workspace on the status bar (contract:
// specs/2808-mg-2808-additions-mg-335-eng/contracts/storage-status.md). Text from ws::describeStorage; reads the
// workspace service's newest version (assessHealth, never writes) and the free space of the workspace folder's drive
// (injectable probe). Tab focus, accessible name, no shortcut; hidden without a song workspace. Refreshes on every save
// state change and every 60 seconds; the low-space warning is emitted once each time space becomes low.
#include <QLabel>
#include <QTimer>
#include <cstdint>
#include <functional>
#include <optional>

namespace mg::gui {
class StudioDocument;

class StorageStatusLabel : public QLabel {
    Q_OBJECT
public:
    using SpaceProbe = std::function<std::optional<std::uint64_t>(const QString& folder)>;
    explicit StorageStatusLabel(StudioDocument* doc, QWidget* parent = nullptr, SpaceProbe probe = {});
    void refresh();
    bool low() const { return low_; }

signals:
    void lowSpace(const QString& warning);

private:
    StudioDocument* doc_;
    SpaceProbe probe_;
    QTimer timer_;
    bool low_ = false;
};

}  // namespace mg::gui
