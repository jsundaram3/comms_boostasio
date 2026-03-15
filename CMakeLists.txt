cmake_minimum_required(VERSION 3.16)

project(boost_flat_rpc)

set(CMAKE_CXX_STANDARD 17)

# Platform-specific settings
if(WIN32)
    add_definitions(-D_WIN32_WINNT=0x0601)  # Windows 7 or later
    add_definitions(-DWIN32_LEAN_AND_MEAN)
    add_definitions(-DNOMINMAX)
endif()

# Add Boost include directory
set(BOOST_ROOT "D:/BNP_Projects/boost")
set(BOOST_LIBRARYDIR "D:/BNP_Projects/boost/stage/lib")
# Find Boost components
find_package(Boost 1.90 COMPONENTS system)

set(FLATBUFFERS_ROOT "D:/BNP_Projects/flatbuffers") # Path to FlatBuffers root
add_subdirectory(${FLATBUFFERS_ROOT} flatbuffers_build) # Add FlatBuffers as CMake
set(Flatbuffers_DIR "D:/BNP_Projects/flatbuffers/CMake")
find_package(Flatbuffers REQUIRED)

include_directories(
generated
${Boost_INCLUDE_DIRS}
rpc
common
)

add_executable(server
server/main.cpp)

target_link_libraries(server
${Boost_LIBRARIES}
flatbuffers)

add_executable(client
client/main.cpp)

target_link_libraries(client
${Boost_LIBRARIES}
flatbuffers)