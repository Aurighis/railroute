cmake_minimum_required(VERSION 3.16)
project(SDLstuff C)

include(FetchContent)

# Set the output directory for built objects.
# This makes sure that the dynamic library goes into the build directory automatically.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

# Make cmake output compile_commands.json for clangd to not complain
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Add libraries
add_subdirectory(vendor/SDL EXCLUDE_FROM_ALL)
add_subdirectory(vendor/curl EXCLUDE_FROM_ALL)
add_subdirectory(vendor/libxml2 EXCLUDE_FROM_ALL)
include_directories(vendor/libxml2/include)

# Add source files
file(GLOB SRC_FILES ${PROJECT_SOURCE_DIR}/src/**.c)
add_executable(SDLstuff WIN32 ${SRC_FILES})

# Link
target_link_libraries(SDLstuff PRIVATE m SDL3::SDL3 CURL::libcurl LibXml2::LibXml2)