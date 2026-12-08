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
#include "CGPath.h"


//
// Number of floats a command occupies in the float array. Keep this in
// sync with enum CGPathCommand.
//
unsigned int   _CGPathCommandFloats( int cmd)
{
   switch( cmd)
   {
   case CGPathMoveCommand:
      return( 3);
   case CGPathLineCommand:
      return( 3);
   case CGPathBezierCommand:
      return( 7);
   case CGPathCloseSubpathCommand:
      return( 1);
   case CGPathFillStyleCommand:
      return( 2);
   case CGPathQuadCommand:
      return( 5);
   case CGPathCircleSegmentCommand:
      return( 5);
   }
   return( 0);
}


void   _CGPathInit( struct CGPath *path, struct mulle_allocator *allocator)
{
   path->_bbox        = CGRectNull;
   path->_length      = 0.0;
   path->_lastLength  = 0;
   path->_cacheFlags  = CGPathCacheNone;
   _mulle_floatarray_init( &path->_floats, 32, allocator);
}


void   _CGPathInitWithCapacity( struct CGPath *path,
                                unsigned int n,
                                struct mulle_allocator *allocator)
{
   path->_bbox        = CGRectNull;
   path->_length      = 0.0;
   path->_lastLength  = 0;
   path->_cacheFlags  = CGPathCacheNone;
   _mulle_floatarray_init( &path->_floats, n, allocator);
}


struct CGPath   *CGPathCreate( struct mulle_allocator *allocator)
{
   CGMutablePathRef   path;

   path = mulle_allocator_malloc( allocator, sizeof( struct CGPath));
   _CGPathInit( path, allocator);
   return( path);
}


struct CGPath   *CGPathCreateWithCapacity( unsigned int n, struct mulle_allocator *allocator)
{
   CGMutablePathRef   path;

   path = mulle_allocator_malloc( allocator, sizeof( struct CGPath));
   _CGPathInitWithCapacity( path, n, allocator);
   return( path);
}


struct CGPath   *CGPathCopy( struct CGPath *path, struct mulle_allocator *allocator)
{
   struct CGPath   *copy;

   if( ! path)
      return( path);

   copy = mulle_allocator_malloc( allocator, sizeof( struct CGPath));
   _CGPathInitWithCapacity( copy, mulle_floatarray_get_count( &path->_floats), allocator);
   copy->_bbox        = path->_bbox;
   copy->_length      = path->_length;
   copy->_lastLength  = path->_lastLength;
   copy->_cacheFlags  = path->_cacheFlags;
   mulle_floatarray_copy( &copy->_floats, &path->_floats);
   return( copy);
}


void   _CGPathDone( struct CGPath *path)
{
   _mulle_floatarray_done( &path->_floats);
}


void   CGPathDestroy( struct CGPath *path)
{
   struct mulle_allocator *allocator;

   if( ! path)
      return;

   allocator = _mulle_floatarray_get_allocator( &path->_floats);
   _CGPathDone( path);
   mulle_allocator_free( allocator, path);
}



// Internal implementation functions with underscore prefix

static void   _CGPathMoveToPoint( CGPath *path, CGPoint point)
{
   _mulle_floatarray_guarantee( &path->_floats, 3);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathMoveCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
   path->_lastLength = 3;  // Command + x + y
   path->_cacheFlags = CGPathCacheNone;
}


static void   _CGPathAddLineToPoint( CGPath *path, CGPoint point)
{
   _mulle_floatarray_guarantee( &path->_floats, 3);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathLineCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
   path->_lastLength = 3;  // Command + x + y
   path->_cacheFlags = CGPathCacheNone;
}


static void   _CGPathAddCurveToPoint( CGPath *path, CGPoint control1, CGPoint control2, CGPoint point)
{
   _mulle_floatarray_guarantee( &path->_floats, 7);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathBezierCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, control1.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, control1.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, control2.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, control2.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
   path->_lastLength = 7;  // Command + 2 control points + end point
   path->_cacheFlags = CGPathCacheNone;
}


static void   _CGPathAddQuadToPoint( CGPath *path, CGPoint control1, CGPoint point)
{
   _mulle_floatarray_guarantee( &path->_floats, 5);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathQuadCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, control1.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, control1.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
   path->_lastLength = 5;  // Command + control point + end point
   path->_cacheFlags = CGPathCacheNone;
}


static void   _CGPathAddCircleSegmentToPoint( CGPath *path, CGPoint center_point, CGPoint end_point)
{
   _mulle_floatarray_guarantee( &path->_floats, 5);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathCircleSegmentCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, center_point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, center_point.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, end_point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, end_point.y);
   path->_lastLength = 5;  // Command + center point + end point
   path->_cacheFlags = CGPathCacheNone;
}


// Appends a FillStyle command without rewinding geometry. Used when the
// geometry being appended is already known to be in its final winding
// order (e.g. replaying an already-rewound path in CGPathByApplyingTransform).
static void   _CGPathAppendFillStyleCommandRaw( CGPath *path, CGPathFillStyle value)
{
   float   v;

   assert( value == CGPathFillStyleSolid || value == CGPathFillStyleHole);
   assert( _mulle_floatarray_get_count( &path->_floats));

   v = (float) value;
   _mulle_floatarray_guarantee( &path->_floats, 2);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathFillStyleCommand);
   _mulle_floatarray_add( &path->_floats, v);
   path->_lastLength = 2;  // Command + value
   path->_cacheFlags = CGPathCacheNone;
}


static void   _CGPathSetSubpathFillStyle( CGPath *path, CGPathFillStyle value)
{
   _CGPathAppendFillStyleCommandRaw( path, value);

   // If marking as hole, rewind the geometry of the last subpath
   if( value == CGPathFillStyleHole)
   {
      _CGPathRewindLastSubpath( path);
   }
}


void   _CGPathCloseSubpath( CGMutablePathRef path)
{
   assert( _mulle_floatarray_get_count( &path->_floats));

   _mulle_floatarray_add( &path->_floats, CGPathCloseSubpathCommand);
   path->_lastLength = 1;  // Just the command
   path->_cacheFlags = CGPathCacheNone;
}


// Public wrapper functions with null checks
// Public function does checks and either updates or adds a move command
void   CGPathMoveToPoint( CGPath *path, CGPoint point)
{
   unsigned int   count;
   int            lastCmd;

   if( ! path)
      return;

   count = _mulle_floatarray_get_count( &path->_floats);

   // If there are previous commands in the path
   if( count > 0)
   {
      lastCmd = CGPathGetLastCommandType( path);
      // Check if the last command was a move - use new helper function
      if( lastCmd == CGPathMoveCommand)
      {
         // Update the coordinates of the existing move command
         _mulle_floatarray_set( &path->_floats, count - 2, point.x);
         _mulle_floatarray_set( &path->_floats, count - 1, point.y);
         path->_cacheFlags = CGPathCacheNone;
         return;
      }
   }

   // Add a new move command
   _CGPathMoveToPoint( path, point);
}


// Helper function to check the path has a valid current point
// Returns 1 if valid, 0 if not
int   _CGPathHasValidGeometryCurrentPoint( CGPath *path)
{
   int   lastCmd;

   if( ! path)
      return( 0);

   // Path must not be empty
   if( _mulle_floatarray_get_count( &path->_floats) == 0)
      return( 0);

   // Check last command using helper function
   lastCmd = CGPathGetLastCommandType( path);

   // Last command must not be CloseSubpath or FillStyle
   if( lastCmd == CGPathCloseSubpathCommand || lastCmd == CGPathFillStyleCommand)
      return( 0);

   return( 1);
}


void   CGPathAddLineToPoint( CGPath *path, CGPoint point)
{
   if( ! path)
      return;

   // Assert that the path has a valid current point
   assert( _CGPathHasValidGeometryCurrentPoint( path));

   _CGPathAddLineToPoint( path, point);
}


void   CGPathAddCurveToPoint( CGPath *path, CGPoint control1, CGPoint control2, CGPoint point)
{
   if( ! path)
      return;

   // Assert that the path has a valid current point
   assert( _CGPathHasValidGeometryCurrentPoint( path));

   _CGPathAddCurveToPoint( path, control1, control2, point);
}


void   CGPathAddQuadToPoint( CGPath *path, CGPoint control1, CGPoint point)
{
   if( ! path)
      return;

   // Assert that the path has a valid current point
   assert( _CGPathHasValidGeometryCurrentPoint( path));

   _CGPathAddQuadToPoint( path, control1, point);
}


void   CGPathAddCircleSegmentToPoint( CGPath *path, CGPoint center_point, CGPoint end_point)
{
   if( ! path)
      return;

   // Assert that the path has a valid current point
   assert( _CGPathHasValidGeometryCurrentPoint( path));

   _CGPathAddCircleSegmentToPoint( path, center_point, end_point);
}


void   CGPathSetSubpathFillStyle( CGPath *path, CGPathFillStyle value)
{
   CGPathFillStyle   old_value;
   int               lastCmd;
   float            *lastCmdPtr;

   if( ! path)
      return;

   // Get the last command using helper function
   lastCmd = CGPathGetLastCommandType( path);

   // If the last command is a FillStyle command, patch its value
   if( lastCmd == CGPathFillStyleCommand)
   {
      // Update the value (which follows the command)
      lastCmdPtr          = CGPathGetLastCommand( path);
      old_value           = (CGPathFillStyle) (int) *(lastCmdPtr + 1);
      *(lastCmdPtr + 1)   = (float) value;
      path->_cacheFlags  &= ~CGPathCacheWindingValid;

      // solid and hole want opposite winding, so the geometry of the last
      // subpath has to follow along
      if( old_value != value &&
          (value == CGPathFillStyleHole || old_value == CGPathFillStyleHole))
         _CGPathRewindLastSubpath( path);
      return;
   }

   // Cannot set fill style after a MoveTo (must have geometry first)
   if( lastCmd != CGPathCloseSubpathCommand)
   {
      assert( 0 || "call CGPathSetSubpathFillStyle only after CGPathCloseSubpath");
      return;
   }

   // Call the internal implementation to add a new FillStyle command
   _CGPathSetSubpathFillStyle( path, value);
}

void   CGPathCloseSubpath( CGPath *path)
{
   unsigned int   count;
   int            lastCmd;

   if( ! path)
      return;

   count = _mulle_floatarray_get_count( &path->_floats);

   // If path is empty, there's nothing to close
   if( count == 0)
      return;

   // Get the last command using helper function
   lastCmd = CGPathGetLastCommandType( path);

   // If the last command is a MoveTo or FillStyle, or already a CloseSubpath,
   // don't add another CloseSubpath command
   if( lastCmd == CGPathMoveCommand || lastCmd == CGPathFillStyleCommand ||
       lastCmd == CGPathCloseSubpathCommand)
      return;

   // Otherwise, close the subpath
   _CGPathCloseSubpath( path);
}


//
// Current point of the path, i.e. the end point of the last geometry
// command. Returns CGPointZero for an empty path.
//
static CGPoint   _CGPathGetCurrentPoint( CGPath *path)
{
   CGPoint        current_point;
   int            cmd;
   unsigned int   count;
   float         *f;
   float         *floats;
   unsigned int   size;
   float         *sentinel;

   current_point = CGPointZero;
   count         = _mulle_floatarray_get_count( &path->_floats);
   floats        = _mulle_floatarray_get_floats( &path->_floats);
   sentinel      = &floats[ count];

   for( f = floats; f < sentinel; )
   {
      cmd = (int) *f;
      switch( cmd)
      {
      case CGPathMoveCommand:
      case CGPathLineCommand:
         current_point = CGPointMake( *(f + 1), *(f + 2));
         break;
      case CGPathQuadCommand:
      case CGPathCircleSegmentCommand:
         current_point = CGPointMake( *(f + 3), *(f + 4));
         break;
      case CGPathBezierCommand:
         current_point = CGPointMake( *(f + 5), *(f + 6));
         break;
      }

      size = _CGPathCommandFloats( cmd);
      if( ! size)
         break;

      f += size;
   }

   return( current_point);
}


static inline void   _CGPathTransformPointData( float *p, CGAffineTransform transform)
{
   CGPoint   point;

   point = CGPointApplyAffineTransform( CGPointMake( p[ 0], p[ 1]), transform);
   p[ 0] = point.x;
   p[ 1] = point.y;
}


//
// Transforms the commands from index start to the end of the path. A
// CircleSegment is transformed through its center and end point, which is
// exact for translation and rotation, but only approximate for scaling
// (same simplification as CGPathByApplyingTransform).
//
static void   _CGPathTransformCommands( CGPath *path,
                                        unsigned int start,
                                        CGAffineTransform transform)
{
   int            cmd;
   unsigned int   count;
   float         *f;
   float         *floats;
   unsigned int   size;
   float         *sentinel;

   count    = _mulle_floatarray_get_count( &path->_floats);
   floats   = _mulle_floatarray_get_floats( &path->_floats);
   f        = &floats[ start];
   sentinel = &floats[ count];

   while( f < sentinel)
   {
      cmd  = (int) *f;
      size = _CGPathCommandFloats( cmd);
      if( ! size)
         return;

      switch( cmd)
      {
      case CGPathMoveCommand:
      case CGPathLineCommand:
         _CGPathTransformPointData( f + 1, transform);
         break;
      case CGPathQuadCommand:
         _CGPathTransformPointData( f + 1, transform);
         _CGPathTransformPointData( f + 3, transform);
         break;
      case CGPathBezierCommand:
         _CGPathTransformPointData( f + 1, transform);
         _CGPathTransformPointData( f + 3, transform);
         _CGPathTransformPointData( f + 5, transform);
         break;
      case CGPathCircleSegmentCommand:
         _CGPathTransformPointData( f + 1, transform);   // center
         _CGPathTransformPointData( f + 3, transform);   // end point
         break;
      }

      f += size;
   }
}


//
// Adds the arc of the given radius that is tangent to the line from the
// current point to control1 and to the line from control1 to point.
//
void   CGPathAddArcToPoint( CGPath *path,
                            CGPoint control1,
                            CGPoint point,
                            CGFloat radius)
{
   CGPoint   center;
   float     blen;
   float     bx;
   float     by;
   float     cos_theta;
   float     len0;
   float     len1;
   float     sin_half;
   CGPoint   start;
   float     t;
   CGPoint   tangent0;
   CGPoint   tangent1;
   float     theta;
   float     v0x;
   float     v0y;
   float     v1x;
   float     v1y;

   if( ! path)
      return;

   start = _CGPathGetCurrentPoint( path);

   // unit vectors from the corner back to the start and on to the end point
   v0x  = start.x - control1.x;
   v0y  = start.y - control1.y;
   len0 = sqrtf( v0x * v0x + v0y * v0y);

   v1x  = point.x - control1.x;
   v1y  = point.y - control1.y;
   len1 = sqrtf( v1x * v1x + v1y * v1y);

   if( radius <= 0.0f || len0 == 0.0f || len1 == 0.0f)
   {
      CGPathAddLineToPoint( path, control1);
      CGPathAddLineToPoint( path, point);
      return;
   }

   v0x /= len0;
   v0y /= len0;
   v1x /= len1;
   v1y /= len1;

   cos_theta = v0x * v1x + v0y * v1y;
   if( cos_theta > 1.0f)
      cos_theta = 1.0f;
   if( cos_theta < -1.0f)
      cos_theta = -1.0f;

   theta = acosf( cos_theta);
   // collinear, so there is no corner to round
   if( theta < 1e-4f || theta > M_PI - 1e-4f)
   {
      CGPathAddLineToPoint( path, control1);
      CGPathAddLineToPoint( path, point);
      return;
   }

   // distance from the corner to the tangent points
   t = radius / tanf( theta * 0.5f);
   if( t > len0)
      t = len0;
   if( t > len1)
      t = len1;
   radius = t * tanf( theta * 0.5f);
   sin_half = sinf( theta * 0.5f);

   tangent0 = CGPointMake( control1.x + v0x * t, control1.y + v0y * t);
   tangent1 = CGPointMake( control1.x + v1x * t, control1.y + v1y * t);

   // the center lies on the bisector of the corner
   bx   = v0x + v1x;
   by   = v0y + v1y;
   blen = sqrtf( bx * bx + by * by);

   if( blen == 0.0f)
   {
      CGPathAddLineToPoint( path, control1);
      CGPathAddLineToPoint( path, point);
      return;
   }

   bx     = bx / blen;
   by     = by / blen;
   center = CGPointMake( control1.x + bx * (radius / sin_half),
                         control1.y + by * (radius / sin_half));

   if( ! CGPointEqualToPoint( start, tangent0))
      CGPathAddLineToPoint( path, tangent0);

   CGPathAddCircleSegmentToPoint( path, center, tangent1);

   if( ! CGPointEqualToPoint( tangent1, point))
      CGPathAddLineToPoint( path, point);
}



//
// rotation can be 1.0 for a full circle (or -1.0 for a counter-clockwise
// one). A 0.0 rotation is a full clockwise circle.
//
void   CGPathAddArcWithCenter( CGPath *path,
                               CGPoint center,
                               CGFloat radius,
                               CAAngle a0,
                               CARotation r0)
{
   CACircle    circle;
   int         num_segments;
   int         i;
   CGPoint     segment_end;
   CGPoint     start_point;
   CARotation  rotation;
   CARotation  step;
   CAAngle     segment_end_angle;
   CARotation  sweep;
   CARotation  magnitude;

   circle      = CACircleMakeWithCenterAndRadius( center, radius);
   start_point = CACirclePointAtAngle( circle, a0);

   CGPathMoveToPoint( path, start_point);

   sweep = CARotationGetSweep( r0);
   // start and end angle are the same, which is a full circle. A zero
   // rotation does not encode a direction, so default to clockwise, the
   // positive CARotation direction.
   if( sweep == 0.0f)
      sweep = 1.0f;

   magnitude = fabsf( sweep);
   // Calculate the sweep angle in radians
   if( magnitude <= 170.0f / 360.0f)
      num_segments = 1;
   else
      if( magnitude >= 340.0f / 360.0f)
         num_segments = 3;
      else
         num_segments = 2;

   // Calculate segment angle step
   step     = sweep / num_segments;
   rotation = 0.0f;
   for( i = 1; i <= num_segments; i++)
   {
      if( i == num_segments)
         rotation = sweep;
      else
         rotation += step;
      segment_end_angle = CAAngleRotate( a0, rotation);

      segment_end = CACirclePointAtAngle( circle, CARadiansToAngle( segment_end_angle));
      // clean up polar point residue
      segment_end = CGPointSnapDefault( segment_end);
      CGPathAddCircleSegmentToPoint( path, center, segment_end);
   }
}


void   CGPathAddArcWithCenterAndAngles( CGPath *path,
                                        CGPoint point,
                                        CGFloat radius,
                                        CAAngle a0,
                                        CAAngle a1,
                                        CARotationDirection dir)
{
   CARotation   r0;

   r0 = CAAngleGetRotationTowardsAngle( a0, a1, dir);

   // a0 == a1 is a full circle, which the rotation reports as 0
   if( r0 == 0.0f)
      r0 = (dir == CARotationDirectionClockWise) ? 1.0f : -1.0f;

   return( CGPathAddArcWithCenter( path, point, radius, a0, r0));
}



//
// we funnel everything through CGPathAddArcWithCenter because that makes
// further checks. And we don't want crap data in our CGPath
//
void   CGPathAddArc( CGPath *path,
                     CGAffineTransform *xform,
                     float cx, float cy,
                     float radius,
                     float radians0, float radians1,
                     CARotationDirection direction)
{
   CARotation   r0;
   CARotation   r1;
   CAAngle      a0;
   CARotation   rotation;
   unsigned int count;
   float       *floats;

   assert( direction == CARotationDirectionCounterClockWise || direction == CARotationDirectionClockWise);

   a0 = CARadiansToAngle( radians0);

   r0 = CAAngleToRotation( a0);
   r1 = CARadiansAsAngleToRotation( radians1);

   if( direction == CARotationDirectionClockWise)
   {
      rotation = r1 - r0;
      if( rotation < 0.0)
         rotation = 1.0 + rotation;
   }
   else
   {
      rotation = r0 - r1;
      if( rotation > 0.0)
         rotation = -1.0 + rotation;
   }

   count = _mulle_floatarray_get_count( &path->_floats);
   CGPathAddArcWithCenter( path, CGPointMake( cx, cy), radius, a0, rotation);

   if( xform)
   {
      // an arc reuses a preceding move command instead of adding one, so
      // the transformation has to start there
      floats = _mulle_floatarray_get_floats( &path->_floats);
      if( count >= 3 && (int) floats[ count - 3] == CGPathMoveCommand)
         count -= 3;

      _CGPathTransformCommands( path, count, *xform);
   }
}


CGPath   *CGPathByApplyingTransform( CGPath *path,
                                     CGAffineTransform transform,
                                     struct mulle_allocator *allocator)
{
   int            cmd;
   CGPoint        cp;
   CGPoint        cp1;
   CGPoint        cp2;
   CGPoint        end;
   float         *f;
   unsigned int   n;
   CGPath        *new_path;
   CGPoint        pt;
   float         *sentinel;
   int            winding;

   if( ! path)
      return( NULL);

   new_path = CGPathCreateWithCapacity( mulle_floatarray_get_count( &path->_floats),
                                        allocator);
   n        = _mulle_floatarray_get_count( &path->_floats);
   f        = _mulle_floatarray_get_floats( &path->_floats);
   sentinel = &f[ n];
   while( f < sentinel)
   {
      cmd  = (int) *f++;

      switch( cmd)
      {
      case CGPathMoveCommand:
         pt = CGPointMake( *f, *(f + 1));
         f += 2;
         pt = CGPointApplyAffineTransform( pt, transform);
         CGPathMoveToPoint( new_path, pt);
         break;

      case CGPathLineCommand:
         pt = CGPointMake( *f, *(f + 1));
         f += 2;
         pt = CGPointApplyAffineTransform( pt, transform);
         CGPathAddLineToPoint( new_path, pt);
         break;

//      case CGPathArcCommand:
//         center = CGPointMake( *f, *(f + 1));
//         radius = *(f + 2);
//         a0     = *(f + 3);
//         a1     = *(f + 4);
//         dir    = *(f + 5);
//         f     += 6;
//
//         // Transform center point
//         center    = CGPointApplyAffineTransform( center, transform);
//
//         // For uniform scaling, transform radius
//         // Note: This is a simplification - non-uniform transforms would distort the arc
//         scale_x   = sqrtf( transform.a * transform.a + transform.c * transform.c);
//         scale_y   = sqrtf( transform.b * transform.b + transform.d * transform.d);
//         avg_scale = (scale_x + scale_y) * 0.5f;
//         radius   *= avg_scale;
//
//         // Transform angles for rotation and calculate rotation amount
//         rotation = atan2f( transform.b, transform.a);
//         a0      += rotation;
//
//         // Calculate the rotation amount from the angle difference
//         float angle_diff = a1 - (a0 - rotation); // a1 is the original end angle
//         CARotation r0 = (dir == CARotationDirectionCounterClockWise) ? -angle_diff / CA_2xPI : angle_diff / CA_2xPI;
//
//         CGPathAddArcWithCenter( new_path, center, radius, CARadiansToAngle( a0), r0);
//         break;

      case CGPathQuadCommand:
         cp  = CGPointMake( *f, *(f + 1));
         end = CGPointMake( *(f + 2), *(f + 3));
         f  += 4;

         cp  = CGPointApplyAffineTransform( cp, transform);
         end = CGPointApplyAffineTransform( end, transform);

         CGPathAddQuadToPoint( new_path, cp, end);
         break;

      case CGPathCircleSegmentCommand:
         cp  = CGPointMake( *f, *(f + 1));
         end = CGPointMake( *(f + 2), *(f + 3));
         f  += 4;

         cp  = CGPointApplyAffineTransform( cp, transform);
         end = CGPointApplyAffineTransform( end, transform);

         CGPathAddCircleSegmentToPoint( new_path, cp, end);
         break;

      case CGPathBezierCommand:
         cp1 = CGPointMake( *f, *(f + 1));
         cp2 = CGPointMake( *(f + 2), *(f + 3));
         end = CGPointMake( *(f + 4), *(f + 5));
         f  += 6;

         cp1 = CGPointApplyAffineTransform( cp1, transform);
         cp2 = CGPointApplyAffineTransform( cp2, transform);
         end = CGPointApplyAffineTransform( end, transform);

         CGPathAddCurveToPoint( new_path, cp1, cp2, end);
         break;

      case CGPathCloseSubpathCommand:
         CGPathCloseSubpath( new_path);
         break;

      case CGPathFillStyleCommand:
         winding = (int) *f++;
         // Source geometry was already emitted in its final (rewound)
         // order by the earlier commands, so append the FillStyle marker
         // without triggering another rewind (see CGPathByApplyingTransform).
         _CGPathAppendFillStyleCommandRaw( new_path, winding);
         break;
      }
   }

   return( new_path);
}

//
// ============================================================================
// PATH REWINDING ARCHITECTURE
// ============================================================================
//
// CORE PRINCIPLE: Rewinding must happen at subpath boundaries, not at individual commands
//
// WHY REWINDING AT COMMAND LEVEL DOESN't WORK:
// - Commands like MoveTo, CloseSubpath, and FillStyle don't have explicit coordinates
// - They represent logical boundaries and state changes, not geometric primitives
// - CloseSubpath creates an *implicit* line segment back to the MoveTo point
// - FillStyle affects the entire subpath's rendering behavior
// - These boundary commands cannot be "geometrically reversed" in isolation
//
// CURRENT ARCHITECTURE:
// 1. High-level functions (CGPathSetSubpathFillStyle) decide WHEN to rewind
// 2. _CGPathRewindLastSubpath() finds the subpath boundaries (MoveTo to FillStyle/CloseSubpath)
// 3. _CGPathRewindCommands() reverses the geometric commands within those boundaries
// 4. Boundary commands (MoveTo, CloseSubpath, FillStyle) are handled as logical units
//
// WHAT GETS REWOUND:
// - LineCommand: endpoints swap (A→B becomes B→A)
// - QuadCommand: endpoints swap, control point stays same
// - BezierCommand: endpoints swap, control points swap
// - CircleSegmentCommand: start/end points swap around same center
// - MoveTo: updated to new starting point after reversal
// - CloseSubpath: remains as logical boundary (implicit segment handled in geometry)
// - FillStyle: triggers rewinding but is not itself reversed
//
// CRITICAL INSIGHT:
// CloseSubpath creates an implicit line segment from last_point → MoveTo_point.
// This implicit segment must be included in area calculations and rewinding logic,
// even though CloseSubpath itself has no explicit coordinates to reverse.
//
// DOUBLE-REWINDING PREVENTION:
// - Only CGPathSetSubpathFillStyle() triggers rewinding
// - _CGPathRewindCommands() processes FillStyle as data, not as rewind trigger
// - This prevents double-reversal when processing existing paths with FillStyle commands
//
// SUBPATH STRUCTURE:
// MoveTo(x,y) → [geometry commands] → [CloseSubpath] → [FillStyle] → [next MoveTo...]
//     ↑                                    ↑              ↑
//  boundary                           boundary        boundary
// (updates coordinates)              (implicit         (triggers
//                                   line segment)      rewinding)
// ============================================================================

// Helper function that takes the command array and count
void   _CGPathRewindCommands( float *subpath_data_start, unsigned int subpath_data_length)
{
   float                      *temp_current;
   CGPoint                     current_point;
   CGPoint                     subpath_start_point;
   float                      *write_pos;
   struct mulle_floatarray     temp_array;
   float                      *temp_storage;
   int                         cmd;
   int                         cmd_size;
   CGPoint                     start;
   CGPoint                     end;
   CGPoint                     control;
   CGPoint                     cp1;
   CGPoint                     cp2;
   CGPoint                     original_end; // For saving original endpoints

   if( ! subpath_data_length)
      return;

   // Get the start point (which is before our subpath_data_start)
   subpath_start_point = CGPointMake( *(subpath_data_start - 2), *(subpath_data_start - 1));

   // Copy to temp
   _mulle_floatarray_init( &temp_array, subpath_data_length, NULL);
   temp_storage = _mulle_floatarray_advance( &temp_array, subpath_data_length);
   memcpy( temp_storage, subpath_data_start, subpath_data_length * sizeof( float));

   // Parse temp forward, fill original backward with geometric reversals
   temp_current  = temp_storage;
   write_pos     = subpath_data_start + subpath_data_length;
   current_point = subpath_start_point;

   mulle_path_log( "DEBUG: Starting reversal with current_point=(%.2f, %.2f)\n",
                   current_point.x, current_point.y);

   while( temp_current < temp_storage + subpath_data_length)
   {
      cmd = (int) *temp_current;

      switch( cmd)
      {
      case CGPathCloseSubpathCommand:
         cmd_size                = 1;
         write_pos              -= cmd_size;
         *write_pos              = *temp_current;
         current_point           = subpath_start_point;
         break;

      case CGPathFillStyleCommand:
         cmd_size    = 2;
         write_pos  -= cmd_size;
         memcpy( write_pos, temp_current, cmd_size * sizeof( float));
         break;

      case CGPathLineCommand:
         start                   = current_point;
         end                     = CGPointMake( *(temp_current + 1), *(temp_current + 2));
         original_end            = end; // Save original endpoint before reversal

         mulle_path_log( "DEBUG: Before line reverse - start=(%.2f,%.2f), end=(%.2f,%.2f)\n",
                         start.x, start.y, end.x, end.y);

         _CGPathReverseLineSegment( &start, &end);

         mulle_path_log( "DEBUG: After line reverse - start=(%.2f,%.2f), end=(%.2f,%.2f)\n",
                         start.x, start.y, end.x, end.y);

         cmd_size                = 3;
         write_pos              -= cmd_size;
         *write_pos              = *temp_current;  // command
         *(write_pos + 1)        = end.x;          // reversed endpoint becomes new endpoint
         *(write_pos + 2)        = end.y;

         current_point           = original_end; // Use original endpoint for next segment
         mulle_path_log( "DEBUG: Updated current_point to original end=(%.2f,%.2f)\n",
                         current_point.x, current_point.y);
         break;

      case CGPathQuadCommand:
         start                   = current_point;
         control                 = CGPointMake( *(temp_current + 1), *(temp_current + 2));
         end                     = CGPointMake( *(temp_current + 3), *(temp_current + 4));
         original_end            = end; // Save original endpoint before reversal

         mulle_path_log( "DEBUG: Before quad reverse - start=(%.2f,%.2f), control=(%.2f,%.2f), end=(%.2f,%.2f)\n",
                         start.x, start.y, control.x, control.y, end.x, end.y);

         _CGPathReverseQuadSegment( &start, &control, &end);

         mulle_path_log( "DEBUG: After quad reverse - start=(%.2f,%.2f), control=(%.2f,%.2f), end=(%.2f,%.2f)\n",
                         start.x, start.y, control.x, control.y, end.x, end.y);

         cmd_size                = 5;
         write_pos              -= cmd_size;
         *write_pos              = *temp_current;      // command
         *(write_pos + 1)        = control.x;          // control point
         *(write_pos + 2)        = control.y;
         *(write_pos + 3)        = end.x;              // reversed endpoint
         *(write_pos + 4)        = end.y;

         current_point           = original_end; // Use original endpoint for next segment
         mulle_path_log( "DEBUG: Updated current_point to original end=(%.2f,%.2f)\n",
                         current_point.x, current_point.y);
         break;

      case CGPathBezierCommand:
         start                   = current_point;
         cp1                     = CGPointMake( *(temp_current + 1), *(temp_current + 2));
         cp2                     = CGPointMake( *(temp_current + 3), *(temp_current + 4));
         end                     = CGPointMake( *(temp_current + 5), *(temp_current + 6));
         original_end            = end; // Save original endpoint before reversal

         mulle_path_log( "DEBUG: Before bezier reverse - start=(%.2f,%.2f), cp1=(%.2f,%.2f), cp2=(%.2f,%.2f), end=(%.2f,%.2f)\n",
                         start.x, start.y, cp1.x, cp1.y, cp2.x, cp2.y, end.x, end.y);

         _CGPathReverseBezierSegment( &start, &cp1, &cp2, &end);

         mulle_path_log( "DEBUG: After bezier reverse - start=(%.2f,%.2f), cp1=(%.2f,%.2f), cp2=(%.2f,%.2f), end=(%.2f,%.2f)\n",
                         start.x, start.y, cp1.x, cp1.y, cp2.x, cp2.y, end.x, end.y);

         cmd_size                = 7;
         write_pos              -= cmd_size;
         *write_pos              = *temp_current;      // command
         *(write_pos + 1)        = cp1.x;              // reversed control point 1
         *(write_pos + 2)        = cp1.y;
         *(write_pos + 3)        = cp2.x;              // reversed control point 2
         *(write_pos + 4)        = cp2.y;
         *(write_pos + 5)        = end.x;              // reversed endpoint
         *(write_pos + 6)        = end.y;

         current_point           = original_end; // Use original endpoint for next segment
         mulle_path_log( "DEBUG: Updated current_point to original end=(%.2f,%.2f)\n",
                         current_point.x, current_point.y);
         break;

      case CGPathCircleSegmentCommand:
      {
         CGPoint   center_point;
         CGPoint   end_point;
         CGPoint   start_point;

         center_point = CGPointMake( *(temp_current + 1), *(temp_current + 2));
         end_point    = CGPointMake( *(temp_current + 3), *(temp_current + 4));
         original_end = end_point; // Save original endpoint before reversal

         // Use correct start point (previous segment's end point)
         start_point = current_point;

         mulle_path_log( "DEBUG: Before circle segment reverse - center=(%.2f,%.2f), "
                         "start=(%.2f,%.2f), end=(%.2f,%.2f)\n",
                         center_point.x, center_point.y,
                         start_point.x, start_point.y,
                         end_point.x, end_point.y);

         // For a properly rewound circle segment:
         // 1. Keep the same center
         // 2. Use the original end as the new start (already done by updating current_point)
         // 3. Use the original start as the new end
         // 4. Ensure the arc follows the same path but in reverse direction

         cmd_size         = 5;
         write_pos       -= cmd_size;
         *write_pos       = *temp_current;           // command
         *(write_pos + 1) = center_point.x;          // center unchanged
         *(write_pos + 2) = center_point.y;
         *(write_pos + 3) = start_point.x;           // original start point becomes new end point
         *(write_pos + 4) = start_point.y;

         mulle_path_log( "DEBUG: After circle segment reverse - center=(%.2f,%.2f), "
                         "end=(%.2f,%.2f)\n",
                         center_point.x, center_point.y,
                         start_point.x, start_point.y);

         // Update current_point to original end point for next segment
         current_point = original_end;
         mulle_path_log( "DEBUG: Updated current_point to original end=(%.2f,%.2f)\n",
                         current_point.x, current_point.y);
         break;
      }

      default:
         goto done;
      }

      temp_current += cmd_size;
   }

   // After processing all segments, current_point contains the end point of the subpath
   // Update the MoveTo command to this end point (without any reflection)
   mulle_path_log( "DEBUG: Finished rewinding. Setting MoveTo point to (%.2f,%.2f)\n",
                   current_point.x, current_point.y);
   *(subpath_data_start - 2) = current_point.x;
   *(subpath_data_start - 1) = current_point.y;

done:
   _mulle_floatarray_done( &temp_array);
}

//
// Recalculates the cached length of the last command. Rewinding moves
// commands around, so a stale value would make CGPathGetLastCommand point
// into the middle of a command.
//
static void   _CGPathUpdateLastLength( CGPath *path)
{
   unsigned int   count;
   float         *f;
   float         *floats;
   unsigned int   size;
   float         *sentinel;

   count    = _mulle_floatarray_get_count( &path->_floats);
   floats   = _mulle_floatarray_get_floats( &path->_floats);
   sentinel = &floats[ count];
   path->_lastLength = 0;

   for( f = floats; f < sentinel; )
   {
      size = _CGPathCommandFloats( (int) *f);
      if( ! size || f + size > sentinel)
         break;

      path->_lastLength = size;
      f                += size;
   }
}


//
// _CGPathRewindLastSubpath - Reverse winding direction of the last subpath
//
// This function finds the last subpath (starting from the most recent CGPathMoveCommand)
// and reverses its winding direction by modifying the geometry commands.
// This is used when a subpath is marked as a hole to ensure proper normal directions.
//
void   _CGPathRewindLastSubpath( CGPath *path)
{
   unsigned int    n;
   float          *f;
   float          *sentinel;
   float          *original_subpath_start;
   float          *current;
   float          *subpath_data_start;
   unsigned int   subpath_data_length;
   float          *close_command;

   n                       = _mulle_floatarray_get_count( &path->_floats);
   f                       = _mulle_floatarray_get_floats( &path->_floats);
   sentinel                = &f[ n];
   original_subpath_start  = NULL;
   current                 = f;
   close_command           = NULL;

   // Find last MoveTo
   while( current < sentinel)
   {
      if( (int) *current == CGPathMoveCommand)
      {
         original_subpath_start = current;
      }

      // Advance by command size
      current++;
      switch( (int) *(current - 1))
      {
      case CGPathMoveCommand:
      case CGPathLineCommand:
         current += 2;
         break;

      case CGPathQuadCommand:
      case CGPathCircleSegmentCommand:
         current += 4;
         break;

      case CGPathBezierCommand:
         current += 6;
         break;

      case CGPathFillStyleCommand:
         current += 1;
         break;

      case CGPathCloseSubpathCommand:
         // Remember the position of the last close command
         if( original_subpath_start)
         {
            close_command = current - 1;
         }
         break;
      }
   }

   if( ! original_subpath_start)
   {
      return;
   }

   // Get the start point of the subpath
   subpath_data_start = original_subpath_start + 3;

   // Calculate data length excluding CloseSubpath if it exists
   if( close_command && close_command > subpath_data_start)
   {
      subpath_data_length = close_command - subpath_data_start;
   }
   else
   {
      subpath_data_length = sentinel - subpath_data_start;
   }

   if( subpath_data_length == 0)
   {
      return;
   }

   mulle_path_log( "DEBUG: In _CGPathRewindLastSubpath, sending %u floats to _CGPathRewindCommands (without CloseSubpath)\n",
                   subpath_data_length);

   // Call our helper function to rewind the commands
   _CGPathRewindCommands( subpath_data_start, subpath_data_length);
   _CGPathUpdateLastLength( path);

   path->_cacheFlags &= ~CGPathCacheWindingValid;  // bbox & length still fine
}

//
// _CGPathReverseLineSegment - Reverse a line segment: A->B becomes B->A
//
void   _CGPathReverseLineSegment( CGPoint *start, CGPoint *end)
{
   CGPoint   temp;

   temp   = *start;
   *start = *end;
   *end   = temp;
}


//
// _CGPathReverseQuadSegment - Reverse a quadratic curve
//
// Original: start->end (via control)
// Reversed: end->start (via control)
// The control point stays geometrically the same, but start/end swap
//
void   _CGPathReverseQuadSegment( CGPoint *start, CGPoint *control, CGPoint *end)
{
   CGPoint   temp;

   // Swap start and end points
   temp   = *start;
   *start = *end;
   *end   = temp;

   // Control point stays the same - it maintains the same geometric relationship
   // to the curve, just now the curve goes in the opposite direction
}

//
// _CGPathReverseBezierSegment - Reverse a cubic Bezier curve
//
// Original: start->end (via cp1, cp2)
// Reversed: end->start (via cp2, cp1)
// Both the endpoints and control points are swapped to maintain geometric correctness
//
void   _CGPathReverseBezierSegment( CGPoint *start, CGPoint *cp1, CGPoint *cp2, CGPoint *end)
{
   CGPoint   temp;

   // Swap start and end points
   temp   = *start;
   *start = *end;
   *end   = temp;

   // Swap control points cp1 and cp2
   temp = *cp1;
   *cp1 = *cp2;
   *cp2 = temp;
}

// Automatically fix winding direction of subpaths according to nanovg rules
void   _CGPathFixWindingDirections( CGPath *path)
{
   int              cmd;
   float           *current;
   CGPathFillStyle  fill_style;
   float           *floats;
   float           *geometry_end;
   unsigned int     geometry_length;
   float           *geometry_start;
#ifdef MULLE_PATH_LOG
   int              has_close_subpath;
   int              subpath_index;
#endif
   int              is_clockwise;
   float           *sentinel;
   int              should_be_clockwise;
   float           *subpath_end;
   unsigned int     count;
   float            area;

   count = _mulle_floatarray_get_count( &path->_floats);
   if( count == 0)
      return;

   floats        = _mulle_floatarray_get_floats( &path->_floats);
   current       = floats;
   sentinel      = &floats[ count];
#ifdef MULLE_PATH_LOG
   subpath_index = 0;
#endif

   mulle_path_log( "DEBUG: Starting CGPathFixWindingDirections with %u floats\n", count);

   while( current < sentinel)
   {
      // Every subpath MUST start with MoveTo (law)
      assert( (int) *current == CGPathMoveCommand);

      //subpath_start = current;
#ifdef MULLE_PATH_LOG
      {
         CGPoint   move_point;

         move_point = CGPointMake( *(current + 1), *(current + 2));

         mulle_path_log( "DEBUG: Found subpath %d starting at index %ld with MoveTo(%.2f, %.2f)\n",
                        subpath_index, (long)(current - floats), move_point.x, move_point.y);
      }
#endif
      // DON'T skip the MoveTo - include it in geometry_start
      geometry_start = current;  // ← Include the MoveTo command

      // Skip MoveTo for continuing the loop
      current += 3;

      // Find the end of this subpath and collect geometry commands
      subpath_end        = sentinel;
      geometry_end       = current;
#ifdef MULLE_PATH_LOG
      has_close_subpath  = 0;
#endif
      fill_style         = CGPathFillStyleSolid; // Default assumption (now CW)
      //found_fill_style   = 0;

      // Scan until next MoveTo or end of path
      while( current < sentinel)
      {
         cmd = (int) *current;

         if( cmd == CGPathMoveCommand)
         {
            // Found next subpath
            subpath_end = current;
            mulle_path_log( "DEBUG: Found end of subpath %d at index %ld (next MoveTo)\n",
                          subpath_index, (long)(current - floats));
            break;
         }

         // Process command within current subpath
         switch( cmd)
         {
         case CGPathLineCommand:
            current += 3;
            geometry_end = current; // Update geometry end
            mulle_path_log( "DEBUG: Subpath %d - LineToPoint(%.2f, %.2f)\n",
                          subpath_index, *(current - 2), *(current - 1));
            break;

         case CGPathQuadCommand:
            current += 5;
            geometry_end = current; // Update geometry end
            mulle_path_log( "DEBUG: Subpath %d - QuadToPoint via (%.2f, %.2f) to (%.2f, %.2f)\n",
                          subpath_index, *(current - 4), *(current - 3),
                          *(current - 2), *(current - 1));
            break;

         case CGPathCircleSegmentCommand:
            current += 5;
            geometry_end = current; // Update geometry end
            mulle_path_log( "DEBUG: Subpath %d - CircleSegment center (%.2f, %.2f) to (%.2f, %.2f)\n",
                          subpath_index, *(current - 4), *(current - 3),
                          *(current - 2), *(current - 1));
            break;

         case CGPathBezierCommand:
            current += 7;
            geometry_end = current; // Update geometry end
            mulle_path_log( "DEBUG: Subpath %d - BezierToPoint via (%.2f, %.2f) and (%.2f, %.2f) to (%.2f, %.2f)\n",
                          subpath_index, *(current - 6), *(current - 5),
                          *(current - 4), *(current - 3),
                          *(current - 2), *(current - 1));
            break;

         case CGPathCloseSubpathCommand:
            current += 1;
#ifdef MULLE_PATH_LOG
            has_close_subpath = 1;
#endif
            mulle_path_log( "DEBUG: Subpath %d - CloseSubpath\n", subpath_index);
            break;

         case CGPathFillStyleCommand:
            fill_style       = (CGPathFillStyle)(int) *(current + 1);
            //found_fill_style = 1;
            current         += 2;
            mulle_path_log( "DEBUG: Subpath %d - FillStyle %d\n",
                          subpath_index, (int)fill_style);
            break;

         default:
            mulle_path_log( "DEBUG: ERROR - Unknown command %d at index %ld\n",
                          cmd, (long)(current - floats));
            goto done;
         }
      }

      if( current >= sentinel)
      {
         mulle_path_log( "DEBUG: Found end of subpath %d at end of path\n", subpath_index);
         subpath_end = sentinel;
      }

      // Calculate geometry length (now includes MoveTo)
      geometry_length = geometry_end - geometry_start;

#ifdef MULLE_PATH_LOG
      mulle_path_log( "DEBUG: Subpath %d has %u geometry floats, fill_style=%d, has_close=%d\n",
                     subpath_index, geometry_length, (int)fill_style, has_close_subpath);
#endif

      // Only process if we have geometry commands
      if( geometry_length > 0)
      {
         // Calculate area with MoveTo included
         area = _CGPathCalculateAreaForCommands( geometry_start, geometry_length);

         mulle_path_log( "DEBUG: Subpath %d geometry area = %.6f\n", subpath_index, area);

         // Skip subpaths with zero or negligible area - they have no meaningful winding direction
         if( fabsf( area) < 1e-6f)
         {
            mulle_path_log( "DEBUG: Subpath %d has zero area - skipping winding direction check\n", subpath_index);
         }
         else
         {
            // Only process non-zero area subpaths
            should_be_clockwise = (fill_style == CGPathFillStyleSolid);
            is_clockwise        = (area >= 0.0f);

            mulle_path_log( "DEBUG: Subpath %d should be clockwise: %d, is clockwise: %d\n",
                           subpath_index, should_be_clockwise, is_clockwise);

            if( should_be_clockwise != is_clockwise)
            {
               mulle_path_log( "DEBUG: Need to rewind subpath %d geometry\n", subpath_index);
               // Skip past MoveTo command + x + y (3 floats) since
               // _CGPathRewindCommands expects data AFTER the MoveTo and
               // reads the MoveTo point via subpath_data_start[-2], [-1]
               _CGPathRewindCommands( geometry_start + 3, geometry_length - 3);
            }
            else
            {
               mulle_path_log( "DEBUG: Subpath %d winding is already correct\n", subpath_index);
            }
         }
      }

      // Move to next subpath
      current = subpath_end;
#ifdef MULLE_PATH_LOG
      subpath_index++;
#endif
   }

done:
   mulle_path_log( "DEBUG: Finished processing %d subpaths\n", subpath_index);
}

