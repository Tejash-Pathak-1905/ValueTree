cmake_minimum_required(VERSION 3.16)
project(ValueTreeML LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(valuetree_core OBJECT
    src/dataset.c
    src/merkle.c
    src/dag.c
    src/model.c
    src/priority_queue.c
    src/experiment.c
)
target_include_directories(valuetree_core PUBLIC include)

add_executable(valuetree src/main.c)
target_link_libraries(valuetree PRIVATE valuetree_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(valuetree_tests tests/test_valuetree.c)
    target_link_libraries(valuetree_tests PRIVATE valuetree_core)

    add_test(NAME core COMMAND valuetree_tests)
    add_test(NAME row_demo COMMAND valuetree demo row 1)
    add_test(NAME cluster_demo COMMAND valuetree demo cluster 1)
    add_test(NAME identical_versions COMMAND valuetree diff data/before.csv data/before.csv)
    set_tests_properties(core row_demo cluster_demo identical_versions
        PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    set_tests_properties(row_demo PROPERTIES
        PASS_REGULAR_EXPRESSION "ID 6 \\| priority 91.40 \\| reverted 1 \\| accuracy 100.00%")
    set_tests_properties(cluster_demo PROPERTIES
        PASS_REGULAR_EXPRESSION "transition \\| priority 91.40 \\| reverted 3 \\| accuracy 100.00%")
    set_tests_properties(identical_versions PROPERTIES
        PASS_REGULAR_EXPRESSION "Changes: 0 \\| Merkle nodes visited: 1")
endif()
