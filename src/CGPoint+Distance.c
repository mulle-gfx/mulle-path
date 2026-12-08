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
#include <mulle-geometry/CACubic.h>
#include <mulle-geometry/CAQuadratic.h>


#include "CGPath.h" // for logging


static inline float   _CGPointNormalizeRadians( float radians)
{
   radians = fmodf( radians, CA_2xPI);
   if( radians < 0.0f)
      radians += CA_2xPI;
   return( radians);
}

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
CGFloat   CGPointDistanceToArc( CGPoint point,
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
   float      dist;
   float      sweep;
   CGPoint    point_on_arc;
   CGPoint    end_point;
   float      dist_to_start;
   float      dist_to_end;

   mulle_path_log( "DEBUG ARC: center=(%.2f,%.2f), radius=%.2f, start=%.3f, end=%.3f, dir=%d\n",
                  center.x, center.y, radius, startRadians, endRadians, direction);

   dx                 = point.x - center.x;
   dy                 = point.y - center.y;
   distance_to_center = sqrtf( dx * dx + dy * dy);

   mulle_path_log( "DEBUG ARC: point=(%.2f,%.2f), dx=%.2f, dy=%.2f, dist_to_center=%.3f\n",
                  point.x, point.y, dx, dy, distance_to_center);

   // Get angle from center to point
   angle = atan2f( dy, dx);

   mulle_path_log( "DEBUG ARC: angle=%.3f\n", angle);

   // Compare against the arc's own sweep. Normalizing both angles into
   // 0-2π would break arcs that cross the -π/π seam, like a clockwise arc
   // from 0 to -90 degrees.
   if( direction == CARotationDirectionClockWise)
   {
      sweep = startRadians - endRadians;
      dist  = startRadians - angle;
   }
   else
   {
      sweep = endRadians - startRadians;
      dist  = angle - startRadians;
   }

   sweep = _CGPointNormalizeRadians( sweep);
   dist  = _CGPointNormalizeRadians( dist);

   // start and end angle are equal, that is a full circle
   if( sweep == 0.0f)
      sweep = CA_2xPI;

   mulle_path_log( "DEBUG ARC: sweep=%.3f, dist=%.3f\n", sweep, dist);

   if( dist <= sweep)
   {
      // Point angle is within arc, closest point is on circumference
      closest_point->x = center.x + radius * cosf( angle);
      closest_point->y = center.y + radius * sinf( angle);
      return( fabsf( distance_to_center - radius));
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
   CACubicBezier   bezier;
   float           distance;
   float           dx;
   float           dy;
   int             i;
   float           min_distance;
   CGPoint         sample_point;
   float           t;

   min_distance   = INFINITY;
   *closest_point = p0;
   bezier         = CACubicBezierMake( p0, p1, p2, p3);

   // sample the curve at multiple points
   for( i = 0; i <= 20; i++)
   {
      t            = (float) i / 20.0f;
      sample_point = CACubicBezierGetPoint( &bezier, t);

      dx       = point.x - sample_point.x;
      dy       = point.y - sample_point.y;
      distance = sqrtf( dx * dx + dy * dy);

      if( distance < min_distance)
      {
         min_distance   = distance;
         *closest_point = sample_point;
      }
   }

   return( min_distance);
}


CGFloat   CGPointDistanceToQuad( CGPoint point,
                                 CGPoint p0,
                                 CGPoint p1,
                                 CGPoint p2,
                                 CGPoint *closest_point)
{
   CAQuadraticBezier   bezier;
   float               distance;
   float               dx;
   float               dy;
   int                 i;
   float               min_distance;
   CGPoint             sample_point;
   float               t;

   min_distance   = INFINITY;
   *closest_point = p0;
   bezier         = CAQuadraticBezierMake( p0, p1, p2);

   for( i = 0; i <= 15; i++)
   {
      t            = (float) i / 15.0f;
      sample_point = CAQuadraticBezierGetPoint( &bezier, t);

      dx       = point.x - sample_point.x;
      dy       = point.y - sample_point.y;
      distance = sqrtf( dx * dx + dy * dy);

      if( distance < min_distance)
      {
         min_distance   = distance;
         *closest_point = sample_point;
      }
   }

   return( min_distance);
}
