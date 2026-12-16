## 0.1.0






* API reference now documents ``_CGPathCommandFloats`,` which reports how many floats a single CGPath command occupies in the raw command array
* README shows how to add mulle-path as a CMake FetchContent subproject, including its dependencies and ``target_link_libraries``
* install instructions updated to the current cmake invocation `(`MULLE_SDK_PATH`,` ``PREFIX_DIR`)` plus tar/zip download hint


feature: add proper tangent arcs, full circles and subpath area to CGPath

* CGPathAddArcToPoint now builds true tangent arcs, so rounded rectangles and
  other corner-rounding shapes come out geometrically correct
* CGPathAddArc, CGPathAddArcWithCenter and CGPathAddArcWithCenterAndAngles support
  full circles: a zero rotation is treated as a complete circle instead of
  producing nothing
* CGPathAddArc now honors its CGAffineTransform argument, transforming the
  previously inserted move command along with the arc
* CGPathCalculateSubpathArea and CGPathFindSubpathIndices are implemented, giving
  per-subpath signed area and the float-array offsets of each subpath
* CGPathCalculateArea returns the signed area again, so fill direction (solid vs.
  hole) is preserved instead of being forced positive
* CGPathSetSubpathFillStyle rewinds the subpath geometry when switching between
  solid and hole, keeping winding consistent with the requested fill style
* **BREAKING** CGPathNearestStrokePoint now interprets its third argument as the
  full stroke width (tolerance is half the width on each side), changing which
  points count as a hit for existing callers
* CGPointDistanceToArc and the winding-number helpers handle arcs that cross the
  -pi/pi seam correctly, and normalize angles with fmodf instead of unbounded
  loops
* CGPathGetVirtualClosure closes to the start of the last subpath rather than the
  start of the path


### 0.0.2





* README now shows how to add mulle-path and its dependencies as git submodules wired up with ``add_subdirectory`/`target_link_libraries``
* documents the `mulle-sde add github:mulle-gfx/mulle-path` alternative and including ``<mulle-path/mulle-path.h>``
* adds the standardized CMake install flow using ``MULLE_SDK_PATH`,` ``CMAKE_INSTALL_PREFIX`,` and ``CMAKE_PREFIX_PATH`,` replacing the legacy manual install instructions



* rename ``MULLE__CGPATH_VERSION`` to ``MULLE__PATH_VERSION`` in `mulle-path.h` (**BREAKING** for code that referenced the old macro name)



* rename ``DEPENDENCY_IGNORE_SYSTEM_LIBARIES`` to ``DEPENDENCY_IGNORE_SYSTEM_LIBRARIES`` so the option that controls system-path searching for dependencies is spelled consistently
* refresh generated reflection headers to the new `mulle-sde environment --global` syntax

### 0.0.1

Various small improvements
