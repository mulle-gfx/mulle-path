//
//  CGPath+Area.c
//  mulle-path
//
//  Calculation of signed area for paths
//

#include "CGPath.h"

//
// Helper function to calculate area for a section of path commands
// Returns the signed area of the provided commands
//
// This implementation uses the shoelace formula (also known as the surveyor's formula)
// for calculating polygon areas. For curved segments (quads, beziers, circles),
// the curves are approximated with discrete points to apply the same algorithm.
//
float   _CGPathCalculateAreaForCommands( float *commands, unsigned int count)
{
   float     area;
   int       cmd;
   CGPoint   current_point;
   float    *f;
   CGPoint   first_point;
   int       is_first_point;
   int       is_in_subpath;
   CGPoint   prev_point;
   float    *sentinel;

   if( ! commands || count == 0)
      return( 0.0f);

   area            = 0.0f;
   first_point     = CGPointZero;
   prev_point      = CGPointZero;
   current_point   = CGPointZero;
   is_first_point  = 1;
   is_in_subpath   = 0;

   f        = commands;
   sentinel = &commands[ count];

   while( f < sentinel)
   {
      cmd = (int) *f++;

      switch( cmd)
      {
      case CGPathMoveCommand:
         // If we were in a previous subpath, close it
         if( is_in_subpath && ! is_first_point)
         {
            // Add final segment back to first point
            area += (prev_point.x * first_point.y - first_point.x * prev_point.y);
            area  = fabsf( area);  // Make sure area is positive (clockwise)
         }

         current_point  = CGPointMake( *f, *(f + 1));
         f             += 2;
         first_point    = current_point;
         prev_point     = current_point;
         is_first_point = 0;
         is_in_subpath  = 1;
         break;

      case CGPathLineCommand:
         current_point = CGPointMake( *f, *(f + 1));
         f            += 2;

         // Add contribution to area using shoelace formula
         area += (prev_point.x * current_point.y - current_point.x * prev_point.y);

         prev_point = current_point;
         break;

      case CGPathQuadCommand:
      {
         CGPoint   control;
         CGPoint   mid1;
         CGPoint   mid2;

         control       = CGPointMake( *f, *(f + 1));
         f            += 2;
         current_point = CGPointMake( *f, *(f + 1));
         f            += 2;

         // For quadratic curves, approximate with two segments
         mid1 = CGPointMake( 0.5f * prev_point.x + 0.5f * control.x,
                             0.5f * prev_point.y + 0.5f * control.y);

         mid2 = CGPointMake( 0.5f * control.x + 0.5f * current_point.x,
                             0.5f * control.y + 0.5f * current_point.y);

         // Add area contributions
         area += (prev_point.x * mid1.y - mid1.x * prev_point.y);
         area += (mid1.x * mid2.y - mid2.x * mid1.y);
         area += (mid2.x * current_point.y - current_point.x * mid2.y);

         prev_point = current_point;
         break;
      }

      case CGPathBezierCommand:
      {
         CGPoint   cp1;
         CGPoint   cp2;
         CGPoint   mid1;
         CGPoint   mid2;
         CGPoint   mid3;

         cp1           = CGPointMake( *f, *(f + 1));
         f            += 2;
         cp2           = CGPointMake( *f, *(f + 1));
         f            += 2;
         current_point = CGPointMake( *f, *(f + 1));
         f            += 2;

         // For cubic curves, approximate with three segments
         mid1 = CGPointMake( 0.75f * prev_point.x + 0.25f * cp1.x,
                             0.75f * prev_point.y + 0.25f * cp1.y);

         mid2 = CGPointMake( 0.25f * prev_point.x + 0.5f * cp1.x + 0.25f * cp2.x,
                             0.25f * prev_point.y + 0.5f * cp1.y + 0.25f * cp2.y);

         mid3 = CGPointMake( 0.25f * cp1.x + 0.5f * cp2.x + 0.25f * current_point.x,
                             0.25f * cp1.y + 0.5f * cp2.y + 0.25f * current_point.y);

         // Add area contributions
         area += (prev_point.x * mid1.y - mid1.x * prev_point.y);
         area += (mid1.x * mid2.y - mid2.x * mid1.y);
         area += (mid2.x * mid3.y - mid3.x * mid2.y);
         area += (mid3.x * current_point.y - current_point.x * mid3.y);

         prev_point = current_point;
         break;
      }

      case CGPathCircleSegmentCommand:
      {
         CGPoint    center;
         CGPoint    last_sample;
         float      radius;
         float      start_angle;
         float      end_angle;
         float      angle_diff;
         const int  NUM_SAMPLES = 8;
         int        i;
         float      t;
         float      angle;
         CGPoint    sample;

         center        = CGPointMake( *f, *(f + 1));
         f            += 2;
         current_point = CGPointMake( *f, *(f + 1));
         f            += 2;

         radius = sqrt( (prev_point.x - center.x) * (prev_point.x - center.x) +
                        (prev_point.y - center.y) * (prev_point.y - center.y));

         // Get angles
         start_angle = atan2f( prev_point.y - center.y, prev_point.x - center.x);
         end_angle   = atan2f( current_point.y - center.y, current_point.x - center.x);

         // Calculate angle difference ensuring we take the shortest path
         angle_diff = end_angle - start_angle;
         if( angle_diff > M_PI)
            angle_diff -= 2.0f * M_PI;
         if( angle_diff < -M_PI)
            angle_diff += 2.0f * M_PI;

         // Sample points along the arc to approximate area
         last_sample = prev_point;

         for( i = 1; i <= NUM_SAMPLES; i++)
         {
            t     = (float) i / NUM_SAMPLES;
            angle = start_angle + angle_diff * t;

            sample = CGPointMake( center.x + radius * cosf( angle),
                                  center.y + radius * sinf( angle));

            // Add area contribution
            area += (last_sample.x * sample.y - sample.x * last_sample.y);

            last_sample = sample;
         }

         prev_point = current_point;
         break;
      }

      case CGPathCloseSubpathCommand:
         // Close the path by connecting back to the first point
         area += (prev_point.x * first_point.y - first_point.x * prev_point.y);
         is_in_subpath = 0;
         current_point = first_point;
         break;

      case CGPathFillStyleCommand:
         // Skip fill style command for area calculation
         f += 1;
         break;

      default:
         // Unknown command
         break;
      }
   }

   // If we ended without a close command, close it implicitly
   if( is_in_subpath && ! is_first_point)
   {
      area += (prev_point.x * first_point.y - first_point.x * prev_point.y);  // Flipped sign
      area  = fabsf( area);  // Make sure area is positive (clockwise)
   }

   return( area * 0.5f);
}
