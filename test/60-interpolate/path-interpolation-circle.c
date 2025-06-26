/*
 * KEY LEARNINGS FROM DEBUGGING SESSION:
 * ====================================
 *
 * COORDINATE SYSTEM:
 * - Uses SCREEN COORDINATES: Y increases DOWNWARD (not mathematical upward)
 * - This affects angle calculations, rotations, and normal vectors
 * - atan2f(y, x) gives angles in screen coordinate system
 *
 * CGPATH CIRCLE SEGMENT ARCHITECTURE:
 * - Each CGPathCircleSegmentCommand is GUARANTEED to be < 180° by design
 * - Longer arcs are automatically split into multiple segments in _CGPathConvertArcToCircleSegment()
 * - Full circles are split into 3 segments of 120° each
 * - There is NO ambiguity about "longer vs shorter arc" - each segment has only ONE path
 *
 * ARC CREATION PROCESS:
 * - CGPathAddArcWithCenter() converts to multiple CGPathCircleSegmentCommand entries
 * - Each segment stores: [command, center.x, center.y, end_point.x, end_point.y]
 * - Start point is implicit (previous current_point), radius calculated dynamically
 * - Direction preserved through proper segment sequencing
 *
 * INTERPOLATION CHALLENGES DISCOVERED:
 * - Angle difference normalization in interpolation can cause issues
 * - The code: if (angle_diff > M_PI) angle_diff -= 2π; can break expected behavior
 * - For segments < 180°, this normalization should be safe, but bugs can creep in
 * - Key debug points: raw atan2f results, angle_diff before/after normalization, final angle calc
 *
 * DEBUGGING METHODOLOGY:
 * - Compare CAPolarPoint expected values vs actual interpolated points
 * - Trace: arc creation → segment storage → interpolation calculation → final coordinates
 * - Add step-by-step debug output for angle calculations in CGPath+Interpolate.c
 * - Verify: a0, a1, angle_diff, t-parameter, final interpolated angle
 *
 * CRITICAL INSIGHT:
 * - The interpolation bug was in angle calculation details, not the high-level architecture
 * - Each individual circle segment is mathematically sound (< 180°)
 * - The issue was in how the interpolation code computed intermediate angles
 */

#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>


void   test_path_interpolation(void)
{
   CGPath         *path;
   CGPoint        point;
   CAPolarPoint   polar;
   CGPoint        check;
   CGFloat        x;

   path = CGPathCreate(NULL);
   CGPathAddArcWithCenter( path,
                           CGPointMake(0.0f, 0.0f),
                           1.0f,
                           CAAngleN,
                           1.0);

   for( x = 0.0; x <= 1.0; x += 1.0f / 16.0f)
   {
      point = _CGPathGetPointAtFraction( path, x);
      polar = CAPolarPointMakeWithRotation( 1.0f, x);
      check = CGPointMakeWithPolarPoint( polar);
      mulle_printf("t=%.2f: %.3f, %.3f (CAPolarPoint: %.3f %.3f)\n", x, point.x, point.y, check.x, check.y);

   }
   CGPathDestroy(path);
}


int   main( int argc, char *argv[])
{
    test_path_interpolation();  // Add this line
    return 0;
}
