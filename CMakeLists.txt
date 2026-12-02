cmake_minimum_required(VERSION 3.16)

project(DhakaMetroSim VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Dependencies: OpenGL, GLU, FreeGLUT
# ---------------------------------------------------------------------------
find_package(OpenGL REQUIRED)

find_package(FreeGLUT CONFIG QUIET)
if(TARGET FreeGLUT::freeglut)
    set(DM_GLUT_TARGET FreeGLUT::freeglut)
elseif(TARGET FreeGLUT::freeglut_static)
    set(DM_GLUT_TARGET FreeGLUT::freeglut_static)
else()
    find_package(GLUT REQUIRED)
    set(DM_GLUT_TARGET GLUT::GLUT)
endif()
message(STATUS "Dhaka Metro Rail 3D: using GLUT target ${DM_GLUT_TARGET}")

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
file(GLOB_RECURSE DM_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE DM_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")

add_executable(DhakaMetroSim ${DM_SOURCES} ${DM_HEADERS})

target_include_directories(DhakaMetroSim PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(DhakaMetroSim PRIVATE ${DM_GLUT_TARGET} OpenGL::GLU OpenGL::GL)

if(WIN32)
    target_compile_definitions(DhakaMetroSim PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES)
    target_link_libraries(DhakaMetroSim PRIVATE winmm ole32 sapi)
endif()

if(MSVC)
    target_compile_options(DhakaMetroSim PRIVATE /W4 /permissive-)
else()
    target_compile_options(DhakaMetroSim PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(MINGW)
    target_link_options(DhakaMetroSim PRIVATE -static)
endif()

# Copy runtime DLLs (e.g. libfreeglut.dll) and external JSON data next to the executable
if(WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.21)
    add_custom_command(TARGET DhakaMetroSim POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:DhakaMetroSim> $<TARGET_FILE_DIR:DhakaMetroSim>
        COMMAND_EXPAND_LISTS)
endif()

add_custom_command(TARGET DhakaMetroSim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:DhakaMetroSim>/data")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio")
    add_custom_command(TARGET DhakaMetroSim POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio" "$<TARGET_FILE_DIR:DhakaMetroSim>/assets/audio")
endif()
