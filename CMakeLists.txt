cmake_minimum_required(VERSION 3.15)
project(ParticleField CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
find_package(GLEW REQUIRED)
file(GLOB SDK_SRC
  "${FFGL_DIR}/source/lib/ffgl/*.cpp"
  "${FFGL_DIR}/source/lib/ffglex/*.cpp")
add_library(ParticleField SHARED ParticleField.cpp ${SDK_SRC})
target_include_directories(ParticleField PRIVATE
  "${FFGL_DIR}/source/lib"
  "${FFGL_DIR}/source/lib/ffgl"
  "${FFGL_DIR}/source/lib/ffglex")
target_compile_definitions(ParticleField PRIVATE GLEW_STATIC)
target_link_libraries(ParticleField PRIVATE GLEW::GLEW opengl32)
