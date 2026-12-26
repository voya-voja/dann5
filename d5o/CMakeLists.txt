# d5o Python module: D-Wave Ocean QUBO compiler, analyzer and solvers.
# Import d5 first; d5o uses the core types registered by d5.
pybind11_add_module(d5o MODULE d5o_main.cpp ${DANN5_OPS_SOURCES})
target_link_libraries(d5o PRIVATE dann5_ocean)
