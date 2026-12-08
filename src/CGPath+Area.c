//
//  CGPath+Area.c
//  mulle-path
//
//  Copyright (c) 2026 Nat!, Mulle kybernetiK.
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
      area += (prev_point.x * first_point.y - first_point.x * prev_point.y);
   }

   return( area * 0.5f);
}



//
// Signed area of a single subpath. subpathStartIndex is the index into the
// float array of the subpath's CGPathMoveCommand, as returned by
// CGPathFindSubpathIndices.
//
float   CGPathCalculateSubpathArea( CGPath *path, unsigned int subpathStartIndex)
{
   unsigned int   count;
   unsigned int   length;
   unsigned int   size;
   float         *f;
   float         *floats;
   float         *sentinel;
   float         *start;

   if( ! path)
      return( 0.0f);

   count  = _mulle_floatarray_get_count( &path->_floats);
   floats = _mulle_floatarray_get_floats( &path->_floats);

   if( subpathStartIndex >= count)
      return( 0.0f);

   start = &floats[ subpathStartIndex];
   if( (int) *start != CGPathMoveCommand)
      return( 0.0f);

   // the subpath ends where the next one begins
   sentinel = &floats[ count];
   for( f = start; f < sentinel; )
   {
      if( f != start && (int) *f == CGPathMoveCommand)
         break;

      size = _CGPathCommandFloats( (int) *f);
      if( ! size)
         break;

      f += size;
   }

   length = (unsigned int) (f - start);
   return( _CGPathCalculateAreaForCommands( start, length));
}


//
// Returns an array of float indices, each one pointing at the
// CGPathMoveCommand that starts a subpath. The array is allocated with the
// default allocator and is owned by the caller.
//
unsigned int   *CGPathFindSubpathIndices( CGPath *path, unsigned int *outCount)
{
   unsigned int   count;
   unsigned int   i;
   unsigned int   n;
   unsigned int   size;
   unsigned int  *indices;
   float         *floats;

   if( outCount)
      *outCount = 0;

   if( ! path)
      return( NULL);

   count  = _mulle_floatarray_get_count( &path->_floats);
   floats = _mulle_floatarray_get_floats( &path->_floats);

   // every subpath needs at least a move command
   indices = mulle_allocator_malloc( NULL, (count / 3 + 1) * sizeof( unsigned int));

   n = 0;
   for( i = 0; i < count; )
   {
      if( (int) floats[ i] == CGPathMoveCommand)
         indices[ n++] = i;

      size = _CGPathCommandFloats( (int) floats[ i]);
      if( ! size)
         break;

      i += size;
   }

   if( outCount)
      *outCount = n;

   return( indices);
}
