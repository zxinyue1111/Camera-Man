cmake_minimum_required(VERSION 3.16)
project(Comp2501Game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

add_executable(camera_man game.cpp)
target_link_libraries(camera_man PRIVATE OpenGL::GL glfw)
set_target_properties(camera_man PROPERTIES OUTPUT_NAME "CameraMan")
