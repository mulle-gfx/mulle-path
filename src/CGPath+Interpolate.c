//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


static float _CGPathBezierLength(CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, int depth)
{
    if (depth > 8) {
        // Fallback to chord length at max recursion
        float dx = p3.x - p0.x;
        float dy = p3.y - p0.y;
        return sqrtf(dx * dx + dy * dy);
    }

    // Calculate chord length and control polygon length
    float chord_dx = p3.x - p0.x;
    float chord_dy = p3.y - p0.y;
    float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

    float control_length = 0.0f;
    float dx, dy;

    dx = p1.x - p0.x; dy = p1.y - p0.y;
    control_length += sqrtf(dx * dx + dy * dy);
    dx = p2.x - p1.x; dy = p2.y - p1.y;
    control_length += sqrtf(dx * dx + dy * dy);
    dx = p3.x - p2.x; dy = p3.y - p2.y;
    control_length += sqrtf(dx * dx + dy * dy);

    // If the difference is small enough, use average
    if (fabsf(control_length - chord_length) < 0.5f) {
        return (control_length + chord_length) * 0.5f;
    }

    // Subdivide the curve
    CGPoint q0, q1, q2, q3, r0, r1, r2, r3;

    // Left half
    q0.x = p0.x;
    q0.y = p0.y;
    q1.x = (p0.x + p1.x) * 0.5f;
    q1.y = (p0.y + p1.y) * 0.5f;
    q2.x = (p0.x + 2*p1.x + p2.x) * 0.25f;
    q2.y = (p0.y + 2*p1.y + p2.y) * 0.25f;
    q3.x = (p0.x + 3*p1.x + 3*p2.x + p3.x) * 0.125f;
    q3.y = (p0.y + 3*p1.y + 3*p2.y + p3.y) * 0.125f;

    // Right half
    r0 = q3;
    r1.x = (p1.x + 2*p2.x + p3.x) * 0.25f;
    r1.y = (p1.y + 2*p2.y + p3.y) * 0.25f;
    r2.x = (p2.x + p3.x) * 0.5f;
    r2.y = (p2.y + p3.y) * 0.5f;
    r3.x = p3.x;
    r3.y = p3.y;

    return _CGPathBezierLength(q0, q1, q2, q3, depth + 1) +
           _CGPathBezierLength(r0, r1, r2, r3, depth + 1);
}

static float _CGPathQuadLength(CGPoint p0, CGPoint p1, CGPoint p2, int depth)
{
    if (depth > 8) {
        // Fallback to chord length at max recursion
        float dx = p2.x - p0.x;
        float dy = p2.y - p0.y;
        return sqrtf(dx * dx + dy * dy);
    }

    // Calculate chord length and control polygon length
    float chord_dx = p2.x - p0.x;
    float chord_dy = p2.y - p0.y;
    float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

    float dx1 = p1.x - p0.x, dy1 = p1.y - p0.y;
    float dx2 = p2.x - p1.x, dy2 = p2.y - p1.y;
    float control_length = sqrtf(dx1 * dx1 + dy1 * dy1) + sqrtf(dx2 * dx2 + dy2 * dy2);

    // If the difference is small enough, use average
    if (fabsf(control_length - chord_length) < 0.5f) {
        return (control_length + chord_length) * 0.5f;
    }

    // Subdivide the curve
    CGPoint q0, q1, q2, r0, r1, r2;

    // Left half
    q0 = p0;
    q1.x = (p0.x + p1.x) * 0.5f;
    q1.y = (p0.y + p1.y) * 0.5f;
    q2.x = (p0.x + 2*p1.x + p2.x) * 0.25f;
    q2.y = (p0.y + 2*p1.y + p2.y) * 0.25f;

    // Right half
    r0 = q2;
    r1.x = (p1.x + p2.x) * 0.5f;
    r1.y = (p1.y + p2.y) * 0.5f;
    r2 = p2;

    return _CGPathQuadLength(q0, q1, q2, depth + 1) +
           _CGPathQuadLength(r0, r1, r2, depth + 1);
}

static int _CGPathFindWindingForCurrentSubpath(float **f, float *sentinel, int default_winding)
{
   float   *current;
   int      cmd;
   int      winding;

   current = *f;

   while (current < sentinel)
   {
      cmd = (int)*current++;

      if (cmd == CGPathCloseSubpathCommand)
      {
         if (current < sentinel && (int)*current == CGPathFillStyleCommand)
         {
            current++;
            winding = (int)*current++;
            *f = current;
            return winding;
         }
         else
         {
            *f = current;
            return default_winding;
         }
      }
      else
      {
         switch (cmd)
         {
            case CGPathMoveCommand:
               current += 2;
               break;
            case CGPathLineCommand:
               current += 2;
               break;
            case CGPathQuadCommand:
               current += 4;
               break;
            case CGPathBezierCommand:
               current += 6;
               break;
            case CGPathArcCommand:
               current += 6;
               break;
            case CGPathFillStyleCommand:
               current += 1;
               break;
            default:
               return default_winding;
         }
      }
   }

   return default_winding;
}

CAPose   CGPathGetPoseAtFraction( CGPath *path, float fraction)
{
   CAPose          result;
   CGPoint         cp;
   CGPoint         cp1;
   CGPoint         cp2;
   CGPoint         center;
   CGPoint         current_point;
   CGPoint         end;
   CGPoint         end_point;
   CGPoint         subpath_start;
   float          *f;
   float          *sentinel;
   float           a0;
   float           a1;
   float           accumulated_length;
   float           angle;
   float           angle_diff;
   float           dir;
   float           dx;
   float           dy;
   float           radius;
   float           segment_length;
   float           t;
   float           t2;
   float           t3;
   float           tangent_length;
   float           target_distance;
   float           total_length;
   float           tx;
   float           ty;
   float           u;
   float           u2;
   float           u3;
   int             cmd;
   int             current_winding;
   int             actual_winding;
   unsigned int    n;

   if( ! path)
      return( CAPoseZero);

   assert( fraction >= 0.0f && fraction <= 1.0f);

   // Set safe default normal once
   result.normal = (CGVector) { 0.0f, -1.0f };

   // Get total length and calculate target distance
   total_length       = CGPathGetLength( path);
   target_distance    = fraction * total_length;
   n                  = _mulle_floatarray_get_count( &path->_floats);
   f                  = _mulle_floatarray_get_floats( &path->_floats);
   sentinel           = &f[ n];
   current_point      = CGPointZero;
   subpath_start      = CGPointZero;
   accumulated_length = 0.0f;
   current_winding    = CARotationDirectionCounterClockWise;

   while( f < sentinel)
   {
      cmd = (int) *f++;

      switch( cmd)
      {
      case CGPathMoveCommand:
         current_point.x  = *f++;
         current_point.y  = *f++;
         subpath_start   = current_point;
         current_winding = CARotationDirectionCounterClockWise;
         break;

      case CGPathLineCommand:
         end_point.x     = *f++;
         end_point.y     = *f++;
         dx              = end_point.x - current_point.x;
         dy              = end_point.y - current_point.y;
         segment_length  = sqrtf( dx * dx + dy * dy);

         if( accumulated_length + segment_length >= target_distance)
         {
            t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            result.position = CGPointMake( current_point.x + t * dx,
                                         current_point.y + t * dy);

            // Only override default normal if we have valid geometry
            if( segment_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  result.normal = (CGVector) { dy / segment_length, -dx / segment_length};
               }
               else
               {
                  result.normal = (CGVector) { -dy / segment_length, dx / segment_length};
               }
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = end_point;
         break;

      case CGPathArcCommand:
         center.x   = *f++;
         center.y   = *f++;
         radius     = *f++;
         a0         = *f++;
         a1         = *f++;
         dir        = *f++;
         angle_diff = a1 - a0;

         (void) dir;
         segment_length = radius * fabsf( angle_diff);
         if( accumulated_length + segment_length >= target_distance)
         {
            t     = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            angle = a0 + t * angle_diff;

            float cos_val = cosf(angle);
            float sin_val = sinf(angle);
            float final_x = center.x + radius * cos_val;
            float final_y = center.y + radius * sin_val;

            result.position = CGPointMake(final_x, final_y);
            // Only override default normal if we have valid geometry
            if( segment_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  result.normal = (CGVector) { cosf( angle), sinf( angle)};
               }
               else
               {
                  result.normal = (CGVector) { -cosf( angle), -sinf( angle)};
               }
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point.x    = center.x + radius * cosf( a1);
         current_point.y    = center.y + radius * sinf( a1);
         break;

      case CGPathQuadCommand:
         cp.x          = *f++;
         cp.y          = *f++;
         end.x         = *f++;
         end.y         = *f++;
         segment_length = _CGPathQuadLength( current_point, cp, end, 0);

         if( accumulated_length + segment_length >= target_distance)
         {
            t  = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            u  = 1.0f - t;
            result.position = CGPointMake( u * u * current_point.x + 2 * u * t * cp.x + t * t * end.x,
                                         u * u * current_point.y + 2 * u * t * cp.y + t * t * end.y);

            // Calculate tangent and only override default normal if valid
            tx = 2 * u * (cp.x - current_point.x) + 2 * t * (end.x - cp.x);
            ty = 2 * u * (cp.y - current_point.y) + 2 * t * (end.y - cp.y);
            tangent_length = sqrtf( tx * tx + ty * ty);

            if( tangent_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  result.normal = (CGVector) { ty / tangent_length, -tx / tangent_length};
               }
               else
               {
                  result.normal = (CGVector) { -ty / tangent_length, tx / tangent_length};
               }
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = end;
         break;

      case CGPathBezierCommand:
         cp1.x          = *f++;
         cp1.y          = *f++;
         cp2.x          = *f++;
         cp2.y          = *f++;
         end.x          = *f++;
         end.y          = *f++;
         segment_length = _CGPathBezierLength( current_point, cp1, cp2, end, 0);

         if( accumulated_length + segment_length >= target_distance)
         {
            t   = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            u   = 1.0f - t;
            u2  = u * u;
            u3  = u2 * u;
            t2  = t * t;
            t3  = t2 * t;
            result.position = CGPointMake( u3 * current_point.x + 3 * u2 * t * cp1.x + 3 * u * t2 * cp2.x + t3 * end.x,
                                           u3 * current_point.y + 3 * u2 * t * cp1.y + 3 * u * t2 * cp2.y + t3 * end.y);

            // Calculate tangent and only override default normal if valid
            tx = 3 * u2 * (cp1.x - current_point.x) + 6 * u * t * (cp2.x - cp1.x) + 3 * t2 * (end.x - cp2.x);
            ty = 3 * u2 * (cp1.y - current_point.y) + 6 * u * t * (cp2.y - cp1.y) + 3 * t2 * (end.y - cp2.y);
            tangent_length = sqrtf( tx * tx + ty * ty);

            if( tangent_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  result.normal = (CGVector) { ty / tangent_length, -tx / tangent_length};
               }
               else
               {
                  result.normal = (CGVector) { -ty / tangent_length, tx / tangent_length};
               }
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = end;
         break;

      case CGPathCloseSubpathCommand:
         dx             = subpath_start.x - current_point.x;
         dy             = subpath_start.y - current_point.y;
         segment_length = sqrtf( dx * dx + dy * dy);

         if( accumulated_length + segment_length >= target_distance)
         {
            t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            result.position = CGPointMake( current_point.x + t * dx,
                                         current_point.y + t * dy);

            // Only override default normal if we have valid geometry
            if( segment_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  result.normal = (CGVector) { dy / segment_length, -dx / segment_length};
               }
               else
               {
                  result.normal = (CGVector) { -dy / segment_length, dx / segment_length};
               }
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = subpath_start;
         break;

      case CGPathFillStyleCommand:
         current_winding = (int) *f++;
         break;
      }
   }

   // Fallback: use last known position (from moveto or last segment) with safe normal
   result.position = current_point;

   actual_winding = _CGPathFindWindingForCurrentSubpath(&f, sentinel, current_winding);

   if (actual_winding != current_winding)
   {
      result.normal.dx = -result.normal.dx;
      result.normal.dy = -result.normal.dy;
   }

   return result;
}
