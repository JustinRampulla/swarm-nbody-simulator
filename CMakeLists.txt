# CMakeLists.txt — Swarm N-body final project starter.
# © 2026 Jeff Hurley · Georgia Institute of Technology. All rights reserved.
# Provided solely for students enrolled in ECE 4122/6122. Redistribution prohibited.
cmake_minimum_required(VERSION 3.18)
project(swarm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Options you will turn on as you add each piece. Keep the default build
# headless so the graders' `--test` and `--verify` runs never need a display.
option(SWARM_WITH_OPENMP "Build the OpenMP backend"        OFF)
option(SWARM_WITH_CUDA   "Build the CUDA backend"          OFF)
option(SWARM_WITH_GL     "Build the OpenGL windowed view"  OFF)
option(SWARM_FETCH_DEPS  "Download and build GLFW/GLM if they are not installed" ON)

# Pin floating-point contraction so serial results are byte-identical across
# GCC versions and hosts (required for the reference diagnostics to match).
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-ffp-contract=off -Wall -Wextra)
endif()

set(SWARM_SOURCES
  src/main.cpp
  src/Simulation.cpp
  src/SerialBackend.cpp
  src/BackendFactory.cpp
  src/InitialConditions.cpp
)

if(SWARM_WITH_OPENMP)
  find_package(OpenMP REQUIRED)
  list(APPEND SWARM_SOURCES src/OmpBackend.cpp)
endif()

if(SWARM_WITH_CUDA)
  enable_language(CUDA)
  set(CMAKE_CUDA_STANDARD 17)
  # list(APPEND SWARM_SOURCES src/CudaBackend.cu)
endif()

if(SWARM_WITH_GL)
  # GLAD generated for OpenGL 3.3 core (https://glad.dav1d.de), unpacked into
  # third_party/glad/{include,src} exactly as in the OpenGL lectures.
  if(NOT EXISTS ${CMAKE_SOURCE_DIR}/third_party/glad/src/glad.c)
    message(WARNING "third_party/glad/src/glad.c not found: generate GLAD (3.3 core) and unpack it there before adding your view sources")
  endif()

  # Let a conda environment's GLFW/GLM be found without any extra flags.
  if(DEFINED ENV{CONDA_PREFIX})
    list(APPEND CMAKE_PREFIX_PATH $ENV{CONDA_PREFIX})
  endif()

  find_package(OpenGL REQUIRED)

  # GLFW: three ways to find it, most to least structured.
  #   1. A CMake package config (glfw3Config.cmake) — distro -dev packages, vcpkg, brew, conda.
  #   2. pkg-config (glfw3.pc) — most Linux installs.
  #   3. A bare header + library search — anything else, or -DGLFW_ROOT=/path.
  find_package(glfw3 CONFIG QUIET)
  if(TARGET glfw)
    set(SWARM_GLFW_TARGET glfw)
  else()
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
      pkg_check_modules(GLFW3 QUIET IMPORTED_TARGET glfw3)
    endif()
    if(TARGET PkgConfig::GLFW3)
      set(SWARM_GLFW_TARGET PkgConfig::GLFW3)
    else()
      find_path(GLFW_INCLUDE_DIR GLFW/glfw3.h HINTS ${GLFW_ROOT} $ENV{GLFW_ROOT} PATH_SUFFIXES include)
      find_library(GLFW_LIBRARY NAMES glfw glfw3 HINTS ${GLFW_ROOT} $ENV{GLFW_ROOT} PATH_SUFFIXES lib lib64)
      if(GLFW_INCLUDE_DIR AND GLFW_LIBRARY)
        add_library(swarm_glfw INTERFACE)
        target_include_directories(swarm_glfw INTERFACE ${GLFW_INCLUDE_DIR})
        target_link_libraries(swarm_glfw INTERFACE ${GLFW_LIBRARY})
        set(SWARM_GLFW_TARGET swarm_glfw)
      elseif(SWARM_FETCH_DEPS)
        # 4. Nothing installed: download GLFW's source and build it as part of this project.
        #    Needs git and network access at configure time. On Linux the X11 development
        #    headers are also required (see the message below if this step fails).
        message(STATUS "Swarm: GLFW not installed; fetching and building GLFW 3.4 from source")
        include(FetchContent)
        set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(glfw
          GIT_REPOSITORY https://github.com/glfw/glfw.git
          GIT_TAG        3.4
          GIT_SHALLOW    TRUE)
        FetchContent_MakeAvailable(glfw)
        set(SWARM_GLFW_TARGET glfw)
        if(UNIX AND NOT APPLE)
          message(STATUS "Swarm: building GLFW on Linux needs X11 dev headers: "
                         "sudo apt install libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev "
                         "(Fedora: libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel)")
        endif()
      else()
        message(FATAL_ERROR
          "GLFW was not found. Install it, then re-run cmake:\n"
          "  Ubuntu/Debian : sudo apt install libglfw3-dev libglm-dev\n"
          "  Fedora        : sudo dnf install glfw-devel glm-devel\n"
          "  macOS (brew)  : brew install glfw glm\n"
          "  conda (PACE)  : conda install -c conda-forge glfw glm\n"
          "  Windows       : vcpkg install glfw3 glm  (then -DCMAKE_TOOLCHAIN_FILE=.../vcpkg.cmake)\n"
          "or point CMake at an install prefix: -DGLFW_ROOT=/path/to/glfw  (contains include/GLFW/glfw3.h and lib/)\n"
          "or let CMake download and build it: -DSWARM_FETCH_DEPS=ON\n"
          "or build without the window: -DSWARM_WITH_GL=OFF")
      endif()
    endif()
  endif()

  # GLM is header-only: a package config if there is one, otherwise just the header.
  find_package(glm CONFIG QUIET)
  if(NOT TARGET glm::glm)
    find_path(GLM_INCLUDE_DIR glm/glm.hpp HINTS ${GLM_ROOT} $ENV{GLM_ROOT} PATH_SUFFIXES include)
    if(NOT GLM_INCLUDE_DIR AND SWARM_FETCH_DEPS)
      message(STATUS "Swarm: GLM not installed; fetching GLM 1.0.1 (header-only)")
      include(FetchContent)
      FetchContent_Declare(glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG        1.0.1
        GIT_SHALLOW    TRUE)
      FetchContent_MakeAvailable(glm)
      # glm 1.0.x exports glm::glm; older tags only provide the source dir.
      if(NOT TARGET glm::glm)
        set(GLM_INCLUDE_DIR ${glm_SOURCE_DIR})
      endif()
    endif()
    if(NOT TARGET glm::glm AND NOT GLM_INCLUDE_DIR)
      message(FATAL_ERROR
        "GLM was not found (glm/glm.hpp). Install it with your GLFW package (see the GLFW message above),\n"
        "or point CMake at it: -DGLM_ROOT=/path/containing/glm  (the directory that contains glm/glm.hpp),\n"
        "or let CMake download it: -DSWARM_FETCH_DEPS=ON")
    endif()
  endif()

  enable_language(C)  # glad.c is C
  list(APPEND SWARM_SOURCES src/GlView.cpp src/App.cpp third_party/glad/src/glad.c)
endif()

add_executable(swarm ${SWARM_SOURCES})
target_include_directories(swarm PRIVATE include)

if(SWARM_WITH_OPENMP)
  target_link_libraries(swarm PRIVATE OpenMP::OpenMP_CXX)
  target_compile_definitions(swarm PRIVATE SWARM_HAVE_OPENMP)
endif()
if(SWARM_WITH_GL)
  target_include_directories(swarm PRIVATE third_party/glad/include)
  target_compile_definitions(swarm PRIVATE SWARM_HAVE_GL)
  target_link_libraries(swarm PRIVATE OpenGL::GL ${SWARM_GLFW_TARGET} ${CMAKE_DL_LIBS})
  if(TARGET glm::glm)
    target_link_libraries(swarm PRIVATE glm::glm)
  else()
    target_include_directories(swarm PRIVATE ${GLM_INCLUDE_DIR})
  endif()
endif()

# The UDP command-line client is a separate, tiny executable.
# add_executable(swarmctl src/swarmctl.cpp)
