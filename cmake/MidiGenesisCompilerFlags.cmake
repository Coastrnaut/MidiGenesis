# Reproducible compiler flags (MG-004). Applied per target through mg_apply_flags().

# Parallel compilation inside a project (MG-639). With the Visual Studio generators `cmake --build -j N` only builds N
# projects at once; each project compiles its files one after another, so mg_core's sources form a serial critical
# path. MSBuild's Multi-ToolTask (UseMultiToolTask) compiles the files of one project in parallel, and
# EnforceProcessCountAcrossBuilds makes one process limit hold across all projects and MSBuild instances on the machine
# (default: the number of logical processors; MIDIGENESIS_VS_COMPILE_PROCESSES sets CL_MPCount). This is chosen over
# /MP because it keeps one compiler process per source file (the compile options stay the same; with a shared /Zi PDB
# MSBuild itself adds /FS, which serialises PDB writes and does not change the generated code; /Z7 needs nothing) and
# because a single limit across projects avoids the /m x /MP oversubscription. It applies to Visual Studio generators only; Ninja parallelises per
# file by itself. Opt out with -DMIDIGENESIS_VS_PARALLEL_COMPILE=OFF.
option(MIDIGENESIS_VS_PARALLEL_COMPILE "Visual Studio generators: compile the files of a project in parallel (MSBuild Multi-ToolTask)" ON)
set(MIDIGENESIS_VS_COMPILE_PROCESSES "" CACHE STRING
    "Visual Studio generators: maximum concurrent compiler processes across builds (CL_MPCount); empty = MSBuild default")
if(MIDIGENESIS_VS_COMPILE_PROCESSES AND NOT MIDIGENESIS_VS_COMPILE_PROCESSES MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "MIDIGENESIS_VS_COMPILE_PROCESSES must be a positive integer or empty (got '${MIDIGENESIS_VS_COMPILE_PROCESSES}')")
endif()
if(CMAKE_GENERATOR MATCHES "^Visual Studio" AND MIDIGENESIS_VS_PARALLEL_COMPILE)
    if(MIDIGENESIS_VS_COMPILE_PROCESSES)
        message(STATUS "MidiGenesis: parallel compile within projects (Multi-ToolTask, at most ${MIDIGENESIS_VS_COMPILE_PROCESSES} compiler processes across builds)")
    else()
        message(STATUS "MidiGenesis: parallel compile within projects (Multi-ToolTask, MSBuild default process limit across builds)")
    endif()
endif()
function(mg_apply_flags target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4 /permissive- /utf-8 /Zc:__cplusplus /Zc:preprocessor /EHsc /bigobj /Brepro
            /wd4251)
        # Unused internal functions at level 1 on every first-party target: AppleClang and GCC stop on them
        # (-Wunused-function under -Werror). MSVC splits them into C4505 (unreferenced static function, level 4) and
        # C5245 (unreferenced function in an anonymous namespace, off by default even under /W4). Without C5245 Windows
        # builds let such code through and macOS/Linux CI then break
        # (chore C4505, MAC-BUILD-011 class). Diagnostics only: the generated code is unchanged.
        target_compile_options(${target} PRIVATE /w14505 /w15245)
        if(MIDIGENESIS_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
        if(CMAKE_GENERATOR MATCHES "^Visual Studio" AND MIDIGENESIS_VS_PARALLEL_COMPILE)
            set_target_properties(${target} PROPERTIES
                VS_GLOBAL_UseMultiToolTask true
                VS_GLOBAL_EnforceProcessCountAcrossBuilds true)
            if(MIDIGENESIS_VS_COMPILE_PROCESSES)
                set_target_properties(${target} PROPERTIES VS_GLOBAL_CL_MPCount ${MIDIGENESIS_VS_COMPILE_PROCESSES})
            endif()
        endif()
        get_target_property(_type ${target} TYPE)
        if(_type STREQUAL "EXECUTABLE" OR _type STREQUAL "SHARED_LIBRARY" OR _type STREQUAL "MODULE_LIBRARY")
            target_link_options(${target} PRIVATE /Brepro)
        elseif(_type STREQUAL "STATIC_LIBRARY")
            set_property(TARGET ${target} APPEND PROPERTY STATIC_LIBRARY_OPTIONS /Brepro)
        endif()
    else()
        # MG-983 (L1, determinism criteria): GCC and Clang compile every target without fused multiply-add
        # contraction, so seeded floating-point results (and the notes made from them) are rounded as on MSVC /fp:precise.
        # No fast-math, -Ofast or host-specific code generation anywhere (CTest governance.r7_fp_flags).
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
        # C46a-2: lets build provenance report fpMode "precise" for this mode (binary64 without contraction).
        target_compile_definitions(${target} PRIVATE MG_FP_CONTRACT_OFF=1)
        # GCC and Clang (and AppleClang) warn under -Wextra about aggregate initializers that leave trailing members to
        # their default member initializers, a deliberate, well-defined idiom used at about 400 sites; MSVC /W4 does not
        # warn there. Only this warning is off, so the others keep their meaning (docs/lab/macos.md MAC-WARN-001;
        # MG-2769 extended it from Clang to GCC).
        target_compile_options(${target} PRIVATE -Wno-missing-field-initializers)
        if(MIDIGENESIS_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
    # BEGIN MG-1012 repro block (F27-B, FB-013). Opt-in, default OFF: a default build is byte-identical to one
    # without this block. When ON, the source and binary roots are trimmed from strings the compiler embeds, so two
    # clean builds of one commit in different folders can give a byte-equal release manifest (cmake/repro_manifest.cmake,
    # the manual windows-ci repro job). /d1trimfile is undocumented; the post-window localisation confirms it on the
    # installed MSVC. Only path flags here: optimisation, floating-point and warning flags are never changed.
    if(MIDIGENESIS_REPRODUCIBLE_PATHS)
        file(TO_NATIVE_PATH "${CMAKE_SOURCE_DIR}" _mg_src_root)
        file(TO_NATIVE_PATH "${CMAKE_BINARY_DIR}" _mg_bin_root)
        if(MSVC)
            target_compile_options(${target} PRIVATE "/d1trimfile:${_mg_src_root}" "/d1trimfile:${_mg_bin_root}")
            get_target_property(_mg_type ${target} TYPE)
            if(_mg_type STREQUAL "EXECUTABLE" OR _mg_type STREQUAL "SHARED_LIBRARY" OR _mg_type STREQUAL "MODULE_LIBRARY")
                # only where debug information is linked: the CodeView record then names the PDB file without its folder
                target_link_options(${target} PRIVATE "$<$<CONFIG:Debug,RelWithDebInfo>:/PDBALTPATH:%_PDB%>")
            endif()
        else()
            # the binary root lies under the source root, so its more specific map comes last
            target_compile_options(${target} PRIVATE "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=."
                                                     "-ffile-prefix-map=${CMAKE_BINARY_DIR}=build")
        endif()
    endif()
    # END MG-1012 repro block
endfunction()

# MG-2769: GCC and Clang warnings of one core-library target as errors when MIDIGENESIS_CORE_WARNINGS_AS_ERRORS is ON.
# Diagnostics only: the generated code is unchanged. MSVC already has /WX from mg_apply_flags.
function(mg_core_warnings_fatal target)
    if(MIDIGENESIS_CORE_WARNINGS_AS_ERRORS AND NOT MSVC)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

# MG-1013 (F27-C): the project warning level, and warnings as errors when
# MIDIGENESIS_WARNINGS_AS_ERRORS is ON, for targets that must not take the product's other flags or definitions: the
# independent oracle programs (cmake/MidiGenesisOracles.cmake). Warning options only; mg_apply_flags is unchanged.
function(mg_apply_warning_flags target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(MIDIGENESIS_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
        if(MIDIGENESIS_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
