#include "midigenesis/shell/commands.h"

#include <utility>

namespace mg::shell {

std::string_view commandSourceId(CommandSource s) {
    switch (s) {
        case CommandSource::Menu: return "menu";
        case CommandSource::Shortcut: return "shortcut";
        case CommandSource::Button: return "button";
        case CommandSource::Search: return "search";
        case CommandSource::Script: return "script";
    }
    return "menu";
}

Status CommandDispatcher::add(CommandSpec spec, Handler handler, Enabled enabled) {
    if (spec.id.empty()) return Status::fail("shell.command.empty_id", "a command needs an identifier");
    if (!handler) return Status::fail("shell.command.no_handler", "command " + spec.id + " has no handler");
    if (commands_.count(spec.id)) return Status::fail("shell.command.duplicate", "command " + spec.id + " is already registered");
    order_.push_back(spec.id);
    std::string id = spec.id;
    commands_.emplace(std::move(id), Entry{std::move(spec), std::move(handler), std::move(enabled)});
    return okStatus();
}

void CommandDispatcher::record(std::string_view id, CommandSource source, const std::string& code) {
    log_.push_back({std::string(id), source, model_.current().revision, code});
    while (log_.size() > kLogCapacity) log_.pop_front();
}

Status CommandDispatcher::dispatch(std::string_view id, CommandSource source, std::optional<std::string> expectedRevision) {
    auto refuse = [&](const char* code, std::string message) {
        record(id, source, code);
        return Status::fail(code, std::move(message));
    };
    const auto it = commands_.find(id);
    if (it == commands_.end()) return refuse("shell.command.unknown", "unknown command " + std::string(id));
    const Entry& e = it->second;
    if (e.enabled && !e.enabled()) return refuse("shell.command.disabled", e.spec.label + " is not available now");
    const SongView& view = model_.current();
    if (e.spec.needsSong && view.serial == 0) return refuse("shell.command.no_song", e.spec.label + " needs an open song");
    if (e.spec.mutatesSong && view.readOnly)
        return refuse("shell.command.read_only", e.spec.label + " would change the song, which is open read-only in this window");
    if (expectedRevision && *expectedRevision != view.revision)
        return refuse("shell.command.stale", e.spec.label + " was requested for revision " + *expectedRevision +
                                                 ", but the song is now at " + view.revision + "; nothing was changed");
    auto st = e.handler(CommandContext{view, source});
    record(id, source, st ? std::string() : st.error().code);
    return st;
}

bool CommandDispatcher::has(std::string_view id) const { return commands_.find(id) != commands_.end(); }

bool CommandDispatcher::isEnabled(std::string_view id) const {
    const auto it = commands_.find(id);
    return it != commands_.end() && (!it->second.enabled || it->second.enabled());
}

std::vector<CommandSpec> CommandDispatcher::specs() const {
    std::vector<CommandSpec> out;
    for (const auto& id : order_) out.push_back(commands_.find(id)->second.spec);
    return out;
}

}  // namespace mg::shell
