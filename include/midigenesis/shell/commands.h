#pragma once
// Studio 2.0 command dispatcher (MG-392). Qt-free. One registered command per identifier (the existing action object
// names, e.g. "actionUndo"), invoked from every entry point (menu, shortcut, button, command search, script) with the
// same checks, so a command does the same thing wherever it is started (information-architecture.md section 2).
// Refusal order: unknown -> disabled -> no_song -> read_only -> stale. The handler's own commit path (MG-327
// compare-and-commit) remains the authority for stale refusals during the commit.
#include <cstddef>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/shell/presentation.h"

namespace mg::shell {

enum class CommandSource : std::uint8_t { Menu, Shortcut, Button, Search, Script };
std::string_view commandSourceId(CommandSource s);  // "menu", "shortcut", "button", "search", "script"

struct CommandSpec {
    std::string id;
    std::string label;
    bool needsSong = false;    // refused with shell.command.no_song before the first publish
    bool mutatesSong = false;  // refused with shell.command.read_only while the song view is read-only
};

struct CommandContext {
    const SongView& view;
    CommandSource source;
};

struct CommandRecord {
    std::string id;
    CommandSource source = CommandSource::Menu;
    std::string revision;  // song revision at dispatch
    std::string code;      // "" = handler succeeded; otherwise the refusal or handler error code
};

class CommandDispatcher {
public:
    using Handler = std::function<Status(const CommandContext&)>;
    using Enabled = std::function<bool()>;
    static constexpr std::size_t kLogCapacity = 256;

    explicit CommandDispatcher(PresentationModel& model) : model_(model) {}

    // Errors: shell.command.empty_id, shell.command.duplicate, shell.command.no_handler.
    Status add(CommandSpec spec, Handler handler, Enabled enabled = {});
    // `expectedRevision`: the revision the caller saw; refused as stale when the song changed since.
    Status dispatch(std::string_view id, CommandSource source, std::optional<std::string> expectedRevision = std::nullopt);
    bool has(std::string_view id) const;
    bool isEnabled(std::string_view id) const;  // false for unknown ids
    std::vector<CommandSpec> specs() const;     // registration order
    const std::deque<CommandRecord>& log() const { return log_; }

private:
    struct Entry {
        CommandSpec spec;
        Handler handler;
        Enabled enabled;
    };
    PresentationModel& model_;
    std::map<std::string, Entry, std::less<>> commands_;
    std::vector<std::string> order_;
    std::deque<CommandRecord> log_;
    void record(std::string_view id, CommandSource source, const std::string& code);
};

}  // namespace mg::shell
