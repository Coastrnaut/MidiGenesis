// `mg_evidence canon FILE [--form pretty|compact|compact-ascii]` (MG-906): the file's JSON in one of the Python
// pipeline's byte forms (canonjson.h). The sample command whose output must be byte-identical on repeat.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"

namespace mgevidence {

Command canonCommand() {
    Command c;
    c.name = "canon";
    c.summary = "print a JSON file in one of the Python pipeline's canonical byte forms";
    c.schema = "mg.evidence.canon/1";
    c.usage = "FILE [--form pretty|compact|compact-ascii]";
    c.valueOptions = {"form"};
    c.minPositional = c.maxPositional = 1;
    c.run = [](const Args& a) {
        const std::string formText = a.value("form").value_or("pretty");
        const auto form = formFromName(formText);
        if (!form)
            throw EvidenceError(kExitUsage, "evidence.usage.form",
                                "unknown form " + formText + " (pretty, compact, compact-ascii)");
        const auto bytes = readBytes(pathFromUtf8(a.positional[0]));
        if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + a.positional[0]);
        std::string why;
        const auto value = parseJson(*bytes, &why);
        if (!value) throw EvidenceError(kExitValidation, "evidence.validation.json", a.positional[0] + ": " + why);
        const std::string text = dumps(*value, *form);
        mg::JsonObject r;
        r["form"] = formName(*form);
        r["sha256"] = sha256(text);
        r["size"] = static_cast<std::int64_t>(text.size());
        Outcome o = Outcome::ok(mg::Json(std::move(r)));
        o.text = text;
        return o;
    };
    return c;
}

}  // namespace mgevidence
