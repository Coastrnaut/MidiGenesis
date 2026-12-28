# MG-4831 (build.tests_off_real_store): no test but real.windows_credential_store can reach this computer's key store.
#   cmake -DSOURCE=<repo> -DWORK=<folder> -P tests_off_real_store_test.cmake
# Reads the test sources and shows planted lines are found; starts nothing but the gate-only script without its marks.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "tests_off_real_store: ${v} is required")
    endif()
endforeach()
set(own "qt/real_store/windows_real_store_check.cpp")
set(paid "tools/real_validation.cpp")

# find_uses(<tests folder> <out list of "file: text">)
function(find_uses folder out)
    set(uses "")
    set(paid_stores 0)
    file(GLOB_RECURSE sources RELATIVE "${folder}" "${folder}/*.cpp" "${folder}/*.h" "${folder}/*.cmake" "${folder}/CMakeLists.txt")
    # The two search scripts hold these names as text. (studio_own_profile_test.cmake: MG-5234.)
    list(REMOVE_ITEM sources "${own}" "cmake/tests_off_real_store_test.cmake" "cmake/studio_own_profile_test.cmake")
    foreach(source IN LISTS sources)
        # A Windows call or its header, the system calls behind the store, the setting of the real-store test.
        file(STRINGS "${folder}/${source}" lines REGEX "Cred(Read|Write|Delete|Enumerate)[A-Z]?[ ]*\\(|wincred\\.h|makeWindowsCredentialApi|makePlatformCredentialStore|KEYRING_TEST_REAL_STORE")
        # The Windows store with no stand-in: WindowsCredentialStore(), {}, or a variable without arguments.
        file(STRINGS "${folder}/${source}" stores REGEX "WindowsCredentialStore(>?[ ]*\\([ ]*\\)|>?[ ]*{[ ]*}|[ ]+[A-Za-z_]+[ ]*;)")
        foreach(line IN LISTS lines)
            string(REPLACE ";" "" line "${line}")
            string(STRIP "${line}" line)
            # keys_cli_check.cpp shows that the setting beside a test record changes nothing; test_r7_credential_store.cpp
            # looks only at the type of the default store and asks it nothing; test_mg4741_credential_guard.cpp puts a stand-in
            # where the computer's store would be. The two tests of MG-5234 ask while the program has a profile of its own, whose keys
            # are in memory, or over their stand-in person's store.
            if(NOT (source STREQUAL "cli/studio/keys/keys_cli_check.cpp" AND (line STREQUAL "setEnv(\"MIDIGENESIS_KEYRING_TEST_REAL_STORE\", g_work.string())" OR
                    line STREQUAL "setEnv(\"MIDIGENESIS_KEYRING_TEST_REAL_STORE\", \"\")")) AND
               NOT (source STREQUAL "r7/linux_qt/test_r7_credential_store.cpp" AND line STREQUAL "auto store = makePlatformCredentialStore()") AND
               NOT (source STREQUAL "qt/test_mg4741_credential_guard.cpp" AND (line STREQUAL "const auto store = makePlatformCredentialStore()" OR
                    line STREQUAL "QCOMPARE(makePlatformCredentialStore()->read(kTestTarget).value_or(QString()), kKey)")) AND
               NOT (source STREQUAL "gui/test_studio_own_profile.cpp" AND (line STREQUAL "QVERIFY(mg::qt::makePlatformCredentialStore()->write(target, mgtest::kInventedKey).ok())" OR
                    line STREQUAL "key = mg::qt::makePlatformCredentialStore()->read(target)")) AND
               NOT (source STREQUAL "qt/test_studio_profile.cpp" AND (line STREQUAL "const auto store = makePlatformCredentialStore()" OR
                    line STREQUAL "QCOMPARE(makePlatformCredentialStore()->read(target).value_or(QString()), mgtest::kInventedKey)" OR
                    line STREQUAL "QVERIFY(makePlatformCredentialStore()->read(\"MidiGenesis/test/mg5234\"))")))
                list(APPEND uses "${source}: ${line}")
            endif()
        endforeach()
        foreach(line IN LISTS stores)
            string(REPLACE ";" "" line "${line}")
            string(STRIP "${line}" line)
            if(source STREQUAL paid AND line STREQUAL "return std::make_shared<qt::WindowsCredentialStore>()")
                math(EXPR paid_stores "${paid_stores} + 1")  # credentialStore(false): the paid runs
            else()
                list(APPEND uses "${source}: ${line}")
            endif()
        endforeach()
    endforeach()
    if(paid_stores GREATER 1)
        list(APPEND uses "${paid}: more than one real store")
    endif()
    set(${out} "${uses}" PARENT_SCOPE)
endfunction()

set(fails 0)
find_uses("${SOURCE}/tests" uses)
foreach(use IN LISTS uses)
    message("tests_off_real_store: FAIL tests/${use}")
    math(EXPR fails "${fails} + 1")
endforeach()
file(STRINGS "${SOURCE}/tests/${paid}" guard REGEX "if \\(mock\\) return mgrv::testing::practiceCredentialStore\\(\\)")
if(NOT guard)
    message("tests_off_real_store: FAIL a practice run of ${paid} does not use the store in memory")
    math(EXPR fails "${fails} + 1")
endif()

# Planted lines: each must be found. A stand-in must not be.
set(plant_1 "CredWriteW(&c, 0)")
set(plant_2 "#include <wincred.h>")
set(plant_3 "auto s = std::make_shared<qt::WindowsCredentialStore>()")
set(plant_4 "WindowsCredentialStore store;")
set(plant_5 "auto a = makeWindowsCredentialApi()")
set(plant_6 "setEnv(\"MIDIGENESIS_KEYRING_TEST_REAL_STORE\", \"1\")")
set(plant_7 "PCREDENTIALW c; CredReadW (t, 1, 0, &c)")
set(plant_8 "AiAccountService account(mg::qt::makePlatformCredentialStore(), target);")
foreach(n RANGE 1 8)
    file(REMOVE_RECURSE "${WORK}/planted")
    file(WRITE "${WORK}/planted/gui/test_planted.cpp" "// planted\n${plant_${n}}\n")
    find_uses("${WORK}/planted" found)
    if(NOT found MATCHES "gui/test_planted.cpp")
        message("tests_off_real_store: FAIL planted line ${n} was not found")
        math(EXPR fails "${fails} + 1")
    endif()
endforeach()
file(WRITE "${WORK}/planted/gui/test_planted.cpp" "auto s = std::make_shared<WindowsCredentialStore>(api_);\n")
find_uses("${WORK}/planted" found)
if(found)
    message("tests_off_real_store: FAIL a store over a stand-in was refused: ${found}")
    math(EXPR fails "${fails} + 1")
endif()

# Without the marks of the gate and of CI the real-store test starts nothing. PROGRAM writes a file if it is started.
set(started "${WORK}/started.txt")
file(REMOVE "${started}")
if(CMAKE_HOST_WIN32)
    set(program "${WORK}/program.cmd")
    file(WRITE "${program}" "@echo started> \"${started}\"\r\n")
else()
    set(program "${WORK}/program.sh")
    file(WRITE "${program}" "#!/bin/sh\necho started > '${started}'\n")
    file(CHMOD "${program}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endif()
foreach(mode check clean)
    execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=MG_GATE_RUN --unset=GITHUB_ACTIONS ${CMAKE_COMMAND}
        "-DPROGRAM=${program}" -DMODE=${mode} -DWS=none -DWORK=none -P "${SOURCE}/tests/qt/real_store/run_in_gate_only.cmake"
        RESULT_VARIABLE result ERROR_VARIABLE text OUTPUT_VARIABLE text)
    if(NOT result EQUAL 0 OR NOT text MATCHES "SKIPPED: the real Windows key store" OR EXISTS "${started}")
        message("tests_off_real_store: FAIL ${mode} did not skip outside the gate and CI (${result}: ${text})")
        math(EXPR fails "${fails} + 1")
    endif()
endforeach()
execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=GITHUB_ACTIONS MG_GATE_RUN=1 ${CMAKE_COMMAND} "-DPROGRAM=${program}" -DMODE=clean
    -P "${SOURCE}/tests/qt/real_store/run_in_gate_only.cmake" RESULT_VARIABLE result ERROR_VARIABLE text OUTPUT_VARIABLE text)
if(NOT result EQUAL 0 OR NOT EXISTS "${started}")
    message("tests_off_real_store: FAIL with the gate's mark the program was not started (${result}: ${text})")
    math(EXPR fails "${fails} + 1")
endif()
file(STRINGS "${SOURCE}/cmake/gate.cmake" mark REGEX "^set\\(ENV{MG_GATE_RUN} 1\\)")
if(NOT mark)
    message("tests_off_real_store: FAIL cmake/gate.cmake does not set the gate's mark")
    math(EXPR fails "${fails} + 1")
endif()

if(fails)
    message(FATAL_ERROR "tests_off_real_store: ${fails} failure(s)")
endif()
message("tests_off_real_store: OK")
