include(FetchContent)

FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  SYSTEM
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# SYSTEM only marks GoogleTest's headers as system headers for consumers;
# GoogleTest's own sources still include them with -I, so silence warnings
# when building its libraries.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  foreach(gtest_target IN ITEMS gtest gtest_main gmock gmock_main)
    if(TARGET ${gtest_target})
      target_compile_options(${gtest_target} PRIVATE -w)
    endif()
  endforeach()
endif()

include(GoogleTest)

add_executable(qcsim_tests test_statevector.cpp)
target_link_libraries(qcsim_tests PRIVATE qcsim::qcsim GTest::gtest_main)

gtest_discover_tests(qcsim_tests)
