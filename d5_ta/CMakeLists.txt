# d5_ta test application and unit tests

# Unit test suites shared by d5_ta and d5_ut
set(D5_UTEST_SOURCES
    UTest.cpp
    UTestBaseline.cpp  # REVIEW: baseline comparison classes
    UTestSection.cpp   # REVIEW: unit-test sections
    UTestQbit.cpp
    UTestQbool.cpp
    UTestQbin.cpp
    UTestQwhole.cpp
    UTestQint.cpp
    UTestQufixed.cpp   # REVIEW: fixed-point quantum types
    UTestQfixed.cpp    # REVIEW: fixed-point quantum types
    UTestCircuit.cpp   # REVIEW: local circuit solver
    UTestPaging.cpp)   # REVIEW: paging, step 1

# REVIEW_START: headers in the generated IDE projects
file(GLOB D5_UTEST_HEADERS CONFIGURE_DEPENDS *.h *.hpp)
source_group("Header Files" FILES ${D5_UTEST_HEADERS})
# REVIEW_END

# d5_ta: interactive test application (main in d5_ta.cpp)
add_executable(d5_ta d5_ta.cpp PNGen.cpp ${D5_UTEST_SOURCES} ${D5_UTEST_HEADERS})
target_link_libraries(d5_ta PRIVATE
    dann5_core dann5_ocean dann5_qiskit pybind11::embed)

# d5_ut: unit test runner, returns non-zero exit code on failure
add_executable(d5_ut d5_ut.cpp ${D5_UTEST_SOURCES} ${D5_UTEST_HEADERS})
# REVIEW: the circuit suite tests the local circuit solver (dann5_qiskit)
#target_link_libraries(d5_ut PRIVATE dann5_core dann5_ocean pybind11::embed)
target_link_libraries(d5_ut PRIVATE
    dann5_core dann5_ocean dann5_qiskit pybind11::embed)

# REVIEW_START: the IDE runs the tests where their baselines are
# Both applications read 'test/<prefix>_baseline.txt' and write 'test/log/'
# relative to the directory they are started in. The add_test() calls below
# set it, so ctest is right; an IDE starts them somewhere else, every section
# then reports "not in the baseline" and the run ends in "baseline not
# found". These two properties tell Xcode and Visual Studio the same thing
# add_test() tells ctest.
set_target_properties(d5_ta d5_ut PROPERTIES
    XCODE_SCHEME_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VS_DEBUGGER_WORKING_DIRECTORY  "${CMAKE_CURRENT_SOURCE_DIR}")
# REVIEW_END

# REVIEW_START: one CTest test per module
# Each module (and each section in it) now starts the ids of auxiliary nodes
# (e.g. _&17) from 0 (Qop::ResetIds), so the modules are independent and run
# as separate tests: ut_qbit, ut_qbool, ut_qbin, ut_qwhole and ut_qint. The
# tests run in this source folder, because baselines are read from
# 'test/<prefix>_baseline.txt' and logs are written to 'test/log/' (ignored
# by git). Note: the baselines were generated with Clang (Xcode); GCC orders
# the creation of some auxiliary nodes differently, so use Clang to compare.
#
# add_test(NAME unit_tests COMMAND d5_ut
#          WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
# set_tests_properties(unit_tests PROPERTIES TIMEOUT 3600)
# REVIEW: qufixed and qfixed, the fixed-point quantum types
# REVIEW: circuit, the local circuit solver
#foreach(suite qbit qbool qbin qwhole qint qufixed qfixed)
#foreach(suite qbit qbool qbin qwhole qint qufixed qfixed circuit)
foreach(suite qbit qbool qbin qwhole qint qufixed qfixed circuit paging) # REVIEW: paging
    # REVIEW: the tests use the exact elimination solver (D5ElimSolver); the
    # exhaustive solver can't finish the qint suite. Run 'd5_ut --solver
    # exhaustive <suite>' to compare.
    #add_test(NAME ut_${suite} COMMAND d5_ut ${suite}
    add_test(NAME ut_${suite} COMMAND d5_ut --solver elim ${suite}
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    # the qwhole and qint suites solve large problems with the exact solver
    set_tests_properties(ut_${suite} PROPERTIES TIMEOUT 3600)
endforeach()
# REVIEW_END
