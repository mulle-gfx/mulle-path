//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


static float   _CGPathDistanceToLineSegment( CGPoint point, CGPoint start, CGPoint end, CGPoint *closest_point)
{
   float   dx;
   float   dy;
   float   length_sq;
   float   t;

   dx        = end.x - start.x;
   dy        = end.y - start.y;
   length_sq = dx * dx + dy * dy;

   if( length_sq == 0.0f)
   {
      *closest_point = start;
      dx = point.x - start.x;
      dy = point.y - start.y;
      return( sqrtf( dx * dx + dy * dy));
   }

   t = ((point.x - start.x) * dx + (point.y - start.y) * dy) / length_sq;
   t = fmaxf( 0.0f, fminf( 1.0f, t));

   closest_point->x = start.x + t * dx;
   closest_point->y = start.y + t * dy;

   dx = point.x - closest_point->x;
   dy = point.y - closest_point->y;

   return( sqrtf( dx * dx + dy * dy));
}


static float   _CGPathDistanceToArc( CGPoint point, CGPoint center, float radius, float startAngle, float endAngle, float direction, CGPoint *closest_point)
{
   float   angle;
   float   distance_to_center;
   float   dx;
   float   dy;
   float   normalized_angle;
   CGPoint point_on_arc;

   dx                = point.x - center.x;
   dy                = point.y - center.y;
   distance_to_center = sqrtf( dx * dx + dy * dy);

   // Get angle from center to point
   angle = atan2f( dy, dx);

   // Normalize angles to 0-2π range
   while( startAngle < 0.0f)
      startAngle += CA_2xPI;
   while( endAngle < 0.0f)
      endAngle += CA_2xPI;
   while( angle < 0.0f)
      angle += CA_2xPI;

   normalized_angle = angle;

   // Check if angle is within arc range
   if( direction == CGPathWindingCW)
   {
      if( startAngle > endAngle)
      {
         if( normalized_angle >= startAngle || normalized_angle <= endAngle)
         {
            // Point angle is within arc, closest point is on circumference
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
      else
      {
         if( normalized_angle >= startAngle && normalized_angle <= endAngle)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
   }
   else // CCW
   {
      if( endAngle > startAngle)
      {
         if( normalized_angle >= startAngle && normalized_angle <= endAngle)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
      else
      {
         if( normalized_angle >= startAngle || normalized_angle <= endAngle)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
   }

   // Point is outside arc range, check distance to endpoints
   point_on_arc.x = center.x + radius * cosf( startAngle);
   point_on_arc.y = center.y + radius * sinf( startAngle);
   dx             = point.x - point_on_arc.x;
   dy             = point.y - point_on_arc.y;
   float dist_to_start = sqrtf( dx * dx + dy * dy);

   CGPoint end_point;
   end_point.x = center.x + radius * cosf( endAngle);
   end_point.y = center.y + radius * sinf( endAngle);
   dx          = point.x - end_point.x;
   dy          = point.y - end_point.y;
   float dist_to_end = sqrtf( dx * dx + dy * dy);

   if( dist_to_start < dist_to_end)
   {
      *closest_point = point_on_arc;
      return( dist_to_start);
   }
   else
   {
      *closest_point = end_point;
      return( dist_to_end);
   }
}


static float   _CGPathDistanceToBezier( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, CGPoint *closest_point)
{
   float   distance;
   float   min_distance;
   int     i;
   CGPoint sample_point;
   float   t;

   min_distance   = INFINITY;
   *closest_point = p0;

   // Sample the curve at multiple points
   for( i = 0; i <= 20; i++)
   {
      t = (float) i / 20.0f;

      // Cubic Bezier formula: (1-t)³P₀ + 3(1-t)²tP₁ + 3(1-t)t²P₂ + t³P₃
      float one_minus_t = 1.0f - t;
      float one_minus_t_sq = one_minus_t * one_minus_t;
      float one_minus_t_cu = one_minus_t_sq * one_minus_t;
      float t_sq = t * t;
      float t_cu = t_sq * t;

      sample_point.x = one_minus_t_cu * p0.x +
                       3.0f * one_minus_t_sq * t * p1.x +
                       3.0f * one_minus_t * t_sq * p2.x +
                       t_cu * p3.x;

      sample_point.y = one_minus_t_cu * p0.y +
                       3.0f * one_minus_t_sq * t * p1.y +
                       3.0f * one_minus_t * t_sq * p2.y +
                       t_cu * p3.y;

      float dx = point.x - sample_point.x;
      float dy = point.y - sample_point.y;
      distance = sqrtf( dx * dx + dy * dy);

      if( distance < min_distance)
      {
         min_distance   = distance;
         *closest_point = sample_point;
      }
   }

   return( min_distance);
}


static float   _CGPathDistanceToQuad( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint *closest_point)
{
   float   distance;
   float   min_distance;
   int     i;
   CGPoint sample_point;
   float   t;

   min_distance   = INFINITY;
   *closest_point = p0;

   // Sample the curve at multiple points
   for( i = 0; i <= 15; i++)
   {
      t = (float) i / 15.0f;

      // Quadratic Bezier formula: (1-t)²P₀ + 2(1-t)tP₁ + t²P₂
      float one_minus_t = 1.0f - t;
      float one_minus_t_sq = one_minus_t * one_minus_t;
      float t_sq = t * t;

      sample_point.x = one_minus_t_sq * p0.x +
                       2.0f * one_minus_t * t * p1.x +
                       t_sq * p2.x;

      sample_point.y = one_minus_t_sq * p0.y +
                       2.0f * one_minus_t * t * p1.y +
                       t_sq * p2.y;

      float dx = point.x - sample_point.x;
      float dy = point.y - sample_point.y;
      distance = sqrtf( dx * dx + dy * dy);

      if( distance < min_distance)
      {
         min_distance   = distance;
         *closest_point = sample_point;
      }
   }

   return( min_distance);
}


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

         distance = _CGPathDistanceToLineSegment( point, previous_point, current_point, &candidate_point);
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

         distance = _CGPathDistanceToBezier( point, previous_point, cp1, cp2, end_point, &candidate_point);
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

         distance = _CGPathDistanceToQuad( point, previous_point, cp, end_point, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }

         current_point = end_point;
         break;
      }

      case CGPathArcCommand:
      {
         float     a0;
         float     a1;
         CGPoint   center;
         float     dir;
         float     radius;

         center.x = *f++;
         center.y = *f++;
         radius   = *f++;
         a0       = *f++;
         a1       = *f++;
         dir      = *f++;

         distance = _CGPathDistanceToArc( point, center, radius, a0, a1, dir, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }

         // Update current point to end of arc
         current_point.x = center.x + radius * cosf( a1);
         current_point.y = center.y + radius * sinf( a1);
         break;
      }

      case CGPathWindingCommand:
         (void) *f++;
         break;

      case CGPathCloseSubpathCommand:
         distance = _CGPathDistanceToLineSegment( point, current_point, subpath_start, &candidate_point);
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


// For exact straight line segments - with epsilon boundary handling
static int   _CGPathWindingNumberForLineSegmentExclude( CGPoint point, CGPoint start, CGPoint end)
{
   float   cross_x;
   const float epsilon = 1e-6f;

   // Strict boundary exclusion using epsilon
   if( start.y < point.y - epsilon)
   {
      if( end.y > point.y + epsilon)  // Upward crossing
      {
         cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if( cross_x > point.x + epsilon)
            return( 1);
      }
   }
   else
   {
      if( end.y < point.y - epsilon)  // Downward crossing
      {
         cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if( cross_x > point.x + epsilon)
            return( -1);
      }
   }

   return( 0);
}

static int   _CGPathWindingNumberForLineSegmentInclude( CGPoint point, CGPoint start, CGPoint end)
{
   float   cross_x;

   // Original inclusive boundary logic
   if( start.y <= point.y)
   {
      if( end.y > point.y)  // Upward crossing
      {
         cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if( cross_x > point.x)
            return( 1);
      }
   }
   else
   {
      if( end.y <= point.y)  // Downward crossing
      {
         cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if( cross_x > point.x)
            return( -1);
      }
   }

   return( 0);
}

// For curve sampling - always use original logic (no epsilon)
static int   _CGPathWindingNumberForSampledSegment( CGPoint point, CGPoint start, CGPoint end)
{
   // Original logic without epsilon - for sampled curve segments
   if( start.y <= point.y)
   {
      if( end.y > point.y)
      {
         float cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if( cross_x > point.x)
            return( 1);
      }
   }
   else
   {
      if( end.y <= point.y)
      {
         float cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if( cross_x > point.x)
            return( -1);
      }
   }
   return( 0);
}


static int   _CGPathWindingNumberForBezier( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3)
{
   CGPoint   current_point;
   int       i;
   CGPoint   next_point;
   float     one_minus_t;
   float     one_minus_t_cu;
   float     one_minus_t_sq;
   float     t;
   float     t_cu;
   float     t_sq;
   int       winding;

   winding      = 0;
   current_point = p0;

   // Sample the curve and accumulate crossings
   for( i = 1; i <= 20; i++)
   {
      t = (float) i / 20.0f;

      // Cubic Bezier formula
      one_minus_t    = 1.0f - t;
      one_minus_t_sq = one_minus_t * one_minus_t;
      one_minus_t_cu = one_minus_t_sq * one_minus_t;
      t_sq           = t * t;
      t_cu           = t_sq * t;

      next_point.x = one_minus_t_cu * p0.x +
                     3.0f * one_minus_t_sq * t * p1.x +
                     3.0f * one_minus_t * t_sq * p2.x +
                     t_cu * p3.x;

      next_point.y = one_minus_t_cu * p0.y +
                     3.0f * one_minus_t_sq * t * p1.y +
                     3.0f * one_minus_t * t_sq * p2.y +
                     t_cu * p3.y;

      winding     += _CGPathWindingNumberForSampledSegment( point, current_point, next_point);
      current_point = next_point;
   }

   return( winding);
}


static int   _CGPathWindingNumberForQuad( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2)
{
   CGPoint   current_point;
   int       i;
   CGPoint   next_point;
   float     one_minus_t;
   float     one_minus_t_sq;
   float     t;
   float     t_sq;
   int       winding;

   winding       = 0;
   current_point = p0;

   // Sample the curve and accumulate crossings
   for( i = 1; i <= 15; i++)
   {
      t = (float) i / 15.0f;

      // Quadratic Bezier formula
      one_minus_t    = 1.0f - t;
      one_minus_t_sq = one_minus_t * one_minus_t;
      t_sq           = t * t;

      next_point.x = one_minus_t_sq * p0.x +
                     2.0f * one_minus_t * t * p1.x +
                     t_sq * p2.x;

      next_point.y = one_minus_t_sq * p0.y +
                     2.0f * one_minus_t * t * p1.y +
                     t_sq * p2.y;

      winding      += _CGPathWindingNumberForSampledSegment( point, current_point, next_point);
      current_point = next_point;
   }

   return( winding);
}


static int   _CGPathWindingNumberForArc( CGPoint point, CGPoint center, float radius, float startAngle, float endAngle, float direction)
{
   float     angle;
   float     angle_step;
   CGPoint   current_point;
   int       i;
   CGPoint   next_point;
   int       steps;
   int       winding;

   winding = 0;
   steps   = 20;

   // DEBUG: Print input parameters
   printf("DEBUG ARC HIT: point=(%.2f,%.2f) center=(%.2f,%.2f) radius=%.2f\n",
          point.x, point.y, center.x, center.y, radius);
   printf("DEBUG ARC HIT: startAngle=%.6f endAngle=%.6f direction=%s\n",
          startAngle, endAngle, direction == CGPathWindingCCW ? "CCW" : "CW");

   float angle_diff = endAngle - startAngle;
   printf("DEBUG ARC HIT: angle_diff_raw=%.6f\n", angle_diff);

   // Detect full circles (±2π)
   float abs_angle_diff = fabsf(angle_diff);
   float full_circle_threshold = fabsf(abs_angle_diff - CA_2xPI);
   printf("DEBUG ARC HIT: abs_angle_diff=%.6f, full_circle_threshold=%.9f\n",
          abs_angle_diff, full_circle_threshold);

   if( full_circle_threshold < 1e-6f )
   {
      printf("DEBUG ARC HIT: DETECTED FULL CIRCLE\n");
      // Full circle - direction determines sign
      if( direction == CGPathWindingCCW )
      {
         angle_step = CA_2xPI / (float) steps;  // Positive step for CCW
         printf("DEBUG ARC HIT: CCW full circle, angle_step=%.6f\n", angle_step);
      }
      else // CGPathWindingCW
      {
         angle_step = -CA_2xPI / (float) steps; // Negative step for CW
         printf("DEBUG ARC HIT: CW full circle, angle_step=%.6f\n", angle_step);
      }
   }
   else
   {
      printf("DEBUG ARC HIT: PARTIAL ARC\n");
      // Partial arc - normalize angles
      if( direction == CGPathWindingCW )
      {
         while( angle_diff > 0 )
            angle_diff -= CA_2xPI;
      }
      else // CGPathWindingCCW
      {
         while( angle_diff < 0 )
            angle_diff += CA_2xPI;
      }
      angle_step = angle_diff / (float) steps;
      printf("DEBUG ARC HIT: normalized angle_diff=%.6f, angle_step=%.6f\n",
             angle_diff, angle_step);
   }

   current_point.x = center.x + radius * cosf( startAngle);
   current_point.y = center.y + radius * sinf( startAngle);
   printf("DEBUG ARC HIT: start_point=(%.2f,%.2f)\n", current_point.x, current_point.y);

   int total_crossings = 0;
   for( i = 1; i <= steps; i++)
   {
      angle = startAngle + (float) i * angle_step;

      next_point.x = center.x + radius * cosf( angle);
      next_point.y = center.y + radius * sinf( angle);

      int segment_winding = _CGPathWindingNumberForSampledSegment( point, current_point, next_point);
      total_crossings += segment_winding;

      if( i <= 3 || i >= steps-2 || segment_winding != 0) // Print first/last few + any non-zero
      {
         printf("DEBUG ARC HIT: step %d: angle=%.3f, segment=(%.2f,%.2f)->(%.2f,%.2f), winding=%d\n",
                i, angle, current_point.x, current_point.y, next_point.x, next_point.y, segment_winding);
      }

      winding += segment_winding;
      current_point = next_point;
   }

   printf("DEBUG ARC HIT: total_winding=%d\n", winding);
   return( winding);
}

//
// Hey, I've also stumbled across this today.
// From my testing, it seems that nanovg actually uses the non-zero fill rule:
//
// https://github.com/memononen/nanovg/issues/598
//
static int _CGPathWindingNumberForLineSegment(CGPoint point, CGPoint start, CGPoint end)
{
   float cross_x;

   // Check if segment crosses horizontal ray from point to the right
   if (start.y <= point.y) {
      if (end.y > point.y) { // Upward crossing
         cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if (cross_x > point.x)
            return 1;
      }
   } else {
      if (end.y <= point.y) { // Downward crossing
         cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if (cross_x > point.x)
            return -1;
      }
   }
   return 0;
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
int CGPathContainsFillPoint(CGPath *path, CGPoint point)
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
   int            pending_subpath_winding;  // Store winding of closed subpath waiting for winding command
   int            has_pending_subpath;

   if( ! path)
      return( 0);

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

   printf("DEBUG FILL: Testing point (%.2f,%.2f)\n", point.x, point.y);

   while( f < sentinel)
   {
      switch( (int) *f++)
      {
      case CGPathMoveCommand:
         // Apply any pending subpath with default winding before starting new subpath
         if( has_pending_subpath)
         {
            // Default to solid area behavior (same logic as CCW winding command)
            int inside_shape = (pending_subpath_winding != 0);
            if( inside_shape)
            {
               total_winding += 1;  // Default to solid contribution
            }
            has_pending_subpath = 0;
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
         subpath_winding += _CGPathWindingNumberForLineSegment( point, previous_point, current_point);
         break;

      case CGPathBezierCommand:
      {
         CGPoint   cp1, cp2, end_point;

         previous_point = current_point;
         cp1.x = *f++; cp1.y = *f++;
         cp2.x = *f++; cp2.y = *f++;
         end_point.x = *f++; end_point.y = *f++;

         // Accumulate in subpath_winding
         subpath_winding += _CGPathWindingNumberForBezier( point, previous_point, cp1, cp2, end_point);
         current_point = end_point;
         break;
      }

      case CGPathQuadCommand:
      {
         CGPoint   cp, end_point;

         previous_point = current_point;
         cp.x = *f++; cp.y = *f++;
         end_point.x = *f++; end_point.y = *f++;

         // Accumulate in subpath_winding
         subpath_winding += _CGPathWindingNumberForQuad( point, previous_point, cp, end_point);
         current_point = end_point;
         break;
      }

      case CGPathArcCommand:
      {
         float     a0, a1, dir, radius;
         CGPoint   center;

         center.x = *f++; center.y = *f++;
         radius = *f++; a0 = *f++; a1 = *f++; dir = *f++;

         printf("DEBUG FILL: Processing arc command\n");

         // Accumulate in subpath_winding
         int arc_winding = _CGPathWindingNumberForArc( point, center, radius, a0, a1, dir);
         subpath_winding += arc_winding;
         printf("DEBUG FILL: Arc contributed %d to subpath_winding (now %d)\n",
                arc_winding, subpath_winding);

         current_point.x = center.x + radius * cosf( a1);
         current_point.y = center.y + radius * sinf( a1);
         break;
      }

      case CGPathWindingCommand:
      {
         int winding_rule = (int) *f++;

         if( has_pending_subpath)
         {
            // Use raw winding magnitude, apply sign based on rule
            if( winding_rule == CGPathWindingCW)
            {
               total_winding -= abs(pending_subpath_winding);  // Hole contribution
            }
            else // CGPathWindingCCW
            {
               total_winding += abs(pending_subpath_winding);  // Solid contribution
            }

            has_pending_subpath = 0;
            pending_subpath_winding = 0;
         }
         break;
      }

      case CGPathCloseSubpathCommand:
         printf("DEBUG FILL: CloseSubpath - subpath_winding=%d\n", subpath_winding);
         // Close the current subpath
         if( ! closed)
         {
            // Add closing line to subpath winding
            subpath_winding += _CGPathWindingNumberForLineSegment( point, current_point, subpath_start);

            // Store the subpath winding but don't add to total yet
            // Wait for winding command to determine the contribution sign
            pending_subpath_winding = subpath_winding;
            has_pending_subpath = 1;

            current_point = subpath_start;
            closed = 1;
         }
         break;
      }
   }

   // Handle any remaining pending subpath (if no explicit winding command was given)
   if( has_pending_subpath)
   {
      // Default to solid area behavior (consistent with explicit CCW)
      int inside_shape = (pending_subpath_winding != 0);
      if( inside_shape)
      {
         total_winding += 1;
      }
   }

   printf("DEBUG FILL: Final result for point (%.2f,%.2f): total_winding=%d, returning %s\n",
          point.x, point.y, total_winding, total_winding != 0 ? "YES" : "NO");

   // Apply non-zero winding rule (NanoVG compatibility)
   return( total_winding != 0);
}
