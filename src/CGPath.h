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

//#include <math.h>
//#include "CGTypes.h"

// values are nanovg compatible

enum CGPathFillStyle
{
   CGPathFillStyleSolid = CARotationDirectionCounterClockWise,  // default
   CGPathFillStyleHole  = CARotationDirectionClockWise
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
typedef uintptr_t  CGPathCommand;

//
// A CGPath can be useful, if you want to keep path information for multiple
// frames. It will likely also form the basis for creating and managing VBOs.
// A CGPath is not like a SVG, as it doesn't contain color, fill or strokeWidth
// information, so it's more low level. We probably need something like
// CGShape, CGVectorDrawing to support more higher level storage.
//

//
// This is always mutable, but CGMutablePathRef is kept in the API for
// slightly better compatibility.
//
// TODO: store commands in _floats for simplicity and compatiblilty with
//       nanovg
//
typedef struct CGPath
{
  struct mulle_floatarray   _floats;
  CGRect                    _bbox;
  CGFloat                   _length;
} CGPath;


typedef struct CGPath   *CGPathRef;
typedef CGPathRef        CGMutablePathRef;


// mulle additions
struct CGPath     *CGPathCreate( struct mulle_allocator *allocator);

void   _CGPathInit( struct CGPath *path, struct mulle_allocator *allocator);
void   _CGPathDone( struct CGPath *path);
void   CGPathDestroy( struct CGPath *path);

// NEW: Internal rewinding function
void   _CGPathRewindLastSubpath( struct CGPath *path );

struct CGPath   *CGPathCopy( struct CGPath *path,
                             struct mulle_allocator *allocator);
struct CGPath   *CGPathByApplyingTransform( CGPath *path,
                                            CGAffineTransform transform,
                                            struct mulle_allocator *allocator);

// will return CGPointNull if point is not on a stroked path with the given stroke width
CGPoint   CGPathNearestStrokePoint( CGPath *path, CGPoint point, CGFloat strokeWidth);
int   CGPathContainsFillPoint( CGPath *path, CGPoint point);


static inline struct mulle_allocator  *_CGPathGetAllocator( struct CGPath *path)
{
   return( mulle_floatarray_get_allocator( &path->_floats)); 
}


// should only be set
static inline void   _CGPathSetBounds( CGPath *path, CGRect bbox)
{
   path->_bbox = bbox;
}

// should only be set
static inline void   _CGPathSetLength( CGPath *path, CGFloat length)
{
   path->_length = length;
}



CGRect    CGPathComputeBounds( CGPath *path);
CGFloat   CGPathComputeLength( CGPath *path);

static inline CGRect   CGPathGetBounds( CGPath *path)
{
   if( ! path)
      return( CGRectNull);
   if( CGRectIsNull( path->_bbox))
      path->_bbox = CGPathComputeBounds( path);
   return( path->_bbox);
}


static inline CGFloat   CGPathGetLength( CGPath *path)
{
   if( ! path)
      return( 0.0f);
   if( path->_length == 0.0f)
      path->_length = CGPathComputeLength( path);
   return( path->_length);
}

/*
 * Interpolation. As this is probably only used by CAPathAnimation we assert
 * that fraction is valid only.
 */
CAPose   CGPathGetPoseAtFraction(CGPath *path, float fraction);

// Public functions
static inline CGPoint   CGPathGetPointAtFraction( CGPath *path, float fraction)
{
    return( CAPoseGetPosition( CGPathGetPoseAtFraction(path, fraction)));
}


static inline CARotation   CGPathGetRotationAtFraction( CGPath *path, float fraction)
{
    return( CAPoseGetRotation( CGPathGetPoseAtFraction( path, fraction)));
}


//
// standard API was too weird...
// The names are supposed to be the same here, but use mulle-geometry.
// Many of the parameters are different as well, no transformation f.e.
// winding is different...
// https://developer.apple.com/documentation/coregraphics/1411201-cgpathaddpath?language=objc
//
static inline void  CGPathMoveToPoint( CGPath *path, CGPoint point)
{
   if( ! path)
      return;

   _mulle_floatarray_guarantee( &path->_floats, 3);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathMoveCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
}


static inline void  CGPathAddLineToPoint( CGPath *path,
                                          CGPoint point)
{
   if( ! path)
      return;

   _mulle_floatarray_guarantee( &path->_floats, 3);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathLineCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
}



static inline void  CGPathAddCurveToPoint( CGPath *path,
                                           CGPoint control1,
                                           CGPoint control2,                                                                                  
                                           CGPoint point)
{
   if( ! path)
      return;

   _mulle_floatarray_guarantee( &path->_floats, 7);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathBezierCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, control1.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, control1.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, control2.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, control2.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
}


static inline void  CGPathAddQuadToPoint( CGPath *path,
                                          CGPoint control1,
                                          CGPoint point)
{
   if( ! path)
      return;

   _mulle_floatarray_guarantee( &path->_floats, 5);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathQuadCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, control1.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, control1.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
}

//
// end_point must not be current_point. Angle must be < 180° else
// use multiple circle segments
//
static inline void  CGPathAddCircleSegmentToPoint( CGPath *path,
                                                   CGPoint center_point,
                                                   CGPoint end_point)
{
   if( ! path)
      return;

   _mulle_floatarray_guarantee( &path->_floats, 5);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathCircleSegmentCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, center_point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, center_point.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, end_point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, end_point.y);
}


void  CGPathAddArcToPoint( CGPath *path,
                          CGPoint control1,
                          CGPoint point,
                          CGFloat radius);

//
// *** this the function you _should_ use, because its much easier to reason
//     about. At least when doing circles or circle sectors.
// TODO: store as angle and rotation internally and then covert to nanovg
//       only as the final step
//
void   CGPathAddArcWithCenter( CGPath *path,
                               CGPoint point,
                               CGFloat radius,
                               CAAngle a0,
                               CARotation r0);


// A.I. finds this easier to use, but CGPathAddArcWithCenter is the
// preferred method, because you don't have to think about winding
// If a0==a1 then its a full circle
//
void  CGPathAddArcWithCenterAndAngles( CGPath *path,
                                       CGPoint point,
                                       CGFloat radius,
                                       CAAngle a0,
                                       CAAngle a1,
                                       CARotationDirection dir);

// not recommended to use this, but AI loves it
void  CGPathAddArc( CGPath *path,
                    CGAffineTransform *xform,
                    float cx,
                    float cy,
                    float radius,
                    float radians0,
                    float radians1,
                    CARotationDirection direction);


//
// CGPathSetSubpathFillStyle and CGPathCloseSubpath
//
// technically CGPathCloseSubpath and CGPathSetSubpathFillStyle "patch" the last added segment
// to the path. You can not call them on an empty CGPath. You can not undo a previous
// CGPathSetSubpathFillStyle of a different value on the same segment.
// A new segment is even a single MoveTo command. Each segment is
// by default open and filled solid (CCW). So you only ever need to call
// CGPathSetSubpathFillStyle with CARotationDirectionClockWise for holes and CGPathCloseSubpath
// again to close it.
static inline void   CGPathSetSubpathFillStyle( CGPath *path, CGPathFillStyle value)
{
   float   v;

   if( ! path)
      return;

   assert( value == CGPathFillStyleSolid || value == CGPathFillStyleHole);
   assert( _mulle_floatarray_get_count( &path->_floats));

   // Add the fill style command for nanovg
   v = (float) value;
   _mulle_floatarray_guarantee( &path->_floats, 2);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathFillStyleCommand);
   _mulle_floatarray_add( &path->_floats, v);

   // If marking as hole, rewind the geometry of the last subpath
   if( value == CGPathFillStyleHole)
   {
      _CGPathRewindLastSubpath( path );
   }
}


static inline void  CGPathCloseSubpath( CGMutablePathRef path)
{
   if( ! path)
      return;

   assert( _mulle_floatarray_get_count( &path->_floats));

   _mulle_floatarray_add( &path->_floats, CGPathCloseSubpathCommand);
}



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


void _CGPathReverseLineSegment(CGPoint *start, CGPoint *end);
void _CGPathReverseQuadSegment(CGPoint *start, CGPoint *control, CGPoint *end);
void _CGPathReverseBezierSegment(CGPoint *start, CGPoint *cp1, CGPoint *cp2, CGPoint *end);
// Remove this function declaration - it's not needed anymore
// void _CGPathReverseArcSegment(CGPoint *center, float *radius, float *a0, float *a1, float *direction);

// Calculate the signed area of a subpath - positive for CW, negative for CCW
float CGPathCalculateSubpathArea(CGPath *path, unsigned int subpathStartIndex);

// Find indices of all subpaths in the path
unsigned int* CGPathFindSubpathIndices(CGPath *path, unsigned int *outCount);

// Fix winding directions according to nanovg rules
void CGPathFixWindingDirections(CGPath *path);
#endif
