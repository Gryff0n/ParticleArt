cmake_minimum_required(VERSION 3.14)
project(ParticleArt C CXX)
set(CMAKE_CXX_STANDARD 20)

# Évite une erreur avec les versions récentes de CMake
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)
FetchContent_Declare(raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5)
set(OPENGL_VERSION "4.3")
FetchContent_MakeAvailable(raylib)

add_executable(ParticleArt ParticleArt.cpp Shaders.h)
target_link_libraries(ParticleArt raylib)

#hide cmd

#if (MSVC)
#  set_target_properties(ParticleArt PROPERTIES WIN32_EXECUTABLE TRUE)
#  target_link_options(ParticleArt PRIVATE "/ENTRY:mainCRTStartup")
#endif()