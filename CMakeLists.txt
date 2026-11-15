# CMakeList.txt : CMake project for Multiplayer_Raylib_Demo, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.30.0)


project ("Multiplayer_Raylib_Demo")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_subdirectory("client")
add_subdirectory("server")


