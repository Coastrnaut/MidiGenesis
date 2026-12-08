// Placeholder of the MG-978/MG-979 conversion (replaced by the converted test before merge).
#include "entry_cases.h"
#include "report.h"

#include "mg_test_main.h"

MG_TEST_MAIN_ARGS(r6_e39, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e39");
    mgh::Report r("r6_e39");
    r.check(false, "E39-TODO", "not converted yet: " + a.error);
    return r.finish();
}
