# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/workspaces/LoD/thirdparty/ImageMagick"
  "/workspaces/LoD/.build/thirdparty/imagemagick-build"
  "/workspaces/LoD/.build/imagemagick_external-prefix"
  "/workspaces/LoD/.build/imagemagick_external-prefix/tmp"
  "/workspaces/LoD/.build/imagemagick_external-prefix/src/imagemagick_external-stamp"
  "/workspaces/LoD/.build/imagemagick_external-prefix/src"
  "/workspaces/LoD/.build/imagemagick_external-prefix/src/imagemagick_external-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/workspaces/LoD/.build/imagemagick_external-prefix/src/imagemagick_external-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/workspaces/LoD/.build/imagemagick_external-prefix/src/imagemagick_external-stamp${cfgdir}") # cfgdir has leading slash
endif()
