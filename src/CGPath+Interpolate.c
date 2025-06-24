//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"

#include "CGPoint+WindingNumber.h"


extern float   _CGPathBezierLength(CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, int depth);
extern float   _CGPathQuadLength(CGPoint p0, CGPoint p1, CGPoint p2, int depth);

int _CGPathFindWindingForCurrentSubpath(float **f, float *sentinel, int default_winding)
{
   int cmd;
   float *current;
   int winding;

   current = *f;

   while( current < sentinel)
   {
      cmd = (int)*current++;

      if( cmd == CGPathCloseSubpathCommand)
      {
         if( current < sentinel && (int)*current == CGPathFillStyleCommand)
         {
            current++;
            winding = (int)*current++;
            *f      = current;
            return( winding);
         }
         else
         {
            *f = current;
            return( default_winding);
         }
      }
      else
      {
         switch( cmd)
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

         case CGPathCircleSegmentCommand:
            current += 6;
            break;

         case CGPathFillStyleCommand:
            current += 1;
            break;

         default:
            return( default_winding);
         }
      }
   }

   return( default_winding);
}


/*
 * CGPathGetPoseAtFraction - Get position and outward-pointing normal at a fraction along the path
 *
 * COORDINATE SYSTEM:
 * - Screen coordinates: Y increases downward (opposite of math coordinates)
 * - Normals point "outward" from filled areas toward empty space
 *
 * SIMPLIFIED APPROACH (POST-REWINDING):
 * Since we now rewind hole geometry to CW direction at path creation time:
 * - CGPathFillStyleSolid subpaths: CCW geometry -> normals point outward from fill
 * - CGPathFillStyleHole subpaths: CW geometry (rewound) -> normals point inward toward hole center
 *
 * This eliminates the need for complex fill context tracking!
 */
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
   current_winding    = CARotationDirectionCounterClockWise;  // Default to CCW

   while( f < sentinel)
   {
      cmd = (int) *f++;

      switch( cmd)
      {
      case CGPathMoveCommand:
         current_point.x = *f++;
         current_point.y = *f++;
         subpath_start   = current_point;
         current_winding = CARotationDirectionCounterClockWise;  // Reset to default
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

            // Simple geometric normal calculation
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

//      case CGPathArcCommand:
//         center.x   = *f++;
//         center.y   = *f++;
//         radius     = *f++;
//         a0         = *f++;
//         a1         = *f++;
//         dir        = *f++;
//
//         angle_diff = a1 - a0;
//         segment_length = radius * fabsf( angle_diff);
//
//         if( accumulated_length + segment_length >= target_distance)
//         {
//            t     = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
//            angle = a0 + t * angle_diff;
//
//            float cos_val = cosf(angle);
//            float sin_val = sinf(angle);
//            float final_x = center.x + radius * cos_val;
//            float final_y = center.y + radius * sin_val;
//
//            result.position = CGPointMake(final_x, final_y);
//
//            // Simple geometric normal calculation for arcs
//            if( segment_length > 0)
//            {
//               if( current_winding == CARotationDirectionCounterClockWise)
//               {
//                  result.normal = (CGVector) { cosf( angle), sinf( angle)};
//               }
//               else
//               {
//                  result.normal = (CGVector) { -cosf( angle), -sinf( angle)};
//               }
//            }
//            return( result);
//         }
//
//         accumulated_length += segment_length;
//         current_point.x    = center.x + radius * cosf( a1);
//         current_point.y    = center.y + radius * sinf( a1);
//         break;

      case CGPathCircleSegmentCommand:
         {
            CGPoint end_point;
            float direction;

            end_point.x = *f++;
            end_point.y = *f++;
            radius      = *f++;
            direction   = *f++;

            // Calculate chord length between current_point and end_point
            float chord_dx = end_point.x - current_point.x;
            float chord_dy = end_point.y - current_point.y;
            float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

            if(chord_length > 0.0f && chord_length <= 2.0f * radius)
            {
               // Calculate the center of the circle
               CGPoint mid_point = CGPointMake((current_point.x + end_point.x) / 2.0f,
                                              (current_point.y + end_point.y) / 2.0f);

               // Distance from chord midpoint to circle center
               float h = sqrtf(radius * radius - (chord_length * chord_length) / 4.0f);

               // Unit vector perpendicular to chord
               float perp_x = -chord_dy / chord_length;
               float perp_y = chord_dx / chord_length;

               // Apply direction (CW vs CCW determines which side of chord)
               if(direction == CARotationDirectionClockWise) {
                  perp_x = -perp_x;
                  perp_y = -perp_y;
               }

               center.x = mid_point.x + h * perp_x;
               center.y = mid_point.y + h * perp_y;

               // Calculate start and end angles
               a0 = atan2f(current_point.y - center.y, current_point.x - center.x);
               a1 = atan2f(end_point.y - center.y, end_point.x - center.x);

               // Calculate angle difference respecting direction
               angle_diff = a1 - a0;
               if(direction == CARotationDirectionCounterClockWise && angle_diff < 0) {
                  angle_diff += 2.0f * M_PI;
               } else if(direction == CARotationDirectionClockWise && angle_diff > 0) {
                  angle_diff -= 2.0f * M_PI;
               }

               segment_length = radius * fabsf(angle_diff);

               if(accumulated_length + segment_length >= target_distance)
               {
                  t     = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
                  angle = a0 + t * angle_diff;

                  float cos_val = cosf(angle);
                  float sin_val = sinf(angle);
                  result.position = CGPointMake(center.x + radius * cos_val,
                                               center.y + radius * sin_val);

                  // Calculate normal - points radially outward from center
                  if(current_winding == CARotationDirectionCounterClockWise)
                  {
                     result.normal = (CGVector) { cos_val, sin_val };
                  }
                  else
                  {
                     result.normal = (CGVector) { -cos_val, -sin_val };
                  }
                  return result;
               }

               accumulated_length += segment_length;
            }
            else
            {
               // Degenerate case: treat as straight line
               segment_length = chord_length;

               if(accumulated_length + segment_length >= target_distance)
               {
                  t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
                  result.position = CGPointMake(current_point.x + t * chord_dx,
                                               current_point.y + t * chord_dy);

                  // Line normal
                  if(segment_length > 0)
                  {
                     if(current_winding == CARotationDirectionCounterClockWise)
                     {
                        result.normal = (CGVector) { chord_dy / segment_length, -chord_dx / segment_length };
                     }
                     else
                     {
                        result.normal = (CGVector) { -chord_dy / segment_length, chord_dx / segment_length };
                     }
                  }
                  return result;
               }

               accumulated_length += segment_length;
            }

            current_point = end_point;
            break;
         }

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

            // Calculate tangent and normal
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

            // Calculate tangent and normal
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

            // Simple geometric normal calculation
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
         // This just tells us what the original intent was, but geometry is already rewound
         // Skip the value but don't change current_winding since geometry is already correct
         f++; // Skip the winding rule value
         break;
      }
   }

   // Fallback: use last known position with safe normal
   result.position = current_point;
   return result;
}
