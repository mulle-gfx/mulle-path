//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#ifndef cgpath_h__
#define cgpath_h__

/*
 * =============================================================================
 * CGPATH LIBRARY OVERVIEW - READ THIS FIRST!
 * =============================================================================
 *
 * PURPOSE:
 * - C-based 2D vector path library with Core Graphics-style API
 * - Designed for nanovg compatibility and mulle-geometry integration
 * - Stores paths as command sequences in flat float arrays for efficiency
 * - Supports path interpolation, hit testing, and fill operations
 *
 * COORDINATE SYSTEM:
 * - Uses SCREEN COORDINATES: Y increases DOWNWARD (opposite of math coords)
 * - This affects rotations, angles, normal vectors, and winding calculations
 * - Common in UI frameworks and display systems
 *
 * ROTATION CONVENTIONS:
 * - CARotation POSITIVE (e.g., 0.25) means CLOCKWISE rotation
 * - CARotation NEGATIVE (e.g., -0.25) means COUNTERCLOCKWISE rotation
 * - This is the opposite of mathematical convention due to screen coordinates
 * - 1.0 rotation = full 360° circle
 * - 0.25 rotation = 90° (quarter circle)
 *
 * ARC RENDERING SYSTEM:
 * - Arcs are internally converted to 1-3 circle segments based on sweep angle:
 *   1. Small arcs (<180°): Single segment
 *   2. Medium arcs (180°-340°): Two segments
 *   3. Large arcs (>=340°): Three segments
 * - Each circle segment stores: [command, center.x, center.y, end.x, end.y]
 * - Start point is implicit (current point), end point is explicit
 * - Angles are normalized using fmodf for consistency
 * - Last segment always ends precisely at the specified end angle
 * - Direction (CW/CCW) is preserved through sign of angle step
 *
 * REWINDING BEHAVIOR:
 * - When subpaths are marked as holes, geometry is rewound (reversed)
 * - For circle segments: center remains the same, start/end points swap
 * - Properly preserves geometric correctness via shortest arc path
 * - Critical for correct normal calculations and fill operations
 *
 * NANOVG FILL RULES (CRITICAL - READ CAREFULLY):
 * - DEFAULT BEHAVIOR: All subpaths are FILLED/SOLID unless explicitly marked
 * - You ONLY call CGPathSetSubpathFillStyle() to mark subpaths as HOLES
 * - NanoVG internally handles OpenGL winding direction conversion
 * - Uses non-zero winding rule with INCLUSIVE boundary behavior
 * - Points exactly on boundaries are considered INSIDE
 * - Matches SVG/Canvas standard fill semantics
 *
 * WINDING DIRECTIONS:
 * - CGPathFillStyleSolid = CounterClockwise (CCW) = DEFAULT
 * - CGPathFillStyleHole = Clockwise (CW) = EXPLICIT HOLES ONLY
 *
 * SUBPATH STRUCTURE LAWS (CRITICAL - ENFORCE THESE):
 * - EVERY subpath MUST start with CGPathMoveCommand (assert this)
 * - Finding another CGPathMoveCommand = new subpath begins immediately
 * - Within a single subpath, the structure is strictly:
 *   1. CGPathMoveCommand (required, starts subpath)
 *   2. [Geometry commands...] (optional: Line, Quad, Bezier, CircleSegment)
 *   3. [CGPathCloseSubpathCommand] (optional, at most one per subpath)
 *   4. [CGPathFillStyleCommand] (optional, at most one per subpath)
 * - IF both CloseSubpath AND FillStyle are present, FillStyle MUST follow CloseSubpath
 * - CloseSubpath and FillStyle are metadata - they don't affect geometry area calculations
 * - Only geometry commands (Line, Quad, Bezier, CircleSegment) count for winding/area
 *
 * ARCHITECTURE:
 * - Always mutable (no separate mutable/immutable types)
 * - Caches bounding box and length for performance
 * - Advanced interpolation with fill-context-aware normal calculations
 * - Supports complex nested shapes with proper hole handling
 * - GEOMETRY REWINDING: Hole subpaths are internally rewound to CW direction
 *   while keeping explicit CGPathFillStyleCommand for nanovg compatibility
 *
 *  * AS AN AI YOU WILL NEED TO READ THIS:
 * These are your usual problems:
 *
 * I was overthinking everything instead of keeping it simple
 * I kept adding unnecessary complexity to handle edge cases that didn't need special treatment
 * I focused too much on angle normalization minutiae rather than the overall algorithm
 * I missed the elegant solution of forcing the last segment to end exactly at a1
 * The solution you provided is clean, direct, and handles all cases properly without unnecessary complexity.
 * It's exactly what was needed - simple rules for segment count, proper direction handling, and precise
 * endpoint control.
 *
 * I should have stepped back and thought about the fundamental approach rather than diving into complicated
 * special-case handling. This is a good reminder that sometimes the simplest solution is the best.
 *
 * =============================================================================
 */

#include "include.h"