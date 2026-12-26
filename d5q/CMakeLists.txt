# d5q Python module: Qiskit circuit compiler and solver.
# Import d5 first; d5q uses the core types registered by d5.
pybind11_add_module(d5q MODULE d5q_main.cpp ${DANN5_OPS_SOURCES})
target_link_libraries(d5q PRIVATE dann5_qiskit)
