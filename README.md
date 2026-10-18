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

**This project is a component of the [mulle-gfx](//github.com/mulle-gfx/mulle-gfx) library.
As such you usually will *not* add or install it individually, unless you
specifically do not want to link against `mulle-gfx`.**


### Add as an individual component

Use [mulle-sde](//github.com/mulle-sde) to add mulle-path to your project:

``` sh
mulle-sde add github:mulle-gfx/mulle-path
```

To only add the sources of mulle-path with dependency
sources use [clib](https://github.com/clibs/clib):


``` sh
clib install --out src/mulle-gfx mulle-gfx/mulle-path
```

Add `-isystem src/mulle-gfx` to your `CFLAGS` and compile all the sources that were downloaded with your project.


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
| [mulle-core](https://github.com/mulle-core/mulle-core)             | 🌋 Amalgamated library of mulle-core + mulle-concurrent + mulle-c
| [mulle-geometry](https://github.com/mulle-gfx/mulle-geometry)             | 🔭 Basic geometric types
| [mulle-fparray](https://github.com/mulle-gfx/mulle-fparray)             | 🛸 A typed, growable array of floats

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



