//
//  CGPoint+WindingNumber.c
//  mulle-path
//
//  Copyright (c) 2025 Nat! - Mulle kybernetiK.
//  All rights reserved.
//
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

/*
 * =============================================================================
 * WINDING NUMBERS AND FILL RULES - TECHNICAL REFERENCE
 * =============================================================================
 *
 * PURPOSE:
 * This file implements winding number calculations for point-in-polygon testing
 * using the ray casting algorithm. It supports the non-zero winding rule used
 * by mulle-path and nanovg for complex polygon filling with holes.
 *
 * FUNDAMENTAL CONCEPTS:
 *
 * ## What is a Winding Number?
 * The winding number is an integer that measures how many times a polygon winds
 * around a given point. It's calculated by casting a ray from the point to
 * infinity and counting edge crossings:
 * - Each upward crossing (edge goes from below to above the ray) adds +1
 * - Each downward crossing (edge goes from above to below the ray) subtracts -1
 * - The final sum is the winding number
 *
 * ## Coordinate System Impact:
 * mulle-path uses SCREEN COORDINATES (Y increases downward), which affects
 * the relationship between geometric winding direction and fill behavior:
 *
 * GEOMETRIC WINDING vs FILL BEHAVIOR:
 * - Clockwise geometric winding    → Positive winding number → SOLID FILL
 * - CounterClockwise geometric winding → Negative winding number → HOLE FILL
 *
 * ## Fill Style Mappings:
 *
 * enum CGPathFillStyle {
 *    CGPathFillStyleSolid = CARotationDirectionClockWise,       // +1 winding
 *    CGPathFillStyleHole  = CARotationDirectionCounterClockWise // -1 winding
 * };
 *
 *
 * ## Non-Zero Winding Rule:
 * A point is considered INSIDE the filled region if its total winding number
 * is NON-ZERO after considering all subpaths:
 * - Solid subpaths contribute positive winding numbers
 * - Hole subpaths contribute negative winding numbers
 * - Final winding number ≠ 0 → point is INSIDE (filled)
 * - Final winding number = 0 → point is OUTSIDE (not filled)
 *
 * PRACTICAL EXAMPLE - SQUARE WITH CIRCULAR HOLE:
 *
 * // Create outer square (clockwise = solid fill)
 * CGPathMoveToPoint(path, CGPointMake(0, 0));     // Start top-left
 * CGPathAddLineToPoint(path, CGPointMake(10, 0)); // → top-right
 * CGPathAddLineToPoint(path, CGPointMake(10, 10));// ↓ bottom-right
 * CGPathAddLineToPoint(path, CGPointMake(0, 10)); // ← bottom-left
 * CGPathCloseSubpath(path);                       // ↑ back to start
 * // Winding: Clockwise → +1 for points inside square
 *
 * // Create inner circle (counterclockwise = hole)
 * CGPathMoveToPoint(path, CGPointMake(8, 5));     // Start right side
 * CGPathAddArcWithCenter(path,
 *                       CGPointMake(5, 5),        // center
 *                       3.0f,                     // radius
 *                       CARadiansToAngle(0),      // start angle 0°
 *                       0.5);                     // +180° (CCW)
 * CGPathCloseSubpath(path);
 * CGPathSetSubpathFillStyle(path, CGPathFillStyleHole);
 * // Winding: CounterClockwise → -1 for points inside circle
 *
 * // WINDING NUMBER ANALYSIS:
 * // Point at (2, 2) - inside square, outside circle:
 * //   Square contributes: +1, Circle contributes: 0 → Total: +1 → FILLED
 * // Point at (5, 5) - inside square, inside circle:
 * //   Square contributes: +1, Circle contributes: -1 → Total: 0 → NOT FILLED
 * // Point at (15, 15) - outside both:
 * //   Square contributes: 0, Circle contributes: 0 → Total: 0 → NOT FILLED
 *
 *
 * ## Ray Casting Algorithm Details:
 * For each polygon edge from point A to point B:
 * 1. Check if edge crosses horizontal ray extending right from test point
 * 2. Calculate X-coordinate where edge intersects ray:
 *    cross_x = A.x + (test_y - A.y) * (B.x - A.x) / (B.y - A.y)
 * 3. If cross_x > test_x (crossing is to the right of test point):
 *    - Upward crossing (A.y ≤ test_y < B.y): winding += 1
 *    - Downward crossing (A.y > test_y ≥ B.y): winding -= 1
 * 4. Sum all crossings to get final winding number
 *
 * ## Edge Cases Handled:
 * - Horizontal edges: Never contribute to winding (parallel to ray)
 * - Vertex touching: Careful inequality handling prevents double-counting
 * - Curved segments: Approximated using linear segments via sampling
 * - Degenerate paths: Zero-length segments return 0 winding contribution
 *
 * ## Performance Considerations:
 * - Bezier curves: Sampled with 20 linear segments for accuracy vs speed
 * - Quadratic curves: Sampled with 15 linear segments
 * - Arcs: Sampled with 20 linear segments with proper angle normalization
 * - Early termination possible when winding number suffices for fill decision
 *
 * ## Integration with nanovg:
 * This implementation provides the mathematical foundation for nanovg's
 * non-zero winding rule. The winding directions are automatically corrected
 * during path processing to ensure consistent fill behavior regardless of
 * how the user originally defined the path vertices.
 *
 * ## CRITICAL: nanovg vs mulle-path Winding Conventions:
 * **nanovg and mulle-path use OPPOSITE default winding conventions:**
 *
 *
 * // nanovg: CCW = fill, CW = hole
 * #define NVG_CCW  1    // Counter-clockwise = DEFAULT FILL
 * #define NVG_CW   2    // Clockwise = HOLE
 *
 * // mulle-path: CW = fill, CCW = hole
 * CGPathFillStyleSolid = CARotationDirectionClockWise,     // CW = DEFAULT FILL
 * CGPathFillStyleHole  = CARotationDirectionCounterClockWise // CCW = HOLE
 *
 *
 * The path processing system handles this conversion automatically during rendering.
 *
 * =============================================================================
 */

#include "CGPoint+WindingNumber.h"

//
// Hey, I've also stumbled across this today.
// From my testing, it seems that nanovg actually uses the non-zero fill rule:
//
// https://github.com/memononen/nanovg/issues/598
//
//
int   CGPointGetWindingNumberForLine( CGPoint point, CGPoint start, CGPoint end)
{
   float cross_x;

   // Check if segment crosses horizontal ray from point to the right
   if( start.y <= point.y)
   {
      if( end.y > point.y) // Upward crossing
      {
         cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if( cross_x > point.x)
         {
            return( 1);
         }
      }
   }
   else
   {
      if( end.y <= point.y) // Downward crossing
      {
         cross_x = start.x + (point.y - start.y) * (end.x - start.x) / (end.y - start.y);
         if( cross_x > point.x)
         {
            return( -1);
         }
      }
   }
   return( 0);
}



int   CGPointGetWindingNumberForBezier( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3)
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

      winding     += CGPointGetWindingNumberForLine( point, current_point, next_point);
      current_point = next_point;
   }

   return( winding);
}


int   CGPointGetWindingNumberForQuad( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2)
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

      winding      += CGPointGetWindingNumberForLine( point, current_point, next_point);
      current_point = next_point;
   }

   return( winding);
}


int   CGPointGetWindingNumberForArc( CGPoint point,
                                     CGPoint center,
                                     CGFloat radius,
                                     CGFloat startAngle,
                                     CGFloat endAngle,
                                     CARotationDirection direction)
{
   float     angle;
   float     angle_step;
   CGPoint   current_point;
   int       i;
   CGPoint   next_point;
   int       steps;
   int       winding;
   int       segment_winding;
   float     angle_diff;
   float     abs_angle_diff;
   float     full_circle_threshold;

   winding = 0;
   steps   = 20;

   angle_diff            = endAngle - startAngle;
   abs_angle_diff        = fabsf(angle_diff);
   full_circle_threshold = fabsf(abs_angle_diff - CA_2xPI);

   if( full_circle_threshold < 1e-6f )
   {
      // Full circle - direction determines sign
      if( direction == CARotationDirectionCounterClockWise )
      {
         angle_step = CA_2xPI / (float) steps;  // Positive step for CCW
      }
      else // CARotationDirectionClockWise
      {
         angle_step = -CA_2xPI / (float) steps; // Negative step for CW
      }
   }
   else
   {
      // Partial arc - normalize angles
      if( direction == CARotationDirectionClockWise )
      {
         while( angle_diff > 0 )
            angle_diff -= CA_2xPI;
      }
      else // CARotationDirectionCounterClockWise
      {
         while( angle_diff < 0 )
            angle_diff += CA_2xPI;
      }
      angle_step = angle_diff / (float) steps;
   }

   current_point.x = center.x + radius * cosf( startAngle);
   current_point.y = center.y + radius * sinf( startAngle);

   for( i = 1; i <= steps; i++)
   {
      angle = startAngle + (float) i * angle_step;

      next_point.x = center.x + radius * cosf( angle);
      next_point.y = center.y + radius * sinf( angle);

      segment_winding = CGPointGetWindingNumberForLine( point, current_point, next_point);

      winding      += segment_winding;
      current_point = next_point;
   }

   return( winding);
}

