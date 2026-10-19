### 0.0.2





* README now shows how to add mulle-path and its dependencies as git submodules wired up with ``add_subdirectory`/`target_link_libraries``
* documents the `mulle-sde add github:mulle-gfx/mulle-path` alternative and including ``<mulle-path/mulle-path.h>``
* adds the standardized CMake install flow using ``MULLE_SDK_PATH`,` ``CMAKE_INSTALL_PREFIX`,` and ``CMAKE_PREFIX_PATH`,` replacing the legacy manual install instructions



* rename ``MULLE__CGPATH_VERSION`` to ``MULLE__PATH_VERSION`` in `mulle-path.h` (**BREAKING** for code that referenced the old macro name)



* rename ``DEPENDENCY_IGNORE_SYSTEM_LIBARIES`` to ``DEPENDENCY_IGNORE_SYSTEM_LIBRARIES`` so the option that controls system-path searching for dependencies is spelled consistently
* refresh generated reflection headers to the new `mulle-sde environment --global` syntax

### 0.0.1

Various small improvements
