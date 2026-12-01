# Parky - cross-platform CMake build (Linux, Windows/MSYS2-MinGW64, macOS).
cmake_minimum_required(VERSION 3.16)

project(Parky VERSION 5.1.0 LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Global language settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(PARKY_BUILD_GUI "Build the GTK4 desktop application" ON)
option(ENABLE_COVERAGE "Instrument code with gcov for gcovr reports" OFF)

# -Wall -Wextra on GCC/Clang (Linux, MSYS2, macOS); /W4 for MSVC toolchains.
function(parky_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endfunction()

if(ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(--coverage -O0 -g)
        add_link_options(--coverage)
    else()
        message(WARNING "ENABLE_COVERAGE is only supported by GCC and Clang.")
    endif()
endif()

# ---------------------------------------------------------------------------
# Headless core: persistence and business services (no GTK dependency).
# ---------------------------------------------------------------------------
add_library(parky_core STATIC
    src/storage.cpp
    src/admin.cpp
    src/agent.cpp
    src/citoyen.cpp
)

target_include_directories(parky_core
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

parky_set_warnings(parky_core)

# ---------------------------------------------------------------------------
# Headless test and benchmark executables: they build on every platform
# without GTK headers or libraries.
# ---------------------------------------------------------------------------
add_executable(test_suite tests/test_suite.cpp)
target_link_libraries(test_suite PRIVATE parky_core)
parky_set_warnings(test_suite)

add_executable(benchmark tests/benchmark.cpp)
target_link_libraries(benchmark PRIVATE parky_core)
parky_set_warnings(benchmark)

# ---------------------------------------------------------------------------
# GTK4 desktop application
# ---------------------------------------------------------------------------
if(PARKY_BUILD_GUI)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)

    add_executable(parky
        src/main.cpp
        src/ui.cpp
        src/ui_theme.cpp
        src/ui_auth.cpp
        src/ui_admin.cpp
        src/ui_agent.cpp
        src/ui_citoyen.cpp
    )

    target_link_libraries(parky
        PRIVATE
            parky_core
            PkgConfig::GTK4
    )

    parky_set_warnings(parky)
endif()

# ---------------------------------------------------------------------------
# Coverage: build with -DENABLE_COVERAGE=ON, then run the CMake target
# "coverage" (or "make coverage"). It executes the headless suite and writes
# coverage.xml at the repository root for SonarQube/SonarCloud.
# ---------------------------------------------------------------------------
if(ENABLE_COVERAGE)
    find_program(GCOVR_EXECUTABLE gcovr)

    if(GCOVR_EXECUTABLE)
        add_custom_target(coverage
            COMMAND $<TARGET_FILE:test_suite>
            COMMAND ${GCOVR_EXECUTABLE}
                    --root "${CMAKE_CURRENT_SOURCE_DIR}"
                    "${CMAKE_BINARY_DIR}"
                    --filter "${CMAKE_CURRENT_SOURCE_DIR}/src/(storage|admin|agent|citoyen)\\.cpp"
                    --filter "${CMAKE_CURRENT_SOURCE_DIR}/include/models\\.hpp"
                    --exclude-throw-branches
                    --exclude-unreachable-branches
                    --sonarqube "${CMAKE_CURRENT_SOURCE_DIR}/coverage.xml"
            DEPENDS test_suite
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Running unit tests and generating coverage.xml with gcovr"
            VERBATIM
        )
    else()
        message(WARNING "gcovr not found: the coverage target is unavailable.")
    endif()
endif()
