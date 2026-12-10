# mulle-path Library Documentation for AI
<!-- Keywords: path, bezier, arc, interpolation, hittest, winding, vector -->

## 1. Introduction & Purpose

`mulle-path` is a C library that provides arbitrary vector paths in the style of
Core Graphics (`CGPath`). A `CGPath` is a collection of line drawing commands —
straight lines, quadratic and cubic Beziers, and arc/circle segments — that is
used for drawing and filling arbitrary (even self-intersecting) shapes.

The library solves the problem of storing, transforming, measuring, filling and
animating path geometry. Beyond the storage of commands, it provides:

- Hit testing on **stroked** paths (`CGPathNearestStrokePoint`) and **filled**
  paths (`CGPathContainsFillPoint`, based on winding numbers).
- **Animation along a path**: `CGPathGetPoseAtFraction`/`_CGPathGetPoseAtFraction`
  return a `CAPose` (position + outward-pointing normal) at any arc-length
  fraction `0.0...1.0` of the path.
- Arc-length computation (`CGPathGetLength`), fine bounds computation
  (`CGPathGetBounds`), and winding/area inspection.
- Support for nested shapes with holes (subpaths marked with
  `CGPathFillStyleHole`), designed for **nanovg** compatibility.

Paths are stored as a flat array of `float` command records (`mulle_floatarray`),
which is efficient to build, transform, and hand to a renderer (VBO generation).
The library is always mutable (there is no mutable/immutable type split).

`mulle-path` is a component of the `mulle-gfx` family. It depends on
`mulle-geometry` (for `CGPoint`, `CGRect`, `CGAffineTransform`, `CAAngle`,
`CARotation`, `CAPose`, ...) and `mulle-fparray` (for the storage type
`struct mulle_floatarray`), plus `mulle-core` (allocator, logging, symbols).

Coordinates are **screen coordinates**: the Y axis increases downward, which
reverses the meaning of rotations (see Section 2).

## 2. Key Concepts & Design Philosophy

### Coordinate system and rotations
- The library operates in **screen coordinates** (Y grows downward). This is the
  opposite of mathematical conventions and affects rotations, normals and winding.
- A `CARotation` is expressed in **turns** (`1.0` = full 360° circle). Positive
  rotation (`+0.25`) means **clockwise**; negative means counter-clockwise.
- A `CAAngle` is an angle in **radians**. Use `CARadiansToAngle()` (from
  `mulle-geometry`) to convert radians to the `CAAngle` type used by the
  arc API (`CGPathAddArcWithCenter`).

### Command storage format
A `CGPath` is stored as a sequence of `float` records in a
`struct mulle_floatarray`. Each record starts with a command code
(`CGPathCommand`), followed by its payload:
- `CGPathMoveCommand` → `[cmd, x, y]` (3 floats)
- `CGPathLineCommand` → `[cmd, x, y]` (3 floats)
- `CGPathQuadCommand` → `[cmd, cx, cy, x, y]` (5 floats)
- `CGPathBezierCommand` → `[cmd, c1x, c1y, c2x, c2y, x, y]` (7 floats)
- `CGPathCircleSegmentCommand` → `[cmd, center.x, center.y, end.x, end.y]`
  (5 floats); the start point is implicit (= the current point).
- `CGPathCloseSubpathCommand` → `[cmd]` (1 float)
- `CGPathFillStyleCommand` → `[cmd, value]` (2 floats)

The `CGPath` struct keeps `_lastLength` (the float count of the most recently
appended command) so the last command can be located quickly.

### Subpath structure laws
- Every subpath **must** begin with `CGPathMoveCommand` (asserted internally).
- The next `CGPathMoveCommand` begins a new subpath.
- Inside one subpath the order is strict:
  1. `CGPathMoveCommand` (required)
  2. `[Geometry commands...]` (Line, Quad, Bezier, CircleSegment — optional)
  3. `[CGPathCloseSubpathCommand]` (optional, at most one)
  4. `[CGPathFillStyleCommand]` (optional, at most one, **must follow CloseSubpath**)
- `Close` and `FillStyle` are metadata and contribute no geometry; only geometry
  commands count for winding/area.

### Holes and rewinding
- All subpaths are **solid by default** (non-zero winding rule, inclusive
  boundaries). Only mark a hole explicitly via
  `CGPathSetSubpathFillStyle( path, CGPathFillStyleHole)` — and only after
  `CGPathCloseSubpath`. You cannot have an "open" hole.
- When a subpath is marked as a hole, its geometry is **internally rewound**
  (reversed direction) so that normals point correctly, while the explicit
  `CGPathFillStyleCommand` is kept for nanovg compatibility.
- `CGPathFixWindingDirectionsIfNeeded` lazily ensures every solid subpath is
  clockwise and every hole is counter-clockwise. `CGPathGetPoseAtFraction`
  calls it first; the `_`-prefixed variant does not.

### Arc rendering
- Arcs are converted into 1–3 circle segments based on the sweep magnitude:
  `<180°` → 1 segment, `180°–340°` → 2 segments, `>=340°` → 3 segments.
  Every individual arc segment is therefore `<180°`.
- Angles are normalized with `fmodf`; the last segment ends exactly at the
  specified end angle; direction (CW/CCW) is preserved through picking the
  shortest rotation.
- `CGPathAddArcWithCenter` (center + start angle + rotation) is the preferred
  arc constructor. `CGPathAddArc` (Angles) and `CGPathAddArc` (Legacy radians)
  are convenience wrappers that funnel into it.

### Caching
The struct caches bounds, length and winding status; the cache is invalidated
(`_cacheFlags = CGPathCacheNone`) whenever geometry is modified. This makes
repeated `CGPathGetBounds`/`CGPathGetLength` calls cheap.

## 3. Core API & Data Structures

Include the library with `#include <mulle-path/mulle-path.h>`. `mulle-path.h`
is an umbrella header that includes `CGPath.h` plus the dependency headers.

### 3.1. `CGPath.h`

#### `enum CGPathFillStyle`
- **Purpose:** determines whether the last closed subpath is a solid (filled)
  area or a hole.
- Verbatim declaration:
```c
enum CGPathFillStyle
{
   CGPathFillStyleSolid = CARotationDirectionClockWise,  // default
   CGPathFillStyleHole  = CARotationDirectionCounterClockWise
};
```
- `CGPathFillStyleSolid` (clockwise) is the default `fill`. `CGPathFillStyleHole`
  (counter-clockwise) marks a hole. The values are **not** nanovg compatible
  (they are `CARotationDirection` enum values).

#### `enum CGPathCommand`
- **Purpose:** command codes used internally in the float array (`_floats`).
- Verbatim declaration:
```c
enum CGPathCommand
{
   CGPathMoveCommand          = 0,
   CGPathLineCommand          = 1,
   CGPathBezierCommand        = 2,
   CGPathCloseSubpathCommand  = 3,
   CGPathFillStyleCommand     = 4,
   CGPathQuadCommand          = 5,
   CGPathCircleSegmentCommand = 6
};
```
- Terminal types:
```c
typedef uintptr_t  CGPathFillStyle;
typedef intptr_t   CGPathCommand;
```

#### `typedef enum CGPathCacheFlags`
- **Purpose:** bitflags describing which cached properties are valid.
- Verbatim declaration:
```c
typedef enum CGPathCacheFlags
{
   CGPathCacheNone          = 0,
   CGPathCacheBoundsValid   = 1 << 0,
   CGPathCacheLengthValid   = 1 << 1,
   CGPathCacheWindingValid  = 1 << 2,
   // Other cached properties as needed
} CGPathCacheFlags;
```

#### `struct CGPath` (typedef'd as `CGPathRef` / `CGMutablePathRef`)
- **Purpose:** the sole mutable container for a path's command list.
- Verbatim declaration:
```c
typedef struct CGPath
{
   struct mulle_floatarray   _floats;
   unsigned int              _lastLength;  // Length of last command (not offset)
   unsigned int              _cacheFlags;  // Bitfield of valid cache information
   CGRect                    _bbox;
   CGFloat                   _length;
} CGPath;

typedef struct CGPath   *CGPathRef;
typedef CGPathRef        CGMutablePathRef;
```
- **Key Fields:**
  - `_floats`: flat `float` command storage (a `struct mulle_floatarray` from
    `mulle-fparray`).
  - `_lastLength`: float count of the last appended command (used to locate the
    last command).
  - `_cacheFlags`: `CGPathCacheFlags` bitmask of valid caches.
  - `_bbox` / `_length`: cached bounding rectangle / total length (valid only when
    the corresponding `_cacheFlags` bit is set).
- These fields are *private-ish* (underscore prefix). Use the public accessors
  (`CGPathGetBounds`, etc.) instead of reading them directly.
- Note: the struct is **always mutable**; the `CGMutablePathRef` name exists only
  for source compatibility with legacy Core Graphics code.

#### Lifecycle Functions
- `CGPathCreate` — allocate and initialize a new empty path on the given allocator.
```c
MULLE__PATH_GLOBAL
struct CGPath     *CGPathCreate( struct mulle_allocator *allocator);
```
- `_CGPathInit` / `_CGPathDone` — raw init/done (no malloc/free of the struct).
```c
MULLE__PATH_GLOBAL
void   _CGPathInit( struct CGPath *path, struct mulle_allocator *allocator);
MULLE__PATH_GLOBAL
void   _CGPathDone( struct CGPath *path);
```
- `CGPathDestroy` — done + free the path (NULL-safe). Prefer over `_CGPathDone`.
```c
MULLE__PATH_GLOBAL
void   CGPathDestroy( struct CGPath *path);
```
- `CGPathCreateMutable` — inline convenience: `CGPathCreate( NULL)` (default allocator).
```c
static inline struct CGPath   *CGPathCreateMutable( void)
```
- `_CGPathGetAllocator` — inline accessor for the allocator backing the path.
```c
static inline struct mulle_allocator  *_CGPathGetAllocator( struct CGPath *path)
```
- `CGPathCopy` — deep-copy a path (including cache state and the float array).
```c
MULLE__PATH_GLOBAL
struct CGPath   *CGPathCopy( struct CGPath *path,
                             struct mulle_allocator *allocator);
```
- `CGPathByApplyingTransform` — build a new path by transforming every point of
  the input path with a `CGAffineTransform` (preserves holes and fill styles).
```c
MULLE__PATH_GLOBAL
struct CGPath   *CGPathByApplyingTransform( CGPath *path,
                                            CGAffineTransform transform,
                                            struct mulle_allocator *allocator);
```

#### Core Operations (constructing geometry)
- `CGPathMoveToPoint` — start a new subpath at `point`. If the last command is
  already a move, the existing move coordinates are updated instead.
```c
MULLE__PATH_GLOBAL
void   CGPathMoveToPoint( CGPath *path, CGPoint point);
```
- `CGPathAddLineToPoint` — append a straight segment from the current point.
```c
MULLE__PATH_GLOBAL
void   CGPathAddLineToPoint( CGPath *path, CGPoint point);
```
- `CGPathAddCurveToPoint` — append a cubic Bezier segment (two control points).
```c
MULLE__PATH_GLOBAL
void   CGPathAddCurveToPoint( CGPath *path, CGPoint control1, CGPoint control2, CGPoint point);
```
- `CGPathAddQuadToPoint` — append a quadratic Bezier segment (one control point).
```c
MULLE__PATH_GLOBAL
void   CGPathAddQuadToPoint( CGPath *path, CGPoint control1, CGPoint point);
```
- `CGPathAddCircleSegmentToPoint` — append a circle segment around `center_point`
  ending at `end_point`. Start point is the implicit current point.
```c
MULLE__PATH_GLOBAL
void   CGPathAddCircleSegmentToPoint( CGPath *path, CGPoint center_point, CGPoint end_point);
```
- `CGPathCloseSubpath` — close the open subpath (implicit line back to the
  subpath's start). A no-op if there is nothing to close. The next command must
  be `CGPathMoveToPoint` again.
```c
MULLE__PATH_GLOBAL
void   CGPathCloseSubpath( CGPath *path);
```
- `CGPathSetSubpathFillStyle` — mark the last closed subpath as solid or as a
  hole. Call it **only after** `CGPathCloseSubpath`. Called implicitly never;
  `CGPathFillStyleSolid` is the "you don't need to call this" default. Marking a
  hole rewinds the last subpath's geometry.
```c
MULLE__PATH_GLOBAL
void   CGPathSetSubpathFillStyle( CGPath *path, CGPathFillStyle value);
```
- `CGPathAddArcToPoint` — append an arc with `control1` as center and given
  radius to `point`. (Simple implementation, not tangent-based.)
```c
MULLE__PATH_GLOBAL
void   CGPathAddArcToPoint( CGPath *path,
                            CGPoint control1,
                            CGPoint point,
                            CGFloat radius);
```
- `CGPathAddArcWithCenter` — **preferred** arc constructor: from `a0` (start
  `CAAngle` in radians) by `r0` (`CARotation` in turns). Positive `r0` = clockwise.
  `r0` of `0.0` adds nothing; `±1.0` (or `0.0 == a1` in the angles variant) is a
  full circle. Internally emits 1–3 `CGPathCircleSegmentCommand`s.
```c
MULLE__PATH_GLOBAL
void   CGPathAddArcWithCenter( CGPath *path,
                               CGPoint point,
                               CGFloat radius,
                               CAAngle a0,
                               CARotation r0);
```
- `CGPathAddArcWithCenterAndAngles` — arc between two angles with an explicit
  direction. If `a0 == a1` it's a full circle.
```c
MULLE__PATH_GLOBAL
void   CGPathAddArcWithCenterAndAngles( CGPath *path,
                                        CGPoint point,
                                        CGFloat radius,
                                        CAAngle a0,
                                        CAAngle a1,
                                        CARotationDirection dir);
```
- `CGPathAddArc` — legacy CoreGraphics-style arc taking a transform, float
  center, radius and **radians**, plus direction. Not recommended (winding is
  easier to get wrong); funnels into `CGPathAddArcWithCenter`.
```c
MULLE__PATH_GLOBAL
void   CGPathAddArc( CGPath *path,
                     CGAffineTransform *xform,
                     float cx,
                     float cy,
                     float radius,
                     float radians0,
                     float radians1,
                     CARotationDirection direction);
```

#### Alternative/legacy inline convenience API (all `*xform*` params are ignored)
These inline helpers wrap the `CGPoint`-based functions above with plain `float`
arguments. `CGAffineTransform *xform` is accepted but unused.
```c
static inline void  CGPathMoveTo( CGPath *path,
                                  CGAffineTransform *xform,
                                  float x, float y);
static inline void  CGPathAddLineTo( CGPath *path,
                                     CGAffineTransform *xform,
                                     float x, float y);
static inline void  CGPathAddCurveTo( CGPath *path,
                                      CGAffineTransform *xform,
                                      float c1x, float c1y,
                                      float c2x, float c2y,
                                      float x, float y);
static inline void  CGPathAddQuadTo( CGPath *path,
                                     CGAffineTransform *xform,
                                     float cx, float cy,
                                     float x, float y);
static inline void  CGPathAddArcTo( CGPath *path,
                                    CGAffineTransform *xform,
                                    float cx, float cy,
                                    float x, float y,
                                    float r);
```

#### Inspection Functions
- `CGPathGetBounds` — cached bounding rect; computes `_CGPathComputeFineBounds`
  on first call. Returns `CGRectNull` for a NULL path.
```c
static inline CGRect   CGPathGetBounds( CGPath *path)
```
- `CGPathGetLength` — cached total arc length; computes `_CGPathComputeLength`
  on first call. Returns `0.0f` for a NULL path.
```c
static inline CGFloat   CGPathGetLength( CGPath *path)
```
- `_CGPathComputeFineBounds` / `_CGPathComputeLength` — the underlying O(n)
  recomputations (exported, but normally you use the cached inline getters).
```c
MULLE__PATH_GLOBAL
CGRect    _CGPathComputeFineBounds( CGPath *path);
MULLE__PATH_GLOBAL
CGFloat   _CGPathComputeLength( CGPath *path);
```
- `_CGPathSetBounds` / `_CGPathSetLength` — manually seed the cache (rarely used).
```c
static inline void   _CGPathSetBounds( CGPath *path, CGRect bbox);
static inline void   _CGPathSetLength( CGPath *path, CGFloat length);
```
- `CGPathGetLastCommand` / `CGPathGetLastCommandType` — inspect the last command
  record. `CGPathGetLastCommandType` returns `-1` if no command exists.
```c
static inline float   *CGPathGetLastCommand( CGPath *path);
static inline int   CGPathGetLastCommandType( CGPath *path);
```
- `CGPathCalculateArea` — signed area of the whole path (positive = CW). Does
  **not** subtract hole areas; every subpath's area is simply summed.
```c
static inline float   CGPathCalculateArea( CGPath *path)
```
- `CGPathIsClockwise` / `CGPathIsCounterClockwise` — winding direction helpers.
```c
static inline int   CGPathIsClockwise( CGPath *path);
static inline int   CGPathIsCounterClockwise( CGPath *path);
```
- `CGPathCalculateSubpathArea` / `CGPathFindSubpathIndices` /
  `_CGPathCalculateAreaForCommands` — declared subpath-area and subpath-index
  helpers. Note: as of the current tree these are declared but **not defined**
  by any source file; do not rely on them.
```c
float   CGPathCalculateSubpathArea( CGPath *path, unsigned int subpathStartIndex);
float   _CGPathCalculateAreaForCommands( float *commands, unsigned int count);
unsigned int   *CGPathFindSubpathIndices( CGPath *path, unsigned int *outCount);
```

#### Interpolation (animation along the path)
- `CGPathGetPoseAtFraction` — returns the `CAPose` (position + outward-pointing
  normal) at `fraction` (0.0≠start, 1.0≠end) sampled by **arc length**. Asserts
  `fraction` is in `[0,1]`. First calls `CGPathFixWindingDirectionsIfNeeded`.
  Returns `CAPoseZero` for a NULL path.
```c
MULLE__PATH_GLOBAL
CAPose   CGPathGetPoseAtFraction( CGPath *path, float fraction);
```
- `_CGPathGetPoseAtFraction` — same, but does NOT NULL-check and does NOT fix
  winding directions (use when the path is already guaranteed wound correctly).
```c
MULLE__PATH_GLOBAL
CAPose   _CGPathGetPoseAtFraction( CGPath *path, float fraction);
```
- Position/rotation convenience getters (public + fast variants):
```c
static inline CGPoint   CGPathGetPointAtFraction( CGPath *path, float fraction);
static inline CARotation   CGPathGetRotationAtFraction( CGPath *path, float fraction);
static inline CGPoint   _CGPathGetPointAtFraction( CGPath *path, float fraction);
static inline CARotation   _CGPathGetRotationAtFraction( CGPath *path, float fraction);
```
- `CGPathGetTopologyAwareNormalAtFraction` — correct a geometric (raw)
  normal so that it points outward from the filled area, taking hole/solid
  topology (and virtual closure of open paths) into account.
```c
CARotation  CGPathGetTopologyAwareNormalAtFraction( CGPath *path,
                                                    float fraction,
                                                    CGPoint position,
                                                    CARotation geometricNormal);
```

#### Hit testing
- `CGPathNearestStrokePoint` — nearest point on the stroked path to `point`
  within `strokeWidth` distance. Returns `CGPointNull` if the point is not within
  `strokeWidth` of any segment.
```c
MULLE__PATH_GLOBAL
CGPoint   CGPathNearestStrokePoint( CGPath *path, CGPoint point, CGFloat strokeWidth);
```
- `CGPathContainsFillPoint` — non-zero-winding fill test; points exactly on the
  boundary count as **inside**. NULL/empty/unclosed paths return 0 (false).
```c
MULLE__PATH_GLOBAL
int       CGPathContainsFillPoint( CGPath *path, CGPoint point);
```
- Winding number queries (NULL-safe; the `WithVirtualClosure` variant treats
  open subpaths as virtually closed for the test):
```c
int         CGPathGetWindingNumberAtPoint( CGPath *path, CGPoint point);
int         CGPathGetWindingNumberAtPointWithVirtualClosure( CGPath *path, CGPoint point);
```

#### Winding fixing / rewinding internals (exported for tests & advanced use)
- `CGPathFixWindingDirectionsIfNeeded` — cached, lazy entry point:
```c
static inline void   CGPathFixWindingDirectionsIfNeeded( CGPath *path)
```
- `_CGPathFixWindingDirections` — force solid subpaths to CW and hole subpaths
  to CCW by rewinding geometry.
```c
void   _CGPathFixWindingDirections( CGPath *path);
```
- `_CGPathRewindLastSubpath` — reverse the winding of the last subpath (called
  when a subpath is marked as a hole).
```c
void   _CGPathRewindLastSubpath( struct CGPath *path);
```
- `_CGPathCommandFloats` — number of `float`s a single command occupies in the
  float array; `0` if the command code is unknown. Exported internals helper for
  walking the raw command array.
```c
MULLE__PATH_GLOBAL
unsigned int   _CGPathCommandFloats( int cmd);
```
- Segment-reversal helpers (swap endpoints / control points):
```c
void   _CGPathReverseLineSegment( CGPoint *start, CGPoint *end);
void   _CGPathReverseQuadSegment( CGPoint *start, CGPoint *control, CGPoint *end);
void   _CGPathReverseBezierSegment( CGPoint *start, CGPoint *cp1, CGPoint *cp2, CGPoint *end);
```

#### Logging
- `mulle_path_log` — debug printf to stderr; compiles to nothing unless the
  project is built with `MULLE_PATH_LOG` defined.
```c
#ifdef MULLE_PATH_LOG
static inline void   mulle_path_log( char *format, ...);
#else
# define mulle_path_log( ...)   do { } while(0)
#endif
```

### 3.2. `CGPoint+Distance.h`

Distance helpers that find the closest point on a geometric primitive. They all
return the distance and (optionally) write the closest point. If the given
`CGPoint *closest_point` is non-NULL it receives the nearest point on the
primitive.

- `CGPointDistanceToLine` — distance from `point` to the segment `start`→`end`.
```c
CGFloat   CGPointDistanceToLine( CGPoint point,
                                 CGPoint start,
                                 CGPoint end,
                                 CGPoint *closest_point);
```
- `CGPointDistanceToBezier` — distance to a cubic Bezier (`p0`..`p3`).
```c
CGFloat   CGPointDistanceToBezier( CGPoint point,
                                   CGPoint p0,
                                   CGPoint p1,
                                   CGPoint p2,
                                   CGPoint p3,
                                   CGPoint *closest_point);
```
- `CGPointDistanceToQuad` — distance to a quadratic Bezier.
```c
CGFloat  CGPointDistanceToQuad( CGPoint point,
                                CGPoint p0,
                                CGPoint p1,
                                CGPoint p2,
                                CGPoint *closest_point);
```
- `CGPointDistanceToArc` — distance to an arc (center + radius + start/end angles
  in radians + direction).
```c
CGFloat  CGPointDistanceToArc( CGPoint point,
                               CGPoint center,
                               CGFloat radius,
                               CGFloat startAngle,
                               CGFloat endAngle,
                               CARotationDirection direction,
                               CGPoint *closest_point);
```

### 3.3. `CGPoint+WindingNumber.h`

Per-primitive winding-number contributions. Summing these around a closed
polygon yields the total winding number at `point` (non-zero ⇒ inside).
Reference: "Computational Geometry" (de Berg et al.) / O'Rourke.

- `CGPointGetWindingNumberForLine` — `+1`/`-1`/`0` contribution of a segment.
```c
int   CGPointGetWindingNumberForLine( CGPoint point, CGPoint start, CGPoint end);
```
- `CGPointGetWindingNumberForBezier` — contribution of a cubic Bezier (sampled
  into segments).
```c
int   CGPointGetWindingNumberForBezier( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3);
```
- `CGPointGetWindingNumberForQuad` — contribution of a quadratic Bezier.
```c
int   CGPointGetWindingNumberForQuad( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2);
```
- `CGPointGetWindingNumberForArc` — contribution of an arc.
```c
int   CGPointGetWindingNumberForArc( CGPoint point,
                                     CGPoint center,
                                     CGFloat radius,
                                     CGFloat startAngle,
                                     CGFloat endAngle,
                                     CARotationDirection direction);
```

### 3.4. `mulle-path.h`

Umbrella header; defines the library version macro and includes the dependency
headers plus `CGPath.h`:
```c
#define MULLE__PATH_VERSION  ((0UL << 20) | (1 << 8) | 0)
```
Include this file (not the individual headers) from client code.

## 4. Performance Characteristics

- **Storage:** flat `float` array (`struct mulle_floatarray`) with amortized
  O(1) append (`guarantee`/`add_guaranteed`). No per-command heap allocations.
- **Length / bounds:** cached. `CGPathGetBounds`/`CGPathGetLength` are O(1) after
  the first call; the first call is a linear O(n) pass (`_CGPathComputeFineBounds`
  / `_CGPathComputeLength`). Every append invalidates the caches (`_cacheFlags =
  CGPathCacheNone`).
- **Interpolation (** `*GetPoseAtFraction*`): O(n) walk of segments to reach the
  requested arc-length fraction (uses the cached total length).
- **Hit testing:** `CGPathNearestStrokePoint`, `CGPathContainsFillPoint`,
  `CGPathGetWindingNumberAtPoint` and the per-primitive distance/winding-number
  helpers are all O(n) in the number of command segments. Curves are evaluated by
  recursive subdivision / polyline approximation, so accuracy of curve measures
  trades CPU for precision via the subdivision depth.
- **Transform / copy:** O(n) full pass over the command array.
- **Winding fixing (**`_CGPathFixWindingDirections`**):** one linear pass; its
  result is cached in `_cacheFlags` so it runs once per "dirty" path.
- **Thread safety:** **not thread-safe**. No locking anywhere. A `CGPath` must be
  confined to a single thread at a time (e.g. build on one thread, then hand
  ownership to the render thread).

## 5. AI Usage Recommendations & Patterns

- **Use the lifecycle functions.** Allocate with `CGPathCreate`/`CGPathCreateMutable`
  and free with `CGPathDestroy` (never `free()` the struct directly). `CGPathDestroy`
  handles NULL.
- **Always start a subpath with a move.** `CGPathMoveToPoint` must be called
  before any geometry command, or `CGPathAddLineToPoint` etc. will trip an
  internal `assert`.
- **Mark holes correctly.** Call `CGPathCloseSubpath` first, then
  `CGPathSetSubpathFillStyle( path, CGPathFillStyleHole)`. Never call
  `CGPathSetSubpathFillStyle` right after a `MoveTo` — it asserts. Open holes are
  not representable.
- **Prefer `CGPathAddArcWithCenter`** over `CGPathAddArc`/`CGPathAddArcToPoint`:
  it is the only arc API audited for winding correctness. Remember positive
  `CARotation` = **clockwise** and `CAAngle` is in radians
  (`CARadiansToAngle( M_PI_2)` etc.). `0.0` rotation adds nothing; exact full
  circles are `r0 = 1.0` or `a0 == a1`.
- **Do not read or write the `_`-prefixed struct fields.** Use
  `CGPathGetBounds`, `CGPathGetLength`, `CGPathGetLastCommandType`. Note that
  `CGPathCalculateArea`, `CGPathIsClockwise` etc. are `static inline` and safe to
  call. `CGPathCalculateSubpathArea`/`CGPathFindSubpathIndices` are currently
  unimplemented — avoid them.
- **Cached getters vs. mutation order:** build all geometry first, then query
  bounds/length. Querying repeatedly is free (cache).
- **Interpolation prerequisites:** `CGPathGetPoseAtFraction` fixes winding
  directions on demand (rewinding is a cheap one-time pass). If you have already
  ensured winding yourself (or built the path exclusively with
  `CGPathAddArcWithCenter`), the `_`-prefixed variant
  (`_CGPathGetPoseAtFraction`) avoids the extra check. The returned `CAPose`
  exposes `pose.position` (CGPoint) and `pose.normal` (CGVector with `dx`,`dy`).
- **Stroke hit-testing semantics:** `CGPathNearestStrokePoint` returns
  `CGPointNull` (use `CGPointIsNull()`) when the query point is farther than
  `strokeWidth` from the path. Boundary points on fills count as inside.
- **Screen coordinates:** don't "fix" signed areas or normal directions to match
  math conventions — the API is intentionally consistent with Y-down.
- **`mulle_printf` / `mulle_fprintf`** (from `mulle-core`) are the idiomatic
  printf functions, used throughout the tests.

## 6. Integration Examples

Coding style for all examples: 3-space indent, Allman braces, aligned
declarations, C89 variable rules, `return( expr);`.

### Example 1: Creating a square-with-hole path and inspecting it

```c
//
// https://mulle-gfx.github.io  square with a hole, then inspect & hittest
//
#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>


int   main( void)
{
   CGPath   *path;
   CGRect    bounds;
   CGFloat   length;
   int       in_hole;
   int       in_ring;

   path = CGPathCreate( NULL);

   // outer square 0,0 - 10,10 (solid, default CW)
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 10.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 10.0f));
   CGPathCloseSubpath( path);

   // inner square 3,3 - 7,7 (hole): close first, then mark as hole
   CGPathMoveToPoint( path, CGPointMake( 3.0f, 3.0f));
   CGPathAddLineToPoint( path, CGPointMake( 7.0f, 3.0f));
   CGPathAddLineToPoint( path, CGPointMake( 7.0f, 7.0f));
   CGPathAddLineToPoint( path, CGPointMake( 3.0f, 7.0f));
   CGPathCloseSubpath( path);
   CGPathSetSubpathFillStyle( path, CGPathFillStyleHole);  // rewinds geometry

   bounds = CGPathGetBounds( path);      // cached after first call
   length = CGPathGetLength( path);

   in_hole = CGPathContainsFillPoint( path, CGPointMake( 5.0f, 5.0f)); // 0
   in_ring = CGPathContainsFillPoint( path, CGPointMake( 1.0f, 1.0f)); // 1

   mulle_printf( "bounds=(%.1f,%.1f,%.1f,%.1f) length=%.1f\n",
                 bounds.origin.x, bounds.origin.y,
                 bounds.size.width, bounds.size.height,
                 length);
   mulle_printf( "in_hole=%d in_ring=%d\n", in_hole, in_ring);

   CGPathDestroy( path);
   return( 0);
}
```

### Example 2: Animating along a path (pose lookup by arc length)

```c
//
// Sample a quarter circle arc at fractions of its arc length
//
#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>


int   main( void)
{
   CGPath   *path;
   CAPose    pose;
   CGFloat   radius;
   int       i;
   float     fraction;

   radius = 4.0f;
   path   = CGPathCreate( NULL);

   // start at 0 degrees (East), sweep 0.25 turns (90 degrees) CLOCKWISE,
   // because screen coordinates are Y-down
   CGPathMoveToPoint( path, CGPointMake( radius, 0.0f));
   CGPathAddArcWithCenter( path,
                           CGPointMake( 0.0f, 0.0f),
                           radius,
                           CARadiansToAngle( 0.0f),   // start angle (radians)
                           0.25f);                    // rotation (+ = CW)

   for( i = 0; i <= 4; i++)
   {
      fraction = (float) i / 4.0f;
      pose     = CGPathGetPoseAtFraction( path, fraction);  // fixes winding
      mulle_printf( "f=%.2f pos=(%.3f, %.3f) normal=(%.3f, %.3f)\n",
                    fraction,
                    pose.position.x, pose.position.y,
                    pose.normal.dx, pose.normal.dy);
   }

   CGPathDestroy( path);
   return( 0);
}
```

### Example 3: Copying a path, applying a transform, stroke hit-testing

```c
//
// Transform a square and find the nearest stroked point on the result
//
#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>


int   main( void)
{
   CGPath   *path;
   CGPath   *xformed;
   CGPoint   nearest;

   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 10.0f));
   CGPathCloseSubpath( path);

   // identity transform: must produce an identical fill pattern
   xformed = CGPathByApplyingTransform( path, CGAffineTransformIdentity, NULL);

   // nearest point on the stroke, given a query point and a fuzz radius
   nearest = CGPathNearestStrokePoint( xformed, CGPointMake( 5.0f, 2.0f), 1.0f);
   mulle_printf( "last=%d\n", CGPathGetLastCommandType( xformed));

   if( ! CGPointIsNull( nearest))
      mulle_printf( "nearest=(%.2f,%.2f)\n", nearest.x, nearest.y);

   CGPathDestroy( xformed);
   CGPathDestroy( path);
   return( 0);
}
```

## 7. Dependencies

Direct `mulle-sde` dependencies (from `.mulle/etc/sourcetree/config` and
`cmake/reflect/_Dependencies.cmake`):

- `m` — system C math library (`<math.h>`; `cosf`, `sinf`, `sqrtf`, `fmodf`, ...).
- `mulle-core` — allocator (`struct mulle_allocator`), printf (`mulle_printf`,
  `mulle_vfprintf`), symbol export macros (`MULLE_C_GLOBAL`).
- `mulle-geometry` — all geometry types used by the API: `CGPoint`, `CGSize`,
  `CGRect`, `CGVector`, `CGAffineTransform`, `CAAngle`, `CARotation`,
  `CARotationDirection`, `CACircle`, `CAPose`, plus helpers like
  `CARadiansToAngle`, `CACircleMakeWithCenterAndRadius`, `CGPointSnapDefault`,
  `CGRectNull`, `CGPointNull`, `CGAffineTransformIdentity`.
- `mulle-fparray` — `struct mulle_floatarray`, the flat `float` array backing the
  `CGPath` command storage (init/guarantee/add/copy/done/get_floats/get_count).

The `README.md` also documents consuming the library standalone: adding
`mulle-path` and its dependencies as git submodules wired up with CMake
(`add_subdirectory`/`target_link_libraries`), or simply running
`mulle-sde add github:mulle-gfx/mulle-path`. Client code includes
`<mulle-path/mulle-path.h>`; installation follows the standard CMake flow
(`MULLE_SDK_PATH`/`CMAKE_INSTALL_PREFIX`).

## 8. Shortcut

No `asset/dox/api/toc/index.md` existed previously (the `asset/dox/` tree was
created Sep 6 16:51 and was empty). This document is generated fresh from the
current `src/` headers, `test/` sources, `README.md` and the sourcetree config.