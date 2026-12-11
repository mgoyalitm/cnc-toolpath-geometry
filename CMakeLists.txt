cmake_minimum_required(VERSION 3.25)

project(Imaginarium LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCASCADE CONFIG REQUIRED)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c" "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h" "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")

add_executable(Imaginarium ${SOURCES} ${HEADERS})

target_include_directories(Imaginarium PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(Imaginarium PRIVATE TKBO TKBRep TKG2d TKG3d TKGeomBase TKOffset TKShHealing TKernel)