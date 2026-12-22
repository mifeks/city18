cmake_minimum_required(VERSION 3.16)
project(City18 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# --- Внешние библиотеки (только низкоуровневые, без игровых движков) ---
# GLFW 3 (окно + ввод) — ищите пакет или укажите GLFW_DIR
find_package(glfw3 QUIET)
if(NOT TARGET glfw)
  message(STATUS "glfw3 не найден через find_package — пробую вручную")

  find_path(GLFW_INCLUDE_DIR GLFW/glfw3.h
    HINTS ENV GLFW_DIR
    PATHS ${CMAKE_SOURCE_DIR}/third_party/glfw/include)
  find_library(GLFW_LIBRARY
    NAMES glfw3 glfw glfw3dll
    HINTS ENV GLFW_DIR
    PATHS ${CMAKE_SOURCE_DIR}/third_party/glfw/lib)

  if(NOT GLFW_INCLUDE_DIR OR NOT GLFW_LIBRARY)
    message(FATAL_ERROR
      "GLFW 3 не найден. Установите GLFW (vcpkg install glfw3, или положите GLFW в third_party/glfw) "
      "и перезапустите CMake. См. README.md.")
  endif()

  add_library(glfw INTERFACE)
  target_include_directories(glfw INTERFACE ${GLFW_INCLUDE_DIR})
  target_link_libraries(glfw INTERFACE ${GLFW_LIBRARY})
endif()

if(NOT WIN32)
  find_package(OpenGL REQUIRED)
endif()

add_executable(City18
  src/main.cpp
  src/render/Renderer.cpp
  src/world/World.cpp
  src/game/Game.cpp
)

target_include_directories(City18 PRIVATE src)

if(WIN32)
  target_link_libraries(City18 PRIVATE glfw opengl32)
  target_compile_definitions(City18 PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
else()
  target_link_libraries(City18 PRIVATE glfw OpenGL::GL)
endif()

target_compile_options(City18 PRIVATE
  $<$<CXX_COMPILER_ID:MSVC>:/W3 /permissive- /EHsc>
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra>
)

# Копируем данные рядом с бинарником
add_custom_command(TARGET City18 POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:City18>/data
  COMMENT "Копирую data/ рядом с City18"
)
