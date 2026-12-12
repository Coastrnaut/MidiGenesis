// See clock.h.
#include "clock.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace mgledger {

std::string nowIso() {
    const char* fixed = std::getenv("MG_LEDGER_NOW");  // NOLINT(concurrency-mt-unsafe): read-only, single thread
    if (fixed && *fixed) {
        static bool warned = false;  // once per run
        if (!warned) std::fprintf(stderr, "mg_ledger: warning: MG_LEDGER_NOW is set; the time written is %s, not the clock\n", fixed);
        warned = true;
        return fixed;
    }
    using namespace std::chrono;
    const auto t = floor<seconds>(system_clock::now());
    const auto day = floor<days>(t);
    const year_month_day ymd{day};
    const hh_mm_ss<seconds> hms{t - day};
    char buf[64];
    std::snprintf(buf, sizeof buf, "%04d-%02u-%02uT%02d:%02d:%02d+00:00", static_cast<int>(ymd.year()),
                  static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()),
                  static_cast<int>(hms.hours().count()), static_cast<int>(hms.minutes().count()),
                  static_cast<int>(hms.seconds().count()));
    return buf;
}

}  // namespace mgledger
