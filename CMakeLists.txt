cmake_minimum_required(VERSION 3.20)

project(chromatik LANGUAGES CXX)

find_package(CLI11 CONFIG REQUIRED)
find_package(Kokkos CONFIG REQUIRED)

add_executable(cli src/cli/main.cpp)
target_compile_features(cli PRIVATE cxx_std_23)
target_link_libraries(cli PRIVATE CLI11::CLI11 Kokkos::kokkos)

set_target_properties(cli PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
