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

#include "CGPoint+WindingNumber.h"

//#define DEBUG_VERBOSE

extern float   _CGPathBezierLength(CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, int depth);
extern float   _CGPathQuadLength(CGPoint p0, CGPoint p1, CGPoint p2, int depth);

/*
 * Helper function to convert geometric normal to topology-aware normal
 */
static CGVector   _CGPathGetTopologyAwareNormal( CGPath *path,
                                                float fraction,
                                                CGPoint position,
                                                CGVector geometricNormal)
{
   CARotation   geometricRotation;
   CARotation   correctedRotation;
   float        correctedAngle;

   // Convert geometric normal vector to rotation
   geometricRotation = CARadiansAsAngleToRotation( atan2f( geometricNormal.dy, geometricNormal.dx));

   // Get topology-aware corrected normal
   correctedRotation = CGPathGetTopologyAwareNormalAtFraction( path, fraction, position, geometricRotation);

   // Convert back to vector
   correctedAngle = CARotationToAngle( correctedRotation);
   return( CGVectorMake( cosf( correctedAngle), sinf( correctedAngle)));
}

/*
 * CGPathGetPoseAtFraction - Get position and outward-pointing normal at a fraction along the path
 *
 * COORDINATE SYSTEM:
 * - Screen coordinates: Y increases downward (opposite of math coordinates)
 * - Normals point "outward" from filled areas toward empty space
 *
 * TOPOLOGY-AWARE APPROACH:
 * Now uses CGPathGetTopologyAwareNormalAtFraction to ensure normals are correctly oriented
 * based on the actual fill topology, including virtual closure for open paths.
 */
CAPose   _CGPathGetPoseAtFraction( CGPath *path, float fraction)
{
   CAPose          result;
   CGPoint         cp;
   CGPoint         cp1;
   CGPoint         cp2;
   CGPoint         current_point;
   CGPoint         end;
   CGPoint         end_point;
   CGPoint         subpath_start;
   float          *f;
   float          *sentinel;
   float           accumulated_length;
   float           dx;
   float           dy;
   float           radius;
   float           segment_length;
   float           t;
   float           t2;
   float           t3;
   float           tangent_length;
   float           target_distance;
   float           total_length;
   float           tx;
   float           ty;
   float           u;
   float           u2;
   float           u3;
   int             cmd;
   int             current_winding;
   unsigned int    n;
   CGVector        geometricNormal;
#ifdef DEBUG_VERBOSE
   int             segment_count;
#endif
   assert( fraction >= 0.0f && fraction <= 1.0f);

   // Set safe default normal once
   result.normal = CGVectorMake( 0.0f, -1.0f);

   // Get total length and calculate target distance
   total_length       = CGPathGetLength( path);
   target_distance    = fraction * total_length;

   mulle_path_log( "DEBUG: Interpolating fraction %.3f, target_distance=%.3f of total_length=%.3f\n",
          fraction, target_distance, total_length);

   n                  = _mulle_floatarray_get_count( &path->_floats);
   f                  = _mulle_floatarray_get_floats( &path->_floats);
   sentinel           = &f[ n];
   current_point      = CGPointZero;
   subpath_start      = CGPointZero;
   accumulated_length = 0.0f;
   current_winding    = CARotationDirectionCounterClockWise;
#ifdef DEBUG_VERBOSE
   segment_count      = 0;
#endif


   while( f < sentinel)
   {
      cmd = (int) *f++;

#ifdef DEBUG_VERBOSE
      segment_count++;
      mulle_path_log( "DEBUG: Segment %d, cmd=%d, accumulated_length=%.3f, current_point=(%.3f,%.3f)\n",
                      segment_count, cmd, accumulated_length, current_point.x, current_point.y);
#endif
      switch( cmd)
      {
      case CGPathMoveCommand:
         current_point.x = *f++;
         current_point.y = *f++;
         subpath_start   = current_point;
         current_winding = CARotationDirectionCounterClockWise;  // Reset to default
#ifdef DEBUG_VERBOSE
         mulle_path_log( "DEBUG:   MoveTo (%.3f, %.3f)\n", current_point.x, current_point.y);
#endif
         break;

      case CGPathLineCommand:
         end_point.x     = *f++;
         end_point.y     = *f++;
         dx              = end_point.x - current_point.x;
         dy              = end_point.y - current_point.y;
         segment_length  = sqrtf( dx * dx + dy * dy);

#ifdef DEBUG_VERBOSE
         mulle_path_log( "DEBUG:   LineTo (%.3f, %.3f), length=%.3f\n",
                end_point.x, end_point.y, segment_length);
#endif
         if( accumulated_length + segment_length >= target_distance)
         {
            t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            result.position = CGPointMake( current_point.x + t * dx,
                                         current_point.y + t * dy);

            mulle_path_log( "DEBUG:   FOUND in line segment at t=%.3f\n", t);

            // Calculate geometric normal first
            if( segment_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  geometricNormal = CGVectorMake( dy / segment_length, -dx / segment_length);
               }
               else
               {
                  geometricNormal = CGVectorMake( -dy / segment_length, dx / segment_length);
               }

               // Apply topology-aware correction
               result.normal = _CGPathGetTopologyAwareNormal( path, fraction, result.position, geometricNormal);
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = end_point;
         break;

//      case CGPathArcCommand:
//         center.x   = *f++;
//         center.y   = *f++;
//         radius     = *f++;
//         a0         = *f++;
//         a1         = *f++;
//         dir        = *f++;
//
//         angle_diff = a1 - a0;
//         segment_length = radius * fabsf( angle_diff);
//
//         if( accumulated_length + segment_length >= target_distance)
//         {
//            t     = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
//            angle = a0 + t * angle_diff;
//
//            float cos_val = cosf(angle);
//            float sin_val = sinf(angle);
//            float final_x = center.x + radius * cos_val;
//            float final_y = center.y + radius * sin_val;
//
//            result.position = CGPointMake(final_x, final_y);
//
//            // Simple geometric normal calculation for arcs
//            if( segment_length > 0)
//            {
//               if( current_winding == CARotationDirectionCounterClockWise)
//               {
//                  result.normal = (CGVector) { cosf( angle), sinf( angle)};
//               }
//               else
//               {
//                  result.normal = (CGVector) { -cosf( angle), -sinf( angle)};
//               }
//            }
//            return( result);
//         }
//
//         accumulated_length += segment_length;
//         current_point.x    = center.x + radius * cosf( a1);
//         current_point.y    = center.y + radius * sinf( a1);
//         break;

      case CGPathCircleSegmentCommand:
      {
         CGPoint   center_point;
         CGPoint   end_point;
         float     dx_start;
         float     dy_start;
         float     start_radians;
         float     end_radians;
         float     angle_diff;
         float     interpolated_radians;

         // Read center and end point from storage
         center_point.x = *f++;
         center_point.y = *f++;
         end_point.x    = *f++;
         end_point.y    = *f++;

         // Calculate radius from center to current point
         dx_start = current_point.x - center_point.x;
         dy_start = current_point.y - center_point.y;
         radius   = sqrtf( dx_start * dx_start + dy_start * dy_start);

         // Convert points to angles in radians
         start_radians = atan2f( current_point.y - center_point.y, current_point.x - center_point.x);
         end_radians   = atan2f( end_point.y - center_point.y, end_point.x - center_point.x);

#ifdef DEBUG_VERBOSE
         mulle_path_log( "DEBUG: Circle segment: start_radians=%.3f, end_radians=%.3f\n",
                         start_radians, end_radians);
#endif
         // Calculate angle difference
         angle_diff = end_radians - start_radians;

         // Normalize angle_diff to be in range [-π, π] to always take the shortest path
         if( angle_diff > M_PI)
         {
            angle_diff -= CA_2xPI;
         }
         else if( angle_diff < -M_PI)
         {
            angle_diff += CA_2xPI;
         }

         // Calculate segment length using absolute value
         segment_length = radius * fabsf( angle_diff);

         if( accumulated_length + segment_length >= target_distance)
         {
            t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;

            // Interpolate angle - respect sign of angle_diff
            interpolated_radians = start_radians + t * angle_diff;

            result.position = CGPointMake( center_point.x + radius * cosf( interpolated_radians),
                                           center_point.y + radius * sinf( interpolated_radians));

            // Calculate geometric normal - points outward from center
            geometricNormal = CGVectorMake( cosf( interpolated_radians), sinf( interpolated_radians));

            // Apply topology-aware correction
            result.normal = _CGPathGetTopologyAwareNormal( path, fraction, result.position, geometricNormal);

            return( result);
         }

         accumulated_length += segment_length;
         current_point = end_point;
         break;
      }

      case CGPathQuadCommand:
         cp.x          = *f++;
         cp.y          = *f++;
         end.x         = *f++;
         end.y         = *f++;
         segment_length = _CGPathQuadLength( current_point, cp, end, 0);

#ifdef DEBUG_VERBOSE
         mulle_path_log( "DEBUG:   QuadCurve: cp=(%.3f,%.3f), end=(%.3f,%.3f), length=%.3f\n",
                cp.x, cp.y, end.x, end.y, segment_length);
#endif
         if( accumulated_length + segment_length >= target_distance)
         {
            t  = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            u  = 1.0f - t;

            result.position = CGPointMake( u * u * current_point.x + 2 * u * t * cp.x + t * t * end.x,
                                         u * u * current_point.y + 2 * u * t * cp.y + t * t * end.y);

            mulle_path_log( "DEBUG:   FOUND in quad curve at t=%.3f\n", t);

            // Calculate tangent and geometric normal
            tx = 2 * u * (cp.x - current_point.x) + 2 * t * (end.x - cp.x);
            ty = 2 * u * (cp.y - current_point.y) + 2 * t * (end.y - cp.y);
            tangent_length = sqrtf( tx * tx + ty * ty);

            if( tangent_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  geometricNormal = CGVectorMake( ty / tangent_length, -tx / tangent_length);
               }
               else
               {
                  geometricNormal = CGVectorMake( -ty / tangent_length, tx / tangent_length);
               }

               // Apply topology-aware correction
               result.normal = _CGPathGetTopologyAwareNormal( path, fraction, result.position, geometricNormal);
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = end;
         mulle_path_log( "DEBUG:   After quad: current_point=(%.3f,%.3f), accumulated_length=%.3f\n",
                current_point.x, current_point.y, accumulated_length);
         break;

      case CGPathBezierCommand:
         cp1.x          = *f++;
         cp1.y          = *f++;
         cp2.x          = *f++;
         cp2.y          = *f++;
         end.x          = *f++;
         end.y          = *f++;
         segment_length = _CGPathBezierLength( current_point, cp1, cp2, end, 0);

#ifdef DEBUG_VERBOSE
         mulle_path_log( "DEBUG:   BezierCurve: cp1=(%.3f,%.3f), cp2=(%.3f,%.3f), end=(%.3f,%.3f), length=%.3f\n",
                cp1.x, cp1.y, cp2.x, cp2.y, end.x, end.y, segment_length);
#endif
         if( accumulated_length + segment_length >= target_distance)
         {
            t   = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            u   = 1.0f - t;
            u2  = u * u;
            u3  = u2 * u;
            t2  = t * t;
            t3  = t2 * t;
            result.position = CGPointMake( u3 * current_point.x + 3 * u2 * t * cp1.x + 3 * u * t2 * cp2.x + t3 * end.x,
                                           u3 * current_point.y + 3 * u2 * t * cp1.y + 3 * u * t2 * cp2.y + t3 * end.y);

            mulle_path_log( "DEBUG:   FOUND in bezier curve at t=%.3f\n", t);

            // Calculate tangent and geometric normal
            tx = 3 * u2 * (cp1.x - current_point.x) + 6 * u * t * (cp2.x - cp1.x) + 3 * t2 * (end.x - cp2.x);
            ty = 3 * u2 * (cp1.y - current_point.y) + 6 * u * t * (cp2.y - cp1.y) + 3 * t2 * (end.y - cp2.y);
            tangent_length = sqrtf( tx * tx + ty * ty);

            if( tangent_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  geometricNormal = CGVectorMake( ty / tangent_length, -tx / tangent_length);
               }
               else
               {
                  geometricNormal = CGVectorMake( -ty / tangent_length, tx / tangent_length);
               }

               // Apply topology-aware correction
               result.normal = _CGPathGetTopologyAwareNormal( path, fraction, result.position, geometricNormal);
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = end;
         mulle_path_log( "DEBUG:   After bezier: current_point=(%.3f,%.3f), accumulated_length=%.3f\n",
                current_point.x, current_point.y, accumulated_length);
         break;

      case CGPathCloseSubpathCommand:
         dx             = subpath_start.x - current_point.x;
         dy             = subpath_start.y - current_point.y;
         segment_length = sqrtf( dx * dx + dy * dy);

         if( accumulated_length + segment_length >= target_distance)
         {
            t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
            result.position = CGPointMake( current_point.x + t * dx,
                                         current_point.y + t * dy);

            // Simple geometric normal calculation
            if( segment_length > 0)
            {
               if( current_winding == CARotationDirectionCounterClockWise)
               {
                  result.normal = CGVectorMake( dy / segment_length, -dx / segment_length);
               }
               else
               {
                  result.normal = CGVectorMake( -dy / segment_length, dx / segment_length);
               }
            }
            return( result);
         }

         accumulated_length += segment_length;
         current_point      = subpath_start;
         break;

      case CGPathFillStyleCommand:
      {
         int   fill_style;

         fill_style = (int) *f++;
         mulle_path_log( "DEBUG:   FillStyle: %d\n", fill_style);
         // Update current_winding to match the actual rewound geometry
         if( fill_style == CGPathFillStyleHole)
         {
            current_winding = CARotationDirectionClockWise;
            mulle_path_log( "DEBUG:     Winding set to CW (hole)\n");
         }
         else
         {
            current_winding = CARotationDirectionCounterClockWise;
            mulle_path_log( "DEBUG:     Winding set to CCW (solid)\n");
         }
         break;
      }
      }
   }

   mulle_path_log( "DEBUG: Reached end of path, using last position\n");
   // Fallback: use last known position with safe normal
   result.position = current_point;
   return( result);
}

CAPose   CGPathGetPoseAtFraction( CGPath *path, float fraction)
{
   if( ! path)
      return( CAPoseZero);

   // here we ensure that what is a fill is wound counter clockwise and
   //
   CGPathFixWindingDirectionsIfNeeded( path);
   return( _CGPathGetPoseAtFraction( path, fraction));
}

