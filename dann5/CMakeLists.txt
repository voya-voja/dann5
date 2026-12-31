# dann5 C++ libraries
#
#   dann5_core   - quantum types, operations and statements (dann5/source)
#   dann5_ocean  - QUBO compiler, analyzer and solvers (dann5/ocean/source)
#   dann5_qiskit - Qiskit circuit compiler and solver (dann5/qiskit/source)

# Headers shared by every dann5 target, plus the third-party headers they
# include (pybind11 and Python headers, Eigen); Python itself is linked only
# by executables (pybind11::embed), never by the extension modules
add_library(dann5_headers INTERFACE)
target_include_directories(dann5_headers INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(dann5_headers INTERFACE
    pybind11::pybind11 Eigen3::Eigen Threads::Threads)

# Core sources used by d5o and d5q modules; the same subset the Visual Studio
# and Xcode projects compile into those modules (the rest comes from d5).
set(DANN5_OPS_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Qcell.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/QcellOps.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Qevaluation.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Qjoin.cpp # REVIEW: paging, step 2
    ${CMAKE_CURRENT_SOURCE_DIR}/source/PageSolver.cpp # REVIEW: paging, step 3
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Qnary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/QnaryOp.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Qop.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/Qstatement.cpp
    PARENT_SCOPE)

# OBJECT libraries rather than STATIC: QTfactory.cpp, CircuitFactory.cpp and
# Qglbls_fctrs.cpp register factory creators through static objects that
# nothing references, and a linker drops such objects from static archives
# (QTfactory::create() then crashes). Object files are always linked.
file(GLOB DANN5_CORE_SOURCES   CONFIGURE_DEPENDS source/*.cpp)
file(GLOB DANN5_OCEAN_SOURCES  CONFIGURE_DEPENDS ocean/source/*.cpp)
file(GLOB DANN5_QISKIT_SOURCES CONFIGURE_DEPENDS qiskit/source/*.cpp)

# REVIEW_START: headers in the generated IDE projects
# A generator is given only what a target lists, so a generated Visual Studio
# or Xcode project shows the sources and no headers at all, and a header can
# be reached only through "Open Quickly". Listing them changes nothing about
# the build - a .h is not compiled - and puts them in the navigator.
file(GLOB DANN5_CORE_HEADERS   CONFIGURE_DEPENDS include/*.h)
file(GLOB DANN5_OCEAN_HEADERS  CONFIGURE_DEPENDS ocean/include/*.h)
file(GLOB DANN5_QISKIT_HEADERS CONFIGURE_DEPENDS qiskit/include/*.h)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Header Files"
             FILES ${DANN5_CORE_HEADERS} ${DANN5_OCEAN_HEADERS}
                   ${DANN5_QISKIT_HEADERS})
# REVIEW_END

add_library(dann5_core OBJECT ${DANN5_CORE_SOURCES} ${DANN5_CORE_HEADERS})
target_link_libraries(dann5_core PUBLIC dann5_headers)

add_library(dann5_ocean OBJECT ${DANN5_OCEAN_SOURCES} ${DANN5_OCEAN_HEADERS})
target_include_directories(dann5_ocean PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/ocean/include)
# only headers here: the d5o module gets the core classes from d5 module at
# runtime, so the core is linked explicitly by executables that need it
target_link_libraries(dann5_ocean PUBLIC dann5_headers)

add_library(dann5_qiskit OBJECT ${DANN5_QISKIT_SOURCES} ${DANN5_QISKIT_HEADERS})
target_include_directories(dann5_qiskit PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/qiskit/include)
# only headers, same reason as dann5_ocean
target_link_libraries(dann5_qiskit PUBLIC dann5_headers)
