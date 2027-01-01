# dann5 - cross-platform CMake build
#
# Builds the dann5 C++ libraries, the d5/d5o/d5q Python extension modules and
# the d5_ta test application. The Visual Studio (.sln) and Xcode
# (.xcworkspace) projects are kept as they are; this build is an alternative
# that also works on Linux and in CI.
#
# Requirements: CMake >= 3.18, a C++17 compiler, Eigen3, Python3 (with
# development headers) and pybind11.
#
#   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
#         -Dpybind11_DIR="$(python3 -m pybind11 --cmakedir)"
#   cmake --build build --parallel
#   ctest --test-dir build --output-on-failure
#
# Use Clang (CXX=clang++) to compare unit tests with the baselines, see
# d5_ta/CMakeLists.txt.
cmake_minimum_required(VERSION 3.18)

project(dann5 VERSION 3.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# REVIEW_START: alternative tokens
# The Visual Studio projects set ConformanceMode (/permissive-) and this did
# not, so MSVC compiled the same sources under different rules here than in
# the solution: a build that passed in Visual Studio failed on GitHub. Ask
# for the same conformance, so that what CI compiles is what Voya compiles.
if(MSVC)
    add_compile_options(/permissive-)
endif()
# REVIEW_END
# the libraries are linked into Python extension modules (shared objects)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# REVIEW_START: a generated project to work in, not only to build
# The Xcode generator writes schemes only when asked, and a target's
# XCODE_SCHEME_* properties do nothing without it. d5_ta/CMakeLists.txt uses
# them to run the tests where their baselines are.
set(CMAKE_XCODE_GENERATE_SCHEME ON)
# REVIEW_END

option(DANN5_BUILD_PYTHON_MODULES "Build d5, d5o and d5q Python modules" ON)
option(DANN5_BUILD_TESTS "Build d5_ta test application and unit tests" ON)

# --- dependencies -----------------------------------------------------------
# Every dann5 header includes <pybind11/pybind11.h> and the test application
# embeds the Python interpreter, so Python and pybind11 are always required.
find_package(Python3 REQUIRED COMPONENTS Interpreter Development)

# REVIEW_START: find pybind11 without being told where it is
# pybind11 ships its CMake package inside the Python package, so the
# interpreter knows where it is. Asking it saves every machine, and the IDEs
# that configure CMake on their own, from having to set pybind11_DIR by hand:
# Visual Studio's "Open Folder" fails with "Could not find a package
# configuration file provided by pybind11" otherwise.
if(NOT pybind11_DIR)
    execute_process(COMMAND "${Python3_EXECUTABLE}" -m pybind11 --cmakedir
                    OUTPUT_VARIABLE DANN5_PYBIND11_DIR
                    OUTPUT_STRIP_TRAILING_WHITESPACE
                    ERROR_QUIET RESULT_VARIABLE DANN5_PYBIND11_FOUND)
    if(DANN5_PYBIND11_FOUND EQUAL 0 AND IS_DIRECTORY "${DANN5_PYBIND11_DIR}")
        # FORCE: a configure that ran before pybind11 was installed leaves
        # pybind11_DIR-NOTFOUND in the cache, and set(... CACHE ...) does not
        # overwrite an entry that already exists. Without FORCE every later
        # configure asks the interpreter, gets the right directory, discards
        # it and fails in find_package, and only deleting the build directory
        # helps. The guard above admits an empty or NOTFOUND value only, so
        # this cannot trample a -Dpybind11_DIR= given on the command line.
        set(pybind11_DIR "${DANN5_PYBIND11_DIR}"
            CACHE PATH "pybind11's CMake package, from the Python interpreter"
            FORCE)
        message(STATUS "pybind11 from ${Python3_EXECUTABLE}: ${pybind11_DIR}")
    else()
        message(WARNING "${Python3_EXECUTABLE} has no pybind11. Install it with"
                " \"${Python3_EXECUTABLE}\" -m pip install pybind11, or set"
                " -Dpybind11_DIR=<pybind11>/share/cmake/pybind11")
    endif()
endif()
# REVIEW_END

find_package(pybind11 CONFIG REQUIRED)

# Eigen3 is header-only. Use its CMake package when installed (apt, brew,
# vcpkg), otherwise accept an include path, e.g. -DEIGEN3_INCLUDE_DIR=...
find_package(Eigen3 3.3 NO_MODULE QUIET)
if(NOT TARGET Eigen3::Eigen)
    # REVIEW: find Eigen without being told where it is - a checkout beside
    # the repository (../eigen-master) is where the Visual Studio projects
    # looked for it, and EIGEN3_ROOT names it anywhere else
    find_path(EIGEN3_INCLUDE_DIR NAMES Eigen/Dense
              HINTS "$ENV{EIGEN3_ROOT}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/../eigen-master"
                    "${CMAKE_CURRENT_SOURCE_DIR}/../eigen"
              PATH_SUFFIXES eigen3)
    if(NOT EIGEN3_INCLUDE_DIR)
        message(FATAL_ERROR "Eigen3 not found: install it or set EIGEN3_INCLUDE_DIR")
    endif()
    add_library(Eigen3::Eigen INTERFACE IMPORTED)
    set_target_properties(Eigen3::Eigen PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${EIGEN3_INCLUDE_DIR}")
endif()

find_package(Threads REQUIRED)

# REVIEW_START: one visibility for every target
# pybind11 compiles each module with hidden visibility, and the Xcode
# projects did the same for everything, so every copy of a typeinfo was
# private and libc++ compared type names rather than addresses -- which is
# what made dynamic_cast work across modules. Compiling the dann5
# libraries with default visibility broke that symmetry: Qcell's typeinfo
# became a strong exported definition in d5 and a private one in d5o,
# macOS two-level namespace did not coalesce them, and the cast failed.
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
# REVIEW_END

# --- libraries and modules --------------------------------------------------
add_subdirectory(dann5)

if(DANN5_BUILD_PYTHON_MODULES)
    add_subdirectory(d5)
    add_subdirectory(d5o)
    add_subdirectory(d5q)
endif()

if(DANN5_BUILD_TESTS)
    enable_testing()
    add_subdirectory(d5_ta)
endif()
