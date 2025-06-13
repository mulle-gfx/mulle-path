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
