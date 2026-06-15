cmake_minimum_required(VERSION 3.10)
project(ProjectThunderCE)

add_library(ProjectThunderCE SHARED
    dllmain.cpp
    Random.cpp
)

set_target_properties(ProjectThunderCE PROPERTIES PREFIX "")
set_target_properties(ProjectThunderCE PROPERTIES SUFFIX ".asi")

# Assuming iv-sdk is placed one directory above
target_include_directories(ProjectThunderCE PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../iv-sdk/include"
)

# NOTE: Since this uses BASS Audio, make sure bass.lib is available and linked.
# target_link_libraries(ProjectThunderCE PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/bass.lib")
