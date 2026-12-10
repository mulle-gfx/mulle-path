# mulle-path

#### 🌀 mulle-path provides arbitrary vector paths

This library defines `CGPath`. A CGPath is a collection of various
line drawing commands like straight, bezier, quad and arc, that is
used for drawing and filling arbitrary shapes.

The library contains support for hit testing on stroked and filled
paths as well as support for animation along a CGPath.




| Release Version                                       | Release Notes  | AI Documentation
|-------------------------------------------------------|----------------|---------------
| ![Mulle kybernetiK tag](https://img.shields.io/github/tag/mulle-gfx/mulle-path.svg) [![Build Status](https://github.com/mulle-gfx/mulle-path/workflows/CI/badge.svg)](//github.com/mulle-gfx/mulle-path/actions) | [RELEASENOTES](RELEASENOTES.md) | [DeepWiki for mulle-path](https://deepwiki.com/mulle-gfx/mulle-path)


#### Color creation

| Name                          | Description
| ------------------------------|-------------------------
| CGHexColorMake                | shortcut for CGColorMakeWithRGBA
| CGHexColorMakeWithRGB         | calls CGColorMakeRGBA which alpha 1.0
| CGHexColorMakeWithRGBA        | the most basic color construction function
| CGHexColorMakeWithCommonName  | create color from HTML name (e.g. "alizarin-crimson")


## Documentation & Guides

* [API Summary](asset/dox/api/toc)




### You are here

![Overview](overview.dot.svg)





## Add





### Add mulle-path as a cmake subproject

In your code include its header:

``` c
#include <mulle-path/mulle-path.h>
```

Add mulle-path and its dependencies to your `CMakeLists.txt` with
[FetchContent](https://cmake.org/cmake/help/latest/module/FetchContent.html):

``` cmake
include( FetchContent)

include_directories( SYSTEM "${CMAKE_BINARY_DIR}/include")

set( STDTHREADS_TAG "master" CACHE STRING "branch or tag to fetch stdthreads from")

FetchContent_Declare( STDTHREADS
   GIT_REPOSITORY 
   GIT_TAG        "${STDTHREADS_TAG}")
FetchContent_MakeAvailable( STDTHREADS)

set( PTHREAD_TAG "master" CACHE STRING "branch or tag to fetch pthread from")

FetchContent_Declare( PTHREAD
   GIT_REPOSITORY 
   GIT_TAG        "${PTHREAD_TAG}")
FetchContent_MakeAvailable( PTHREAD)

set( MULLE__CORE_TAG "master" CACHE STRING "branch or tag to fetch mulle-core from")

FetchContent_Declare( MULLE__CORE
   GIT_REPOSITORY https://github.com/mulle-core/mulle-core.git
   GIT_TAG        "${MULLE__CORE_TAG}")
FetchContent_MakeAvailable( MULLE__CORE)

set( MULLE__GEOMETRY_TAG "master" CACHE STRING "branch or tag to fetch mulle-geometry from")

FetchContent_Declare( MULLE__GEOMETRY
   GIT_REPOSITORY https://github.com/mulle-gfx/mulle-geometry.git
   GIT_TAG        "${MULLE__GEOMETRY_TAG}")
FetchContent_MakeAvailable( MULLE__GEOMETRY)

set( MULLE__FPARRAY_TAG "master" CACHE STRING "branch or tag to fetch mulle-fparray from")

FetchContent_Declare( MULLE__FPARRAY
   GIT_REPOSITORY https://github.com/mulle-gfx/mulle-fparray.git
   GIT_TAG        "${MULLE__FPARRAY_TAG}")
FetchContent_MakeAvailable( MULLE__FPARRAY)

set( MULLE__PATH_TAG "master" CACHE STRING "branch or tag to fetch mulle-path from")

FetchContent_Declare( MULLE__PATH
   GIT_REPOSITORY https://github.com/mulle-gfx/mulle-path.git
   GIT_TAG        "${MULLE__PATH_TAG}")
FetchContent_MakeAvailable( MULLE__PATH)

target_link_libraries( ${PROJECT_NAME} PUBLIC mulle-path)
```

Or add to your mulle-sde project with:

``` sh
mulle-sde add github:mulle-gfx/mulle-path
```

## Install

Use [mulle-sde](https://mulle-sde.github.io/) to build and install mulle-path and all dependencies:

``` sh
mulle-sde install --prefix /usr/local \
   https://github.com/mulle-gfx/mulle-path/archive/latest.tar.gz
```

### Manual Installation

Install the requirements:

| Requirements                                 | Description
|----------------------------------------------|-----------------------
| [mulle-geometry](https://github.com/mulle-gfx/mulle-geometry)             | 🔭 Basic geometric types
| [mulle-fparray](https://github.com/mulle-gfx/mulle-fparray)             | 🛸 A typed, growable array of floats

Download the latest [tar](https://github.com/mulle-gfx/mulle-path/archive/refs/tags/latest.tar.gz) or [zip](https://github.com/mulle-gfx/mulle-path/archive/refs/tags/latest.zip) archive and unpack it.

Install **mulle-path** into `/usr/local` with [cmake](https://cmake.org):

``` sh
PREFIX_DIR="/usr/local"
cmake -B build                               \
      -DMULLE_SDK_PATH="${PREFIX_DIR}"       \
      -DCMAKE_INSTALL_PREFIX="${PREFIX_DIR}" \
      -DCMAKE_PREFIX_PATH="${PREFIX_DIR}"    \
      -DCMAKE_BUILD_TYPE=Release &&
cmake --build build --config Release &&
cmake --install build --config Release
```


## Author

[Nat!](https://mulle-kybernetik.com/weblog) for Mulle kybernetiK  



