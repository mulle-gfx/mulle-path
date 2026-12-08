//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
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
 * - Direction (CW/CCW) is preserved through angle differences (pick shortest)
 *
 * REWINDING BEHAVIOR:
 * - When subpaths are marked as holes, geometry is **rewound (reversed) when needed**
 * - For circle segments: center remains the same, start/end points swap
 * - Properly preserves geometric correctness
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
 * - CGPathFillStyleSolid = Clockwise (CW) = DEFAULT
 * - CGPathFillStyleHole = CounterClockwise (CCW) = EXPLICIT HOLES ONLY
 *
 * SUBPATH STRUCTURE LAWS (CRITICAL - ENFORCE THESE):
 * - EVERY subpath MUST start with CGPathMoveCommand (assert this)
 * - Finding another CGPathMoveCommand = new subpath begins immediately
 * - Within a single subpath, the structure is strictly:
 *   1. CGPathMoveCommand (required, starts subpath)
 *   2. [Geometry commands...] (optional: Line, Quad, Bezier, CircleSegment)
 *   3. [CGPathCloseSubpathCommand] (optional, at most one per subpath)
 *   4. [CGPathFillStyleCommand] (optional, at most one per subpath)
 * - IF FillStyle is present, FillStyle MUST follow a CloseSubpath
 * - CloseSubpath and FillStyle are metadata - they don't add geometry
 * - Only geometry commands (Line, Quad, Bezier, CircleSegment) count for winding/area
 *
 * * ARCHITECTURE:
 * - Always mutable (no separate mutable/immutable types)
 * - Caches bounding box and length for performance
 * - Advanced interpolation with fill-context-aware normal calculations
 * - Supports complex nested shapes with proper hole handling
 * - GEOMETRY REWINDING: Hole subpaths are internally rewound to CCW direction
 *   while keeping explicit CGPathFillStyleCommand for nanovg compatibility
 *
 *  * AS AN AI YOU WILL NEED TO READ THIS:
 *
 * These are your usual problems:
 * - You overthink everything instead of keeping it simple
 * - You keep adding unnecessary complexity to handle edge cases that don't need special treatment
 * - You focus too much on angle normalization minutiae rather than the overall algorithm
 * - You miss the elegant solutions consistently. So you should step back and think about the
 * - fundamental approach rather than diving into complicated special-case handling.
 * - The simplest solution is ususally best.
 *
 * =============================================================================
 */


#include "include.h"

//#include <math.h>
//#include "CGTypes.h"



// MEMO: to future self. CGPath is legacy support. Create a new
//       API, just with simple shapes. Only one Move (or bette NO)
//       and one Close command (also could be just transformed to lineTo)
//       And one fillStyle preferably set beforehand. Complex paths
//       are then "just" an array of these simple shapes and you can
//       nicely interpolate over them still. Simplifies so much
//       for most use cases.

// values are NOT nanovg compatible
enum CGPathFillStyle
{
   CGPathFillStyleSolid = CARotationDirectionClockWise,  // default
   CGPathFillStyleHole  = CARotationDirectionCounterClockWise
};



// pure C file, can't use NS_ENUM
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


typedef uintptr_t  CGPathFillStyle;
typedef intptr_t   CGPathCommand;

//
// A CGPath can be useful, if you want to keep path information for multiple
// frames. It will likely also form the basis for creating and managing VBOs.
// A CGPath is not like a SVG, as it doesn't contain color, fill or strokeWidth
// information, so it's more low level. We probably need something like
// CGShape, CGVectorDrawing to support more higher level storage.
//

//
// This is always mutable, but CGMutablePathRef is kept in the API for
// slightly better compatibility with legacy code.
//
// TODO: store commands in _floats for simplicity and compatiblilty with
//       nanovg
//
typedef enum CGPathCacheFlags
{
   CGPathCacheNone          = 0,
   CGPathCacheBoundsValid   = 1 << 0,
   CGPathCacheLengthValid   = 1 << 1,
   CGPathCacheWindingValid  = 1 << 2,
   // Other cached properties as needed
} CGPathCacheFlags;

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


// mulle additions
MULLE__PATH_GLOBAL
struct CGPath     *CGPathCreate( struct mulle_allocator *allocator);

MULLE__PATH_GLOBAL
void   _CGPathInit( struct CGPath *path, struct mulle_allocator *allocator);
MULLE__PATH_GLOBAL
void   _CGPathDone( struct CGPath *path);
MULLE__PATH_GLOBAL
void   CGPathDestroy( struct CGPath *path);

// NEW: Internal rewinding function
MULLE__PATH_GLOBAL
void   _CGPathRewindLastSubpath( struct CGPath *path);

// number of floats a single command occupies in the float array,
// 0 if the command is unknown
MULLE__PATH_GLOBAL
unsigned int   _CGPathCommandFloats( int cmd);

MULLE__PATH_GLOBAL
struct CGPath   *CGPathCopy( struct CGPath *path,
                             struct mulle_allocator *allocator);
MULLE__PATH_GLOBAL
struct CGPath   *CGPathByApplyingTransform( CGPath *path,
                                            CGAffineTransform transform,
                                            struct mulle_allocator *allocator);

// will return CGPointNull if point is not on a stroked path with the given stroke width
MULLE__PATH_GLOBAL
CGPoint   CGPathNearestStrokePoint( CGPath *path, CGPoint point, CGFloat strokeWidth);
MULLE__PATH_GLOBAL
int       CGPathContainsFillPoint( CGPath *path, CGPoint point);


static inline struct mulle_allocator  *_CGPathGetAllocator( struct CGPath *path)
{
   return( mulle_floatarray_get_allocator( &path->_floats));
}


MULLE__PATH_GLOBAL
CGRect    _CGPathComputeFineBounds( CGPath *path);
MULLE__PATH_GLOBAL
CGFloat   _CGPathComputeLength( CGPath *path);


static inline CGRect   CGPathGetBounds( CGPath *path)
{
   if( ! path)
      return( CGRectNull);

   if( path->_cacheFlags & CGPathCacheBoundsValid)
      return( path->_bbox);

   path->_bbox        = _CGPathComputeFineBounds( path);
   path->_cacheFlags |= CGPathCacheBoundsValid;
   return( path->_bbox);
}


static inline CGFloat   CGPathGetLength( CGPath *path)
{
   if( ! path)
      return( 0.0f);

   if( path->_cacheFlags & CGPathCacheLengthValid)
      return( path->_length);

   path->_length      = _CGPathComputeLength( path);
   path->_cacheFlags |= CGPathCacheLengthValid;
   return( path->_length);
}

/*
 * Interpolation. As this is probably only used by CAPathAnimation we assert
 * that fraction is valid only.
 */
MULLE__PATH_GLOBAL
CAPose   CGPathGetPoseAtFraction( CGPath *path, float fraction);
// does not check path for NULL, will not call CGPathFixWindingDirectionsIfNeeded
MULLE__PATH_GLOBAL
CAPose   _CGPathGetPoseAtFraction( CGPath *path, float fraction);

// Public functions
static inline CGPoint   CGPathGetPointAtFraction( CGPath *path, float fraction)
{
   return( CAPoseGetPosition( CGPathGetPoseAtFraction( path, fraction)));
}


static inline CARotation   CGPathGetRotationAtFraction( CGPath *path, float fraction)
{
   return( CAPoseGetRotation( CGPathGetPoseAtFraction( path, fraction)));
}

// Public functions
static inline CGPoint   _CGPathGetPointAtFraction( CGPath *path, float fraction)
{
   return( CAPoseGetPosition( _CGPathGetPoseAtFraction( path, fraction)));
}


static inline CARotation   _CGPathGetRotationAtFraction( CGPath *path, float fraction)
{
   return( CAPoseGetRotation( _CGPathGetPoseAtFraction( path, fraction)));
}


// rarely useful, but sometimes you have a better idea, what the bbox
// is supposed to be (like freetype f.e.)
static inline void   _CGPathSetBounds( CGPath *path, CGRect bbox)
{
   path->_bbox        = bbox;
   path->_cacheFlags |= CGPathCacheBoundsValid;
}

// even less useful, could play havoc with interpolation
static inline void   _CGPathSetLength( CGPath *path, CGFloat length)
{
   path->_length      = length;
   path->_cacheFlags |= CGPathCacheLengthValid;
}



//
// standard API was too weird...
// The names are supposed to be the same here, but use mulle-geometry.
// Many of the parameters are different as well, no transformation f.e.
// winding is different...
// https://developer.apple.com/documentation/coregraphics/1411201-cgpathaddpath?language=objc
//
MULLE__PATH_GLOBAL
void   CGPathMoveToPoint( CGPath *path, CGPoint point);
MULLE__PATH_GLOBAL
void   CGPathAddLineToPoint( CGPath *path, CGPoint point);
MULLE__PATH_GLOBAL
void   CGPathAddCurveToPoint( CGPath *path, CGPoint control1, CGPoint control2, CGPoint point);
MULLE__PATH_GLOBAL
void   CGPathAddQuadToPoint( CGPath *path, CGPoint control1, CGPoint point);
MULLE__PATH_GLOBAL
void   CGPathAddCircleSegmentToPoint( CGPath *path, CGPoint center_point, CGPoint end_point);
// next call must be  CGPathMoveToPoint again
MULLE__PATH_GLOBAL
void   CGPathCloseSubpath( CGPath *path);
// you must call CGPathCloseSubpath if you want to create a hole, you can
// not have an open hole. If you need this you can need to draw manually
// nanovg can do this

// you need to call this only to create a hole, so
// CGPathSetSubpathFillStyle( path, CGPathFillStyleFill) is superflous in
// all cases
MULLE__PATH_GLOBAL
void   CGPathSetSubpathFillStyle( CGPath *path, CGPathFillStyle value);


MULLE__PATH_GLOBAL
void   CGPathAddArcToPoint( CGPath *path,
                            CGPoint control1,
                            CGPoint point,
                            CGFloat radius);

//
// *** this the function you _should_ use, because its much easier to reason
//     about. At least when doing circles or circle sectors.
// TODO: store as angle and rotation internally and then covert to nanovg
//       only as the final step
//
MULLE__PATH_GLOBAL
void   CGPathAddArcWithCenter( CGPath *path,
                               CGPoint point,
                               CGFloat radius,
                               CAAngle a0,
                               CARotation r0);


// A.I. finds this easier to use, but CGPathAddArcWithCenter is the
// preferred method, because you don't have to think about winding
// If a0==a1 then its a full circle
//
MULLE__PATH_GLOBAL
void   CGPathAddArcWithCenterAndAngles( CGPath *path,
                                       CGPoint point,
                                       CGFloat radius,
                                       CAAngle a0,
                                       CAAngle a1,
                                       CARotationDirection dir);

// not recommended to use this, but AI loves it
MULLE__PATH_GLOBAL
void   CGPathAddArc( CGPath *path,
                    CGAffineTransform *xform,
                    float cx,
                    float cy,
                    float radius,
                    float radians0,
                    float radians1,
                    CARotationDirection direction);



// alternative API:
static inline struct CGPath   *CGPathCreateMutable( void)
{
   return( CGPathCreate( NULL));
}


static inline void  CGPathMoveTo( CGPath *path,
                                  CGAffineTransform *xform,
                                  float x, float y)
{
   CGPathMoveToPoint( path, CGPointMake( x, y));
}


static inline void  CGPathAddLineTo( CGPath *path,
                                     CGAffineTransform *xform,
                                     float x, float y)
{
   CGPathAddLineToPoint( path, CGPointMake( x, y));
}


static inline void  CGPathAddCurveTo( CGPath *path,
                                      CGAffineTransform *xform,
                                      float c1x, float c1y,
                                      float c2x, float c2y,
                                      float x, float y)
{
   CGPathAddCurveToPoint( path, CGPointMake( c1x, c1y),
                                CGPointMake( c2x, c2y),
                                CGPointMake( x, y));
}


static inline void  CGPathAddQuadTo( CGPath *path,
                                     CGAffineTransform *xform,
                                     float cx, float cy,
                                     float x, float y)
{
   CGPathAddQuadToPoint( path, CGPointMake( cx, cy),
                               CGPointMake( x, y));
}


static inline void  CGPathAddArcTo( CGPath *path,
                                    CGAffineTransform *xform,
                                    float cx, float cy,
                                    float x, float y,
                                    float r)
{
   CGPathAddArcToPoint( path, CGPointMake( cx, cy),
                              CGPointMake( x, y),
                              r);
}


void   _CGPathReverseLineSegment( CGPoint *start, CGPoint *end);
void   _CGPathReverseQuadSegment( CGPoint *start, CGPoint *control, CGPoint *end);
void   _CGPathReverseBezierSegment( CGPoint *start, CGPoint *cp1, CGPoint *cp2, CGPoint *end);
// Remove this function declaration - it's not needed anymore
// void _CGPathReverseArcSegment(CGPoint *center, float *radius, float *a0, float *a1, float *direction);

// Calculate the signed area of a subpath - positive for CW, negative for CCW
float   CGPathCalculateSubpathArea( CGPath *path, unsigned int subpathStartIndex);
float   _CGPathCalculateAreaForCommands( float *commands, unsigned int count);

// Find indices of all subpaths in the path
unsigned int   *CGPathFindSubpathIndices( CGPath *path, unsigned int *outCount);

void   _CGPathFixWindingDirections( CGPath *path);

static inline void   CGPathFixWindingDirectionsIfNeeded( CGPath *path)
{
   if( ! path)
      return;

   if( path->_cacheFlags & CGPathCacheWindingValid)
      return;

   _CGPathFixWindingDirections( path);
   path->_cacheFlags |= CGPathCacheWindingValid;
}


//
// Calculate the signed area of a path or subpath
// NOTE: This function calculates the raw geometric area of paths.
// It does not currently handle subpaths marked as holes (CGPathFillStyleHole)
// by subtracting their areas from the total. Each subpath's area is simply added
// to the total, regardless of its fill style.
//
// Returns:
//   Positive area = Clockwise winding (CW)
//   Negative area = Counter-clockwise winding (CCW)
//
static inline float   CGPathCalculateArea( CGPath *path)
{
   unsigned int   count;
   float          *floats;

   if( ! path)
      return( 0.0f);

   count  = _mulle_floatarray_get_count( &path->_floats);
   floats = _mulle_floatarray_get_floats( &path->_floats);

   return( _CGPathCalculateAreaForCommands( floats, count));
}

//
// Check if a path has clockwise winding (positive area)
//
static inline int   CGPathIsClockwise( CGPath *path)
{
   return( CGPathCalculateArea( path) > 0.0f);
}

//
// Check if a path has counter-clockwise winding (negative area)
//
static inline int   CGPathIsCounterClockwise( CGPath *path)
{
   return( CGPathCalculateArea( path) < 0.0f);
}

// Get pointer to the last command in the path, or NULL if path is empty
static inline float   *CGPathGetLastCommand( CGPath *path)
{
   unsigned int   count;

   if( ! path)
      return( NULL);

   count = _mulle_floatarray_get_count( &path->_floats);

   if( count == 0 || count < path->_lastLength)
      return( NULL);

   assert( path->_lastLength != 0);

   return( _mulle_floatarray_get_floats( &path->_floats) + (count - path->_lastLength));
}

// Get the last command type, or -1 if no command exists
static inline int   CGPathGetLastCommandType( CGPath *path)
{
   float   *lastCmd;

   lastCmd = CGPathGetLastCommand( path);
   return( lastCmd ? (int) *lastCmd : -1);
}

int         CGPathGetWindingNumberAtPoint( CGPath *path, CGPoint point);
int         CGPathGetWindingNumberAtPointWithVirtualClosure( CGPath *path, CGPoint point);
CARotation  CGPathGetTopologyAwareNormalAtFraction( CGPath *path,
                                                    float fraction,
                                                    CGPoint position,
                                                    CARotation geometricNormal);



#ifdef MULLE_PATH_LOG
static inline void   mulle_path_log( char *format, ...)
{
   va_list   args;

   va_start( args, format);
   mulle_vfprintf( stderr, format, args);
   va_end( args);
}
#else
# define mulle_path_log( ...)   do { } while(0)
#endif

#endif