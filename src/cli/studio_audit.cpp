// `studio audit export` (MG-677, R6-043; RP-169 U7): the session audit as content-free JSON lines with a
// per-configuration summary (mg::ai::exportAudit). Reads a raw session audit JSON file or an `MGAUDIT1 plain <sha256>`
// file; a DPAPI-encrypted audit is refused (decrypting it is a per-user act of the Qt layer, never done here). Needs no
// song. Exit codes from the one R6-061 table: 0 ok (result.outcome "exported"), 2 usage, 3 I/O, 4 parse, 7 existing
// output. Qt-free, offline: no provider, no network.
#include <string>

#include "studio_core.h"

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/project.h"

namespace mg::studio {

namespace {

constexpr std::size_t kMaxAuditFileBytes = 64u * 1024u * 1024u;  // same bound as the studio's audit store

Result<ai::SessionAudit> readAuditFile(const std::string& path) {
    using R = Result<ai::SessionAudit>;
    auto text = readText(path, kMaxAuditFileBytes + 1);
    if (!text.ok()) return R::fail("studio.io.audit", "cannot read the audit file: " + text.error().message);
    std::string body = std::move(text).take();
    if (body.size() > kMaxAuditFileBytes) return R::fail("studio.io.audit", "the audit file is larger than 64 MiB");
    static const std::string kPlain = "MGAUDIT1 plain ";
    static const std::string kDpapi = "MGAUDIT1 dpapi";
    if (body.rfind(kDpapi, 0) == 0)
        return R::fail("studio.io.audit_encrypted",
                       "the audit is encrypted for a Windows user; open it in the studio and save an unencrypted copy to export it");
    if (body.rfind(kPlain, 0) == 0) {
        const std::size_t nl = body.find('\n');
        if (nl == std::string::npos) return R::fail("studio.parse.audit", "the audit header is incomplete");
        const std::string hash = body.substr(kPlain.size(), nl - kPlain.size());
        std::string json = body.substr(nl + 1);
        if (sha256Hex(json) != hash) return R::fail("studio.parse.audit", "the audit body does not match its SHA-256 header");
        body = std::move(json);
    }
    auto j = Json::parse(body);
    if (!j.ok()) return R::fail("studio.parse.audit", "the audit is not valid JSON");
    auto a = ai::auditFromJson(j.value());
    if (!a.ok()) return R::fail("studio.parse.audit", a.error().message);
    return a;
}

Result<ai::PriceTable> readPrices(const Json& p) {
    using R = Result<ai::PriceTable>;
    ai::PriceTable t;
    if (p.isNull()) return t;
    if (!p.isArray()) return R::fail("studio.usage.prices", "params.prices must be an array of {model, input_per_mtok, output_per_mtok, ...}");
    for (const auto& e : p.asArray()) {
        if (!e.isObject() || !e["model"].isString()) return R::fail("studio.usage.prices", "every price needs a string 'model'");
        ai::ModelPrice m;
        m.model = e["model"].asString();
        auto num = [&](const char* k, std::optional<double>& out) -> bool {
            if (!e.contains(k)) return true;
            if (!e[k].isNumber()) return false;
            out = e[k].asDouble();
            return true;
        };
        if (!num("input_per_mtok", m.inputPerMTok) || !num("output_per_mtok", m.outputPerMTok) ||
            !num("cache_write_per_mtok", m.cacheWritePerMTok) || !num("cache_read_per_mtok", m.cacheReadPerMTok))
            return R::fail("studio.usage.prices", "prices must be numbers per million tokens");
        if (auto s = t.set(m); !s.ok()) return R::fail("studio.usage.prices", s.error().message);
    }
    return t;
}

Result<Json> cmdAuditExport(Invocation& inv) {
    std::string auditPath;
    const Json& args = inv.params["args"];
    if (inv.params["audit"].isString()) auditPath = inv.params["audit"].asString();
    if (auditPath.empty() && args.isArray() && args.size() > 0 && args.asArray()[0].isString()) auditPath = args.asArray()[0].asString();
    if (auditPath.empty()) return Result<Json>::fail("studio.usage.audit", "name the audit file: studio audit export <audit file> --out FILE");
    if (args.isArray() && args.size() > 1) return Result<Json>::fail("studio.usage.audit", "give exactly one audit file");
    const Json& out = inv.params["out"];
    if (!out.isString() || out.asString().empty()) return Result<Json>::fail("studio.usage.out", "give the output file: --out FILE");
    auto prices = readPrices(inv.params["prices"]);
    if (!prices.ok()) return Result<Json>(prices.error());
    auto audit = readAuditFile(auditPath);
    if (!audit.ok()) return Result<Json>(audit.error());
    const ai::AuditExport e = ai::exportAudit(audit.value(), prices.value());
    auto written = inv.writeOutput(out.asString(), e.jsonl, "jsonl");
    if (!written.ok()) return written;
    if (audit->overflow > 0)
        inv.warnings.push_back("the audit stopped recording after " + std::to_string(audit->records.size()) + " records; " +
                               std::to_string(audit->overflow) + " later calls are not in it");
    Json j = Json::object();
    j["outcome"] = "exported";
    j["records"] = Json(static_cast<std::uint64_t>(audit->records.size()));
    j["overflow"] = Json(static_cast<std::int64_t>(audit->overflow));
    j["calls"] = e.calls;
    j["summary"] = e.summary;
    j["output"] = written.value();
    return j;
}

}  // namespace

void addAuditCommands(Registry& r) {
    CommandRow row{"audit export",
                   "the session audit as content-free JSON lines with a per-configuration summary (--out FILE; no song needed)",
                   nullptr,
                   false,
                   {0, 1, 2, 3, 4, 7},
                   cmdAuditExport};
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
