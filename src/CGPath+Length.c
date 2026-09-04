//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


float   _CGPathBezierLength( CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, int depth)
{
   float        chord_dx;
   float        chord_dy;
   float        chord_length;
   float        control_length;
   float        dx;
   float        dy;
   CGPoint      q0;
   CGPoint      q1;
   CGPoint      q2;
   CGPoint      q3;
   CGPoint      r0;
   CGPoint      r1;
   CGPoint      r2;
   CGPoint      r3;

   if( depth > 8)
   {
      // Fallback to chord length at max recursion
      dx = p3.x - p0.x;
      dy = p3.y - p0.y;
      return( sqrtf( dx * dx + dy * dy));
   }

   // Calculate chord length and control polygon length
   chord_dx       = p3.x - p0.x;
   chord_dy       = p3.y - p0.y;
   chord_length   = sqrtf( chord_dx * chord_dx + chord_dy * chord_dy);

   control_length = 0.0f;

   dx              = p1.x - p0.x;
   dy              = p1.y - p0.y;
   control_length += sqrtf( dx * dx + dy * dy);
   dx              = p2.x - p1.x;
   dy              = p2.y - p1.y;
   control_length += sqrtf( dx * dx + dy * dy);
   dx              = p3.x - p2.x;
   dy              = p3.y - p2.y;
   control_length += sqrtf( dx * dx + dy * dy);

   // If the difference is small enough, use average
   if( fabsf( control_length - chord_length) < 0.5f)
   {
      return( (control_length + chord_length) * 0.5f);
   }

   // Subdivide the curve

   // Left half
   q0.x = p0.x;
   q0.y = p0.y;
   q1.x = (p0.x + p1.x) * 0.5f;
   q1.y = (p0.y + p1.y) * 0.5f;
   q2.x = (p0.x + 2.0f * p1.x + p2.x) * 0.25f;
   q2.y = (p0.y + 2.0f * p1.y + p2.y) * 0.25f;
   q3.x = (p0.x + 3.0f * p1.x + 3.0f * p2.x + p3.x) * 0.125f;
   q3.y = (p0.y + 3.0f * p1.y + 3.0f * p2.y + p3.y) * 0.125f;

   // Right half
   r0   = q3;
   r1.x = (p1.x + 2.0f * p2.x + p3.x) * 0.25f;
   r1.y = (p1.y + 2.0f * p2.y + p3.y) * 0.25f;
   r2.x = (p2.x + p3.x) * 0.5f;
   r2.y = (p2.y + p3.y) * 0.5f;
   r3.x = p3.x;
   r3.y = p3.y;

   return( _CGPathBezierLength( q0, q1, q2, q3, depth + 1) +
            _CGPathBezierLength( r0, r1, r2, r3, depth + 1));
}


float   _CGPathQuadLength( CGPoint p0, CGPoint p1, CGPoint p2, int depth)
{
   float        chord_dx;
   float        chord_dy;
   float        chord_length;
   float        control_length;
   float        dx1;
   float        dx2;
   float        dy1;
   float        dy2;
   CGPoint      q0;
   CGPoint      q1;
   CGPoint      q2;
   CGPoint      r0;
   CGPoint      r1;
   CGPoint      r2;

   if( depth > 8)
   {
      // Fallback to chord length at max recursion
      dx1 = p2.x - p0.x;
      dy1 = p2.y - p0.y;
      return( sqrtf( dx1 * dx1 + dy1 * dy1));
   }

   // Calculate chord length and control polygon length
   chord_dx       = p2.x - p0.x;
   chord_dy       = p2.y - p0.y;
   chord_length   = sqrtf( chord_dx * chord_dx + chord_dy * chord_dy);

   dx1            = p1.x - p0.x;
   dy1            = p1.y - p0.y;
   dx2            = p2.x - p1.x;
   dy2            = p2.y - p1.y;
   control_length = sqrtf( dx1 * dx1 + dy1 * dy1) + sqrtf( dx2 * dx2 + dy2 * dy2);

   // If the difference is small enough, use average
   if( fabsf( control_length - chord_length) < 0.5f)
   {
      return( (control_length + chord_length) * 0.5f);
   }

   // Subdivide the curve

   // Left half
   q0   = p0;
   q1.x = (p0.x + p1.x) * 0.5f;
   q1.y = (p0.y + p1.y) * 0.5f;
   q2.x = (p0.x + 2.0f * p1.x + p2.x) * 0.25f;
   q2.y = (p0.y + 2.0f * p1.y + p2.y) * 0.25f;

   // Right half
   r0   = q2;
   r1.x = (p1.x + p2.x) * 0.5f;
   r1.y = (p1.y + p2.y) * 0.5f;
   r2   = p2;

   return( _CGPathQuadLength( q0, q1, q2, depth + 1) +
            _CGPathQuadLength( r0, r1, r2, depth + 1));
}


CGFloat   _CGPathComputeLength( CGPathRef path)
{
   unsigned int    n;
   float          *f;
   float          *sentinel;
   CGFloat         length;
   CGPoint         current_point;
   CGPoint         subpath_start;
   CGPoint         point;
   CGPoint         cp1;
   CGPoint         cp2;
   float           dx;
   float           dy;

   length        = 0.0f;
   current_point = CGPointMake( 0, 0);
   subpath_start = CGPointMake( 0, 0);
   n             = _mulle_floatarray_get_count( &path->_floats);
   f             = _mulle_floatarray_get_floats( &path->_floats);
   sentinel      = &f[ n];

   while( f < sentinel)
   {
      switch( (int) *f++)
      {
      case CGPathMoveCommand:
         current_point.x = *f++;
         current_point.y = *f++;
         subpath_start   = current_point;
         break;

      case CGPathLineCommand:
         point.x = *f++;
         point.y = *f++;
         dx      = point.x - current_point.x;
         dy      = point.y - current_point.y;
         length += sqrtf( dx * dx + dy * dy);
         current_point = point;
         break;

      case CGPathBezierCommand:
         cp1.x   = *f++;
         cp1.y   = *f++;
         cp2.x   = *f++;
         cp2.y   = *f++;
         point.x = *f++;
         point.y = *f++;
         length += _CGPathBezierLength( current_point, cp1, cp2, point, 0);
         current_point = point;
         break;

      case CGPathQuadCommand:
         cp1.x   = *f++;
         cp1.y   = *f++;
         point.x = *f++;
         point.y = *f++;
         length += _CGPathQuadLength( current_point, cp1, point, 0);
         current_point = point;
         break;

      case CGPathCircleSegmentCommand:
      {
         CGPoint   center_point;
         CGPoint   end_point;
         float     radius;
         float     dx_start;
         float     dy_start;
         float     a0;
         float     a1;
         float     angle_diff;

         // Read center and end point directly from storage
         center_point.x = *f++;
         center_point.y = *f++;
         end_point.x    = *f++;
         end_point.y    = *f++;

         // Calculate radius from center to current point
         dx_start = current_point.x - center_point.x;
         dy_start = current_point.y - center_point.y;
         radius   = sqrtf( dx_start * dx_start + dy_start * dy_start);

         // Calculate arc length using start and end angles
         a0 = atan2f( current_point.y - center_point.y, current_point.x - center_point.x);
         a1 = atan2f( end_point.y - center_point.y, end_point.x - center_point.x);

         // Calculate angle difference - always take shorter arc (<180°)
         angle_diff = a1 - a0;
         if( angle_diff > M_PI)
            angle_diff -= 2.0f * M_PI;
         else if( angle_diff < -M_PI)
            angle_diff += 2.0f * M_PI;

         length += radius * fabsf( angle_diff);
         current_point = end_point;
         break;
      }

      case CGPathCloseSubpathCommand:
         dx = subpath_start.x - current_point.x;
         dy = subpath_start.y - current_point.y;
         length += sqrtf( dx * dx + dy * dy);
         current_point = subpath_start;
         break;

      case CGPathFillStyleCommand:
         (void) *f++; // skip winding value
         break;
      }
   }

   return( length);
}
