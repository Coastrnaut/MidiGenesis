// MG-1226: command-line caller driver (see cli_driver.h).
#include "midigenesis/workspace/cli_driver.h"

#include <cstdio>
#include <cstdlib>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace mg::ws {

CliDriver classifyCliDriver(bool stdinIsTerminal, const EnvLookup& env) {
    if (env)
        for (const char* name : kAgentSessionMarkers)
            if (auto v = env(name); v && !v->empty() && *v != "0") return CliDriver::AgentSession;
    return stdinIsTerminal ? CliDriver::Person : CliDriver::Script;
}

CliDriver detectedCliDriver() {
    static const CliDriver driver = [] {
#ifdef _WIN32
        const bool terminal = _isatty(_fileno(stdin)) != 0;
#else
        const bool terminal = isatty(0) != 0;
#endif
        return classifyCliDriver(terminal, [](std::string_view name) -> std::optional<std::string> {
            const std::string n(name);
#ifdef _MSC_VER
            char* value = nullptr;
            std::size_t len = 0;
            if (_dupenv_s(&value, &len, n.c_str()) != 0 || value == nullptr) return std::nullopt;
            std::string out(value);
            std::free(value);
            return out;
#else
            const char* value = std::getenv(n.c_str());
            if (value == nullptr) return std::nullopt;
            return std::string(value);
#endif
        });
    }();
    return driver;
}

}  // namespace mg::ws
