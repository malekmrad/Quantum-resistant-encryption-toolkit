cmake_minimum_required(VERSION 3.10)

# Benchmark executable
add_executable(bench bench.c)
target_link_libraries(bench pqc_static m pthread)

# Install benchmark
install(TARGETS bench
    RUNTIME DESTINATION bin
)
