//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"

#include "CGPoint+Distance.h"
#include "CGPoint+WindingNumber.h"


CGPoint   CGPathNearestStrokePoint( CGPathRef path, CGPoint point, CGFloat radiusFuzz)
{
   CGPoint      candidate_point;
   CGPoint      closest_point;
   CGPoint      current_point;
   float        distance;
   float       *f;
   float        min_distance;
   unsigned int n;
   CGPoint      previous_point;
   float       *sentinel;
   CGPoint      subpath_start;

   if( ! path)
      return( CGPointNull);

   closest_point  = CGPointMake( 0.0f, 0.0f);
   current_point  = CGPointMake( 0.0f, 0.0f);
   min_distance   = INFINITY;
   n              = _mulle_floatarray_get_count( &path->_floats);
   f              = _mulle_floatarray_get_floats( &path->_floats);
   previous_point = CGPointMake( 0.0f, 0.0f);
   sentinel       = &f[n];
   subpath_start  = CGPointMake( 0.0f, 0.0f);

   while( f < sentinel)
   {
      switch( (int) *f++)
      {
      case CGPathMoveCommand:
         current_point.x = *f++;
         current_point.y = *f++;
         previous_point  = current_point;
         subpath_start   = current_point;
         break;

      case CGPathLineCommand:
         previous_point = current_point;
         current_point.x = *f++;
         current_point.y = *f++;

         distance = CGPointDistanceToLine( point, previous_point, current_point, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }
         break;

      case CGPathBezierCommand:
      {
         CGPoint   cp1;
         CGPoint   cp2;
         CGPoint   end_point;

         previous_point = current_point;
         cp1.x = *f++;
         cp1.y = *f++;
         cp2.x = *f++;
         cp2.y = *f++;
         end_point.x = *f++;
         end_point.y = *f++;

         distance = CGPointDistanceToBezier( point, previous_point, cp1, cp2, end_point, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }

         current_point = end_point;
         break;
      }

      case CGPathQuadCommand:
      {
         CGPoint   cp;
         CGPoint   end_point;

         previous_point = current_point;
         cp.x = *f++;
         cp.y = *f++;
         end_point.x = *f++;
         end_point.y = *f++;

         distance = CGPointDistanceToQuad( point, previous_point, cp, end_point, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }

         current_point = end_point;
         break;
      }

//     case CGPathArcCommand:
//     {
//        float     a0;
//        float     a1;
//        CGPoint   center;
//        int      dir;
//        float     radius;
//
//        center.x = *f++;
//        center.y = *f++;
//        radius   = *f++;
//        a0       = *f++;
//        a1       = *f++;
//        dir      = (int) *f++;
//
//        distance = CGPointDistanceToArc( point, center, radius, a0, a1, dir, &candidate_point);
//        if( distance < min_distance)
//        {
//           min_distance  = distance;
//           closest_point = candidate_point;
//        }
//
//        // Update current point to end of arc
//        current_point.x = center.x + radius * cosf( a1);
//        current_point.y = center.y + radius * sinf( a1);
//        break;
//     }

      case CGPathCircleSegmentCommand:
      {
         CGPoint center;
         CGPoint end_point;

         // Read center and end point from the path data
         center.x = *f++;
         center.y = *f++;
         end_point.x = *f++;
         end_point.y = *f++;

         // Calculate start and end angles correctly
         float start_angle = atan2f(current_point.y - center.y, current_point.x - center.x);
         float end_angle = atan2f(end_point.y - center.y, end_point.x - center.x);

         // Calculate radius (should be the same from center to both points)
         float dx = current_point.x - center.x;
         float dy = current_point.y - center.y;
         float radius = sqrtf(dx * dx + dy * dy);

         // Direction is determined by the arc's geometry
         // The arc sweeps from current_point to end_point
         // Determine if this is CW or CCW based on angles
         int direction;
         float angle_diff = end_angle - start_angle;

         // Normalize angle difference
         while (angle_diff > M_PI) angle_diff -= 2.0f * M_PI;
         while (angle_diff < -M_PI) angle_diff += 2.0f * M_PI;

         // If angle_diff is positive, we're going CCW; if negative, CW
         direction = (angle_diff >= 0) ? CARotationDirectionCounterClockWise : CARotationDirectionClockWise;

         // Calculate distance to arc
         distance = CGPointDistanceToArc(point, center, radius,
                                     start_angle, end_angle, direction, &candidate_point);

         if(distance < min_distance)
         {
            min_distance = distance;
            closest_point = candidate_point;
         }

         // Update current point to end point
         current_point = end_point;
         break;
      }

      case CGPathFillStyleCommand:
         (void) *f++;
         break;

      case CGPathCloseSubpathCommand:
         distance = CGPointDistanceToLine( point, current_point, subpath_start, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }
         current_point = subpath_start;
         break;
      }
   }

   if( min_distance <= radiusFuzz)
      return( closest_point);
   else
      return( CGPointNull);
}


/*
 * Fill hit testing using non-zero winding rule.
 *
 * IMPORTANT: DO NOT ADD BOUNDARY RULE PARAMETERS OR EPSILON LOGIC!
 *
 * Previous attempts to add "boundary exclusion" modes failed because:
 * 1. Geometric complexity: Points on edges create ambiguous cases that require
 *    complex epsilon handling across all curve types (lines, quads, beziers, arcs)
 * 2. Implementation complexity: Each curve type needs different sampling strategies
 *    combined with epsilon logic, creating maintenance nightmares
 * 3. API confusion: Users don't understand when to use include vs exclude modes
 * 4. Performance cost: Adding epsilon checks to every winding calculation
 * 5. Numerical instability: Epsilon values are context-dependent and fragile
 *
 * The current implementation uses the standard computer graphics approach:
 * - Points exactly on boundaries are considered "inside" (inclusive behavior)
 * - This matches SVG, Canvas, and most graphics libraries
 * - Simple, predictable, and numerically stable
 *
 * If you need boundary exclusion, implement it at a higher level by:
 * 1. First checking if point is near boundary using CGPathNearestStrokePoint()
 * 2. Then calling this function only for non-boundary points
 */
int   CGPathContainsFillPoint(CGPath *path, CGPoint point)
{
   int            closed;
   CGPoint        current_point;
   float          *f;
   unsigned int   n;
   CGPoint        previous_point;
   float          *sentinel;
   CGPoint        subpath_start;
   int            subpath_winding;
   int            total_winding;
   int            winding_rule;
   int            arc_winding;
   int            inside_shape;
   int            pending_subpath_winding;  // Store winding of closed subpath waiting for winding command
   int            has_pending_subpath;
   float          a0, a1, dir, radius;
   CGPoint        center;
   CGPoint        cp1, cp2;
   CGPoint        cp, end_point;


   if( ! path)
      return( 0);

   // here we ensure that what is a fill is wound counter clockwise and
   // holes are clockwise, we do it like nanovg does it, our are calculation
   // is not tesselated like nanovg so in edge cases some areas can be different
   // on nanovg, but for hittesting it should be ok 
   CGPathFixWindingDirectionsIfNeeded( path);

   closed                  = 0;
   current_point           = CGPointMake( 0.0f, 0.0f);
   n                       = _mulle_floatarray_get_count( &path->_floats);
   f                       = _mulle_floatarray_get_floats( &path->_floats);
   previous_point          = CGPointMake( 0.0f, 0.0f);
   sentinel                = &f[n];
   subpath_start           = CGPointMake( 0.0f, 0.0f);
   subpath_winding         = 0;
   total_winding           = 0;
   pending_subpath_winding = 0;
   has_pending_subpath     = 0;

   while( f < sentinel)
   {
      switch( (int) *f++)
      {
      case CGPathMoveCommand:
         // Apply any pending subpath with default winding before starting new subpath
         if( has_pending_subpath)
         {
            // Default to solid area behavior (same logic as CCW winding command)
            inside_shape = (pending_subpath_winding != 0);
            if( inside_shape)
            {
               total_winding += 1;  // Default to solid contribution
            }
            has_pending_subpath     = 0;
            pending_subpath_winding = 0;
         }

         // Start new subpath - reset everything
         closed          = 0;
         subpath_winding = 0;
         current_point.x = *f++;
         current_point.y = *f++;
         previous_point  = current_point;
         subpath_start   = current_point;
         break;

      case CGPathLineCommand:
         previous_point = current_point;
         current_point.x = *f++;
         current_point.y = *f++;

         // Choose line segment function based on boundary rule
         subpath_winding += CGPointGetWindingNumberForLine( point, previous_point, current_point);
         break;

      case CGPathBezierCommand:
         previous_point = current_point;
         cp1.x = *f++; cp1.y = *f++;
         cp2.x = *f++; cp2.y = *f++;
         end_point.x = *f++; end_point.y = *f++;

         // Accumulate in subpath_winding
         subpath_winding += CGPointGetWindingNumberForBezier( point, previous_point, cp1, cp2, end_point);
         current_point = end_point;
         break;

      case CGPathQuadCommand:
         previous_point = current_point;
         cp.x           = *f++;
         cp.y           = *f++;
         end_point.x    = *f++;
         end_point.y = *f++;

         // Accumulate in subpath_winding
         subpath_winding += CGPointGetWindingNumberForQuad( point, previous_point, cp, end_point);
         current_point = end_point;
         break;

      case CGPathCircleSegmentCommand:
      {
         CGPoint center;
         CGPoint end_point;

         // Read center and end point from the path data
         center.x = *f++;
         center.y = *f++;
         end_point.x = *f++;
         end_point.y = *f++;

         // Calculate radius as distance from center to current point
         float dx = current_point.x - center.x;
         float dy = current_point.y - center.y;
         float radius = sqrtf(dx * dx + dy * dy);

         // Calculate angles
         float start_angle = atan2f(current_point.y - center.y, current_point.x - center.x);
         float end_angle = atan2f(end_point.y - center.y, end_point.x - center.x);

         // Determine direction from cross product
         float cross = (current_point.x - center.x) * (end_point.y - center.y) -
                       (current_point.y - center.y) * (end_point.x - center.x);
         int direction = (cross < 0) ? CARotationDirectionClockWise :
                                   CARotationDirectionCounterClockWise;

         // Get winding number contribution
         arc_winding = CGPointGetWindingNumberForArc(point, center, radius,
                                                   start_angle, end_angle, direction);
         subpath_winding += arc_winding;

         // Update current point to the end point
         current_point = end_point;
         break;
      }

      case CGPathFillStyleCommand:
         winding_rule = (int) *f++;

         if( has_pending_subpath)
         {
            // Use raw winding magnitude, apply sign based on rule
            if( winding_rule == CGPathFillStyleHole)
            {
               total_winding -= (pending_subpath_winding < 0 ? -pending_subpath_winding : pending_subpath_winding);  // Hole contribution
            }
            else // CARotationDirectionClockWise (CGPathFillStyleSolid)
            {
               total_winding += (pending_subpath_winding < 0 ? -pending_subpath_winding : pending_subpath_winding);  // Solid contribution
            }

            has_pending_subpath     = 0;
            pending_subpath_winding = 0;
         }
         break;

      case CGPathCloseSubpathCommand:
         // Close the current subpath
         if( ! closed)
         {
            // Add closing line to subpath winding
            subpath_winding += CGPointGetWindingNumberForLine( point, current_point, subpath_start);

            // Store the subpath winding but don't add to total yet
            // Wait for winding command to determine the contribution sign
            pending_subpath_winding = subpath_winding;
            has_pending_subpath     = 1;

            current_point = subpath_start;
            closed        = 1;
         }
         break;
      }
   }

   // Handle any remaining pending subpath (if no explicit winding command was given)
   if( has_pending_subpath)
   {
      // Default to solid area behavior (consistent with explicit CCW)
      inside_shape = (pending_subpath_winding != 0);
      if( inside_shape)
      {
         total_winding += 1;
      }
   }

   // Apply non-zero winding rule (NanoVG compatibility)
   return( total_winding != 0);
}
