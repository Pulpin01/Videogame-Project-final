cmake_minimum_required(VERSION 3.16)
project(underfall LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(underfall WIN32
  src/main.cpp
  src/renderer.cpp
  src/audio.cpp
  src/data.cpp
  src/sprites.cpp
  src/battle.cpp
  src/game.cpp
)

if(WIN32)
  target_link_libraries(underfall PRIVATE gdi32 user32 winmm)
  if(MINGW)
    target_link_options(underfall PRIVATE -static)
  endif()
endif()
