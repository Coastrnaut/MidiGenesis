# MG-5234 (build.studio_own_profile): every start of the studio program in this repository uses a profile of its own.
#   cmake -DSOURCE=<repo> -DWORK=<folder> -P studio_own_profile_test.cmake
# It reads files and starts nothing. Four rules:
#   1. A line that starts the studio has --profile. Such a line has one of the three smoke options (a start without them
#      would wait for a person) or runs the program by its target name.
#   2. A file that names the studio program is in one of the two lists below. A new one has to be looked at first.
#   3. In src/gui, src/qt and src/workspace only the places listed below ask the computer for a folder, a setting or a key
#      of the person.
#   4. In src/gui and src/qt a text that names Windows Credential Manager goes through keyStoreWords, because an own profile
#      keeps keys in memory. A text of several lines whose first line has keyStoreWords is listed below.
# At the end planted lines and files show that each rule finds a fault.
cmake_minimum_required(VERSION 3.25)
foreach(v SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "studio_own_profile: ${v} is required")
    endif()
endforeach()
set(ME "tests/cmake/studio_own_profile_test.cmake")
set(PROGRAM "midigenesis_studio([^_A-Za-z0-9]|$)|MG_STUDIO_EXE")
set(START "--smoke-(test|window|offer-pending)|COMMAND \"?(midigenesis_studio|.<TARGET_FILE:midigenesis_studio>)[\" ]")

# Files that start the studio.
set(STARTERS
    .github/workflows/linux-ci.yml
    cmake/check_package.cmake
    tests/gui/studio_missing_runtime_test.cpp
    tests/cli/help_does_nothing.cmake
    tests/gui/studio_own_profile.cmake
    tests/macos/bundle_smoke.cmake
    tests/qt/CMakeLists.txt
    tests/qt/studio_startup_own_profile.cmake
    tests/qt/studio_startup_workspace.cmake
    tools/repo_check/checks/offline_probe.cpp)
# Files that only name it: they build, install, list or describe the program, or give it to one of the starters.
set(MENTIONS
    .github/workflows/windows-ci.yml
    cmake/MidiGenesisInstall.cmake
    cmake/drop_match.cmake
    cmake/release_regression.cmake
    tests/cli/CMakeLists.txt
    tests/governance/gate_build_manifest_test.cmake
    tests/gui/test_studio_own_profile.cpp
    tests/gui/window_user_flows.cmake
    tests/qt/test_studio_profile.cpp
    tests/repo_check/batches/r6-282.cmake
    tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake
    tools/repo_check/checks/architecture.cpp
    tools/repo_check/checks/check_package.cpp
    tools/repo_check/checks/distribution.cpp
    tools/repo_check/checks/docs_count.cpp
    tools/repo_check/checks/sbom.cpp)
# Lines with a smoke option that start nothing: "file|text in the line".
set(NOT_A_START
    "tests/core_standalone/shell_integration_check.cpp|song.mgworkspace"                 # arguments for the parser of --shell
    "tests/gui/test_studio.cpp|stays non-interactive"                                      # a remark
    "tests/gui/test_studio_own_profile.cpp|--smoke-"                                       # inside the test, a stand-in person
    "tests/qt/test_studio_profile.cpp|--smoke-"                                            # the same
    "tests/macos/bundle_smoke.cmake|_bad("                                                 # a message
    "tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake|--smoke-test"             # programs that stand in for the studio
    "tools/repo_check/checks/check_package.cpp|{\"midigenesis_studio.exe\", \"--smoke-test\"}"  # the list; the start is in check_package.cmake
    "tools/repo_check/checks/offline_probe.cpp|kPreAcceptanceFlag = ")                    # the option's name; the start is looked for below
# Starts whose line has no smoke option of its own: "file|text that must be there".
set(ALSO_NEEDED
    "cmake/check_package.cmake|--profile"
    "tools/repo_check/checks/offline_probe.cpp|kPreAcceptanceFlag, \"--profile\"")
# The one unit that knows the places, and lines that are no way to one of them: "file|text in the line".
set(PLACES "QStandardPaths::(writableLocation|standardLocations|locate)|QDir::home|QSettings::(NativeFormat|UserScope|SystemScope)|QSettings[> a-z]*.(QStringLiteral.)?\"|make(Keychain|SecretService)Backend|makeWindowsCredentialApi|(Windows|Keychain|SecretService)CredentialStore>|APPDATA|USERPROFILE|\"HOME\"|QSettings[> a-z]*.[A-Za-z_]+, *[A-Za-z_]+[)}]|QSettings.*organizationName|SHGet(Known|Special)?Folder|FOLDERID_")
set(KNOWN_PLACES
    "src/qt/studio_profile.cpp|"
    "src/qt/credentials.cpp|"             # makePlatformCredentialStore, which asks the profile first
    "src/qt/credentials_keychain.cpp|"    # the store itself
    "src/qt/secret_service_dbus.cpp|"     # the store itself
    "src/gui/studio_shell.cpp|QSettings::IniFormat, QSettings::UserScope"  # moved with the profile's settings place
    "src/gui/system_prefs.cpp|Accessibility"                               # the computer's text size, only read
    "src/qt/cli_studio_route.cpp|TempLocation"
    "src/workspace/consent_store.cpp|\"APPDATA\", \"LOCALAPPDATA\", \"HOME\""  # userSettingsFolder, which asks for the profile's first
    # studioDataFolder: only `studio consent withdraw` asks for it, to count the songs' consents, and only when no consent place
    # was given. The studio itself takes its data folder from the profile and never calls this.
    "src/workspace/consent_store.cpp|if (auto base = environmentPath(\"APPDATA\"))"
    "src/workspace/consent_store.cpp|if (auto base = environmentPath(\"HOME\"))"
    "src/qt/lmstudio_log.cpp|USERPROFILE"                                  # another program's settings, only read
    "src/qt/private_work_folder.cpp|FOLDERID_ProgramData"                  # MG-4816: the common program data folder, no person's place
    "src/qt/private_work_folder.cpp|pathNamesUser(root, currentUser(), QDir::homePath())"  # MG-4816: only to refuse a path that names the user
    "src/qt/usersettings.cpp|s.format() == QSettings::NativeFormat")       # asks for the kind of a settings object

set(KEY_TEXT "\"[^\"]*Credential Manager")
set(KNOWN_KEY_TEXTS
    "src/gui/connect_claude_dialog.cpp|The key is kept only in"  # the consent sentence: one text over several lines, in keyStoreWords
    "src/qt/credentials.cpp|cred."                 # what the Windows store itself says
    "src/qt/studio_profile.cpp|")                  # keyStoreWords

# Is "file|text" of the list met by this file and line?
function(listed list file line out)
    set(${out} FALSE PARENT_SCOPE)
    foreach(entry IN LISTS ${list})
        string(FIND "${entry}" "|" bar)
        string(SUBSTRING "${entry}" 0 ${bar} known_file)
        math(EXPR bar "${bar} + 1")
        string(SUBSTRING "${entry}" ${bar} -1 text)
        string(FIND "${line}" "${text}" at)
        if(known_file STREQUAL file AND at GREATER_EQUAL 0)
            set(${out} TRUE PARENT_SCOPE)
        endif()
    endforeach()
endfunction()

# The lines of a file that match, without comment lines, as "number:text". Brackets, semicolons and backslashes would
# break a CMake list, so they are replaced first.
function(matching_lines path regex out)
    file(READ "${path}" text)
    string(REPLACE "\\" "/" text "${text}")
    string(REPLACE ";" "," text "${text}")
    string(REPLACE "[" "(" text "${text}")
    string(REPLACE "]" ")" text "${text}")
    string(REPLACE "\r" "" text "${text}")
    string(REPLACE "\n" ";" text "${text}")
    set(number 0)
    set(found "")
    foreach(line IN LISTS text)
        math(EXPR number "${number} + 1")
        if(line MATCHES "${regex}" AND NOT line MATCHES "^[ \t]*(#|//|\\*)")
            string(STRIP "${line}" line)
            list(APPEND found "${number}:${line}")
        endif()
    endforeach()
    set(${out} "${found}" PARENT_SCOPE)
endfunction()

# faults(<repository> <out findings> <out number of starts>)
function(faults root out out_starts)
    set(findings "")
    set(starts 0)
    # Sealed test data is never read, so the test folders are listed one by one.
    file(GLOB folders LIST_DIRECTORIES true "${root}/tests/*")
    list(FILTER folders EXCLUDE REGEX "hold[_-]?out")
    set(files "")
    foreach(folder IN LISTS folders ITEMS "${root}/cmake" "${root}/tools" "${root}/scripts" "${root}/.github/workflows")
        if(IS_DIRECTORY "${folder}")
            # Endings, not "*." names: the tooling-portable check takes a name with a script's ending for a command.
            foreach(kind ".cmake" "CMakeLists.txt" ".cpp" ".h" ".yml" ".sh" ".ps1" ".py" ".lua")
                file(GLOB_RECURSE more RELATIVE "${root}" "${folder}/*${kind}")
                list(APPEND files ${more})
            endforeach()
        elseif(EXISTS "${folder}")
            file(RELATIVE_PATH more "${root}" "${folder}")
            list(APPEND files "${more}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES files)
    list(REMOVE_ITEM files "${ME}")
    foreach(file IN LISTS files)
        file(STRINGS "${root}/${file}" quick REGEX "${PROGRAM}|--smoke-" LIMIT_COUNT 1)
        if(NOT quick)
            continue()
        endif()
        matching_lines("${root}/${file}" "${PROGRAM}" named)
        if(named AND NOT file IN_LIST STARTERS AND NOT file IN_LIST MENTIONS)
            list(GET named 0 first)
            string(REGEX REPLACE ":.*" "" first "${first}")
            list(APPEND findings "${file}:${first}: names the studio program and is in no list of ${ME}")
        endif()
        matching_lines("${root}/${file}" "${START}" lines)
        foreach(line IN LISTS lines)
            listed(NOT_A_START "${file}" "${line}" known)
            if(known)
                continue()
            endif()
            math(EXPR starts "${starts} + 1")
            if(NOT line MATCHES "--profile")
                string(REGEX REPLACE ":.*" "" line "${line}")
                list(APPEND findings "${file}:${line}: starts the studio without --profile, so with the person's own settings")
            endif()
        endforeach()
    endforeach()
    foreach(entry IN LISTS ALSO_NEEDED)
        string(FIND "${entry}" "|" bar)
        string(SUBSTRING "${entry}" 0 ${bar} file)
        math(EXPR bar "${bar} + 1")
        string(SUBSTRING "${entry}" ${bar} -1 text)
        if(EXISTS "${root}/${file}")
            math(EXPR starts "${starts} + 1")
            file(READ "${root}/${file}" all)
            string(FIND "${all}" "${text}" at)
            if(at LESS 0)
                list(APPEND findings "${file}:1: starts the studio without --profile, so with the person's own settings")
            endif()
        endif()
    endforeach()
    file(GLOB sources RELATIVE "${root}" "${root}/src/gui/*.cpp" "${root}/src/gui/*.h" "${root}/src/qt/*.cpp" "${root}/src/qt/*.h"
         "${root}/src/workspace/*.cpp" "${root}/src/workspace/*.h")
    foreach(file IN LISTS sources)
        file(STRINGS "${root}/${file}" quick REGEX "${PLACES}|${KEY_TEXT}" LIMIT_COUNT 1)
        if(NOT quick)
            continue()
        endif()
        matching_lines("${root}/${file}" "${PLACES}" lines)
        foreach(line IN LISTS lines)
            listed(KNOWN_PLACES "${file}" "${line}" known)
            if(NOT known)
                string(REGEX REPLACE ":.*" "" line "${line}")
                list(APPEND findings "${file}:${line}: asks for one of the person's places, use midigenesis/qt/studio_profile.h")
            endif()
        endforeach()
        matching_lines("${root}/${file}" "${KEY_TEXT}" lines)
        foreach(line IN LISTS lines)
            listed(KNOWN_KEY_TEXTS "${file}" "${line}" known)
            if(NOT known AND NOT line MATCHES "keyStoreWords")
                string(REGEX REPLACE ":.*" "" line "${line}")
                list(APPEND findings "${file}:${line}: names the computer's key store also where an own profile keeps the key in memory, use keyStoreWords")
            endif()
        endforeach()
    endforeach()
    set(${out} "${findings}" PARENT_SCOPE)
    set(${out_starts} ${starts} PARENT_SCOPE)
endfunction()

set(fails 0)
faults("${SOURCE}" findings starts)
foreach(finding IN LISTS findings)
    message("studio_own_profile: FAIL ${finding}")
    math(EXPR fails "${fails} + 1")
endforeach()
if(starts LESS 10)
    message("studio_own_profile: FAIL only ${starts} starts were found, so the search doesn't see them")
    math(EXPR fails "${fails} + 1")
endif()

# planted(<file> <text> <what must be found, empty: nothing>)
set(planted 0)
function(planted file text want)
    file(REMOVE_RECURSE "${WORK}/planted")
    file(WRITE "${WORK}/planted/${file}" "first line\n${text}\n")
    faults("${WORK}/planted" found ignored)
    if((want AND NOT found MATCHES "^${file}:2: [^;]*${want}[^;]*$") OR (NOT want AND found))
        message("studio_own_profile: FAIL planted in ${file}: wanted '${want}', found '${found}'")
        math(EXPR fails "${fails} + 1")
        set(fails ${fails} PARENT_SCOPE)
    endif()
    math(EXPR planted "${planted} + 1")
    set(planted ${planted} PARENT_SCOPE)
endfunction()
set(no_switch "without --profile")
planted("tests/qt/CMakeLists.txt" "add_test(NAME x COMMAND midigenesis_studio --smoke-test)" "${no_switch}")
planted("tests/qt/CMakeLists.txt" "add_test(NAME x COMMAND midigenesis_studio --monitor runs)" "${no_switch}")
planted("tests/qt/CMakeLists.txt" "add_test(NAME x COMMAND $<TARGET_FILE:midigenesis_studio> --shell=classic)" "${no_switch}")
planted("tests/qt/studio_startup_workspace.cmake" "execute_process(COMMAND \"\${STUDIO}\" --smoke-window --workspace \"\${song}\")" "${no_switch}")
planted("tests/gui/studio_missing_runtime_test.cpp" "p.start(program, {\"--smoke-test\"}); // [1]" "${no_switch}")
planted("tests/new/test_new.cpp" "p.start(exe, {\"--smoke-offer-pending\"});" "${no_switch}")
planted(".github/workflows/linux-ci.yml" "  \"$P/bin/midigenesis_studio\" --smoke-window 2>&1" "${no_switch}")
planted("tests/new/new.cmake" "set(PROGRAM_TO_START \"\${BIN}/midigenesis_studio.exe\")" "in no list")
planted("tests/new/new.cpp" "p.start(MG_STUDIO_EXE);" "in no list")
planted("src/gui/new_panel.cpp" "auto d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);" "person's places")
planted("src/qt/new_store.cpp" "return std::make_shared<WindowsCredentialStore>();" "person's places")
planted("src/gui/new_panel.cpp" "QSettings s(\"MidiGenesis\", \"MidiGenesis Studio\");" "person's places")
planted("src/qt/new_store.cpp" "return std::make_unique<QSettings>(QStringLiteral(\"MidiGenesis\"), app);" "person's places")
planted("src/gui/studio_shell.cpp" "QSettings s(QSettings::NativeFormat, QSettings::UserScope, org);" "person's places")
planted("src/gui/new_panel.cpp" "QSettings s(organisation, application);" "person's places")
planted("src/gui/new_panel.cpp" "QSettings s{QCoreApplication::organizationName(), QCoreApplication::applicationName()};" "person's places")
planted("src/qt/new_store.cpp" "SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p);" "person's places")
planted("src/workspace/new_record.cpp" "if (const char* p = std::getenv(\"APPDATA\")) return p;" "person's places")
planted("src/gui/new_panel.cpp" "label->setText(tr(\"Stored in Windows Credential Manager\"));" "keyStoreWords")
# And what is right must not be found.
planted("src/gui/new_panel.cpp" "label->setText(qt::keyStoreWords(tr(\"Stored in Windows Credential Manager\")));" "")
planted("tests/qt/CMakeLists.txt" "add_test(NAME x COMMAND midigenesis_studio --smoke-test --profile p)" "")
planted("tests/qt/CMakeLists.txt" "# midigenesis_studio --smoke-test" "")
planted("tests/new/new.cmake" "add_test(NAME x COMMAND midigenesis_studio_core studio --help)" "")
planted("src/gui/new_panel.cpp" "auto d = qt::studioAppDataFolder(); QSettings s(file, QSettings::IniFormat);" "")
file(REMOVE_RECURSE "${WORK}/planted")

if(fails GREATER 0)
    message(FATAL_ERROR "studio_own_profile: ${fails} finding(s)")
endif()
message("studio_own_profile: OK (${starts} starts use an own profile, ${planted} planted cases judged as expected)")
