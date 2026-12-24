cmake_minimum_required(VERSION 3.16)

project(ModifiedBTree LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(btree_core STATIC
    BTreeIndex.cpp
    Display.cpp
    Insert.cpp
    Redistribute.cpp
    Search.cpp
    Split.cpp
)

target_include_directories(btree_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(btree main.cpp)
target_link_libraries(btree PRIVATE btree_core)

include(CTest)

if(BUILD_TESTING)
    foreach(test_name IN ITEMS
        test_p1
        Test_search
        Test_insert
        testSplit
        test_redistribute
        test_integration
    )
        add_executable(${test_name} tests/${test_name}.cpp)
        target_link_libraries(${test_name} PRIVATE btree_core)
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()
endif()
