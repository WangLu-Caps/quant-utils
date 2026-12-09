# Verifies that domain source files do not include adapter headers (ADR-0002:
# "the domain does not depend on adapters"). Called from CMake via:
#   cmake -DSOURCES="<src1>;<src2>" -DFORBIDDEN="<hdr1>;<hdr2>" -P check_no_adapter_dep.cmake
#
# If any forbidden header is #included by a domain source, the build is stopped
# with a clear error, so the architecture description cannot drift from the code.

foreach(src IN LISTS SOURCES)
    if(NOT EXISTS "${src}")
        message(FATAL_ERROR "check_no_adapter_dep: source not found: ${src}")
    endif()
    file(READ "${src}" content)
    foreach(forbidden IN LISTS FORBIDDEN)
        string(FIND "${content}" "${forbidden}" pos)
        if(NOT pos EQUAL -1)
            message(FATAL_ERROR
                "ARCHITECTURE VIOLATION: domain source '${src}' includes adapter header '${forbidden}'. "
                "Domain must depend only on ports (ADR-0002).")
        endif()
    endforeach()
endforeach()

message(STATUS "Architecture check passed: domain does not depend on adapters.")
