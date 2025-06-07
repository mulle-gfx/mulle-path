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




### You are here

![Overview](overview.dot.svg)





## Add

Use [mulle-sde](//github.com/mulle-sde) to add mulle-path to your project.
As long as your sources are using `#include "include-private.h"` and your headers use `#include "include.h"`, there will nothing more to do:

``` sh
mulle-sde add github:mulle-gfx/mulle-path
```

To only add the sources of mulle-path with all the sources of its
dependencies replace "github:" with [clib:](https://github.com/clibs/clib):

## Legacy adds

One common denominator is that you will likely have to add
`#include <mulle-path/mulle-path.h>` to your source files.


### Add sources to your project with clib

``` sh
clib install --out src/mulle-gfx mulle-gfx/mulle-path
```

Add `-isystem src/mulle-gfx` to your `CFLAGS` and compile all the
sources that were downloaded with your project. (In **cmake** add
`include_directories( BEFORE SYSTEM src/mulle-gfx)` to your `CMakeLists.txt`
file).







### Add as subproject with cmake and git

``` bash
git submodule add -f --name "mulle-core" \
                            "https://github.com/mulle-core/mulle-core.git" \
                            "stash/mulle-core"
git submodule add -f --name "mulle-geometry" \
                            "https://github.com/mulle-gfx/mulle-geometry.git" \
                            "stash/mulle-geometry"
git submodule add -f --name "mulle-fparray" \
                            "https://github.com/mulle-gfx/mulle-fparray.git" \
                            "stash/mulle-fparray"
git submodule add -f --name "mulle-path" \
                            "https://github.com/mulle-gfx/mulle-path" \
                            "stash/mulle-path"
git submodule update --init --recursive
```

``` cmake
add_subdirectory( stash/mulle-path)
add_subdirectory( stash/mulle-fparray)
add_subdirectory( stash/mulle-geometry)
add_subdirectory( stash/mulle-core)

target_link_libraries( ${PROJECT_NAME} PUBLIC mulle-path)
target_link_libraries( ${PROJECT_NAME} PUBLIC mulle-fparray)
target_link_libraries( ${PROJECT_NAME} PUBLIC mulle-geometry)
target_link_libraries( ${PROJECT_NAME} PUBLIC mulle-core)
```


## Install

### Install with mulle-sde

Use [mulle-sde](//github.com/mulle-sde) to build and install mulle-path and all dependencies:

``` sh
mulle-sde install --prefix /usr/local \
   https://github.com/mulle-gfx/mulle-path/archive/latest.tar.gz
```

### Manual Installation

Install the requirements:

| Requirements                                 | Description
|----------------------------------------------|-----------------------
| [mulle-core](https://github.com/mulle-core/mulle-core)             | 🌋 Almagamated library of mulle-core + mulle-concurrent + mulle-c
| [mulle-geometry](https://github.com/mulle-gfx/mulle-geometry)             | 
| [mulle-fparray](https://github.com/mulle-gfx/mulle-fparray)             | 

Install **mulle-path** into `/usr/local` with [cmake](https://cmake.org):

``` sh
cmake -B build \
      -DCMAKE_INSTALL_PREFIX=/usr/local \
      -DCMAKE_PREFIX_PATH=/usr/local \
      -DCMAKE_BUILD_TYPE=Release &&
cmake --build build --config Release &&
cmake --install build --config Release
```


## Author

[Nat!](https://mulle-kybernetik.com/weblog) for Mulle kybernetiK  



