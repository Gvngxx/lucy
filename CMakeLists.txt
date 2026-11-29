cmake_minimum_required(VERSION 3.22)

project(LandOfDreams LANGUAGES C CXX)

include(ExternalProject)
include(GNUInstallDirs)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(PkgConfig REQUIRED)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(WIN32)
  find_package(Freetype REQUIRED)
  find_package(Bullet REQUIRED)
  find_package(assimp CONFIG REQUIRED)
  find_package(glfw3 CONFIG QUIET)
  pkg_search_module(MAGICKPP REQUIRED IMPORTED_TARGET
    Magick++
    Magick++-7.Q16HDRI
    Magick++-7.Q16
    Magick++-6.Q16
  )
  pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET "sdl2>=2.0.14")

  if(TARGET assimp::assimp)
    set(LOD_ASSIMP_TARGET assimp::assimp)
  elseif(TARGET assimp)
    set(LOD_ASSIMP_TARGET assimp)
  else()
    message(FATAL_ERROR "The Assimp package did not define a supported CMake target")
  endif()

  if(TARGET glfw)
    set(LOD_GLFW_TARGET glfw)
  elseif(TARGET glfw3::glfw)
    set(LOD_GLFW_TARGET glfw3::glfw)
  else()
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    add_subdirectory(thirdparty/glfw EXCLUDE_FROM_ALL)
    set(LOD_GLFW_TARGET glfw)
  endif()

  set(LOD_ENGINE_DEPENDENCIES
    Freetype::Freetype
    ${BULLET_LIBRARIES}
    ${LOD_ASSIMP_TARGET}
    PkgConfig::MAGICKPP
    PkgConfig::SDL2
    ${LOD_GLFW_TARGET}
  )
else()
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build vendored dependencies statically" FORCE)

  set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
  add_subdirectory(thirdparty/assimp EXCLUDE_FROM_ALL)

  set(BUILD_BULLET2_DEMOS OFF CACHE BOOL "" FORCE)
  set(BUILD_BULLET3 OFF CACHE BOOL "" FORCE)
  set(BUILD_CPU_DEMOS OFF CACHE BOOL "" FORCE)
  set(BUILD_ENET OFF CACHE BOOL "" FORCE)
  set(BUILD_CLSOCKET OFF CACHE BOOL "" FORCE)
  set(BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
  set(BUILD_OPENGL3_DEMOS OFF CACHE BOOL "" FORCE)
  set(BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
  add_subdirectory(thirdparty/bullet3 EXCLUDE_FROM_ALL)

  set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
  set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
  set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
  set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
  set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
  add_subdirectory(thirdparty/freetype EXCLUDE_FROM_ALL)

  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_STATIC_PIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST OFF CACHE BOOL "" FORCE)
  set(SDL_TESTS OFF CACHE BOOL "" FORCE)
  set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
  add_subdirectory(thirdparty/SDL EXCLUDE_FROM_ALL)

  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  add_subdirectory(thirdparty/glfw EXCLUDE_FROM_ALL)

  find_program(LOD_AUTOTOOLS_MAKE NAMES gmake make REQUIRED)
  set(LOD_MAGICK_INSTALL_DIR "${CMAKE_BINARY_DIR}/thirdparty/imagemagick")
  set(LOD_MAGICK_BUILD_DIR "${CMAKE_BINARY_DIR}/thirdparty/imagemagick-build")
  set(LOD_MAGICK_INCLUDE_DIR "${LOD_MAGICK_INSTALL_DIR}/include/ImageMagick-6")
  set(LOD_MAGICK_LIBRARY_DIR "${LOD_MAGICK_INSTALL_DIR}/lib")
  file(MAKE_DIRECTORY "${LOD_MAGICK_INCLUDE_DIR}")

  if(NOT EXISTS "${LOD_MAGICK_BUILD_DIR}/Makefile")
    file(MAKE_DIRECTORY "${LOD_MAGICK_BUILD_DIR}")
    execute_process(
      COMMAND
        "${CMAKE_COMMAND}" -E env "CFLAGS=-fPIC" "CXXFLAGS=-fPIC"
        "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/ImageMagick/configure"
        --prefix=${LOD_MAGICK_INSTALL_DIR}
        --with-quantum-depth=16
        --disable-hdri
        --disable-shared
        --enable-static
        --disable-openmp
        --without-x
        --without-modules
        --with-magick-plus-plus=yes
      WORKING_DIRECTORY "${LOD_MAGICK_BUILD_DIR}"
      ULT_VARIABLE LOD_MAGICK_CONFIGURE_ULT
      OUTPUT_VARIABLE LOD_MAGICK_CONFIGURE_OUTPUT
      ERROR_VARIABLE LOD_MAGICK_CONFIGURE_ERROR
    )
    if(NOT LOD_MAGICK_CONFIGURE_ULT EQUAL 0)
      message(FATAL_ERROR
        "ImageMagick configure failed:\n${LOD_MAGICK_CONFIGURE_OUTPUT}\n${LOD_MAGICK_CONFIGURE_ERROR}"
      )
    endif()
  endif()

  set(LOD_MAGICK_PKG_CONFIG_PATH
    "${LOD_MAGICK_BUILD_DIR}/Magick++/lib:${LOD_MAGICK_BUILD_DIR}/wand:${LOD_MAGICK_BUILD_DIR}/magick"
  )
  execute_process(
    COMMAND
      "${CMAKE_COMMAND}" -E env
      "PKG_CONFIG_PATH=${LOD_MAGICK_PKG_CONFIG_PATH}"
      "${PKG_CONFIG_EXECUTABLE}" --static --libs Magick++-6.Q16
    ULT_VARIABLE LOD_MAGICK_PKG_CONFIG_ULT
    OUTPUT_VARIABLE LOD_MAGICK_STATIC_LDFLAGS
    ERROR_VARIABLE LOD_MAGICK_PKG_CONFIG_ERROR
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
  if(NOT LOD_MAGICK_PKG_CONFIG_ULT EQUAL 0)
    message(FATAL_ERROR
      "Could not read the vendored ImageMagick linker flags:\n${LOD_MAGICK_PKG_CONFIG_ERROR}"
    )
  endif()
  separate_arguments(LOD_MAGICK_STATIC_LDFLAGS UNIX_COMMAND
    "${LOD_MAGICK_STATIC_LDFLAGS}"
  )
  set(LOD_MAGICK_LINK_LIBRARIES "")
  set(LOD_MAGICK_LINK_DIRECTORIES "")
  set(LOD_MAGICK_LINK_OPTIONS "")
  foreach(LOD_MAGICK_LINK_FLAG IN LISTS LOD_MAGICK_STATIC_LDFLAGS)
    if(LOD_MAGICK_LINK_FLAG MATCHES "^-lMagick")
      continue()
    elseif(LOD_MAGICK_LINK_FLAG MATCHES "^-l(.+)$")
      list(APPEND LOD_MAGICK_LINK_LIBRARIES "${CMAKE_MATCH_1}")
    elseif(LOD_MAGICK_LINK_FLAG MATCHES "^-L(.+)$")
      set(LOD_MAGICK_LINK_DIRECTORY "${CMAKE_MATCH_1}")
      if(NOT "${LOD_MAGICK_LINK_DIRECTORY}" STREQUAL "${LOD_MAGICK_LIBRARY_DIR}")
        list(APPEND LOD_MAGICK_LINK_DIRECTORIES "${LOD_MAGICK_LINK_DIRECTORY}")
      endif()
    elseif(LOD_MAGICK_LINK_FLAG MATCHES "^-")
      list(APPEND LOD_MAGICK_LINK_OPTIONS "${LOD_MAGICK_LINK_FLAG}")
    endif()
  endforeach()

  ExternalProject_Add(imagemagick_external
    SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/ImageMagick"
    BINARY_DIR "${LOD_MAGICK_BUILD_DIR}"
    CONFIGURE_COMMAND ""
    BUILD_COMMAND "${LOD_AUTOTOOLS_MAKE}" -j2
    INSTALL_COMMAND "${LOD_AUTOTOOLS_MAKE}" install
    UPDATE_DISCONNECTED TRUE
    BUILD_BYPRODUCTS
      "${LOD_MAGICK_LIBRARY_DIR}/libMagick++-6.Q16.a"
      "${LOD_MAGICK_LIBRARY_DIR}/libMagickWand-6.Q16.a"
      "${LOD_MAGICK_LIBRARY_DIR}/libMagickCore-6.Q16.a"
  )

  add_library(LOD_MagickPP STATIC IMPORTED GLOBAL)
  add_library(LOD_MagickWand STATIC IMPORTED GLOBAL)
  add_library(LOD_MagickCore STATIC IMPORTED GLOBAL)
  set_target_properties(LOD_MagickPP PROPERTIES
    IMPORTED_LOCATION "${LOD_MAGICK_LIBRARY_DIR}/libMagick++-6.Q16.a"
    INTERFACE_INCLUDE_DIRECTORIES "${LOD_MAGICK_INCLUDE_DIR}"
  )
  set_target_properties(LOD_MagickWand PROPERTIES
    IMPORTED_LOCATION "${LOD_MAGICK_LIBRARY_DIR}/libMagickWand-6.Q16.a"
    INTERFACE_INCLUDE_DIRECTORIES "${LOD_MAGICK_INCLUDE_DIR}"
  )
  set_target_properties(LOD_MagickCore PROPERTIES
    IMPORTED_LOCATION "${LOD_MAGICK_LIBRARY_DIR}/libMagickCore-6.Q16.a"
    INTERFACE_INCLUDE_DIRECTORIES "${LOD_MAGICK_INCLUDE_DIR}"
  )

  set(LOD_ENGINE_DEPENDENCIES
    freetype
    BulletDynamics
    BulletCollision
    LinearMath
    assimp
    LOD_MagickPP
    LOD_MagickWand
    LOD_MagickCore
    ${LOD_MAGICK_LINK_LIBRARIES}
    SDL2-static
    glfw
  )
endif()

set(FREETYPE_GL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/freetype-gl")
add_library(freetype_gl STATIC
  "${FREETYPE_GL_DIR}/font-manager.c"
  "${FREETYPE_GL_DIR}/mat4.c"
  "${FREETYPE_GL_DIR}/platform.c"
  "${FREETYPE_GL_DIR}/shader.c"
  "${FREETYPE_GL_DIR}/text-buffer.c"
  "${FREETYPE_GL_DIR}/texture-atlas.c"
  "${FREETYPE_GL_DIR}/texture-font.c"
  "${FREETYPE_GL_DIR}/vector.c"
  "${FREETYPE_GL_DIR}/vertex-attribute.c"
  "${FREETYPE_GL_DIR}/vertex-buffer.c"
)
target_include_directories(freetype_gl PUBLIC "${FREETYPE_GL_DIR}")
if(WIN32)
  target_link_libraries(freetype_gl PUBLIC Freetype::Freetype)
else()
  target_link_libraries(freetype_gl PUBLIC freetype)
endif()
target_link_libraries(freetype_gl PUBLIC GLEW::GLEW OpenGL::GL)
if(UNIX AND NOT APPLE)
  target_link_libraries(freetype_gl PUBLIC m)
endif()

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/*.cpp"
)
list(FILTER ENGINE_SOURCES EXCLUDE REGEX "/unit_tests/")

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/game/*.cpp"
)

if(WIN32)
  add_library(Engine STATIC ${ENGINE_SOURCES})
else()
  add_library(Engine SHARED ${ENGINE_SOURCES})
endif()
target_compile_featu(Engine PUBLIC cxx_std_11)
target_include_directories(Engine
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/glm"
    "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/glfw/include"
)
if(NOT WIN32)
  target_include_directories(Engine SYSTEM PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/bullet3/src"
  )
endif()
target_link_libraries(Engine
  PUBLIC
    GLEW::GLEW
    OpenGL::GL
    ${LOD_ENGINE_DEPENDENCIES}
    freetype_gl
)
if(NOT WIN32)
  find_package(Threads REQUIRED)
  find_package(X11 REQUIRED)
  target_link_libraries(Engine PUBLIC
    ${X11_LIBRARIES}
    ${X11_Xrandr_LIB}
    ${X11_Xinerama_LIB}
    ${X11_Xi_LIB}
    ${X11_Xcursor_LIB}
    ${X11_Xxf86vm_LIB}
    Threads::Threads
    ${CMAKE_DL_LIBS}
  )
  target_link_directories(Engine PRIVATE ${LOD_MAGICK_LINK_DIRECTORIES})
  target_link_options(Engine PRIVATE ${LOD_MAGICK_LINK_OPTIONS})
  add_dependencies(Engine imagemagick_external)
endif()
target_compile_definitions(Engine PUBLIC
  OGLWRAP_USE_IMAGEMAGICK=1
  OGLWRAP_DEFAULT_SHADER_PATH="src//glsl/"
)

add_executable(Game ${GAME_SOURCES})
target_compile_featu(Game PRIVATE cxx_std_11)
target_link_libraries(Game PRIVATE Engine)

set(LOD_RUNTIME_OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set_target_properties(Engine PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${LOD_RUNTIME_OUTPUT_DIR}"
  LIBRARY_OUTPUT_DIRECTORY "${LOD_RUNTIME_OUTPUT_DIR}"
  RUNTIME_OUTPUT_DIRECTORY "${LOD_RUNTIME_OUTPUT_DIR}"
)
set_target_properties(Game PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${LOD_RUNTIME_OUTPUT_DIR}"
  BUILD_RPATH "$ORIGIN"
  INSTALL_RPATH "$ORIGIN"
)

if(MSVC)
  target_compile_options(Engine PRIVATE /W4)
  target_compile_options(Game PRIVATE /W4)
else()
  target_compile_options(Engine PRIVATE -Wall)
  target_compile_options(Game PRIVATE -Wall)
endif()

add_custom_command(TARGET Game POST_BUILD
  COMMAND "${CMAKE_COMMAND}"
          "-DVERSION_FILE=${CMAKE_CURRENT_SOURCE_DIR}/src//version"
  COMMAND "${CMAKE_COMMAND}" -E copy_directory
          "${CMAKE_CURRENT_SOURCE_DIR}/src/"
          "$<TARGET_FILE_DIR:Game>/src/"
  VERBATIM
)

install(TARGETS Game RUNTIME DESTINATION .)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/src/" DESTINATION src)
