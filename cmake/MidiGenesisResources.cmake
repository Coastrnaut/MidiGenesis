# MG-1018 (F07-1): the canonical resources tree. resources/MANIFEST.json
# (mg.resources.manifest/1) lists every product resource; this module validates the whole manifest and only then
# writes the embedded sources the build compiles into mg_core (design tokens MG-410, original icons MG-403, IA
# catalogue MG-598; symbols and bytes as before the move out of docs/).
#
# Rules (contract: specs/1018-mg-1018-canonical-resources-tree/contracts/resources-manifest.md): schema
# mg.resources.manifest/1; per row id ([a-z0-9][a-z0-9-]* words joined by '.', unique), kind (design.tokens,
# design.icon, ux.ia-catalogue, mgl.diagnostics, kit.schema (MG-1042, data only), kit.rules (MG-1044, data only), kit.corpus (MG-1046, data only), factory.guide (MG-3654 amendment 001, embedded as factory_guides_embedded.cpp when listed), factory.harness (MG-3654 amendment 002, data; amendment 004: the rows a harness sheet sends are embedded beside the guides), factory.leadmap (MG-3684, embedded beside the guides), kit.keymap (MG-3685, embedded beside the guides), analysis.profile (MG-3683, embedded beside the guides), factory.genre (MG-3688, embedded beside the guides), analysis.range (MG-3706: range declarations and gate records, embedded beside the guides)), path (relative, under resources/, forward slashes, no '..'), schema_version 1, sha256
# (64 lower-case hex over the bytes with CRLF folded to LF, so one manifest serves LF and CRLF checkouts; the build
# embeds the working-copy bytes unchanged), consumer, mode (embed, install or data; MG-1019: a data row is validated and digest-checked
# here, never embedded or installed). Every .svg in a folder that holds an
# icon row must have a row. Problems are collected as `resources: row <n> (<id>): <reason>` or `resources: <reason>`
# and reported together; nothing is written unless there is none (no partial registration).
#
# Use from CMake:  include(MidiGenesisResources)
#                  mg_embed_resources(TARGET mg_core MANIFEST <file> OUT <dir>)
# Script mode:     cmake -DMANIFEST=<file> -DROOT=<repo root> -DOUT=<dir> -P cmake/MidiGenesisResources.cmake
#                  prints `resources: OK (<n> rows)` after writing the sources into OUT; exits non-zero otherwise.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST, CMP0054) as in the top-level project
include_guard(GLOBAL)

# Validates MANIFEST against the files below ROOT. Sets <out_problems> to the list of problem lines (empty when valid),
# <out_rows> to the number of rows and, when valid, MG_RES_<kind-with-underscores> lists of "id|path" in sorted path
# order in the caller's scope.
function(mg_resources_validate manifest root out_problems out_rows)
    set(problems "")
    set(nrows 0)
    if(NOT EXISTS "${manifest}")
        list(APPEND problems "resources: missing manifest ${manifest}")
        set(${out_problems} "${problems}" PARENT_SCOPE)
        set(${out_rows} 0 PARENT_SCOPE)
        return()
    endif()
    file(READ "${manifest}" doc)
    string(JSON schema ERROR_VARIABLE err GET "${doc}" schema)
    if(err OR NOT schema STREQUAL "mg.resources.manifest/1")
        list(APPEND problems "resources: schema is not mg.resources.manifest/1")
    endif()
    string(JSON nrows ERROR_VARIABLE err LENGTH "${doc}" resources)
    if(err)
        list(APPEND problems "resources: no resources array")
        set(nrows 0)
    endif()
    set(ids "")
    set(listed "")
    set(icon_dirs "")
    set(tokens "")
    set(icons "")
    set(catalogue "")
    set(guides "")
    if(nrows GREATER 0)
        math(EXPR last "${nrows} - 1")
        foreach(i RANGE ${last})
            math(EXPR n "${i} + 1")
            foreach(f id kind path schema_version sha256 consumer mode)
                string(JSON v_${f} ERROR_VARIABLE err GET "${doc}" resources ${i} ${f})
                if(err)
                    set(v_${f} "")
                endif()
            endforeach()
            set(where "resources: row ${n} (${v_id})")
            set(row_ok TRUE)
            if(NOT v_id MATCHES "^[a-z0-9][a-z0-9-]*(\\.[a-z0-9][a-z0-9-]*)*$")
                list(APPEND problems "${where}: bad id")
                set(row_ok FALSE)
            elseif(v_id IN_LIST ids)
                list(APPEND problems "${where}: duplicate id")
                set(row_ok FALSE)
            else()
                list(APPEND ids "${v_id}")
            endif()
            if(NOT v_kind MATCHES "^(design\\.tokens|design\\.icon|ux\\.ia-catalogue|mgl\\.diagnostics|kit\\.schema|kit\\.rules|kit\\.corpus|factory\\.guide|factory\\.harness|factory\\.leadmap|kit\\.keymap|analysis\\.profile|factory\\.genre|analysis\\.range)$")
                list(APPEND problems "${where}: unknown kind ${v_kind}")
                set(row_ok FALSE)
            endif()
            if(NOT v_schema_version STREQUAL "1")
                list(APPEND problems "${where}: unknown schema_version ${v_schema_version}")
                set(row_ok FALSE)
            endif()
            if(NOT v_mode MATCHES "^(embed|install|data)$")
                list(APPEND problems "${where}: unknown mode ${v_mode}")
                set(row_ok FALSE)
            endif()
            if(v_consumer STREQUAL "")
                list(APPEND problems "${where}: no consumer")
                set(row_ok FALSE)
            endif()
            if(v_path MATCHES "^/" OR v_path MATCHES "^[A-Za-z]:" OR v_path MATCHES "\\\\")
                list(APPEND problems "${where}: absolute path ${v_path}")
                set(row_ok FALSE)
            elseif(v_path MATCHES "(^|/)\\.\\.(/|$)")
                list(APPEND problems "${where}: path escapes the tree ${v_path}")
                set(row_ok FALSE)
            elseif(NOT v_path MATCHES "^resources/[^/]")
                list(APPEND problems "${where}: path not under resources/ ${v_path}")
                set(row_ok FALSE)
            elseif(NOT EXISTS "${root}/${v_path}" OR IS_DIRECTORY "${root}/${v_path}")
                list(APPEND problems "${where}: missing file ${v_path}")
                set(row_ok FALSE)
            else()
                file(READ "${root}/${v_path}" content)
                string(REPLACE "\r\n" "\n" content "${content}")
                string(SHA256 got "${content}")
                if(NOT got STREQUAL v_sha256)
                    list(APPEND problems "${where}: sha256 ${v_sha256} != ${got} for ${v_path}")
                    set(row_ok FALSE)
                endif()
                list(APPEND listed "${v_path}")
            endif()
            if(row_ok AND v_mode STREQUAL "embed")
                if(v_kind STREQUAL "design.tokens")
                    list(APPEND tokens "${v_id}|${v_path}")
                elseif(v_kind STREQUAL "design.icon")
                    list(APPEND icons "${v_path}|${v_id}")
                    get_filename_component(d "${v_path}" DIRECTORY)
                    list(APPEND icon_dirs "${d}")
                elseif(v_kind MATCHES "^(factory\\.guide|factory\\.harness|factory\\.leadmap|kit\\.keymap|analysis\\.profile|factory\\.genre|analysis\\.range)$")
                    list(APPEND guides "${v_id}|${v_path}")
                else()
                    list(APPEND catalogue "${v_id}|${v_path}")
                endif()
            endif()
        endforeach()
    endif()
    list(REMOVE_DUPLICATES icon_dirs)
    foreach(d IN LISTS icon_dirs)
        file(GLOB present RELATIVE "${root}" "${root}/${d}/*.svg")
        list(SORT present)
        foreach(p IN LISTS present)
            if(NOT p IN_LIST listed)
                list(APPEND problems "resources: unlisted file ${p}")
            endif()
        endforeach()
    endforeach()
    list(LENGTH tokens nt)
    list(LENGTH catalogue nc)
    if(NOT nt EQUAL 1)
        list(APPEND problems "resources: ${nt} embedded rows of kind design.tokens (need 1)")
    endif()
    if(NOT nc EQUAL 1)
        list(APPEND problems "resources: ${nc} embedded rows of kind ux.ia-catalogue (need 1)")
    endif()
    list(SORT icons)  # by path: the file-name order of the former icon folder glob
    set(${out_problems} "${problems}" PARENT_SCOPE)
    set(${out_rows} "${nrows}" PARENT_SCOPE)
    set(MG_RES_tokens "${tokens}" PARENT_SCOPE)
    set(MG_RES_icons "${icons}" PARENT_SCOPE)
    set(MG_RES_catalogue "${catalogue}" PARENT_SCOPE)
    list(SORT guides)
    set(MG_RES_guides "${guides}" PARENT_SCOPE)
endfunction()

# "0x..,0x..," bytes and byte count of a file (working-copy bytes, unchanged).
function(_mg_resource_bytes file out_bytes out_len)
    file(READ "${file}" hex HEX)
    string(LENGTH "${hex}" len)
    math(EXPR len "${len} / 2")
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
    set(${out_bytes} "${bytes}" PARENT_SCOPE)
    set(${out_len} "${len}" PARENT_SCOPE)
endfunction()

# Writes the three embedded sources into OUT from the lists set by mg_resources_validate. Sets <out_files>.
function(mg_resources_write root out out_files)
    list(GET MG_RES_tokens 0 row)
    string(REPLACE "|" ";" row "${row}")
    list(GET row 1 path)
    _mg_resource_bytes("${root}/${path}" _mg_tokens_bytes _mg_tokens_len)
    file(CONFIGURE OUTPUT "${out}/design_tokens_embedded.cpp" CONTENT
"// Generated by cmake/MidiGenesisResources.cmake from ${path} (MG-410, MG-1018). Do not edit.
#include <cstddef>
namespace mg::roll::detail {
extern const unsigned char kDesignTokens[] = {@_mg_tokens_bytes@};
extern const std::size_t kDesignTokensSize = @_mg_tokens_len@;
}  // namespace mg::roll::detail
" @ONLY)

    set(_mg_icon_arrays "")
    set(_mg_icon_table "")
    set(_mg_icon_index 0)
    foreach(row IN LISTS MG_RES_icons)
        string(REPLACE "|" ";" row "${row}")
        list(GET row 0 path)
        get_filename_component(name "${path}" NAME)
        _mg_resource_bytes("${root}/${path}" bytes len)
        string(APPEND _mg_icon_arrays "const unsigned char kIcon${_mg_icon_index}[] = {${bytes}};\n")
        string(APPEND _mg_icon_table "    {\"${name}\", kIcon${_mg_icon_index}, ${len}},\n")
        math(EXPR _mg_icon_index "${_mg_icon_index} + 1")
    endforeach()
    file(CONFIGURE OUTPUT "${out}/design_icons_embedded.cpp" CONTENT
"// Generated by cmake/MidiGenesisResources.cmake from the design.icon rows of resources/MANIFEST.json (MG-403, MG-1018). Do not edit.
#include <cstddef>
namespace mg::shell::detail {
struct EmbeddedIcon {
    const char* file;
    const unsigned char* data;
    std::size_t size;
};
namespace {
@_mg_icon_arrays@}  // namespace
extern const EmbeddedIcon kEmbeddedIcons[] = {
@_mg_icon_table@};
extern const std::size_t kEmbeddedIconCount = @_mg_icon_index@;
}  // namespace mg::shell::detail
" @ONLY)

    list(GET MG_RES_catalogue 0 row)
    string(REPLACE "|" ";" row "${row}")
    list(GET row 1 path)
    _mg_resource_bytes("${root}/${path}" _mg_ia_bytes _mg_ia_len)
    file(CONFIGURE OUTPUT "${out}/ia_catalogue_embedded.cpp" CONTENT
"// Generated by cmake/MidiGenesisResources.cmake from ${path} (MG-598, MG-1018). Do not edit.
#include <cstddef>
namespace mg::shell::detail {
extern const unsigned char kIaCatalogue[] = {@_mg_ia_bytes@};
extern const std::size_t kIaCatalogueSize = @_mg_ia_len@;
}  // namespace mg::shell::detail
" @ONLY)
    set(_mg_files "${out}/design_tokens_embedded.cpp;${out}/design_icons_embedded.cpp;${out}/ia_catalogue_embedded.cpp")
    # MG-3654 amendment 001 (owner decision 206): the legacy factory format guides, by manifest id, only when listed.
    if(MG_RES_guides)
        set(_mg_guide_arrays "")
        set(_mg_guide_table "")
        set(_mg_guide_index 0)
        foreach(row IN LISTS MG_RES_guides)
            string(REPLACE "|" ";" row "${row}")
            list(GET row 0 id)
            list(GET row 1 path)
            _mg_resource_bytes("${root}/${path}" bytes len)
            string(APPEND _mg_guide_arrays "const unsigned char kGuide${_mg_guide_index}[] = {${bytes}};\n")
            string(APPEND _mg_guide_table "    {\"${id}\", kGuide${_mg_guide_index}, ${len}},\n")
            math(EXPR _mg_guide_index "${_mg_guide_index} + 1")
        endforeach()
        file(CONFIGURE OUTPUT "${out}/factory_guides_embedded.cpp" CONTENT
"// Generated by cmake/MidiGenesisResources.cmake from the embedded factory.guide and factory.harness rows of resources/MANIFEST.json (MG-3654). Do not edit.
#include <cstddef>
namespace mg::factory::detail {
struct EmbeddedGuide {
    const char* id;
    const unsigned char* data;
    std::size_t size;
};
namespace {
@_mg_guide_arrays@}  // namespace
extern const EmbeddedGuide kEmbeddedGuides[] = {
@_mg_guide_table@};
extern const std::size_t kEmbeddedGuideCount = @_mg_guide_index@;
}  // namespace mg::factory::detail
" @ONLY)
        list(APPEND _mg_files "${out}/factory_guides_embedded.cpp")
    endif()
    set(${out_files} "${_mg_files}" PARENT_SCOPE)
endfunction()

# Prints every problem line unwrapped (message NOTICE keeps the text as is), then stops with a short error.
function(_mg_resources_refuse problems)
    foreach(p IN LISTS problems)
        message(NOTICE "${p}")
    endforeach()
    list(LENGTH problems n)
    message(FATAL_ERROR "resources manifest refused (${n} problems, nothing embedded)")
endfunction()

# Validates the manifest, then writes the embedded sources and adds them to TARGET. Configure stops with every problem
# line and writes nothing when the manifest is not valid. The manifest and each listed file are configure inputs.
function(mg_embed_resources)
    cmake_parse_arguments(ARG "" "TARGET;MANIFEST;OUT" "" ${ARGN})
    get_filename_component(root "${ARG_MANIFEST}" DIRECTORY)
    get_filename_component(root "${root}" DIRECTORY)
    mg_resources_validate("${ARG_MANIFEST}" "${root}" problems rows)
    if(problems)
        _mg_resources_refuse("${problems}")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ARG_MANIFEST}")
    foreach(row IN LISTS MG_RES_tokens MG_RES_catalogue MG_RES_guides)
        string(REPLACE "|" ";" row "${row}")
        list(GET row 1 path)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${root}/${path}")
    endforeach()
    foreach(row IN LISTS MG_RES_icons)
        string(REPLACE "|" ";" row "${row}")
        list(GET row 0 path)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${root}/${path}")
    endforeach()
    mg_resources_write("${root}" "${ARG_OUT}" files)
    target_sources(${ARG_TARGET} PRIVATE ${files})
endfunction()

if(CMAKE_SCRIPT_MODE_FILE AND CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    foreach(v MANIFEST ROOT OUT)
        if(NOT DEFINED ${v})
            message(FATAL_ERROR "resources: -D${v}=... is required")
        endif()
    endforeach()
    mg_resources_validate("${MANIFEST}" "${ROOT}" problems rows)
    if(problems)
        _mg_resources_refuse("${problems}")
    endif()
    mg_resources_write("${ROOT}" "${OUT}" files)
    message(STATUS "resources: OK (${rows} rows)")
endif()
