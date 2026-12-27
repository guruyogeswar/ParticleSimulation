
cmake_minimum_required(VERSION 3.20)

project(My2DWorld LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)

add_executable(My2DWorld
    src/main.cpp
    include/particles.hpp
    include/randomiser.hpp
    src/randomiser.cpp
    src/particleSystem.cpp
    include/world.hpp
    src/world.cpp
    include/renderer.hpp
    src/renderer.cpp
    include/collision.hpp
    include/config.hpp
    include/benchmark.hpp
    src/spatialGrid.cpp
    include/spatialGrid.hpp
)

target_include_directories(My2DWorld PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(My2DWorld PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
)
