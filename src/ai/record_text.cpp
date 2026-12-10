// MG-1080 record text bounds and the leak check (see include/midigenesis/ai/record_text.h).
#include "midigenesis/ai/record_text.h"

#include "midigenesis/ai/secret_scan.h"

namespace mg::ai {

std::string boundedRedacted(std::string_view text, std::size_t maxBytes, const PrivacyPolicy& policy) {
    std::string r = redactText(text, policy);
    if (r.size() <= maxBytes || text.size() > secretscan::kMaxRedactBytes) return r;
    std::size_t cut = maxBytes;
    while (cut > 0 && (static_cast<unsigned char>(r[cut]) & 0xC0) == 0x80) --cut;  // never split a UTF-8 sequence
    r.resize(cut);
    return r;
}

std::vector<LeakFinding> scanText(std::string_view text, const std::vector<std::string>& sessionSecrets) {
    std::vector<LeakFinding> out;
    std::size_t lineNo = 0, start = 0;
    while (start <= text.size()) {
        const std::size_t nl = text.find('\n', start);
        const std::string_view line = text.substr(start, nl == std::string_view::npos ? std::string_view::npos : nl - start);
        ++lineNo;
        if (!line.empty()) {
            RedactionReport rep;
            (void)secretscan::redactPatterns(line, rep);
            int listed = 0;
            (void)secretscan::replaceListed(line, sessionSecrets, 8, "[secret]", &listed);
            if (rep.secrets > 0 || listed > 0) out.push_back({lineNo, "secret"});
            if (rep.emails > 0) out.push_back({lineNo, "email"});
            if (rep.paths > 0) out.push_back({lineNo, "path"});
        }
        if (nl == std::string_view::npos) break;
        start = nl + 1;
    }
    return out;
}

}  // namespace mg::ai
