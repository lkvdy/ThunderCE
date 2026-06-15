cmake_minimum_required(VERSION 3.14)
project(ProjectThunderCE)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(ProjectThunderCE SHARED
    dllmain.cpp
    Random.cpp
)

set_target_properties(ProjectThunderCE PROPERTIES PREFIX "")
set_target_properties(ProjectThunderCE PROPERTIES SUFFIX ".asi")

# iv-sdk is checked out next to the project folder by GitHub Actions
target_include_directories(ProjectThunderCE PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../iv-sdk/include"
)

target_compile_definitions(ProjectThunderCE PRIVATE
    IVSDK_USE_BASS
    _CRT_SECURE_NO_WARNINGS
)
