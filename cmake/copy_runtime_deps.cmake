file(GET_RUNTIME_DEPENDENCIES
    EXECUTABLES ${exe}
    RESOLVED_DEPENDENCIES_VAR deps
    UNRESOLVED_DEPENDENCIES_VAR missing
)

# Known Windows system DLLs (never ship these)
set(WINDOWS_DLLS
    ntdll.dll
    kernel32.dll
    kernelbase.dll
    user32.dll
    gdi32.dll
    gdi32full.dll
    win32u.dll
    winmm.dll
    version.dll
    opengl32.dll
    advapi32.dll
    ole32.dll
    oleaut32.dll
    imm32.dll
    rpcrt4.dll
    shell32.dll
    ucrtbase.dll
    msvcrt.dll
    combase.dll
    sechost.dll
    wintypes.dll
    cfgmgr32.dll
)

foreach(dep ${deps})
    get_filename_component(dep_name ${dep} NAME)
    string(TOLOWER ${dep_name} dep_name_lower)

    list(FIND WINDOWS_DLLS ${dep_name_lower} is_system)
    if (is_system GREATER -1)
        continue()
    endif()

    file(COPY ${dep} DESTINATION ${out_dir})
endforeach()

if (missing)
    message(WARNING "Unresolved DLLs: ${missing}")
endif()
