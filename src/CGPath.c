//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


void   _CGPathInit( struct CGPath *path, struct mulle_allocator *allocator)
{
   path->_bbox   = CGRectNull;
   path->_length = 0.0;
   _mulle_floatarray_init( &path->_floats, 32, allocator);
}


void   _CGPathInitWithCapacity( struct CGPath *path,
                                unsigned int n,
                                struct mulle_allocator *allocator)
{
   path->_bbox   = CGRectNull;
   path->_length = 0.0;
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
   copy->_bbox = path->_bbox;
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



// Helper function to convert old arc format to new format
static void _CGPathConvertArcToCircleSegment(CGPath *path,
                                             CGPoint center, float radius,
                                             float a0, float a1, int direction)
{
   float total_angle;

   mulle_fprintf(stderr, "DEBUG: _CGPathConvertArcToCircleSegment: center=(%.3f,%.3f), radius=%.3f, a0=%.3f, a1=%.3f, dir=%d\n",
          center.x, center.y, radius, a0, a1, direction);

   // Calculate the actual rotation amount based on direction
   if (direction == CARotationDirectionCounterClockWise) {
      total_angle = a1 - a0;
   } else {
      total_angle = a0 - a1;
   }
   // NO NORMALIZATION! Just use the raw angle difference

   mulle_fprintf(stderr, "DEBUG: total_angle=%.3f (%.1f degrees), abs=%.3f\n",
          total_angle, total_angle * 180.0f / M_PI, fabsf(total_angle));

   // Handle full circle case
   if (fabsf(fabsf(total_angle) - CA_2xPI) < 1e-6f) {
      mulle_fprintf(stderr, "DEBUG: Full circle detected, creating 3 segments\n");

      // Full circle: split into 3 segments of 120° each
      float segment_angle = total_angle / 3.0f;

      for (int i = 1; i <= 3; i++) {
         float current_angle = a0 + i * segment_angle;
         CGPoint segment_end = CGPointMake(center.x + radius * cosf(current_angle),
                                          center.y + radius * sinf(current_angle));
         mulle_fprintf(stderr, "DEBUG: Segment %d: angle=%.3f, end point (%.3f, %.3f)\n",
                i, current_angle, segment_end.x, segment_end.y);
         CGPathAddCircleSegmentToPoint(path, center, segment_end);
      }
      return;
   }

   float abs_total_angle = fabsf(total_angle);

   if (abs_total_angle >= M_PI) {
      // >= 180°: split into multiple segments of ~120° each for better accuracy
      int num_segments = (int)ceilf(abs_total_angle / (2.0f * M_PI / 3.0f)); // ~120° segments
      float segment_angle = total_angle / num_segments;

      mulle_fprintf(stderr, "DEBUG: Creating %d segments (>=180°), segment_angle=%.3f\n",
             num_segments, segment_angle);

      for (int i = 1; i <= num_segments; i++) {
         float current_angle = a0 + i * segment_angle;
         CGPoint segment_end = CGPointMake(center.x + radius * cosf(current_angle),
                                          center.y + radius * sinf(current_angle));
         mulle_fprintf(stderr, "DEBUG: Segment %d: angle=%.3f, end point (%.3f, %.3f)\n",
                i, current_angle, segment_end.x, segment_end.y);
         CGPathAddCircleSegmentToPoint(path, center, segment_end);
      }
   } else {
      mulle_fprintf(stderr, "DEBUG: Creating 1 segment (<180°)\n");

      // < 180°: single segment
      CGPoint end_point = CGPointMake(center.x + radius * cosf(a1),
                                     center.y + radius * sinf(a1));
      CGPathAddCircleSegmentToPoint(path, center, end_point);
   }
}

void  CGPathAddArcToPoint( CGPath *path,
                           CGPoint control1,
                           CGPoint point,
                           CGFloat radius)
{
   if( ! path)
      return;

   // Simple implementation: create an arc with control1 as center
   // This is not the correct tangent arc behavior, but will work for now
   CGPathMoveToPoint( path, CGPointMake(control1.x + radius, control1.y));
   CGPathAddCircleSegmentToPoint( path, control1, point);
}


//
// rotation can be 1.0 for a full circle
// A 0.0 rotation is just not added
//
void   CGPathAddArcWithCenter( CGPath *path,
                               CGPoint point,
                               CGFloat radius,
                               CAAngle a0,
                               CARotation r0) // CW or CCW
{
   if (r0 == 0.0f) {
      CAPolarPoint polar = CAPolarPointMakeWithPoint(point);
      polar = CAPolarPointAddRadius(polar, radius);
      CGPathMoveToPoint(path, CGPointMakeWithPolarPoint(polar));
      return;
   }

   CARotationDirection winding = CARotationGetRotationDirection(r0);
   float radians0 = CAAngleToRadians(a0);
   float radians1 = radians0 + CARotationToRadiansAsRotation(r0);

   // ADD THIS: Move to the starting point of the arc
   CGPoint start_point = CGPointMake(point.x + radius * cosf(radians0),
                                    point.y + radius * sinf(radians0));
   CGPathMoveToPoint(path, start_point);

   _CGPathConvertArcToCircleSegment(path, point, radius, radians0, radians1, winding);
}


void  CGPathAddArcWithCenterAndAngles( CGPath *path,
                                       CGPoint point,
                                       CGFloat radius,
                                       CAAngle a0,
                                       CAAngle a1,
                                       CARotationDirection dir)
{
   CARotation   r0;

   r0 = CAAngleGetRotationTowardsAngle( a0, a1, dir);
   return( CGPathAddArcWithCenter( path, point, radius, a0, r0));
}



//
// we funnel everything through CGPathAddArcWithCenter because that makes
// further checks. And we don't want crap data in our CGPath
//
void  CGPathAddArc( CGPath *path,
                    CGAffineTransform *xform,
                    float cx, float cy,
                    float radius,
                    float radians0, float radians1,
                    CARotationDirection direction)
{
   CARotation   r0, r1;
   CAAngle      a0;
   CARotation   rotation;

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

   return( CGPathAddArcWithCenter( path, CGPointMake( cx, cy), radians0, a0, rotation));
}


CGPath  *CGPathByApplyingTransform( CGPath *path,
                                    CGAffineTransform transform,
                                    struct mulle_allocator *allocator)
{
    float          a0;
    float          a1;
    float          avg_scale;
    CGPoint        center;
    int            cmd;
    CGPoint        cp;
    CGPoint        cp1;
    CGPoint        cp2;
    float          dir;
    CGPoint        end;
    float          *f;
    unsigned int   n;
    CGPath         *new_path;
    CGPoint        pt;
    float          radius;
    float          rotation;
    float          scale_x;
    float          scale_y;
    float          *sentinel;
    int            winding;

    if( ! path)
       return( NULL);

    new_path = CGPathCreateWithCapacity( mulle_floatarray_get_count( &path->_floats),
                                         allocator);
    n        = _mulle_floatarray_get_count( &path->_floats);
    f        = _mulle_floatarray_get_floats( &path->_floats);
    sentinel = &f[n];
    while( f < sentinel)
    {
       cmd  = (int) *f++;

       switch( cmd)
       {
       case CGPathMoveCommand:
          pt  = CGPointMake( *f, *(f+1));
          f  += 2;
          pt  = CGPointApplyAffineTransform( pt, transform);
          CGPathMoveToPoint( new_path, pt);
          break;

       case CGPathLineCommand:
          pt  = CGPointMake( *f, *(f+1));
          f  += 2;
          pt  = CGPointApplyAffineTransform( pt, transform);
          CGPathAddLineToPoint( new_path, pt);
          break;

//       case CGPathArcCommand:
//          center = CGPointMake( *f, *(f+1));
//          radius = *(f+2);
//          a0     = *(f+3);
//          a1     = *(f+4);
//          dir    = *(f+5);
//          f     += 6;
//
//          // Transform center point
//          center    = CGPointApplyAffineTransform( center, transform);
//
//          // For uniform scaling, transform radius
//          // Note: This is a simplification - non-uniform transforms would distort the arc
//          scale_x   = sqrtf( transform.a * transform.a + transform.c * transform.c);
//          scale_y   = sqrtf( transform.b * transform.b + transform.d * transform.d);
//          avg_scale = (scale_x + scale_y) * 0.5f;
//          radius   *= avg_scale;
//
//          // Transform angles for rotation and calculate rotation amount
//          rotation = atan2f( transform.b, transform.a);
//          a0      += rotation;
//
//          // Calculate the rotation amount from the angle difference
//          float angle_diff = a1 - (a0 - rotation); // a1 is the original end angle
//          CARotation r0 = (dir == CARotationDirectionCounterClockWise) ? -angle_diff / CA_2xPI : angle_diff / CA_2xPI;
//
//          CGPathAddArcWithCenter( new_path, center, radius, CARadiansToAngle(a0), r0);
//          break;


       case CGPathQuadCommand:
          cp  = CGPointMake( *f, *(f+1));
          end = CGPointMake( *(f+2), *(f+3));
          f  += 4;

          cp  = CGPointApplyAffineTransform( cp, transform);
          end = CGPointApplyAffineTransform( end, transform);

          CGPathAddQuadToPoint( new_path, cp, end);
          break;

       case CGPathCircleSegmentCommand:
          cp  = CGPointMake( *f, *(f+1));
          end = CGPointMake( *(f+2), *(f+3));
          f  += 4;

          cp  = CGPointApplyAffineTransform( cp, transform);
          end = CGPointApplyAffineTransform( end, transform);

          CGPathAddCircleSegmentToPoint( new_path, cp, end);
          break;


       case CGPathBezierCommand:
          cp1 = CGPointMake( *f, *(f+1));
          cp2 = CGPointMake( *(f+2), *(f+3));
          end = CGPointMake( *(f+4), *(f+5));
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
          CGPathSetSubpathFillStyle( new_path, winding);
          break;
       }
    }

    return( new_path);
}

//
// _CGPathRewindLastSubpath - Reverse winding direction of the last subpath
//
// This function finds the last subpath (starting from the most recent CGPathMoveCommand)
// and reverses its winding direction by modifying the geometry commands.
// This is used when a subpath is marked as a hole to ensure proper normal directions.
//
void _CGPathRewindLastSubpath( CGPath *path)
{
   CGPoint                    center;
   int                        cmd;
   int                        cmd_size;
   CGPoint                    control;
   CGPoint                    cp1;
   CGPoint                    cp2;
   float                     *current;
   CGPoint                    current_point;
   float                      direction;
   CGPoint                    end;
   float                     *f;
   unsigned int               n;
   float                     *original_subpath_start;
   float                      radius;
   float                     *sentinel;
   CGPoint                    start;
   CGPoint                    subpath_start_point;
   float                     *subpath_data_start;
   unsigned int               subpath_data_length;
   struct mulle_floatarray    temp_array;
   float                     *temp_current;
   float                     *temp_storage;
   float                     *write_pos;
   float                      a0;
   float                      a1;

   if( ! path)
   {
      return;
   }

   n                       = _mulle_floatarray_get_count( &path->_floats);
   f                       = _mulle_floatarray_get_floats( &path->_floats);
   sentinel                = &f[ n];
   original_subpath_start  = NULL;
   current                 = f;

   // Find last MoveTo
   while( current < sentinel)
   {
      if( (int) *current == CGPathMoveCommand)
      {
         original_subpath_start = current;
      }

      // Advance by command size
      current++;
      switch( (int) *(current-1))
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
         break;
      }
   }

   if( ! original_subpath_start)
   {
      return;
   }

   // Get the start point of the subpath
   subpath_start_point = CGPointMake( *(original_subpath_start + 1), *(original_subpath_start + 2));

   subpath_data_start  = original_subpath_start + 3;
   subpath_data_length = sentinel - subpath_data_start;

   if( subpath_data_length == 0)
   {
      return;
   }

   // Copy to temp
   _mulle_floatarray_init( &temp_array, subpath_data_length, _CGPathGetAllocator( path));
   temp_storage = _mulle_floatarray_advance( &temp_array, subpath_data_length);
   memcpy( temp_storage, subpath_data_start, subpath_data_length * sizeof( float));

   // Parse temp forward, fill original backward with geometric reversals
   temp_current  = temp_storage;
   write_pos     = subpath_data_start + subpath_data_length;
   current_point = subpath_start_point;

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
         cmd_size = 2;
         write_pos -= cmd_size;
         memcpy( write_pos, temp_current, cmd_size * sizeof( float));
         break;

      case CGPathLineCommand:
         start                   = current_point;
         end                     = CGPointMake( *(temp_current + 1), *(temp_current + 2));

         _CGPathReverseLineSegment( &start, &end);

         cmd_size                = 3;
         write_pos              -= cmd_size;
         *write_pos              = *temp_current;  // command
         *(write_pos + 1)        = end.x;          // reversed endpoint becomes new endpoint
         *(write_pos + 2)        = end.y;

         current_point           = end;
         break;

      case CGPathQuadCommand:
         start                   = current_point;
         control                 = CGPointMake( *(temp_current + 1), *(temp_current + 2));
         end                     = CGPointMake( *(temp_current + 3), *(temp_current + 4));

         _CGPathReverseQuadSegment( &start, &control, &end);

         cmd_size                = 5;
         write_pos              -= cmd_size;
         *write_pos              = *temp_current;      // command
         *(write_pos + 1)        = control.x;          // control point
         *(write_pos + 2)        = control.y;
         *(write_pos + 3)        = end.x;              // reversed endpoint
         *(write_pos + 4)        = end.y;

         current_point           = CGPointMake( *(temp_current + 3), *(temp_current + 4)); // original end
         break;

      case CGPathBezierCommand:
         start                   = current_point;
         cp1                     = CGPointMake( *(temp_current + 1), *(temp_current + 2));
         cp2                     = CGPointMake( *(temp_current + 3), *(temp_current + 4));
         end                     = CGPointMake( *(temp_current + 5), *(temp_current + 6));

         _CGPathReverseBezierSegment( &start, &cp1, &cp2, &end);

         cmd_size                = 7;
         write_pos              -= cmd_size;
         *write_pos              = *temp_current;      // command
         *(write_pos + 1)        = cp1.x;              // reversed control point 1
         *(write_pos + 2)        = cp1.y;
         *(write_pos + 3)        = cp2.x;              // reversed control point 2
         *(write_pos + 4)        = cp2.y;
         *(write_pos + 5)        = end.x;              // reversed endpoint
         *(write_pos + 6)        = end.y;

         current_point           = CGPointMake( *(temp_current + 5), *(temp_current + 6)); // original end
         break;

      case CGPathCircleSegmentCommand:
         {
            CGPoint center_point = CGPointMake( *(temp_current + 1), *(temp_current + 2));
            CGPoint end_point = CGPointMake( *(temp_current + 3), *(temp_current + 4));

            // For circle segments, reversing means the arc goes from end_point back to current_point
            // Original: current_point -> end_point around center_point
            // Reversed: end_point -> current_point around center_point

            cmd_size = 5;  // command + 4 floats (not 7!)
            write_pos -= cmd_size;
            *write_pos = *temp_current;           // command
            *(write_pos + 1) = center_point.x;    // center unchanged
            *(write_pos + 2) = center_point.y;
            *(write_pos + 3) = current_point.x;   // new end point is original start
            *(write_pos + 4) = current_point.y;

            current_point = end_point;  // advance to original end point
         }
         break;

      default:
         goto done;
      }

      temp_current += cmd_size;
   }

done:
   _mulle_floatarray_done( &temp_array);
}

//
// _CGPathReverseLineSegment - Reverse a line segment: A->B becomes B->A
//
void _CGPathReverseLineSegment(CGPoint *start, CGPoint *end)
{
   CGPoint   temp;

   temp  = *start;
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
void _CGPathReverseQuadSegment(CGPoint *start, CGPoint *control, CGPoint *end)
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
void _CGPathReverseBezierSegment(CGPoint *start, CGPoint *cp1, CGPoint *cp2, CGPoint *end)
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

