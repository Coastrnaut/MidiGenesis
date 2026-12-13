// MGL command-line exit codes (MG-161).
#include "midigenesis/mgl/exit_codes.h"

#include <algorithm>

namespace mg::mgl {

CliExit exitClassOf(const std::string& code) {
    auto starts = [&](const char* prefix) { return code.rfind(prefix, 0) == 0; };
    if (starts("mgl.lex.") || starts("mgl.parse.") || starts("mgl.schema.") || starts("mgl.migrate.") || starts("mgl.tx.schema.") ||
        code == "mgl.decompile.midi" || starts("mgl.import."))
        return CliExit::Parse;
    if (code == "mgl.compile.engine_failed" || code == "mgl.compile.invalid_score" || code == "mgl.compile.too_large" || code == "mgl.fmt.unrepresentable")
        return CliExit::Generation;
    return CliExit::Validation;
}

CliExit cliExitCode(const std::vector<Diagnostic>& diagnostics) {
    CliExit worst = CliExit::Ok;
    for (const auto& d : diagnostics) {
        if (d.severity != Severity::Error) continue;
        const CliExit e = exitClassOf(d.code);
        if (static_cast<int>(e) > static_cast<int>(worst)) worst = e;
    }
    return worst;
}

}  // namespace mg::mgl
