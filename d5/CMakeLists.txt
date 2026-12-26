# d5 Python module: dann5 quantum types, operations and statements
pybind11_add_module(d5 MODULE d5main.cpp)
target_link_libraries(d5 PRIVATE dann5_core)
