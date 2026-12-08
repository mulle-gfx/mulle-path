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
#include <mulle-geometry/CACubic.h>
#include <mulle-geometry/CAQuadratic.h>



//
// Curve evaluation is delegated to mulle-geometry, so that bounds, distance
// and winding number all use the same polynomial.
//
static CGPoint   _bezierPointAt( CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, CGFloat t)
{
   CACubicBezier   bezier;

   bezier = CACubicBezierMake( p0, p1, p2, p3);
   return( CACubicBezierGetPoint( &bezier, t));
}


static CGPoint   _quadPointAt( CGPoint p0, CGPoint p1, CGPoint p2, CGFloat t)
{
   CAQuadraticBezier   bezier;

   bezier = CAQuadraticBezierMake( p0, p1, p2);
   return( CAQuadraticBezierGetPoint( &bezier, t));
}


static void   _addBezierBounds( CGRect *bbox, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3)
{
#ifdef MULLE_PATH_LOG
   static int   call_count = 0;

   call_count++;
#endif
   float        ax;
   float        ay;
   CGRect       bbox_before;
   float        bx;
   float        by;
   float        cx;
   float        cy;
   float        discriminant;
   float        sqrt_disc;
   float        t;
   float        t1;
   float        t2;

   mulle_path_log( "BEZIER_DEBUG %d: p0=(%.2f,%.2f) p1=(%.2f,%.2f) p2=(%.2f,%.2f) p3=(%.2f,%.2f)\n",
                   call_count, p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y);

   bbox_before = *bbox;

   // Always include endpoints
   *bbox = CGRectEnclosePoint( *bbox, p0);
   *bbox = CGRectEnclosePoint( *bbox, p3);

   // Find extrema by solving derivative = 0
   // B'(t) = at² + bt + c where:
   //   a = 3(P3 - 3P2 + 3P1 - P0)
   //   b = 6(P2 - 2P1 + P0)
   //   c = 3(P1 - P0)

   // Check X extrema
   ax = 3.0f * (p3.x - 3.0f * p2.x + 3.0f * p1.x - p0.x);
   bx = 6.0f * (p2.x - 2.0f * p1.x + p0.x);
   cx = 3.0f * (p1.x - p0.x);

   if( fabsf( ax) > 1e-6f)
   {
      discriminant = bx * bx - 4.0f * ax * cx;
      if( discriminant >= 0.0f)
      {
         sqrt_disc = sqrtf( discriminant);
         t1        = (-bx + sqrt_disc) / (2.0f * ax);
         t2        = (-bx - sqrt_disc) / (2.0f * ax);

         if( t1 >= 0.0f && t1 <= 1.0f)
            *bbox = CGRectEnclosePoint( *bbox, _bezierPointAt( p0, p1, p2, p3, t1));
         if( t2 >= 0.0f && t2 <= 1.0f)
            *bbox = CGRectEnclosePoint( *bbox, _bezierPointAt( p0, p1, p2, p3, t2));
      }
   }
   else if( fabsf( bx) > 1e-6f)
   {
      t = -cx / bx;
      if( t >= 0.0f && t <= 1.0f)
         *bbox = CGRectEnclosePoint( *bbox, _bezierPointAt( p0, p1, p2, p3, t));
   }

   // Check Y extrema
   ay = 3.0f * (p3.y - 3.0f * p2.y + 3.0f * p1.y - p0.y);
   by = 6.0f * (p2.y - 2.0f * p1.y + p0.y);
   cy = 3.0f * (p1.y - p0.y);

   if( fabsf( ay) > 1e-6f)
   {
      discriminant = by * by - 4.0f * ay * cy;
      if( discriminant >= 0.0f)
      {
         sqrt_disc = sqrtf( discriminant);
         t1        = (-by + sqrt_disc) / (2.0f * ay);
         t2        = (-by - sqrt_disc) / (2.0f * ay);

         if( t1 >= 0.0f && t1 <= 1.0f)
            *bbox = CGRectEnclosePoint( *bbox, _bezierPointAt( p0, p1, p2, p3, t1));
         if( t2 >= 0.0f && t2 <= 1.0f)
            *bbox = CGRectEnclosePoint( *bbox, _bezierPointAt( p0, p1, p2, p3, t2));
      }
   }
   else if( fabsf( by) > 1e-6f)
   {
      t = -cy / by;
      if( t >= 0.0f && t <= 1.0f)
         *bbox = CGRectEnclosePoint( *bbox, _bezierPointAt( p0, p1, p2, p3, t));
   }

   // DEBUG: Print what changed
   if( ! CGRectEqualToRect( *bbox, bbox_before))
   {
      mulle_path_log( "BEZIER_DEBUG %d: bbox changed from (%.2f,%.2f,%.2f,%.2f) to (%.2f,%.2f,%.2f,%.2f)\n",
                      call_count, bbox_before.origin.x, bbox_before.origin.y, bbox_before.size.width, bbox_before.size.height,
                      bbox->origin.x, bbox->origin.y, bbox->size.width, bbox->size.height);
   }
}


static void   _addQuadBounds( CGRect *bbox, CGPoint p0, CGPoint p1, CGPoint p2)
{
   float   denom_x;
   float   denom_y;
   float   t;

   // Always include endpoints
   *bbox = CGRectEnclosePoint( *bbox, p0);
   *bbox = CGRectEnclosePoint( *bbox, p2);

   // For quadratic Bezier: B'(t) = 2(1-t)(P1-P0) + 2t(P2-P1)
   // Setting to 0: t = (P0-P1)/(P0-2P1+P2)

   // Check X extrema
   denom_x = p0.x - 2.0f * p1.x + p2.x;
   if( fabsf( denom_x) > 1e-6f)
   {
      t = (p0.x - p1.x) / denom_x;
      if( t >= 0.0f && t <= 1.0f)
      *bbox = CGRectEnclosePoint( *bbox, _quadPointAt( p0, p1, p2, t));
   }

   // Check Y extrema
   denom_y = p0.y - 2.0f * p1.y + p2.y;
   if( fabsf( denom_y) > 1e-6f)
   {
      t = (p0.y - p1.y) / denom_y;
      if( t >= 0.0f && t <= 1.0f)
      *bbox = CGRectEnclosePoint( *bbox, _quadPointAt( p0, p1, p2, t));
   }
}


static void   _addArcBounds( CGRect *bbox,
                             CGPoint center,
                             float radius,
                             float a0,
                             float a1,
                             float dir)
{
   CACircle       circle;
   const float    cardinals_rad[4] = { 0.0f, M_PI_2, M_PI, -M_PI_2 };
#ifdef MULLE_PATH_LOG
   const char     *cardinal_names[4] = { "0°", "90°", "180°", "-90°" };
#endif
   float          c_rad;
   int            i;
   int            is_in_arc;
   int            found_cardinal;
   const int      NUM_SAMPLES = 8;
   float          t;
   float          angle;
   CGPoint        cardinal_point;
   CGPoint        sample_point;

   circle = CACircleMakeWithCenterAndRadius( center, radius);

   // Always include the endpoints
   *bbox = CGRectEnclosePoint( *bbox, CACirclePointAtAngle( circle, CARadiansToAngle( a0)));
   *bbox = CGRectEnclosePoint( *bbox, CACirclePointAtAngle( circle, CARadiansToAngle( a1)));

   mulle_path_log( "DEBUG ARC_BOUNDS: center=(%.2f,%.2f), radius=%.2f, a0=%.3f, a1=%.3f, dir=%d\n",
                   center.x, center.y, radius, a0, a1, (int) dir);

   // Define cardinal angles in radians matching atan2f range [-π, π]
   // Track if we've found any cardinal points
   found_cardinal = 0;

   // Check each cardinal point to see if it falls within the arc
   for( i = 0; i < 4; i++)
   {
      c_rad     = cardinals_rad[ i];
      is_in_arc = 0;

      if( (int) dir == CARotationDirectionClockWise)
      {
         // For clockwise arcs
#ifdef MULLE_PATH_LOG
         mulle_path_log( "DEBUG ARC_BOUNDS: Testing cardinal %s (%.3f) for CW arc\n", cardinal_names[ i], c_rad);
#endif
         // Direct comparison without crossing -π (a0 > a1)
         if( a0 >= a1)
         {
            is_in_arc = (c_rad <= a0 && c_rad >= a1);
            mulle_path_log( "DEBUG ARC_BOUNDS: CW no-cross: c_rad <= a0 && c_rad >= a1 -> %.3f <= %.3f && %.3f >= %.3f = %d\n",
                            c_rad, a0, c_rad, a1, is_in_arc);
         }
         else
         {
            // Arc crosses -π (a0 < a1)
            is_in_arc = (c_rad <= a0 || c_rad >= a1);
            mulle_path_log( "DEBUG ARC_BOUNDS: CW cross: c_rad <= a0 || c_rad >= a1 -> %.3f <= %.3f || %.3f >= %.3f = %d\n",
                            c_rad, a0, c_rad, a1, is_in_arc);
         }
      }
      else
      {
         // Counter-clockwise
#ifdef MULLE_PATH_LOG
         mulle_path_log( "DEBUG ARC_BOUNDS: Testing cardinal %s (%.3f) for CCW arc\n", cardinal_names[ i], c_rad);
#endif
         // Direct comparison without crossing -π (a0 < a1)
         if( a0 <= a1)
         {
            is_in_arc = (c_rad >= a0 && c_rad <= a1);
            mulle_path_log( "DEBUG ARC_BOUNDS: CCW no-cross: c_rad >= a0 && c_rad <= a1 -> %.3f >= %.3f && %.3f <= %.3f = %d\n",
                            c_rad, a0, c_rad, a1, is_in_arc);
         }
         else
         {
            // Arc crosses -π (a0 > a1)
            is_in_arc = (c_rad >= a0 || c_rad <= a1);
            mulle_path_log( "DEBUG ARC_BOUNDS: CCW cross: c_rad >= a0 || c_rad <= a1 -> %.3f >= %.3f || %.3f <= %.3f = %d\n",
                            c_rad, a0, c_rad, a1, is_in_arc);
         }
      }

      if( is_in_arc)
      {
         cardinal_point = CACirclePointAtAngle( circle, CARadiansToAngle( c_rad));
         mulle_path_log( "DEBUG ARC_BOUNDS: Including cardinal %s at (%.2f,%.2f)\n",
                         cardinal_names[ i], cardinal_point.x, cardinal_point.y);
         *bbox          = CGRectEnclosePoint( *bbox, cardinal_point);
         found_cardinal = 1;
      }
   }

   mulle_path_log( "DEBUG ARC_BOUNDS: found_cardinal=%d\n", found_cardinal);

   // Fallback: Add sample points only if no cardinal points were found
   // This handles small arcs that don't contain any cardinal extrema points
   if( ! found_cardinal)
   {
      mulle_path_log( "DEBUG ARC_BOUNDS: Using fallback sampling\n");
      for( i = 1; i < NUM_SAMPLES; i++)
      {
         t            = (float) i / NUM_SAMPLES;
         angle        = a0 + t * (a1 - a0); // Works for both CW and CCW
         sample_point = CACirclePointAtAngle( circle, CARadiansToAngle( angle));
         mulle_path_log( "DEBUG ARC_BOUNDS: Sample %d: t=%.3f, angle=%.3f, point=(%.2f,%.2f)\n",
                         i, t, angle, sample_point.x, sample_point.y);
         *bbox        = CGRectEnclosePoint( *bbox, sample_point);
      }
   }

   mulle_path_log( "DEBUG ARC_BOUNDS: Final bbox=(%.2f,%.2f,%.2f,%.2f)\n",
                   bbox->origin.x, bbox->origin.y, bbox->size.width, bbox->size.height);
}


CGRect   _CGPathComputeFineBounds( CGPath *path)
{
   CGRect        bbox;
   CGPoint       center_point;
   CGPoint       current_point;
   CGPoint       end_point;
   float        *f;
   unsigned int  n;
   CGPoint       point;
   float        *sentinel;
   CGPoint       start_point;

   bbox          = CGRectNull; // sic!
   start_point   =
   current_point = CGPointZero;
   n             = _mulle_floatarray_get_count( &path->_floats);
   f             = _mulle_floatarray_get_floats( &path->_floats);
   sentinel      = &f[ n];

   while( f < sentinel)
   {
      switch( (int) *f++)
      {
      case CGPathMoveCommand:
         point.x       = *f++;
         point.y       = *f++;
         current_point = point;
         start_point   = point;
         bbox          = CGRectEnclosePoint( bbox, point);
         break;

      case CGPathLineCommand:
         point.x       = *f++;
         point.y       = *f++;
         current_point = point;
         bbox          = CGRectEnclosePoint( bbox, point);
         break;

      case CGPathBezierCommand:
      {
         CGPoint   cp1;
         CGPoint   cp2;
         CGPoint   end;

         cp1 = CGPointMake( *f, *(f + 1));
         f  += 2;
         cp2 = CGPointMake( *f, *(f + 1));
         f  += 2;
         end = CGPointMake( *f, *(f + 1));
         f  += 2;
         _addBezierBounds( &bbox, current_point, cp1, cp2, end);
         current_point = end;
         break;
      }

      case CGPathQuadCommand:
      {
         CGPoint   cp;
         CGPoint   end;

         cp  = CGPointMake( *f, *(f + 1));
         f  += 2;
         end = CGPointMake( *f, *(f + 1));
         f  += 2;
         _addQuadBounds( &bbox, current_point, cp, end);
         current_point = end;
         break;
      }

 //         // TODO: this is crap angles are ignored
 //      case CGPathArcCommand:
 //      {
 //         CGPoint center = CGPointMake( *f, *(f + 1));   f += 2;
 //         float radius = *f++;
 //         float a0 = *f++;      // start angle
 //         float a1 = *f++;      // end angle
 //         float dir = *f++;     // direction
 //
 //         _addArcBounds( &bbox, center, radius, a0, a1, dir);
 //
 //         // Update current point to end of arc
 //         current_point.x = center.x + radius * cosf( a1);
 //         current_point.y = center.y + radius * sinf( a1);
 //         break;
 //      }

      case CGPathCircleSegmentCommand:
      {
         float   a0;
         float   a1;
         float   diff_ccw;
         float   diff_cw;
         int     direction;
         float   dx_start;
         float   dy_start;
         float   radius;

         // Read center and end point from storage
         center_point.x = *f++;
         center_point.y = *f++;
         end_point.x    = *f++;
         end_point.y    = *f++;

         // Calculate radius and angles
         dx_start = current_point.x - center_point.x;
         dy_start = current_point.y - center_point.y;
         radius   = sqrtf( dx_start * dx_start + dy_start * dy_start);

         a0 = atan2f( current_point.y - center_point.y, current_point.x - center_point.x);
         a1 = atan2f( end_point.y - center_point.y, end_point.x - center_point.x);

         mulle_path_log( "DEBUG BOUNDS: center=(%.2f,%.2f), current=(%.2f,%.2f), end=(%.2f,%.2f), radius=%.2f, a0=%.3f, a1=%.3f\n",
                         center_point.x, center_point.y, current_point.x, current_point.y,
                         end_point.x, end_point.y, radius, a0, a1);

         // Since our segments are always < 180°, determine direction by shorter path
         diff_ccw = a1 - a0;
         if( diff_ccw < 0)
            diff_ccw += CA_2xPI;

         diff_cw = a0 - a1;
         if( diff_cw < 0)
            diff_cw += CA_2xPI;

         direction = (diff_ccw <= diff_cw) ? CARotationDirectionCounterClockWise : CARotationDirectionClockWise;

         mulle_path_log( "DEBUG BOUNDS: diff_ccw=%.3f, diff_cw=%.3f, direction=%d\n",
                         diff_ccw, diff_cw, direction);

         _addArcBounds( &bbox, center_point, radius, a0, a1, direction);

         current_point = end_point;
         break;
      }

      case CGPathFillStyleCommand:
         (void) *f++;
         break;

      case CGPathCloseSubpathCommand:
         current_point = start_point;
         break;

      default:
         return( CGRectNull);
      }
   }
   return( bbox);
}
