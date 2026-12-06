# governance.r6_pin_manifest (MG-651 User Story 4 and User Story 6 scenario 3; batch R6-284, MG-859): the former
# tests/r6/goldens/test_pin_manifest.py.
#   1. the checked-in tree passes `goldens check-pins` (every SHA-256 literal under tests/ and include/ is classified,
#      counts agree, determinism values present, behaviour entries name a registered property check);
#   2. a determinism value replaced in place fails, naming the file and the value (copy of the real regression library
#      entries, and a planted tree);
#   3. a new version (library_v2 with a reason; a corpus-style pin keeping its previous value and a reason) passes after
#      the pins class of cmake/goldens_update.cmake, which itself refuses an in-place change;
#   4. a literal in an unlisted file and a behaviour entry without a property check fail, naming the file;
#   5. the paper-critical determinism pins are classified `determinism`.
#   cmake -DSRC=<repo> -DREPO_CHECK=<mg_repo_check> -DWORK=<build dir> [-DLOG=<parity log>] -P pin_manifest_driver.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/driver_common.cmake")
set(NAME governance.r6_pin_manifest)
set(FRONT "${SRC}/cmake/goldens_update.cmake")
set(MANIFEST "tests/fixtures/pins-manifest.json")
set(PAPER tests/fixtures/regression/library_v1.txt tests/fixtures/regression/library_v2.txt
    tests/fixtures/regression/library_v3.txt tests/fixtures/mgl/corpus/corpus.json tests/fixtures/mgl/compile/oracle.json
    tests/fixtures/round5/pre-repair/pre_repair.json)
# "%064x" % (0x1234 * (i + 1)), i = 0..5
set(z "0000000000000000000000000000000000000000000000000000000000")
set(H0 "${z}001234")
set(H1 "${z}002468")
set(H2 "${z}00369c")
set(H3 "${z}0048d0")
set(H4 "${z}005b04")
set(H5 "${z}006d38")

macro(check_pins label root)
    run("${label}" "${CMAKE_COMMAND}" -DCHECK_PINS=ON "-DROOT=${root}" "-DREPO_CHECK=${REPO_CHECK}" -P "${FRONT}")
endmacro()

# 1. real tree
check_pins("real-tree" "${SRC}")
expect_rc(0 "the checked-in manifest must pass")
expect_out("pins: OK" "the checked-in manifest must pass")
file(READ "${SRC}/${MANIFEST}" real)
string(JSON nfiles LENGTH "${real}" files)
math(EXPR last "${nfiles} - 1")
foreach(k RANGE ${last})
    string(JSON p GET "${real}" files ${k} path)
    string(JSON c GET "${real}" files ${k} class)
    set(class_${p} "${c}")
endforeach()
# 5. paper-critical pins are determinism
foreach(rel IN LISTS PAPER)
    if(NOT "${class_${rel}}" STREQUAL "determinism")
        fail("${rel} must be listed as determinism, got '${class_${rel}}'")
    endif()
endforeach()

r284_tmp(pins tmp)
# 2a. real regression library entries: an in-place change of a real determinism value fails
set(sub "${tmp}/real")
list(SUBLIST PAPER 0 3 lib3)
foreach(rel IN LISTS lib3)
    get_filename_component(d "${sub}/${rel}" DIRECTORY)
    file(COPY "${SRC}/${rel}" DESTINATION "${d}")
endforeach()
file(WRITE "${sub}/tests/CMakeLists.txt" "# planted\n")
string(JSON m SET "${real}" files "[]")
set(j 0)
foreach(k RANGE ${last})
    string(JSON p GET "${real}" files ${k} path)
    if(p IN_LIST lib3)
        string(JSON e GET "${real}" files ${k})
        string(JSON m SET "${m}" files ${j} "${e}")
        math(EXPR j "${j} + 1")
    endif()
endforeach()
file(WRITE "${sub}/${MANIFEST}" "${m}\n")
check_pins("real-library-copy" "${sub}")
expect_rc(0 "a copy of the real regression library entries must pass")
list(GET PAPER 2 v3rel)
string(JSON victim GET "${m}" files 2 values 0)
string(REPEAT "f" 64 f64)
replace_first("${sub}/${v3rel}" "${victim}" "${f64}")
check_pins("real-library-in-place" "${sub}")
expect_rc(1 "an in-place change of a real determinism pin")
expect_out("${v3rel}" "in-place change names the file")
expect_out("${victim}" "in-place change names the value")
expect_out("changed in place" "in-place change wording")

# planted tree
set(root "${tmp}/planted")
file(WRITE "${root}/tests/CMakeLists.txt" "add_test(NAME core.planted_property COMMAND x)\n")
set(good_lib "# mg.regression pins version=1\n# reason: planted\nvalue=${H0}\nvalue=${H1}\n")
set(lib "${root}/tests/fixtures/regression/library_v1.txt")
file(WRITE "${lib}" "${good_lib}")
file(WRITE "${root}/tests/fixtures/corpus.json" "{\n \"entries\": [\n  {\n   \"midi_sha256\": \"${H2}\"\n  }\n ]\n}\n")
file(WRITE "${root}/tests/core/behaviour_check.cpp" "const char* kPin = \"${H3}\";\n")
file(WRITE "${root}/include/x.h" "// input literal ${H4}\n")
set(base_manifest "{\"schema\": \"mg.pins.manifest/1\", \"roots\": [\"tests\", \"include\"], \"rules\": [
  {\"glob\": \"tests/fixtures/regression/library_v*.txt\", \"class\": \"determinism\", \"why\": \"planted library\"},
  {\"glob\": \"tests/fixtures/corpus.json\", \"class\": \"determinism\", \"why\": \"planted corpus\"}], \"files\": [
  {\"path\": \"include/x.h\", \"class\": \"input\", \"count\": 1, \"why\": \"planted input\"},
  {\"path\": \"tests/core/behaviour_check.cpp\", \"class\": \"behaviour\", \"count\": 1, \"why\": \"planted behaviour\",
   \"property_check\": {\"test\": \"core.planted_property\", \"what\": \"planted property\"}},
  {\"path\": \"tests/fixtures/corpus.json\", \"class\": \"determinism\", \"count\": 1, \"values\": [\"${H2}\"], \"why\": \"planted corpus\"},
  {\"path\": \"tests/fixtures/regression/library_v1.txt\", \"class\": \"determinism\", \"count\": 2, \"values\": [\"${H0}\", \"${H1}\"], \"why\": \"planted library\"}]}
")
set(mpath "${root}/${MANIFEST}")
file(WRITE "${mpath}" "${base_manifest}")
check_pins("planted-baseline" "${root}")
expect_rc(0 "the planted baseline must pass")
# 2b. in-place change in the planted library
file(WRITE "${lib}" "# mg.regression pins version=1\n# reason: planted\nvalue=${H0}\nvalue=${H5}\n")
check_pins("planted-in-place" "${root}")
expect_rc(1 "planted in-place change")
expect_out("library_v1.txt" "planted in-place change names the file")
expect_out("${H1}" "planted in-place change names the value")
file(WRITE "${lib}" "${good_lib}")
# 4a. unlisted file
file(WRITE "${root}/tests/fixtures/stray.json" "{\"sha256\": \"${H5}\"}\n")
check_pins("unlisted" "${root}")
expect_rc(1 "an unlisted literal")
expect_out("tests/fixtures/stray.json: unlisted" "an unlisted literal names the file")
file(REMOVE "${root}/tests/fixtures/stray.json")
# 4b. behaviour without a property check, and with an unregistered test
string(JSON mm REMOVE "${base_manifest}" files 1 property_check)
file(WRITE "${mpath}" "${mm}")
check_pins("behaviour-no-property" "${root}")
expect_rc(1 "behaviour without a property check")
expect_out("behaviour_check.cpp: behaviour without property check" "behaviour without a property check wording")
string(JSON mm SET "${base_manifest}" files 1 property_check "{\"test\": \"core.no_such_test\", \"what\": \"x\"}")
file(WRITE "${mpath}" "${mm}")
check_pins("behaviour-unregistered" "${root}")
expect_rc(1 "an unregistered property check test")
expect_out("not registered" "an unregistered property check test wording")
file(WRITE "${mpath}" "${base_manifest}")
# count drift: enforced for input and determinism entries, informational for behaviour entries
file(WRITE "${root}/include/x.h" "// input literal ${H4}\n// another ${H5}\n")
check_pins("input-count-drift" "${root}")
expect_rc(1 "an input count drift")
expect_out("include/x.h: count 1 != 2" "an input count drift wording")
file(WRITE "${root}/include/x.h" "// input literal ${H4}\n")
file(WRITE "${root}/tests/core/behaviour_check.cpp" "const char* kPin = \"${H3}\";\nconst char* k2 = \"${H4}\";\n")
check_pins("behaviour-count-change" "${root}")
expect_rc(0 "a behaviour count change needs no manifest edit")
file(WRITE "${root}/tests/core/behaviour_check.cpp" "const char* kPin = \"${H3}\";\n")

# 3. new versions pass after regeneration through the front end (git repository; the pins class needs no binaries)
init_repo("${root}")
commit_all("${root}" "planted base" sha)
file(WRITE "${root}/tests/fixtures/regression/library_v2.txt"
    "# mg.regression pins version=2\n# reason: planted engine change\nvalue=${H0}\nvalue=${H5}\n")
file(WRITE "${root}/tests/fixtures/corpus.json"
    "{\n \"entries\": [\n  {\n   \"midi_sha256\": \"${H4}\",\n   \"previous_midi_sha256\": \"${H2}\",\n   \"reason\": \"planted change\"\n  }\n ]\n}\n")
check_pins("new-versions-unlisted" "${root}")
expect_rc(1 "before regeneration the new version is unlisted / counts differ")
commit_all("${root}" "planted new versions" sha)
set(report "${tmp}/pins-report.json")
run("pins-regenerate" "${CMAKE_COMMAND}" "-DROOT=${root}" -DCLASS=pins "-DREASON=planted: new versions" "-DREPORT=${report}"
    "-DREPO_CHECK=${REPO_CHECK}" -P "${FRONT}")
expect_rc(0 "pins regeneration must accept new versions")
check_pins("new-versions-pass" "${root}")
expect_rc(0 "new versions must pass after regeneration")
file(READ "${mpath}" regen)
string(JSON n LENGTH "${regen}" files)
math(EXPR rl "${n} - 1")
set(v2found 0)
foreach(k RANGE ${rl})
    string(JSON p GET "${regen}" files ${k} path)
    if(p MATCHES "library_v2\\.txt$")
        set(v2found 1)
        string(JSON c GET "${regen}" files ${k} class)
        string(JSON vals GET "${regen}" files ${k} values)
        string(REGEX REPLACE "[][ \n\"]" "" vals "${vals}")
        if(NOT c STREQUAL "determinism" OR NOT vals STREQUAL "${H0},${H5}")
            fail("rule applied to library_v2: ${c} ${vals}")
        endif()
    endif()
endforeach()
if(NOT v2found)
    fail("library_v2 not in the regenerated manifest")
endif()
if(EXISTS "${report}")
    file(READ "${report}" rep)
    string(JSON n LENGTH "${rep}" files)
    string(JSON p ERROR_VARIABLE e GET "${rep}" files 0 path)
    if(NOT n EQUAL 1 OR NOT p STREQUAL MANIFEST)
        fail("pins report lists the manifest: ${rep}")
    endif()
else()
    fail("no pins report")
endif()
# the regeneration refuses an in-place change
commit_all("${root}" "regenerated manifest" sha)
file(WRITE "${lib}" "# mg.regression pins version=1\n# reason: planted\nvalue=${H0}\nvalue=${H3}\n")
commit_all("${root}" "planted in-place change" sha)
file(SHA256 "${mpath}" before)
run("pins-refuse-in-place" "${CMAKE_COMMAND}" "-DROOT=${root}" -DCLASS=pins -DREASON=x "-DREPORT=${report}"
    "-DREPO_CHECK=${REPO_CHECK}" -P "${FRONT}")
expect_rc(1 "regeneration must refuse an in-place change")
expect_out("changed in place" "regeneration refusal wording")
file(SHA256 "${mpath}" after)
if(NOT before STREQUAL after)
    fail("a refused regeneration must not rewrite the manifest")
endif()
file(REMOVE_RECURSE "${tmp}")
finish(${NAME})
