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
 * Check if a path is effectively open (needs virtual closure for fill calculations)
 */
static int   CGPathNeedsVirtualClosure( CGPath *path)
{
   int            cmd;
   float          *commands;
   unsigned int   count;
   unsigned int   i;

   if( ! path)
      return( 0);

   count = _mulle_floatarray_get_count( &path->_floats);
   if( count == 0)
      return( 0);

   commands = _mulle_floatarray_get_floats( &path->_floats);

   // Find the last command
   i = count;
   while( i > 0)
   {
      i--;
      cmd = (int) commands[ i];
      if( cmd == CGPathCloseSubpathCommand)
         return( 0); // Already explicitly closed

      if( cmd == CGPathMoveCommand || cmd == CGPathLineCommand ||
          cmd == CGPathQuadCommand || cmd == CGPathBezierCommand ||
          cmd == CGPathCircleSegmentCommand)
      {
         break; // Found a geometric command, path is open
      }
   }

   return( 1); // Path is open and needs virtual closure
}


/*
 * Get the virtual closing line segment for an open path
 * Returns 1 if a virtual closure is needed, 0 otherwise
 */
static int   CGPathGetVirtualClosure( CGPath *path, CGPoint *startPoint, CGPoint *endPoint)
{
   int            command;
   float          *commands;
   unsigned int   count;
   CGPoint        currentPoint;
   unsigned int   i;

   if( ! CGPathNeedsVirtualClosure( path))
      return( 0);

   count = _mulle_floatarray_get_count( &path->_floats);
   if( count < 3)
      return( 0); // Need at least a move command

   commands = _mulle_floatarray_get_floats( &path->_floats);

   // Find first point (after first move command)
   *startPoint = CGPointMake( commands[ 1], commands[ 2]);

   // Find last point by walking through all commands
   i            = 0;
   currentPoint = *startPoint;

   while( i < count)
   {
      command = (int) commands[ i];

      switch( command)
      {
      case CGPathMoveCommand:
         currentPoint = CGPointMake( commands[ i + 1], commands[ i + 2]);
         i           += 3;
         break;

      case CGPathLineCommand:
         currentPoint = CGPointMake( commands[ i + 1], commands[ i + 2]);
         i           += 3;
         break;

      case CGPathQuadCommand:
         currentPoint = CGPointMake( commands[ i + 3], commands[ i + 4]);
         i           += 5;
         break;

      case CGPathBezierCommand:
         currentPoint = CGPointMake( commands[ i + 5], commands[ i + 6]);
         i           += 7;
         break;

      case CGPathCircleSegmentCommand:
         currentPoint = CGPointMake( commands[ i + 3], commands[ i + 4]);
         i           += 5;
         break;

      default:
         i += 1; // Skip unknown commands
         break;
      }
   }

   *endPoint = currentPoint;

   // Only return 1 if start and end are different
   return( ! CGPointEqualToPoint( *startPoint, *endPoint));
}


/*
 * Calculate winding number including virtual closure for open paths
 */
int   CGPathGetWindingNumberAtPointWithVirtualClosure( CGPath *path, CGPoint point)
{
   CGPoint   virtualEnd;
   CGPoint   virtualStart;
   int       winding;

   winding = CGPathGetWindingNumberAtPoint( path, point);

   // Add contribution from virtual closure if needed
   if( CGPathGetVirtualClosure( path, &virtualStart, &virtualEnd))
   {
      winding += CGPointGetWindingNumberForLine( point, virtualEnd, virtualStart);
   }

   return( winding);
}


/*
 * =============================================================================
 * CGPathGetTopologyAwareNormalAtFraction - TECHNICAL DOCUMENTATION
 * =============================================================================
 *
 * PURPOSE:
 * Corrects geometric normals to account for actual fill topology and winding
 * behavior, ensuring normals point "outward" from filled regions toward empty
 * space regardless of path complexity, holes, or virtual closure.
 *
 * PROBLEM SOLVED:
 * Pure geometric normals (perpendicular to tangent) can point in the "wrong"
 * direction relative to fill behavior:
 * - Clockwise paths: geometric normal might point inward to fill
 * - Counterclockwise paths: geometric normal might point outward from fill
 * - Open paths: virtual closure affects fill topology but not geometric calculation
 * - Nested shapes: holes reverse the expected "outward" direction
 *
 * ALGORITHMIC APPROACH:
 * 1. **Spatial Sampling**: Generate 4 test points around the interpolation position:
 *    - 2 points along the geometric normal direction (±sampleRadius)
 *    - 2 points along the tangent direction (±sampleRadius)
 *
 * 2. **Winding Analysis**: For each test point, calculate winding number using
 *    the complete path INCLUDING virtual closure for open paths. This requires:
 *    - Full path traversal for each test point (4 total traversals)
 *    - Ray-casting intersection tests for every path segment
 *    - Curve sampling (Bezier: 20 samples, Quad: 15, Arc: 20)
 *
 * 3. **Topology Detection**: Compare winding numbers on opposite sides of the
 *    normal to determine fill topology:
 *    - normalSideWinding vs oppositeSideWinding
 *    - Higher absolute winding number indicates "more inside" fill region
 *    - Sign differences indicate boundary transitions
 *
 * 4. **Normal Correction**: Apply non-zero winding rule logic:
 *    - If normal points toward higher winding magnitude → flip normal 180°
 *    - If opposing sides have different signs → use side with lower magnitude
 *    - This ensures normal points from "more filled" toward "less filled"
 *
 * COMPUTATIONAL COMPLEXITY:
 * - Time: O(4 × N × S) where N = path segments, S = samples per curve
 * - For complex paths: 4 full path traversals × up to 20 samples per segment
 * - Typical cost: 100-1000× more expensive than geometric normal calculation
 *
 * COORDINATE SYSTEM INTEGRATION:
 * - Works in screen coordinates (Y increases downward)
 * - Handles mulle-path winding conventions:
 *   * Clockwise geometry → positive winding → solid fill
 *   * Counterclockwise geometry → negative winding → hole fill
 * - Compatible with nanovg non-zero fill rule
 *
 * VIRTUAL CLOSURE HANDLING:
 * - Uses CGPathGetWindingNumberAtPointWithVirtualClosure() for accuracy
 * - Critical for open paths that rely on implicit closure for fill behavior
 * - Ensures consistent normal orientation even when path geometry is incomplete
 *
 * WHEN TO USE:
 * - Path interpolation for UI animations requiring correct "outward" normals
 * - Complex shapes with holes where geometric normals are insufficient
 * - Open paths where virtual closure affects fill semantics
 * - Any case where normal direction must match visual fill behavior
 *
 * PERFORMANCE CONSIDERATIONS:
 * - Cache results when interpolating multiple points on the same path
 * - Consider using pure geometric normals for simple, known-topology paths
 * - Sample radius (2.0f) is tunable but affects accuracy vs performance
 * - Most expensive during curve-heavy path interpolation
 *
 * MATHEMATICAL FOUNDATION:
 * Based on the principle that the "correct" normal direction is the one that
 * points from higher winding number regions toward lower winding number regions,
 * consistent with the non-zero winding rule used for polygon filling.
 *
 * =============================================================================
 */
CARotation   CGPathGetTopologyAwareNormalAtFraction( CGPath *path,
                                                     float fraction,
                                                     CGPoint position,
                                                     CARotation geometricNormal)
{
   CARotation   flippedNormal;
   int          hasWindingVariation;
   int          i;
   float        normalAngle;
   float        normalX;
   float        normalY;
   int          normalSideWinding;
   int          oppositeSideWinding;
   float        sampleRadius;
   int          shouldFlipNormal;
   float        tangentX;
   float        tangentY;
   CGPoint      testPoints[ 4];
   int          windings[ 4];

   if( ! path)
      return( geometricNormal);

   // Use virtual closure-aware winding calculation
   sampleRadius = 2.0f;

   // Create perpendicular vectors from the geometric normal
   normalAngle = CARotationToAngle( geometricNormal);
   normalX     = cosf( normalAngle);
   normalY     = sinf( normalAngle);

   // Tangent is perpendicular to normal (rotate 90 degrees)
   tangentX = -normalY;
   tangentY =  normalX;

   // Sample along normal and tangent directions
   testPoints[ 0] = CGPointMake( position.x + normalX * sampleRadius, position.y + normalY * sampleRadius);
   testPoints[ 1] = CGPointMake( position.x - normalX * sampleRadius, position.y - normalY * sampleRadius);
   testPoints[ 2] = CGPointMake( position.x + tangentX * sampleRadius, position.y + tangentY * sampleRadius);
   testPoints[ 3] = CGPointMake( position.x - tangentX * sampleRadius, position.y - tangentY * sampleRadius);

   // Calculate winding numbers INCLUDING virtual closure
   for( i = 0; i < 4; i++)
   {
      windings[ i] = CGPathGetWindingNumberAtPointWithVirtualClosure( path, testPoints[ i]);
   }

   normalSideWinding   = windings[ 0];
   oppositeSideWinding = windings[ 1];

   // Check if we're in a region affected by virtual closure
   hasWindingVariation = (normalSideWinding != oppositeSideWinding) ||
                         (abs( normalSideWinding) > 0) || (abs( oppositeSideWinding) > 0);

   shouldFlipNormal = 0;

   if( hasWindingVariation)
   {
      // For nanovg non-zero fill rule: flip normal if it points toward higher winding number
      if( abs( normalSideWinding) > abs( oppositeSideWinding))
      {
         shouldFlipNormal = 1;
      }
      // Additional check: if winding numbers have opposite signs, use the side with lower magnitude
      else if( normalSideWinding * oppositeSideWinding < 0)
      {
         shouldFlipNormal = (abs( normalSideWinding) > abs( oppositeSideWinding));
      }
   }

   if( shouldFlipNormal)
   {
      flippedNormal = geometricNormal + 0.5f;
      if( flippedNormal >= 1.0f)
         flippedNormal -= 1.0f;
      return( flippedNormal);
   }

   return( geometricNormal);
}


/*
 * Calculate winding number for a single point against the entire path
 * This is the main function used by the topology-aware normal calculation
 */
int   CGPathGetWindingNumberAtPoint( CGPath *path, CGPoint point)
{
   int            command;
   float          *commands;
   unsigned int   count;
   CGPoint        control1;
   CGPoint        control2;
   CGPoint        controlPoint;
   CGPoint        currentPoint;
   CARotationDirection direction;
   CGFloat        endAngle;
   CGPoint        endPoint;
   unsigned int   i;
   CGFloat        radius;
   CGFloat        startAngle;
   CGPoint        subpathStart;
   int            totalWinding;
   CGFloat        angleDiff;
   CGPoint        centerPoint;

   if( ! path)
      return( 0);

   count        = _mulle_floatarray_get_count( &path->_floats);
   commands     = _mulle_floatarray_get_floats( &path->_floats);

   currentPoint  = CGPointNull;
   i             = 0;
   subpathStart  = CGPointNull;
   totalWinding  = 0;

   while( i < count)
   {
      command = (int) commands[ i];

      switch( command)
      {
      case CGPathMoveCommand:
         currentPoint = CGPointMake( commands[ i + 1], commands[ i + 2]);
         subpathStart = currentPoint;
         i           += 3;
         break;

      case CGPathLineCommand:
         endPoint      = CGPointMake( commands[ i + 1], commands[ i + 2]);
         totalWinding += CGPointGetWindingNumberForLine( point, currentPoint, endPoint);
         currentPoint  = endPoint;
         i            += 3;
         break;

      case CGPathQuadCommand:
         controlPoint  = CGPointMake( commands[ i + 1], commands[ i + 2]);
         endPoint      = CGPointMake( commands[ i + 3], commands[ i + 4]);
         totalWinding += CGPointGetWindingNumberForQuad( point, currentPoint, controlPoint, endPoint);
         currentPoint  = endPoint;
         i            += 5;
         break;

      case CGPathBezierCommand:
         control1      = CGPointMake( commands[ i + 1], commands[ i + 2]);
         control2      = CGPointMake( commands[ i + 3], commands[ i + 4]);
         endPoint      = CGPointMake( commands[ i + 5], commands[ i + 6]);
         totalWinding += CGPointGetWindingNumberForBezier( point, currentPoint, control1, control2, endPoint);
         currentPoint  = endPoint;
         i            += 7;
         break;

      case CGPathCircleSegmentCommand:
         centerPoint = CGPointMake( commands[ i + 1], commands[ i + 2]);
         endPoint    = CGPointMake( commands[ i + 3], commands[ i + 4]);

         // Calculate radius and angles for the arc
         radius     = CGPointDistanceToPoint( currentPoint, centerPoint);
         startAngle = atan2f( currentPoint.y - centerPoint.y, currentPoint.x - centerPoint.x);
         endAngle   = atan2f( endPoint.y - centerPoint.y, endPoint.x - centerPoint.x);

         // Determine direction (shortest path)
         angleDiff = endAngle - startAngle;
         if( angleDiff > M_PI_f)
            angleDiff -= 2.0f * M_PI_f;
         if( angleDiff < -M_PI_f)
            angleDiff += 2.0f * M_PI_f;

         direction = (angleDiff >= 0) ? CARotationDirectionCounterClockWise : CARotationDirectionClockWise;

         totalWinding += CGPointGetWindingNumberForArc( point, centerPoint, radius, startAngle, endAngle, direction);
         currentPoint  = endPoint;
         i            += 5;
         break;

      case CGPathCloseSubpathCommand:
         if( ! CGPointEqualToPoint( currentPoint, subpathStart))
         {
            totalWinding += CGPointGetWindingNumberForLine( point, currentPoint, subpathStart);
         }
         i += 1;
         break;

      case CGPathFillStyleCommand:
         // Skip fill style commands - they don't affect winding calculation
         i += 2;
         break;

      default:
         // Skip unknown commands
         i += 1;
         break;
      }
   }

   return( totalWinding);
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
int   CGPathContainsFillPoint( CGPath *path, CGPoint point)
{
   int   winding;

   if( ! path)
      return( 0);

   // Use virtual closure-aware winding calculation for proper nanovg compatibility
   winding = CGPathGetWindingNumberAtPointWithVirtualClosure( path, point);

   // Apply non-zero winding rule
   return( winding != 0);
}

