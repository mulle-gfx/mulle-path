#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

// Helper function to print raw path data
static void _debug_print_path_floats(CGPath *path)
{
   float *f = _mulle_floatarray_get_floats(&path->_floats);
   unsigned int n = _mulle_floatarray_get_count(&path->_floats);

   mulle_fprintf(stderr, "Path floats (%d total): ", n);
   for(unsigned int i = 0; i < n; i++) {
      mulle_fprintf(stderr, "%.3f ", f[i]);
   }
   mulle_fprintf(stderr, "\n");
}

// Exact copy of examplePath6 from demo
static CGPath *examplePath6(int close)
{
   CGPath *path;
   float cx = 1.5f, cy = 1.5f;  // center

   path = CGPathCreate(NULL);

   // 1. Outer circle (solid) - keep same size
   CGPathMoveToPoint(path, CGPointMake(cx + 1.2f, cy));
   CGPathAddArcWithCenter(path,
                         CGPointMake(cx, cy),    // center
                         1.2f,                   // radius
                         0.0f,                   // start angle
                         -1.0);                  // full circle CCW
   CGPathCloseSubpath(path);
   CGPathSetSubpathFillStyle(path, CARotationDirectionCounterClockWise);  // Solid

   // DEBUG: Print path after first subpath
   mulle_fprintf(stderr, "=== AFTER CIRCLE SUBPATH ===\n");
   _debug_print_path_floats(path);

   // 2. Bezier curve hole (even larger, almost touching circle)
   CGPathMoveToPoint(path, CGPointMake(cx + 1.05f, cy));

   // DEBUG: Print path after MoveTo
   mulle_fprintf(stderr, "=== AFTER HOLE MOVETO ===\n");
   _debug_print_path_floats(path);

   CGPathAddCurveToPoint(path,
                        CGPointMake(cx + 1.05f, cy - 0.7f),   // control 1 - up
                        CGPointMake(cx - 1.05f, cy - 0.7f),   // control 2 - up left
                        CGPointMake(cx - 1.05f, cy));          // end left

   // DEBUG: Print path after first bezier
   mulle_fprintf(stderr, "=== AFTER FIRST BEZIER ===\n");
   mulle_fprintf(stderr, "Expected: cp1=(%.3f,%.3f) cp2=(%.3f,%.3f) end=(%.3f,%.3f)\n",
          cx + 1.05f, cy - 0.7f, cx - 1.05f, cy - 0.7f, cx - 1.05f, cy);
   _debug_print_path_floats(path);

   CGPathAddCurveToPoint(path,
                        CGPointMake(cx - 1.05f, cy + 0.7f),   // control 1 - down
                        CGPointMake(cx + 1.05f, cy + 0.7f),   // control 2 - down right
                        CGPointMake(cx + 1.05f, cy));          // back to start

   // DEBUG: Print path after second bezier
   mulle_fprintf(stderr, "=== AFTER SECOND BEZIER ===\n");
   mulle_fprintf(stderr, "Expected: cp1=(%.3f,%.3f) cp2=(%.3f,%.3f) end=(%.3f,%.3f)\n",
          cx - 1.05f, cy + 0.7f, cx + 1.05f, cy + 0.7f, cx + 1.05f, cy);
   _debug_print_path_floats(path);

   CGPathCloseSubpath(path);

   // DEBUG: Print path before hole marking
   mulle_fprintf(stderr, "=== BEFORE HOLE MARKING ===\n");
   _debug_print_path_floats(path);

   CGPathSetSubpathFillStyle(path, CARotationDirectionClockWise);   // Hole

   // DEBUG: Print path after hole marking
   mulle_fprintf(stderr, "=== AFTER HOLE MARKING ===\n");
   _debug_print_path_floats(path);

   // 3. Quadratic curve inside (much larger - ~4x area) - THE PROBLEM AREA
   CGPathMoveToPoint(path, CGPointMake(cx + 0.7f, cy));
   CGPathAddQuadToPoint(path,
                       CGPointMake(cx, cy - 0.5f),          // control point up
                       CGPointMake(cx - 0.7f, cy));         // end left
   CGPathAddQuadToPoint(path,
                       CGPointMake(cx, cy + 0.5f),          // control point down
                       CGPointMake(cx + 0.7f, cy));         // back to start
   CGPathCloseSubpath(path);
   CGPathSetSubpathFillStyle(path, CARotationDirectionCounterClockWise);  // Solid again

   return(path);
}



void test_examplePath6_normals(void)
{
    CGPath *path;
    CAPose pose;
    float test_fractions[] = { 0.0f, 0.25f, 0.5f, 0.75f, 0.9f, 0.95f, 0.961f, 1.0f };
    int num_tests = sizeof(test_fractions) / sizeof(test_fractions[0]);

    mulle_printf( "=== ExamplePath6 Normal Test ===\n\n");  // Test output to stdout

    path = examplePath6(1);  // closed

    float length = CGPathGetLength(path);
    mulle_fprintf(stderr, "DEBUG: Path length: %.3f\n", length);  // Debug to stderr

    for(int i = 0; i < num_tests; i++)
    {
        float fraction = test_fractions[i];
        mulle_printf( "Testing fraction %.3f:\n", fraction);  // Test result to stdout

        pose = CGPathGetPoseAtFraction(path, fraction);

        mulle_printf( "Position: (%.3f, %.3f)\n", pose.position.x, pose.position.y);  // Test result
        mulle_printf( "Normal:   (%.3f, %.3f)\n", pose.normal.dx, pose.normal.dy);    // Test result

        // For CCW direction, we want the intended rotation amount
        if (direction == CARotationDirectionCounterClockWise) {
            total_angle = a1 - a0;
            // Don't normalize! Use the original rotation magnitude
            // The sign already indicates direction
        } else {
            total_angle = a0 - a1;
            // Don't normalize! Use the original rotation magnitude
        }

        // Use absolute value only for segment creation logic
        float abs_total_angle = fabsf(total_angle);

        // Calculate normal length (should be 1.0)
        float normal_length = sqrtf(pose.normal.dx * pose.normal.dx + pose.normal.dy * pose.normal.dy);
        mulle_printf( "Normal length: %.6f %s\n", normal_length,
               (fabsf(normal_length - 1.0f) < 0.001f) ? "✓" : "✗");  // Test result
        mulle_printf( "\n");
    }

    CGPathDestroy(path);
}

int main(void)
{
    mulle_printf( "CGPath ExamplePath6 Pose/Normal Test\n");     // Test framework needs this
    mulle_printf( "====================================\n\n");

    test_examplePath6_normals();

    mulle_printf( "Test Complete\n");  // Test framework result
    return 0;
}
