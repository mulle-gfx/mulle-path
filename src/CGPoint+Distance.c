//
//  CGPoint+Distance.c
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
#include "CGPoint+Distance.h"

CGFloat   CGPointDistanceToLine( CGPoint point,
                                 CGPoint start,
                                 CGPoint end,
                                 CGPoint *closest_point)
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


// TODO: use CAAngle and lose normalization
CGFloat  CGPointDistanceToArc( CGPoint point,
                               CGPoint center,
                               CGFloat radius,
                               CGFloat startRadians,
                               CGFloat endRadians,
                               CARotationDirection direction,
                               CGPoint *closest_point)
{
   float      angle;
   float      distance_to_center;
   float      dx;
   float      dy;
   float      normalized_angle;
   CGPoint    point_on_arc;
   CGPoint    end_point;
   float      dist_to_start;
   float      dist_to_end;

   mulle_fprintf( stderr, "DEBUG ARC: center=(%.2f,%.2f), radius=%.2f, start=%.3f, end=%.3f, dir=%d\n",
                  center.x, center.y, radius, startRadians, endRadians, direction);

   dx                 = point.x - center.x;
   dy                 = point.y - center.y;
   distance_to_center = sqrtf( dx * dx + dy * dy);

   mulle_fprintf( stderr, "DEBUG ARC: point=(%.2f,%.2f), dx=%.2f, dy=%.2f, dist_to_center=%.3f\n",
                  point.x, point.y, dx, dy, distance_to_center);

   // Get angle from center to point
   angle = atan2f( dy, dx);

   mulle_fprintf( stderr, "DEBUG ARC: angle=%.3f\n", angle);

   // Normalize angles to 0-2π range
   while( startRadians < 0.0f)
      startRadians += CA_2xPI;
   while( endRadians < 0.0f)
      endRadians += CA_2xPI;
   while( angle < 0.0f)
      angle += CA_2xPI;

   normalized_angle = angle;

   mulle_fprintf( stderr, "DEBUG ARC: normalized - start=%.3f, end=%.3f, angle=%.3f\n",
                  startRadians, endRadians, normalized_angle);

   // Check if angle is within arc range
   if( direction == CARotationDirectionClockWise)
   {
      if( startRadians > endRadians)
      {
         if( normalized_angle >= startRadians || normalized_angle <= endRadians)
         {
            // Point angle is within arc, closest point is on circumference
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
      else
      {
         if( normalized_angle >= startRadians && normalized_angle <= endRadians)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
   }
   else // CCW
   {
      if( endRadians > startRadians)
      {
         if( normalized_angle >= startRadians && normalized_angle <= endRadians)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
      else
      {
         if( normalized_angle >= startRadians || normalized_angle <= endRadians)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
   }

   // Point is outside arc range, check distance to endpoints
   point_on_arc.x = center.x + radius * cosf( startRadians);
   point_on_arc.y = center.y + radius * sinf( startRadians);
   dx             = point.x - point_on_arc.x;
   dy             = point.y - point_on_arc.y;
   dist_to_start  = sqrtf( dx * dx + dy * dy);

   end_point.x    = center.x + radius * cosf( endRadians);
   end_point.y    = center.y + radius * sinf( endRadians);
   dx             = point.x - end_point.x;
   dy             = point.y - end_point.y;
   dist_to_end    = sqrtf( dx * dx + dy * dy);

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


CGFloat   CGPointDistanceToBezier( CGPoint point,
                                   CGPoint p0,
                                   CGPoint p1,
                                   CGPoint p2,
                                   CGPoint p3,
                                   CGPoint *closest_point)
{
   float     distance;
   float     min_distance;
   int       i;
   CGPoint   sample_point;
   float     t;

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


CGFloat  CGPointDistanceToQuad( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint *closest_point)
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

CGFloat   CGPointDistanceToCircleSegment( CGPoint point,
                                         CGPoint start_point,
                                         CGPoint end_point,
                                         CGFloat radius,
                                         CARotationDirection direction,
                                         CGPoint *closest_point)
{
   float chord_dx = end_point.x - start_point.x;
   float chord_dy = end_point.y - start_point.y;
   float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

   // Handle degenerate cases
   if( chord_length == 0.0f)
   {
      *closest_point = start_point;
      float dx = point.x - start_point.x;
      float dy = point.y - start_point.y;
      return( sqrtf( dx * dx + dy * dy));
   }

   if( chord_length > 2.0f * radius)
   {
      // Treat as straight line when radius is too small
      return( CGPointDistanceToLine( point, start_point, end_point, closest_point));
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
   float startRadians = atan2f(start_point.y - center.y, start_point.x - center.x);
   float endRadians = atan2f(end_point.y - center.y, end_point.x - center.x);

   // Use existing CGPointDistanceToArc function
   return( CGPointDistanceToArc( point, center, radius, startRadians, endRadians, direction, closest_point));
}

