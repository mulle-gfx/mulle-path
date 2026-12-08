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

#include "CGPoint+Distance.h"
#include "CGPoint+WindingNumber.h"


CGPoint   CGPathNearestStrokePoint( CGPathRef path, CGPoint point, CGFloat strokeWidth)
{
   CGPoint      candidate_point;
   CGPoint      closest_point;
   CGPoint      current_point;
   float        distance;
   float       *f;
   float        min_distance;
   unsigned int n;
   float       *sentinel;
   CGPoint      subpath_start;

   if( ! path)
      return( CGPointNull);

   closest_point  = CGPointMake( 0.0f, 0.0f);
   current_point  = CGPointMake( 0.0f, 0.0f);
   min_distance   = INFINITY;
   n              = _mulle_floatarray_get_count( &path->_floats);
   f              = _mulle_floatarray_get_floats( &path->_floats);
   sentinel       = &f[n];
   subpath_start  = CGPointMake( 0.0f, 0.0f);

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
      {
         CGPoint   start;
         CGPoint   end_point;

         start       = current_point;
         end_point.x = *f++;
         end_point.y = *f++;

         distance = CGPointDistanceToLine( point, start, end_point, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }
         current_point = end_point;
         break;
      }

      case CGPathBezierCommand:
      {
         CGPoint   start;
         CGPoint   cp1;
         CGPoint   cp2;
         CGPoint   end_point;

         start  = current_point;
         cp1.x  = *f++;
         cp1.y  = *f++;
         cp2.x  = *f++;
         cp2.y  = *f++;
         end_point.x = *f++;
         end_point.y = *f++;

         distance = CGPointDistanceToBezier( point, start, cp1, cp2, end_point, &candidate_point);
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
         CGPoint   start;
         CGPoint   cp;
         CGPoint   end_point;

         start  = current_point;
         cp.x   = *f++;
         cp.y   = *f++;
         end_point.x = *f++;
         end_point.y = *f++;

         distance = CGPointDistanceToQuad( point, start, cp, end_point, &candidate_point);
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
          CGPoint   center;
          CGPoint   end_point;
          float     start_angle;
          float     end_angle;
          float     dx;
          float     dy;
          float     radius;
          float     angle_diff;
          int       direction;

          // Read center and end point from the path data
          center.x = *f++;
          center.y = *f++;
          end_point.x    = *f++;
          end_point.y    = *f++;

          // Calculate start and end angles correctly
          start_angle = atan2f( current_point.y - center.y, current_point.x - center.x);
          end_angle   = atan2f( end_point.y - center.y, end_point.x - center.x);

          // Calculate radius
          dx     = current_point.x - center.x;
          dy     = current_point.y - center.y;
          radius = sqrtf( dx * dx + dy * dy);

          // Determine direction from angle difference
          angle_diff = end_angle - start_angle;
          while( angle_diff > M_PI)
             angle_diff -= 2.0f * M_PI;
          while( angle_diff < -M_PI)
             angle_diff += 2.0f * M_PI;

          direction = (angle_diff >= 0) ? CARotationDirectionCounterClockWise : CARotationDirectionClockWise;

          distance = CGPointDistanceToArc( point, center, radius,
                                           start_angle, end_angle, direction, &candidate_point);

          if( distance < min_distance)
          {
             min_distance  = distance;
             closest_point = candidate_point;
          }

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

      default:
         return( CGPointNull);
      }
   }

   // strokeWidth is the full width of the stroke, so the tolerance is
   // half of it on either side of the center line
   if( min_distance <= strokeWidth * 0.5f)
      return( closest_point);
   else
      return( CGPointNull);
}


/*
 * Get the virtual closing line segment for an open path.
 * Returns 1 if a virtual closure is needed, 0 otherwise.
 * A single traversal determines both whether the path is open and
 * what the closure endpoints are.
 */
static int   CGPathGetVirtualClosure( CGPath *path, CGPoint *startPoint, CGPoint *endPoint)
{
   int            command;
   float          *commands;
   unsigned int   count;
   CGPoint        currentPoint;
   CGPoint        subpathStart;
   unsigned int   i;
   int            lastCmd;

   if( ! path)
      return( 0);

   count = _mulle_floatarray_get_count( &path->_floats);
   if( count < 3)
      return( 0);

   commands = _mulle_floatarray_get_floats( &path->_floats);

   currentPoint = CGPointZero;
   subpathStart = CGPointZero;

   // Walk through all commands to find last point and last command
   i       = 0;
   lastCmd = -1;

   while( i < count)
   {
      command = (int) commands[ i];
      lastCmd = command;

      switch( command)
      {
      case CGPathMoveCommand:
         currentPoint = CGPointMake( commands[ i + 1], commands[ i + 2]);
         subpathStart = currentPoint;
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

      case CGPathCloseSubpathCommand:
         i += 1;
         break;

      case CGPathFillStyleCommand:
         i += 2;
         break;

      default:
         i += 1;
         break;
      }
   }

   // Path is already closed — no virtual closure needed
   if( lastCmd == CGPathCloseSubpathCommand || lastCmd == CGPathFillStyleCommand)
      return( 0);

   // the closure connects the end of the path to the start of the *last*
   // subpath, not to the start of the path
   *startPoint = subpathStart;
   *endPoint   = currentPoint;

   // Only need closure if start and end are different
   return( ! CGPointEqualToPoint( subpathStart, currentPoint));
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
 * Correct a geometric normal so it points "outward" from the filled region.
 *
 * Samples winding numbers on both sides of the path at the given position.
 * If the normal side has a higher absolute winding number than the opposite
 * side, the normal is flipped 180°.  Uses the non-zero fill rule.
 *
 * The sample radius scales with the path's bounding box diagonal (1%).
 * Virtual closure is included for open paths.
 */
CARotation   CGPathGetTopologyAwareNormalAtFraction( CGPath *path,
                                                     float fraction,
                                                     CGPoint position,
                                                     CARotation geometricNormal)
{
   CARotation   flippedNormal;
   float        normalAngle;
   float        normalX;
   float        normalY;
   int          normalSideWinding;
   int          oppositeSideWinding;
   float        sampleRadius;
   int          shouldFlipNormal;
   CGPoint      testPoints[ 2];

   if( ! path)
      return( geometricNormal);

   // Sample distance in world units. This is a compromise:
   // too small and we sample inside stroke width; too large and we
   // sample outside tiny paths entirely. Ideally this would scale
   // with local path curvature or bounding box, but 2.0 works for
   // the typical coordinate ranges in this project (1..200 units).
   sampleRadius = 2.0f;

   // Create perpendicular vectors from the geometric normal
   normalAngle = CARotationToAngle( geometricNormal);
   normalX     = cosf( normalAngle);
   normalY     = sinf( normalAngle);

   // Sample along normal direction (both sides of the path)
   testPoints[ 0] = CGPointMake( position.x + normalX * sampleRadius, position.y + normalY * sampleRadius);
   testPoints[ 1] = CGPointMake( position.x - normalX * sampleRadius, position.y - normalY * sampleRadius);

   // Calculate winding numbers INCLUDING virtual closure
   normalSideWinding   = CGPathGetWindingNumberAtPointWithVirtualClosure( path, testPoints[ 0]);
   oppositeSideWinding = CGPathGetWindingNumberAtPointWithVirtualClosure( path, testPoints[ 1]);

   shouldFlipNormal = 0;

   // For non-zero fill rule: flip normal if it points toward higher winding number
   if( abs( normalSideWinding) > abs( oppositeSideWinding))
   {
      shouldFlipNormal = 1;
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

   currentPoint  = CGPointZero;
   i             = 0;
   subpathStart  = CGPointZero;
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

