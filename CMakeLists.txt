cmake_minimum_required(VERSION 3.15)
project(ParticleField CXX)
set(CMAKE_CXX_STANDARD 17)
file(GLOB SDK_SRC
  "${FFGL_DIR}/source/lib/ffgl/*.cpp"
  "${FFGL_DIR}/source/lib/ffglex/*.cpp")
add_library(ParticleField SHARED ParticleField.cpp ${SDK_SRC})
target_include_directories(ParticleField PRIVATE
  "${FFGL_DIR}/source/lib"
  "${FFGL_DIR}/source/lib/ffgl"
  "${FFGL_DIR}/source/lib/ffglex")
target_link_libraries(ParticleField opengl32)
