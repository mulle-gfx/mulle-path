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

         case CGPathArcCommand:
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
 * - For a CCW circle, normals point away from center; for CW circle, normals point toward center
 *
 * FILL CONTEXT AWARENESS:
 * The challenge is that subpaths can be nested (shapes inside holes inside shapes).
 * Each subpath has an explicit winding direction (CCW=solid, CW=hole), but the visual
 * "outward" direction depends on the cumulative fill context.
 *
 * Examples:
 * - Shape 1: CCW circle (solid) -> normals point outward from circle
 * - Shape 2: CW hole inside shape 1 -> creates empty space
 * - Shape 3: CCW shape inside shape 2's hole -> fills part of the hole
 *
 * For Shape 3, even though it's CCW (solid), it's inside a hole, so its normals should
 * point outward from Shape 3 itself, not inward.
 *
 * SOLUTION:
 * Track cumulative fill context like CGPathContainsFillPoint does. Use total_winding
 * to determine if we're in a "net solid" or "net hole" area, then adjust normal direction
 * accordingly.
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
   int             actual_winding;
   unsigned int    n;
   CGVector        base_normal;
   // Fill context tracking variables (similar to CGPathContainsFillPoint)
   int             subpath_winding;
   int             total_winding;
   int             pending_subpath_winding;
   int             has_pending_subpath;
   int             closed;
   int             winding_rule;
   int             net_fill_direction;  // +1 for net solid, -1 for net hole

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

   // Initialize fill context tracking
   subpath_winding         = 0;
   total_winding           = 0;
   pending_subpath_winding = 0;
   has_pending_subpath     = 0;
   closed                  = 0;
   net_fill_direction      = 1;  // Start assuming net solid

   while( f < sentinel)
   {
      cmd = (int) *f++;

      switch( cmd)
      {
      case CGPathMoveCommand:
         // Apply any pending subpath with default winding before starting new subpath
         if( has_pending_subpath)
         {
            // Default to solid area behavior
            total_winding += (pending_subpath_winding != 0) ? 1 : 0;
            has_pending_subpath     = 0;
            pending_subpath_winding = 0;
         }

         // Start new subpath - reset subpath tracking
         closed          = 0;
         subpath_winding = 0;
         current_point.x = *f++;
         current_point.y = *f++;
         subpath_start   = current_point;
         current_winding = CARotationDirectionCounterClockWise;

         // Update net fill direction based on current total winding
         net_fill_direction = (total_winding != 0) ? 1 : -1;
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

            // Calculate normal with fill context awareness
            if( segment_length > 0)
            {
               // Base normal calculation (same as before)
               CGVector base_normal;
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  base_normal = (CGVector) { dy / segment_length, -dx / segment_length};
               }
               else
               {
                  base_normal = (CGVector) { -dy / segment_length, dx / segment_length};
               }

               // Adjust for fill context
               if( net_fill_direction < 0)  // We're in a net hole area
               {
                  result.normal = (CGVector) { -base_normal.dx, -base_normal.dy };
               }
               else
               {
                  result.normal = base_normal;
               }
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = end_point;

         // Update subpath winding for line segment
         subpath_winding += CGPointGetWindingNumberForLine( CGPointMake(0, 0), current_point, end_point);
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
               // Base normal calculation (same as before)

               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  base_normal = (CGVector) { ty / tangent_length, -tx / tangent_length};
               }
               else
               {
                  base_normal = (CGVector) { -ty / tangent_length, tx / tangent_length};
               }

               // Adjust for fill context
               if( net_fill_direction < 0)  // We're in a net hole area
               {
                  result.normal = (CGVector) { -base_normal.dx, -base_normal.dy };
               }
               else
               {
                  result.normal = base_normal;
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

            // Calculate normal with fill context awareness
            if( segment_length > 0)
            {
               // Base normal calculation (same as before)
               CGVector base_normal;
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  base_normal = (CGVector) { dy / segment_length, -dx / segment_length};
               }
               else
               {
                  base_normal = (CGVector) { -dy / segment_length, dx / segment_length};
               }

               // Adjust for fill context
               if( net_fill_direction < 0)  // We're in a net hole area
               {
                  result.normal = (CGVector) { -base_normal.dx, -base_normal.dy };
               }
               else
               {
                  result.normal = base_normal;
               }
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = subpath_start;

         // Close the current subpath - add closing line to subpath winding
         if( ! closed)
         {
            subpath_winding += CGPointGetWindingNumberForLine( CGPointMake(0, 0), current_point, subpath_start);

            // Store the subpath winding but don't add to total yet
            // Wait for winding command to determine the contribution sign
            pending_subpath_winding = subpath_winding;
            has_pending_subpath     = 1;
            closed                  = 1;
         }
         break;

      case CGPathFillStyleCommand:
         winding_rule = (int) *f++;
         current_winding = winding_rule;

         if( has_pending_subpath)
         {
            if( winding_rule == CGPathFillStyleHole)
            {
               total_winding -= (pending_subpath_winding < 0 ? -pending_subpath_winding : pending_subpath_winding);
            }
            else
            {
               total_winding += (pending_subpath_winding < 0 ? -pending_subpath_winding : pending_subpath_winding);
            }
            has_pending_subpath = 0;
            pending_subpath_winding = 0;
         }

         net_fill_direction = (total_winding != 0) ? 1 : -1;
         break;
      }
   }

   // Handle any remaining pending subpath (if no explicit winding command was given)
   if( has_pending_subpath)
   {
      // Default to solid area behavior (consistent with hit testing)
      total_winding += (pending_subpath_winding != 0) ? 1 : 0;
   }

   // Fallback: use last known position with safe normal
   result.position = current_point;
   actual_winding  = _CGPathFindWindingForCurrentSubpath( &f, sentinel, current_winding);

   // Final fill context adjustment
   net_fill_direction = (total_winding != 0) ? 1 : -1;

   if (actual_winding != current_winding)
   {
      result.normal.dx = -result.normal.dx;
      result.normal.dy = -result.normal.dy;
   }

   // Apply final fill context adjustment to fallback normal
   if( net_fill_direction < 0)
   {
      result.normal.dx = -result.normal.dx;
      result.normal.dy = -result.normal.dy;
   }

   return result;
}
