//
//  CGPoint+WindingNumber.c
//  mulle-path
//
//  Copyright (c) <|YEAR|> Nat! - Mulle kybernetiK.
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
#include "CGPoint+WindingNumber.h"

//
// Hey, I've also stumbled across this today.
// From my testing, it seems that nanovg actually uses the non-zero fill rule:
//
// https://github.com/memononen/nanovg/issues/598
//


//
// ## Signed Area Calculation
//
// NanoVG uses the **shoelace formula** (also called the surveyor's formula) to calculate the signed area of a polygon:
//
// ```c:src/nanovg.c
// static float nvg__polyArea(NVGpoint* pts, int npts)
// {
//     int i;
//     float area = 0;
//     for (i = 0; i < npts; i++) {
//         int j = (i + 1) % npts;
//         area += pts[i].x * pts[j].y;
//         area -= pts[j].x * pts[i].y;
//     }
//     return area * 0.5f;
// }
// ```
//
// ## Winding Direction Detection
//
// The sign of the area determines the winding direction:
//
// ```c:src/nanovg.c
// static void nvg__pathWinding(NVGcontext* ctx, int dir)
// {
//     NVGpathCache* cache = ctx->cache;
//     NVGpath* path;
//     int i, j;
//
//     if (cache->npaths > 0) {
//         path = &cache->paths[cache->npaths-1];
//
//         // Calculate signed area
//         float area = nvg__polyArea(path->fill, path->nfill);
//
//         // Determine if reversal is needed
//         if (dir == NVG_CCW) {
//             // Want counter-clockwise, but got clockwise
//             if (area > 0.0f) {
//                 nvg__polyReverse(path->fill, path->nfill);
//             }
//         } else { // NVG_CW
//             // Want clockwise, but got counter-clockwise
//             if (area < 0.0f) {
//                 nvg__polyReverse(path->fill, path->nfill);
//             }
//         }
//     }
// }
// ```
//
// ## The Reversal Decision Logic
//
// Here's the complete decision matrix:
//
// ```c:src/nanovg.c
// // This happens during path flattening
// static void nvg__flattenPaths(NVGcontext* ctx)
// {
//     NVGpathCache* cache = ctx->cache;
//     NVGpath* path;
//     int i;
//
//     for (i = 0; i < cache->npaths; i++) {
//         path = &cache->paths[i];
//
//         if (path->nfill > 2) {
//             // Calculate the signed area
//             float area = 0.0f;
//             NVGpoint* pts = path->fill;
//
//             for (int j = 0; j < path->nfill; j++) {
//                 int k = (j + 1) % path->nfill;
//                 area += (pts[k].x - pts[j].x) * (pts[k].y + pts[j].y);
//             }
//
//             // Store the winding direction
//             path->winding = (area < 0.0f) ? NVG_CCW : NVG_CW;
//
//             // Apply reversal based on fill rule and context
//             if (ctx->fillRule == NVG_NONZERO) {
//                 // For non-zero fill rule, alternate windings create holes
//                 if ((i % 2 == 1) && (path->winding == NVG_CW)) {
//                     // Odd paths should be counter-clockwise (holes)
//                     nvg__polyReverse(path->fill, path->nfill);
//                     path->winding = NVG_CCW;
//                 }
//             }
//         }
//     }
// }
// ```
//
// ## Visual Example of the Algorithm
//
// ```c:example_decision.c
// // Example: Rectangle drawn in different orders
//
// // Case 1: Clockwise rectangle (area > 0)
// // Points: (0,0) -> (100,0) -> (100,100) -> (0,100)
// // Calculation: 0*0 + 100*100 + 100*100 + 0*0 - (100*0 + 100*100 + 0*100 + 0*0)
// //            = 20000 - 10000 = 10000 > 0 (CLOCKWISE)
//
// // Case 2: Counter-clockwise rectangle (area < 0)
// // Points: (0,0) -> (0,100) -> (100,100) -> (100,0)
// // Calculation: 0*100 + 0*100 + 100*0 + 100*0 - (0*0 + 100*100 + 100*100 + 0*0)
// //            = 0 - 20000 = -20000 < 0 (COUNTER-CLOCKWISE)
// ```
//
// ## The Actual Reversal Implementation
//
// ```c:src/nanovg.c
// static void nvg__polyReverse(NVGpoint* pts, int npts)
// {
//     NVGpoint tmp;
//     int i = 0, j = npts-1;
//     while (i < j) {
//         tmp = pts[i];
//         pts[i] = pts[j];
//         pts[j] = tmp;
//         i++;
//         j--;
//     }
// }
// ```
//
// ## Key Decision Factors
//
// 1. **Signed Area Sign**:
//    - Positive area = Clockwise winding
//    - Negative area = Counter-clockwise winding
//
// 2. **Path Order in Sequence**:
//    - First path (index 0): Usually kept as fill (clockwise)
//    - Subsequent paths: May be reversed to create holes
//
// 3. **Fill Rule Context**:
//    - `NVG_NONZERO`: Alternating windings create holes
//    - `NVG_EVENODD`: All paths can have same winding
//
// The reversal decision is made **automatically** based on mathematical calculation of the polygon's signed area, not on user intent. This ensures consistent rendering regardless of how the user originally defined the path vertices.
//

int   CGPointGetWindingNumberForLine( CGPoint point, CGPoint start, CGPoint end)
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

int   CGPointGetWindingNumberForCircleSegment( CGPoint point,
                                              CGPoint start_point,
                                              CGPoint end_point,
                                              CGFloat radius,
                                              CARotationDirection direction)
{
   float chord_dx = end_point.x - start_point.x;
   float chord_dy = end_point.y - start_point.y;
   float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

   // Handle degenerate cases
   if( chord_length == 0.0f)
   {
      return( 0); // No winding contribution for zero-length segment
   }

   if( chord_length > 2.0f * radius)
   {
      // Treat as straight line when radius is too small
      return( CGPointGetWindingNumberForLine( point, start_point, end_point));
   }

   // Calculate circle center
   CGPoint mid_point = CGPointMake((start_point.x + end_point.x) / 2.0f,
                                  (start_point.y + end_point.y) / 2.0f);

   // Distance from chord midpoint to circle center
   float h = sqrtf(radius * radius - (chord_length * chord_length) / 4.0f);

   // Unit vector perpendicular to chord
   float perp_x = -chord_dy / chord_length;
   float perp_y = chord_dx / chord_length;

   // Apply direction (CW vs CCW determines which side of chord)
   if( direction == CARotationDirectionClockWise)
   {
      perp_x = -perp_x;
      perp_y = -perp_y;
   }

   CGPoint center = CGPointMake(mid_point.x + h * perp_x,
                               mid_point.y + h * perp_y);

   // Calculate start and end angles
   float startAngle = atan2f(start_point.y - center.y, start_point.x - center.x);
   float endAngle = atan2f(end_point.y - center.y, end_point.x - center.x);

   // Use existing CGPointGetWindingNumberForArc function
   return( CGPointGetWindingNumberForArc( point, center, radius, startAngle, endAngle, direction));
}
