cmake_minimum_required(VERSION 3.16)
project(transfer-calc CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

function(enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
  endif()
endfunction()

# core：純 C++20、零第三方依賴的靜態函式庫（規則引擎 + TPASS 介面）
add_library(transfer_core STATIC
  src/types.cpp
  src/rules.cpp
  src/pass.cpp
  src/engine.cpp
)
target_include_directories(transfer_core PUBLIC include)
enable_warnings(transfer_core)

add_executable(transfer-calc src/main.cpp)
target_link_libraries(transfer-calc PRIVATE transfer_core)
enable_warnings(transfer-calc)

enable_testing()
add_executable(transfer_tests tests/test_main.cpp)
target_link_libraries(transfer_tests PRIVATE transfer_core)
enable_warnings(transfer_tests)
add_test(NAME transfer_tests COMMAND transfer_tests)
