# d5_ta test application and unit tests

# Unit test suites shared by d5_ta and d5_ut
set(D5_UTEST_SOURCES
    UTest.cpp
    UTestQbit.cpp
    UTestQbool.cpp
    UTestQbin.cpp
    UTestQwhole.cpp
    UTestQint.cpp)

# d5_ta: interactive test application (main in d5_ta.cpp)
add_executable(d5_ta d5_ta.cpp PNGen.cpp ${D5_UTEST_SOURCES})
target_link_libraries(d5_ta PRIVATE
    dann5_core dann5_ocean dann5_qiskit pybind11::embed)

# d5_ut: unit test runner, returns non-zero exit code on failure
add_executable(d5_ut d5_ut.cpp ${D5_UTEST_SOURCES})
target_link_libraries(d5_ut PRIVATE dann5_core dann5_ocean pybind11::embed)

# All suites run in one process, in the order of d5_ta.cpp unitTests(): the
# ids of auxiliary nodes (e.g. _&17) come from process-wide counters, so the
# baselines only match when the suites run in this sequence. The test runs in
# this source folder, because baselines are read from
# 'test/<prefix>_baseline.txt' and logs are written to 'test/log/' (ignored
# by git). Note: the baselines were generated with Clang (Xcode); GCC orders
# the creation of some auxiliary nodes differently, so use Clang to compare.
add_test(NAME unit_tests COMMAND d5_ut
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
# the qwhole and qint suites solve large problems with the exact solver
set_tests_properties(unit_tests PROPERTIES TIMEOUT 3600)
