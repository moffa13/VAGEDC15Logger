include(FetchContent)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)   # MSVC
FetchContent_MakeAvailable(googletest)

add_executable(tests test_kwp1281.cpp test_catalog.cpp test_patch.cpp)
target_link_libraries(tests PRIVATE vagedc15 GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(tests)