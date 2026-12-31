// See cli.h.
#include "cli.h"

#include "secret.h"

#include "canonjson.h"
<<<<<<< HEAD
#include "midigenesis/core/build_provenance.h"
=======
#include "midigenesis/core/help_request.h"
>>>>>>> ac2caed2c5

#include <algorithm>

namespace mgevidence {

std::optional<std::string> Args::value(const std::string& name) const {
    auto it = values.find(name);
    if (it == values.end()) return std::nullopt;
    return it->second;
}

namespace {

mg::Json exitTable() {
    mg::JsonObject t;
    t["0"] = "done (the verdict is in the result)";
    t["1"] = "internal";
    t["2"] = "usage";
    t["3"] = "io";
    t["5"] = "validation";
    t["7"] = "refused";
    return mg::Json(std::move(t));
}

std::string usageText(const std::vector<Command>& cmds) {
    std::string s = "usage: mg_evidence <command> [options] [--json]\n"
                    "       mg_evidence --help [--json]\n"
                    "       mg_evidence --version --json\n\ncommands:\n";
    for (const auto& c : cmds) s += "  " + c.name + (c.usage.empty() ? "" : " " + c.usage) + "\n      " + c.summary + "\n";
    s += "\nexit codes: 0 done, 1 internal, 2 usage, 3 io, 5 validation, 7 refused\n";
    return s;
}

std::string commandUsage(const Command& c) {
    return "usage: mg_evidence " + c.name + (c.usage.empty() ? "" : " " + c.usage) + "\n  " + c.summary + "\n";
}

mg::Json helpResult(const std::vector<Command>& cmds) {
    mg::JsonArray list;
    for (const auto& c : cmds) {
        mg::JsonObject o;
        o["name"] = c.name;
        o["summary"] = c.summary;
        o["schema"] = c.schema;
        o["usage"] = c.usage;
        list.emplace_back(std::move(o));
    }
    mg::JsonObject r;
    r["tool"] = "mg_evidence";
    r["version"] = kToolVersion;
    r["envelope_schema"] = kEnvelopeSchema;
    r["exit_codes"] = exitTable();
    r["commands"] = mg::Json(std::move(list));
    return mg::Json(std::move(r));
}

std::string envelope(const std::string& command, bool ok, const mg::Json& body) {
    mg::JsonObject e;
    e["schema"] = kEnvelopeSchema;
    e["command"] = command;
    e["ok"] = ok;
    e[ok ? "result" : "error"] = body;
    return dumps(mg::Json(std::move(e)), Form::Pretty);
}

mg::Json errorBody(const std::string& code, const std::string& message) {
    mg::JsonObject o;
    o["code"] = code;
    o["message"] = message;
    return mg::Json(std::move(o));
}

// Parses the words after the command name. Throws EvidenceError (usage) on an unknown option or a missing value.
Args parseArgs(const Command& c, const std::vector<std::string>& words) {
    Args a;
    for (std::size_t i = 0; i < words.size(); ++i) {
        const std::string& w = words[i];
        if (w.size() > 2 && w.compare(0, 2, "--") == 0) {
            std::string name = w.substr(2), val;
            bool inlineVal = false;
            if (auto eq = name.find('='); eq != std::string::npos) {
                val = name.substr(eq + 1);
                name = name.substr(0, eq);
                inlineVal = true;
            }
            const bool isValue = c.valueOptions.count(name) > 0, isList = c.listOptions.count(name) > 0;
            if (isValue || isList) {
                if (!inlineVal) {
                    if (i + 1 >= words.size())
                        throw EvidenceError(kExitUsage, "evidence.usage.argument", "option --" + name + " needs a value");
                    val = words[++i];
                }
                if (isList) a.lists[name].push_back(val);
                else a.values[name] = val;
            } else if (c.flagOptions.count(name) && !inlineVal) {
                a.flags.insert(name);
            } else {
                throw EvidenceError(kExitUsage, "evidence.usage.option", "unknown option --" + name + " for " + c.name);
            }
        } else {
            a.positional.push_back(w);
        }
    }
    if (a.positional.size() < c.minPositional)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", c.name + " needs: " + c.usage);
    if (a.positional.size() > c.maxPositional)
        throw EvidenceError(kExitUsage, "evidence.usage.argument",
                            c.name + " takes at most " + std::to_string(c.maxPositional) + " argument(s)");
    return a;
}

}  // namespace

int runCli(const std::vector<std::string>& argvIn, std::string& out, std::string& err) {
    std::vector<Command> cmds = builtinCommands();
    std::sort(cmds.begin(), cmds.end(), [](const Command& a, const Command& b) { return a.name < b.name; });
    // MG-4144: help never runs a command. `op`, and the words after `--` or --cell-command, belong to another program's
    // line. An unknown command stays a wrong call.
    std::vector<std::string> own(argvIn.begin(), std::find_if(argvIn.begin(), argvIn.end(), [](const std::string& w) { return w == "--" || w == "--cell-command"; }));
    if (mg::takeHelp(own, 0) && (own.empty() || own[0] != "op") && !secretLike(argvIn)) {
        const bool asJson = std::find(own.begin(), own.end(), "--json") != own.end();
        own.erase(std::remove(own.begin(), own.end(), "--json"), own.end());
        const Command* named = nullptr;
        for (const auto& c : cmds)
            if (!own.empty() && (c.name == own[0] || (own.size() > 1 && c.name == own[0] + " " + own[1]))) named = &c;  // two words sort last
        if (own.empty() || named) {
            out = asJson ? envelope("help", true, helpResult(cmds)) : named ? commandUsage(*named) : usageText(cmds);
            return kExitOk;
        }
    }
    if (!argvIn.empty())  // MG-956: raw commands (`op`) parse, check and print for themselves
        for (const auto& c : cmds)
            if (c.raw && c.name == argvIn[0])
                return c.raw(std::vector<std::string>(argvIn.begin() + 1, argvIn.end()), out, err);
    std::vector<std::string> argv;
    bool json = false;
    for (const auto& a : argvIn) {
        if (a == "--json") json = true;
        else argv.push_back(a);
    }
    auto fail = [&](const std::string& command, int code, const std::string& ecode, const std::string& msg) {
        if (json) out = envelope(command, false, errorBody(ecode, msg));
        else err = "error: " + msg + "\n";
        return code;
    };
    // MG-908 FR-008: a secret-like word is refused before anything else (position only, never the value).
    if (const auto pos = secretLike(argvIn))
        return fail("rejected", kExitValidation, "evidence.validation.secret_like",  // never echo a word: it may be the secret
                    "argument " + std::to_string(*pos + 1) +
                        " looks like a credential; it was not used, recorded or echoed (pass secrets only through the provider's own settings)");
    if (argv.empty()) {
        out = json ? envelope("help", true, helpResult(cmds)) : usageText(cmds);
        return json ? kExitOk : kExitUsage;
    }
    if (argv[0] == "--version") {
        if (argv.size() > 1) return fail("version", kExitUsage, "evidence.usage.argument", "--version takes no argument");
        mg::JsonObject r;
        r["tool"] = "mg_evidence";
        r["version"] = kToolVersion;
        r["sourceCommit"] = mg::thisBuild().sourceCommit;  // MG-4111: the commit of this build, as midigenesis --version --json
        out = json ? envelope("version", true, mg::Json(std::move(r)))
                   : std::string(kToolVersion) + " " + mg::thisBuild().commitText() + "\n";
        return kExitOk;
    }
    const Command* cmd = nullptr;
    std::size_t used = 0;
    for (const auto& c : cmds) {  // two-word names first
        const auto sp = c.name.find(' ');
        if (sp != std::string::npos && argv.size() >= 2 && argv[0] + " " + argv[1] == c.name) {
            cmd = &c;
            used = 2;
        }
    }
    if (!cmd)
        for (const auto& c : cmds)
            if (c.name == argv[0]) {
                cmd = &c;
                used = 1;
            }
    if (!cmd) return fail(argv[0], kExitUsage, "evidence.usage.command", "unknown command " + argv[0] + " (see --help)");
    try {
        const Args a = parseArgs(*cmd, std::vector<std::string>(argv.begin() + static_cast<std::ptrdiff_t>(used), argv.end()));
        Outcome o = cmd->run(a);
        if (json) out = envelope(cmd->name, true, o.result);
        else out = o.text ? *o.text : dumps(o.result, Form::Pretty);
        return o.exit;
    } catch (const EvidenceError& e) {
        return fail(cmd->name, e.exit, e.code, e.what());
    } catch (const CanonError& e) {
        return fail(cmd->name, kExitInternal, "evidence.internal.canon", e.what());
    } catch (const std::exception& e) {
        return fail(cmd->name, kExitInternal, "evidence.internal", e.what());
    }
}

}  // namespace mgevidence
