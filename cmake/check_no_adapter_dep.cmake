# Verifies that domain source files do not include adapter headers (ADR-0002:
# "the domain does not depend on adapters").
#
# Self-contained: the source list and the forbidden-header list are defined
# here, so the invocation is a plain `cmake -P check_no_adapter_dep.cmake`
# with no -D list passing (which is fragile with semicolons).
#
# If any forbidden header is #included by a domain source, the build is stopped
# with a clear error, so the architecture description cannot drift from the code.

set(DOMAIN_SOURCES
    "${CMAKE_CURRENT_LIST_DIR}/../src/indicators.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../src/engine.cpp"
)
set(FORBIDDEN
    simulated_feed.hpp
    console_sink.hpp
    csv_feed.hpp
)

foreach(src IN LISTS DOMAIN_SOURCES)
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
