#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

void   test_arc_reverse_basic(void)
{
        CGPoint center;
        float radius, a0, a1, direction;
        CGPoint original_center;
        float original_radius, original_a0, original_a1, original_direction;

        printf("=== Arc Reversal - Basic Tests ===\n\n");

        // Test 1: Simple quarter arc clockwise
        printf("Test 1: Basic quarter arc reversal (clockwise)\n");
        center = CGPointMake(0.0f, 0.0f);
        radius = 5.0f;
        a0 = 0.0f;           // 0 degrees (3 o'clock)
        a1 = M_PI_2;         // 90 degrees (12 o'clock)
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Original: center(%.1f,%.1f) radius=%.1f from %.2f to %.2f direction=%.0f\n",
               original_center.x, original_center.y, original_radius,
               original_a0, original_a1, original_direction);
        printf("Reversed: center(%.1f,%.1f) radius=%.1f from %.2f to %.2f direction=%.0f\n",
               center.x, center.y, radius, a0, a1, direction);

        printf("Center unchanged: %s\n", CGPointEqualToPoint(center, original_center) ? "YES" : "NO");
        printf("Radius unchanged: %s\n", (radius == original_radius) ? "YES" : "NO");
        printf("Angles swapped: %s\n", (a0 == original_a1 && a1 == original_a0) ? "YES" : "NO");
        printf("Direction flipped: %s\n", (direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 2: Counter-clockwise arc
        printf("Test 2: Counter-clockwise arc reversal\n");
        center = CGPointMake(10.0f, -5.0f);
        radius = 3.0f;
        a0 = M_PI;           // 180 degrees (9 o'clock)
        a1 = 3*M_PI_2;       // 270 degrees (6 o'clock)
        direction = (float)CARotationDirectionCounterClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("CCW arc reversal correct: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 3: Large arc (more than 180 degrees)
        printf("Test 3: Large arc reversal\n");
        center = CGPointMake(-2.0f, 8.0f);
        radius = 12.0f;
        a0 = 0.0f;
        a1 = 5*M_PI_4;       // 225 degrees
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Large arc reversal correct: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");
}

void   test_arc_reverse_edge_cases(void)
{
        CGPoint center;
        float radius, a0, a1, direction;
        CGPoint original_center;
        float original_radius, original_a0, original_a1, original_direction;

        printf("=== Arc Reversal - Edge Cases ===\n\n");

        // Test 1: Zero angle arc (degenerate)
        printf("Test 1: Zero angle arc (start == end)\n");
        center = CGPointMake(0.0f, 0.0f);
        radius = 5.0f;
        a0 = M_PI_4;         // 45 degrees
        a1 = M_PI_4;         // Same as start - degenerate arc
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Zero arc handled: angles remain same, direction flipped: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&  // Still same since they were equal
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 2: Full circle (2π radians)
        printf("Test 2: Full circle arc\n");
        center = CGPointMake(5.0f, -5.0f);
        radius = 8.0f;
        a0 = 0.0f;
        a1 = 2*M_PI;         // Full circle
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Full circle reversal: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 3: Very small arc
        printf("Test 3: Very small arc (minimal angle)\n");
        center = CGPointMake(0.0f, 0.0f);
        radius = 10.0f;
        a0 = 0.0f;
        a1 = 0.001f;         // Very small angle
        direction = (float)CARotationDirectionCounterClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Tiny arc precision preserved: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                fabsf(a0 - original_a1) < 0.0001f && fabsf(a1 - original_a0) < 0.0001f &&
                direction == (float)CARotationDirectionClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 4: Zero radius (degenerate)
        printf("Test 4: Zero radius arc\n");
        center = CGPointMake(3.0f, 7.0f);
        radius = 0.0f;
        a0 = M_PI_4;
        a1 = 3*M_PI_4;
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Zero radius handled: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 5: Negative angles
        printf("Test 5: Negative angles\n");
        center = CGPointMake(-10.0f, 15.0f);
        radius = 6.0f;
        a0 = -M_PI_2;        // -90 degrees
        a1 = -M_PI_4;        // -45 degrees
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Negative angles handled: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");
}

void   test_arc_reverse_double_reversal(void)
{
        CGPoint center;
        float radius, a0, a1, direction;
        CGPoint original_center;
        float original_radius, original_a0, original_a1, original_direction;

        printf("=== Arc Reversal - Double Reversal ===\n\n");

        printf("Test 1: Double reversal returns to original\n");
        center = CGPointMake(15.0f, -8.0f);
        radius = 4.5f;
        a0 = M_PI_4;         // 45 degrees
        a1 = 7*M_PI_4;       // 315 degrees (large arc)
        direction = (float)CARotationDirectionCounterClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        printf("Original: center(%.1f,%.1f) radius=%.1f from %.2f to %.2f direction=%.0f\n",
               original_center.x, original_center.y, original_radius,
               original_a0, original_a1, original_direction);

        // First reversal
        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);
        printf("After 1st reversal: center(%.1f,%.1f) radius=%.1f from %.2f to %.2f direction=%.0f\n",
               center.x, center.y, radius, a0, a1, direction);

        // Second reversal
        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);
        printf("After 2nd reversal: center(%.1f,%.1f) radius=%.1f from %.2f to %.2f direction=%.0f\n",
               center.x, center.y, radius, a0, a1, direction);

        printf("Returned to original: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a0 && a1 == original_a1 &&
                direction == original_direction) ? "YES" : "NO");
        printf("\n");
}

void   test_arc_reverse_special_angles(void)
{
        CGPoint center;
        float radius, a0, a1, direction;
        CGPoint original_center;
        float original_radius, original_a0, original_a1, original_direction;

        printf("=== Arc Reversal - Special Angles ===\n\n");

        // Test 1: Cardinal directions
        printf("Test 1: Cardinal direction arc (0° to 90°)\n");
        center = CGPointMake(0.0f, 0.0f);
        radius = 10.0f;
        a0 = 0.0f;           // East
        a1 = M_PI_2;         // North
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Cardinal arc reversal: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 2: Diagonal arc (45° to 225°)
        center = CGPointMake(5.0f, 5.0f);
        radius = 7.0f;
        a0 = M_PI_4;         // 45 degrees (NE)
        a1 = 5*M_PI_4;       // 225 degrees (SW)
        direction = (float)CARotationDirectionCounterClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Diagonal arc reversal: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 3: Semicircle
        printf("Test 3: Semicircle (180°)\n");
        center = CGPointMake(-3.0f, 8.0f);
        radius = 12.0f;
        a0 = 0.0f;           // 0 degrees
        a1 = M_PI;           // 180 degrees
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Semicircle reversal: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 4: Three-quarter circle
        printf("Test 4: Three-quarter circle (270°)\n");
        center = CGPointMake(20.0f, -10.0f);
        radius = 15.0f;
        a0 = M_PI_2;         // 90 degrees
        a1 = 2*M_PI;         // 360 degrees (equivalent to 0)
        direction = (float)CARotationDirectionCounterClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Three-quarter circle reversal: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionClockWise) ? "YES" : "NO");
        printf("\n");
}

void   test_arc_reverse_large_values(void)
{
        CGPoint center;
        float radius, a0, a1, direction;
        CGPoint original_center;
        float original_radius, original_a0, original_a1, original_direction;

        printf("=== Arc Reversal - Large Values ===\n\n");

        // Test 1: Large radius
        printf("Test 1: Large radius arc\n");
        center = CGPointMake(0.0f, 0.0f);
        radius = 1000000.0f;
        a0 = 0.0f;
        a1 = M_PI_4;
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Large radius handled: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 2: Large center coordinates
        printf("Test 2: Large center coordinates\n");
        center = CGPointMake(500000.0f, -750000.0f);
        radius = 25.0f;
        a0 = M_PI;
        a1 = 3*M_PI_2;
        direction = (float)CARotationDirectionCounterClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Large center coordinates handled: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 3: Large angles (multiple rotations)
        printf("Test 3: Large angles (multiple rotations)\n");
        center = CGPointMake(10.0f, 10.0f);
        radius = 5.0f;
        a0 = 0.0f;
        a1 = 6*M_PI;         // 3 full rotations
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Multiple rotations handled: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");
}

void   test_arc_reverse_precision(void)
{
        CGPoint center;
        float radius, a0, a1, direction;
        CGPoint original_center;
        float original_radius, original_a0, original_a1, original_direction;

        printf("=== Arc Reversal - Precision Tests ===\n\n");

        // Test 1: High precision angles
        printf("High precision angles\n");
        center = CGPointMake(1.234567f, -9.876543f);
        radius = 3.141592f;
        a0 = 0.123456789f;
        a1 = 2.987654321f;
        direction = (float)CARotationDirectionCounterClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        printf("Before reversal: a0=%.9f, a1=%.9f\n", a0, a1);

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("After reversal: a0=%.9f, a1=%.9f\n", a0, a1);
        printf("Expected: a0=%.9f, a1=%.9f\n", original_a1, original_a0);
        printf("Differences: a0_diff=%.9f, a1_diff=%.9f\n",
               fabsf(a0 - original_a1), fabsf(a1 - original_a0));

   /*printf("Part 1 (center.x): %.9f < 0.0001 = %s\n", fabsf(center.x - original_center.x), (fabsf(center.x - original_center.x) < 0.0001f) ? "PASS" : "FAIL");
   printf("Part 2 (center.y): %.9f < 0.0001 = %s\n", fabsf(center.y - original_center.y), (fabsf(center.y - original_center.y) < 0.0001f) ? "PASS" : "FAIL");
   printf("Part 3 (radius): %.9f < 0.0001 = %s\n", fabsf(radius - original_radius), (fabsf(radius - original_radius) < 0.0001f) ? "PASS" : "FAIL");
   printf("Part 6 (direction): %.0f == %.0f = %s\n", direction, (float)CARotationDirectionClockWise, (direction == (float)CARotationDirectionClockWise) ? "PASS" : "FAIL");
*/
// Part 1 (center.x)
   printf("Part 1 (center.x): %.9f < 0.0001 = %s\n", fabsf(center.x - original_center.x),
          (fabsf(center.x - original_center.x) < 0.0001f) ? "PASS" : "FAIL");

// Part 2 (center.y)
   printf("Part 2 (center.y): %.9f < 0.0001 = %s\n", fabsf(center.y - original_center.y),
          (fabsf(center.y - original_center.y) < 0.0001f) ? "PASS" : "FAIL");

// Part 3 (radius)
   printf("Part 3 (radius): %.9f < 0.0001 = %s\n", fabsf(radius - original_radius),
          (fabsf(radius - original_radius) < 0.0001f) ? "PASS" : "FAIL");

// Part 6 (direction)
   printf("Part 6 (direction): %.0f == %.0f = %s\n", direction, (float) CARotationDirectionClockWise,
          (direction == (float) CARotationDirectionClockWise) ? "PASS" : "FAIL");
        printf("High precision preserved: %s\n",
               (fabsf(center.x - original_center.x) < 0.0001f &&
                fabsf(center.y - original_center.y) < 0.0001f &&
                fabsf(radius - original_radius) < 0.0001f &&
                fabsf(a0 - original_a1) < 0.0001f &&
                fabsf(a1 - original_a0) < 0.0001f &&
                direction == (float)CARotationDirectionClockWise) ? "YES" : "NO");
        printf("\n");

        // Test 2: Very small radius
        printf("Test 2: Very small radius\n");
        center = CGPointMake(0.0f, 0.0f);
        radius = 0.000001f;
        a0 = 0.0f;
        a1 = M_PI_2;
        direction = (float)CARotationDirectionClockWise;

        original_center = center;
        original_radius = radius;
        original_a0 = a0;
        original_a1 = a1;
        original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("Tiny radius preserved: %s\n",
               (CGPointEqualToPoint(center, original_center) &&
                fabsf(radius - original_radius) < 0.0000001f &&
                fabsf(a0 - original_a1) < 0.000001f &&
                fabsf(a1 - original_a0) < 0.000001f &&
                direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
        printf("\n");
}

void   test_arc_reverse_multiple_arcs(void)
{
        typedef struct {
            CGPoint center;
            float radius;
            float a0;
            float a1;
            float direction;
        } ArcSegment;

        ArcSegment arcs[4];
        ArcSegment originals[4];
        int i;

        printf("=== Arc Reversal - Multiple Arcs ===\n\n");

        printf("Test 1: Multiple independent arcs\n");

        // Initialize test arcs
        arcs[0].center = CGPointMake(0.0f, 0.0f);
        arcs[0].radius = 5.0f;
        arcs[0].a0 = 0.0f;
        arcs[0].a1 = M_PI_2;
        arcs[0].direction = (float)CARotationDirectionClockWise;

        arcs[1].center = CGPointMake(10.0f, 10.0f);
        arcs[1].radius = 8.0f;
        arcs[1].a0 = M_PI;
        arcs[1].a1 = 3*M_PI_2;
        arcs[1].direction = (float)CARotationDirectionCounterClockWise;

        arcs[2].center = CGPointMake(-5.0f, 15.0f);
        arcs[2].radius = 3.0f;
        arcs[2].a0 = M_PI_4;
        arcs[2].a1 = 7*M_PI_4;
        arcs[2].direction = (float)CARotationDirectionClockWise;

        arcs[3].center = CGPointMake(20.0f, -10.0f);
        arcs[3].radius = 12.0f;
        arcs[3].a0 = 0.0f;
        arcs[3].a1 = 2*M_PI;
        arcs[3].direction = (float)CARotationDirectionCounterClockWise;

        // Save originals
        for(i = 0; i < 4; i++)
        {
            originals[i] = arcs[i];
        }

        printf("Before reversal:\n");
        for(i = 0; i < 4; i++)
        {
            printf("  Arc %d: center(%.1f,%.1f) radius=%.1f from %.2f to %.2f direction=%.0f\n", i,
                   arcs[i].center.x, arcs[i].center.y, arcs[i].radius,
                   arcs[i].a0, arcs[i].a1, arcs[i].direction);
        }

        // Reverse all arcs
        for(i = 0; i < 4; i++)
        {
            _CGPathReverseArcSegment(&arcs[i].center, &arcs[i].radius, &arcs[i].a0, &arcs[i].a1, &arcs[i].direction);
        }

        printf("After reversal:\n");
        for(i = 0; i < 4; i++)
        {
            printf("  Arc %d: center(%.1f,%.1f) radius=%.1f from %.2f to %.2f direction=%.0f\n", i,
                   arcs[i].center.x, arcs[i].center.y, arcs[i].radius,
                   arcs[i].a0, arcs[i].a1, arcs[i].direction);
        }

        // Verify each arc was reversed correctly
        int all_correct = 1;
        for(i = 0; i < 4; i++)
        {
            float expected_direction = (originals[i].direction == (float)CARotationDirectionClockWise) ?
                                       (float)CARotationDirectionCounterClockWise : (float)CARotationDirectionClockWise;

            if(!CGPointEqualToPoint(arcs[i].center, originals[i].center) ||
               arcs[i].radius != originals[i].radius ||
               arcs[i].a0 != originals[i].a1 ||
               arcs[i].a1 != originals[i].a0 ||
               arcs[i].direction != expected_direction)
            {
                all_correct = 0;
                break;
            }
        }

        printf("All arcs reversed correctly: %s\n", all_correct ? "YES" : "NO");
        printf("\n");
}

void   test_arc_reverse_geometric_properties(void)
{
        CGPoint center;
        float radius, a0, a1, direction;
        float original_arc_length, reversed_arc_length;
        float angle_span, original_angle_span;

        printf("=== Arc Reversal - Geometric Properties ===\n\n");

        printf("Test 1: Arc length preservation\n");
        center = CGPointMake(5.0f, -3.0f);
        radius = 10.0f;
        a0 = M_PI_4;         // 45 degrees
        a1 = 5*M_PI_4;       // 225 degrees
        direction = (float)CARotationDirectionClockWise;

        // Calculate original arc length
        original_angle_span = fabsf(a1 - a0);
        original_arc_length = radius * original_angle_span;

        printf("Original arc: span=%.3f radians, length=%.2f\n", original_angle_span, original_arc_length);

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        // Calculate reversed arc length
        angle_span = fabsf(a1 - a0);
        reversed_arc_length = radius * angle_span;

        printf("Reversed arc: span=%.3f radians, length=%.2f\n", angle_span, reversed_arc_length);
        printf("Arc length preserved: %s\n",
               (fabsf(original_arc_length - reversed_arc_length) < 0.001f) ? "YES" : "NO");
        printf("\n");

        // Test 2: Center distance preservation
        printf("Test 2: Distance from center to arc endpoints\n");
        center = CGPointMake(0.0f, 0.0f);
        radius = 7.5f;
        a0 = 0.0f;
        a1 = M_PI/3;         // 60 degrees
        direction = (float)CARotationDirectionCounterClockWise;

        // Calculate endpoint distances (should always equal radius)
        CGPoint start_point = CGPointMake(center.x + radius * cosf(a0), center.y + radius * sinf(a0));
        CGPoint end_point = CGPointMake(center.x + radius * cosf(a1), center.y + radius * sinf(a1));

        float original_start_dist = sqrtf(powf(start_point.x - center.x, 2) + powf(start_point.y - center.y, 2));
        float original_end_dist = sqrtf(powf(end_point.x - center.x, 2) + powf(end_point.y - center.y, 2));

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        // Recalculate after reversal
        start_point = CGPointMake(center.x + radius * cosf(a0), center.y + radius * sinf(a0));
        end_point = CGPointMake(center.x + radius * cosf(a1), center.y + radius * sinf(a1));

        float reversed_start_dist = sqrtf(powf(start_point.x - center.x, 2) + powf(start_point.y - center.y, 2));
        float reversed_end_dist = sqrtf(powf(end_point.x - center.x, 2) + powf(end_point.y - center.y, 2));

        printf("Distance consistency: original(%.2f,%.2f) reversed(%.2f,%.2f) all equal radius: %s\n",
               original_start_dist, original_end_dist, reversed_start_dist, reversed_end_dist,
               (fabsf(original_start_dist - radius) < 0.001f &&
                fabsf(original_end_dist - radius) < 0.001f &&
                fabsf(reversed_start_dist - radius) < 0.001f &&
                fabsf(reversed_end_dist - radius) < 0.001f) ? "YES" : "NO");
    printf("\n");
}

void   test_arc_reverse_angle_normalization(void)
{
    CGPoint center;
    float radius, a0, a1, direction;
    CGPoint original_center;
    float original_radius, original_a0, original_a1, original_direction;

    printf("=== Arc Reversal - Angle Normalization ===\n\n");

    // Test 1: Angles greater than 2π
    printf("Test 1: Angles greater than 2π\n");
    center = CGPointMake(8.0f, -12.0f);
    radius = 6.0f;
    a0 = 3*M_PI;         // 540 degrees (equivalent to π)
    a1 = 5*M_PI;         // 900 degrees (equivalent to π)
    direction = (float)CARotationDirectionClockWise;

    original_center = center;
    original_radius = radius;
    original_a0 = a0;
    original_a1 = a1;
    original_direction = direction;

    _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

    printf("Large angles handled: %s\n",
           (CGPointEqualToPoint(center, original_center) &&
            radius == original_radius &&
            a0 == original_a1 && a1 == original_a0 &&
            direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
    printf("\n");

    // Test 2: Mixed positive and negative angles
    printf("Test 2: Mixed positive and negative angles\n");
    center = CGPointMake(-15.0f, 20.0f);
    radius = 9.0f;
    a0 = -M_PI_4;        // -45 degrees
    a1 = M_PI_4;         // 45 degrees
    direction = (float)CARotationDirectionCounterClockWise;

    original_center = center;
    original_radius = radius;
    original_a0 = a0;
    original_a1 = a1;
    original_direction = direction;

    _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

    printf("Mixed sign angles handled: %s\n",
           (CGPointEqualToPoint(center, original_center) &&
            radius == original_radius &&
            a0 == original_a1 && a1 == original_a0 &&
            direction == (float)CARotationDirectionClockWise) ? "YES" : "NO");
    printf("\n");

    // Test 3: Equivalent angles (differ by 2π)
    printf("Test 3: Equivalent angles (differ by 2π)\n");
    center = CGPointMake(0.0f, 0.0f);
    radius = 4.0f;
    a0 = M_PI_2;         // 90 degrees
    a1 = M_PI_2 + 2*M_PI; // 90 + 360 = 450 degrees (equivalent to 90)
    direction = (float)CARotationDirectionClockWise;

    original_center = center;
    original_radius = radius;
    original_a0 = a0;
    original_a1 = a1;
    original_direction = direction;

    _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

    printf("Equivalent angles handled: %s\n",
           (CGPointEqualToPoint(center, original_center) &&
            radius == original_radius &&
            a0 == original_a1 && a1 == original_a0 &&
            direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
    printf("\n");
}

void   test_arc_reverse_extreme_cases(void)
{
    CGPoint center;
    float radius, a0, a1, direction;

    printf("=== Arc Reversal - Extreme Cases ===\n\n");

    // Test 1: Very large radius with tiny angle
    printf("Test 1: Huge radius with tiny angle\n");
    center = CGPointMake(0.0f, 0.0f);
    radius = 1000000.0f;
    a0 = 0.0f;
    a1 = 0.000001f;      // Tiny angle
    direction = (float)CARotationDirectionClockWise;

    CGPoint original_center = center;
    float original_radius = radius;
    float original_a0 = a0;
    float original_a1 = a1;
    float original_direction = direction;

    _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

    printf("Extreme radius/angle combo handled: %s\n",
           (CGPointEqualToPoint(center, original_center) &&
            radius == original_radius &&
            fabsf(a0 - original_a1) < 0.0000001f &&
            fabsf(a1 - original_a0) < 0.0000001f &&
            direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
    printf("\n");

    // Test 2: Tiny radius with large angle
    printf("Test 2: Tiny radius with large angle\n");
    center = CGPointMake(100.0f, -200.0f);
    radius = 0.000001f;
    a0 = 0.0f;
    a1 = 10*M_PI;        // 5 full rotations
    direction = (float)CARotationDirectionCounterClockWise;

    original_center = center;
    original_radius = radius;
    original_a0 = a0;
    original_a1 = a1;
    original_direction = direction;

    _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

    printf("Tiny radius/large angle combo handled: %s\n",
           (CGPointEqualToPoint(center, original_center) &&
            fabsf(radius - original_radius) < 0.0000001f &&
            a0 == original_a1 && a1 == original_a0 &&
            direction == (float)CARotationDirectionClockWise) ? "YES" : "NO");
    printf("\n");

    // Test 3: Extreme center coordinates
    printf("Test 3: Extreme center coordinates\n");
    center = CGPointMake(999999.0f, -999999.0f);
    radius = 50.0f;
    a0 = M_PI / 3;
    a1 = 2*M_PI / 3;
    direction = (float)CARotationDirectionClockWise;

    original_center = center;
    original_radius = radius;
    original_a0 = a0;
    original_a1 = a1;
    original_direction = direction;

    _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

    printf("Extreme coordinates handled: %s\n",
           (CGPointEqualToPoint(center, original_center) &&
            radius == original_radius &&
            a0 == original_a1 && a1 == original_a0 &&
            direction == (float)CARotationDirectionCounterClockWise) ? "YES" : "NO");
    printf("\n");
}

void   test_arc_reverse_consistency(void)
{
    CGPoint center;
    float radius, a0, a1, direction;
    int i;

    printf("=== Arc Reversal - Consistency Tests ===\n\n");

    printf("Test 1: Multiple reversals of same arc\n");

    // Test the same arc multiple times to ensure consistent behavior
    for(i = 0; i < 5; i++)
    {
        center = CGPointMake(7.0f, -4.0f);
        radius = 8.5f;
        a0 = M_PI / 6;         // 30 degrees
        a1 = 5* M_PI / 6;       // 150 degrees
        direction = (float)CARotationDirectionClockWise;

        CGPoint original_center = center;
        float original_radius = radius;
        float original_a0 = a0;
        float original_a1 = a1;
        float original_direction = direction;

        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("  Iteration %d: %s\n", i+1,
               (CGPointEqualToPoint(center, original_center) &&
                radius == original_radius &&
                a0 == original_a1 && a1 == original_a0 &&
                direction == (float)CARotationDirectionCounterClockWise) ? "PASS" : "FAIL");
    }
    printf("\n");

    printf("Test 2: Alternating double reversals\n");
    center = CGPointMake(-8.0f, 12.0f);
    radius = 6.0f;
    a0 = 0.0f;
    a1 = 3*M_PI_4;
    direction = (float)CARotationDirectionCounterClockWise;

    CGPoint start_center = center;
    float start_radius = radius;
    float start_a0 = a0;
    float start_a1 = a1;
    float start_direction = direction;

    // Perform multiple double reversals
    for(i = 0; i < 3; i++)
    {
        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);
        _CGPathReverseArcSegment(&center, &radius, &a0, &a1, &direction);

        printf("  After double reversal %d: %s\n", i+1,
               (CGPointEqualToPoint(center, start_center) &&
                radius == start_radius &&
                a0 == start_a0 && a1 == start_a1 &&
                direction == start_direction) ? "BACK TO ORIGINAL" : "DIFFERS");
    }
    printf("\n");
}

int   main(void)
{
    printf("CGPath Arc Reversal Test\n");
    printf("========================\n\n");

    test_arc_reverse_basic();
    test_arc_reverse_edge_cases();
    test_arc_reverse_double_reversal();
    test_arc_reverse_special_angles();
    test_arc_reverse_large_values();
    test_arc_reverse_precision();
    test_arc_reverse_multiple_arcs();
    test_arc_reverse_geometric_properties();
    test_arc_reverse_angle_normalization();
    test_arc_reverse_extreme_cases();
    test_arc_reverse_consistency();

    printf("CGPath Arc Reversal Test Complete\n");

    return(0);
}