#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

void _CGPathReverseBezierSegment(CGPoint *start, CGPoint *cp1, CGPoint *cp2, CGPoint *end);


void   test_bezier_reverse_basic(void)
{
        CGPoint start, cp1, cp2, end;
        CGPoint original_start, original_cp1, original_cp2, original_end;

        mulle_printf("=== Cubic Bezier Reversal - Basic Tests ===\n\n");

        // Test 1: Simple cubic Bezier curve reversal
        mulle_printf("Test 1: Basic cubic Bezier reversal\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(3.0f, 10.0f);
        cp2 = CGPointMake(7.0f, 10.0f);
        end = CGPointMake(10.0f, 0.0f);
        original_start = start;
        original_cp1 = cp1;
        original_cp2 = cp2;
        original_end = end;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Original: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n",
               original_start.x, original_start.y, original_cp1.x, original_cp1.y,
               original_cp2.x, original_cp2.y, original_end.x, original_end.y);
        mulle_printf("Reversed: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n",
               start.x, start.y, cp1.x, cp1.y, cp2.x, cp2.y, end.x, end.y);
        mulle_printf("Start swapped correctly: %s\n",
               (CGPointEqualToPoint(start, original_end)) ? "YES" : "NO");
        mulle_printf("CP1 swapped correctly: %s\n",
               (CGPointEqualToPoint(cp1, original_cp2)) ? "YES" : "NO");
        mulle_printf("CP2 swapped correctly: %s\n",
               (CGPointEqualToPoint(cp2, original_cp1)) ? "YES" : "NO");
        mulle_printf("End swapped correctly: %s\n",
               (CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 2: Cubic Bezier with negative coordinates
        mulle_printf("Test 2: Negative coordinate handling\n");
        start = CGPointMake(-10.0f, -5.0f);
        cp1 = CGPointMake(-5.0f, 15.0f);
        cp2 = CGPointMake(5.0f, 15.0f);
        end = CGPointMake(10.0f, -5.0f);
        original_start = start;
        original_cp1 = cp1;
        original_cp2 = cp2;
        original_end = end;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Original: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n",
               original_start.x, original_start.y, original_cp1.x, original_cp1.y,
               original_cp2.x, original_cp2.y, original_end.x, original_end.y);
        mulle_printf("Reversed: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n",
               start.x, start.y, cp1.x, cp1.y, cp2.x, cp2.y, end.x, end.y);
        mulle_printf("All points swapped correctly: %s\n",
               (CGPointEqualToPoint(start, original_end) &&
                CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1) &&
                CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 3: S-curve (control points on opposite sides)
        mulle_printf("Test 3: S-curve Bezier\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(0.0f, 10.0f);
        cp2 = CGPointMake(10.0f, -10.0f);
        end = CGPointMake(10.0f, 0.0f);
        original_start = start;
        original_cp1 = cp1;
        original_cp2 = cp2;
        original_end = end;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("S-curve reversal correct: %s\n",
               (CGPointEqualToPoint(start, original_end) &&
                CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1) &&
                CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
        mulle_printf("\n");
}

void   test_bezier_reverse_edge_cases(void)
{
        CGPoint start, cp1, cp2, end;
        CGPoint original_start, original_cp1, original_cp2, original_end;

        mulle_printf("=== Cubic Bezier Reversal - Edge Cases ===\n\n");

        // Test 1: All points identical (degenerate curve)
        mulle_printf("Test 1: All points identical (degenerate curve)\n");
        start = CGPointMake(5.0f, 5.0f);
        cp1 = CGPointMake(5.0f, 5.0f);
        cp2 = CGPointMake(5.0f, 5.0f);
        end = CGPointMake(5.0f, 5.0f);

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("All points remain (5,5): %s\n",
               (CGPointEqualToPoint(start, CGPointMake(5.0f, 5.0f)) &&
                CGPointEqualToPoint(cp1, CGPointMake(5.0f, 5.0f)) &&
                CGPointEqualToPoint(cp2, CGPointMake(5.0f, 5.0f)) &&
                CGPointEqualToPoint(end, CGPointMake(5.0f, 5.0f))) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 2: Start and end identical, different control points
        mulle_printf("Test 2: Start and end identical, different control points\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(-5.0f, 10.0f);
        cp2 = CGPointMake(5.0f, 10.0f);
        end = CGPointMake(0.0f, 0.0f);
        original_cp1 = cp1;
        original_cp2 = cp2;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Start and end remain same: %s\n",
               (CGPointEqualToPoint(start, CGPointMake(0.0f, 0.0f)) &&
                CGPointEqualToPoint(end, CGPointMake(0.0f, 0.0f))) ? "YES" : "NO");
        mulle_printf("Control points swapped: %s\n",
               (CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1)) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 3: Collinear points (degenerate to straight line)
        mulle_printf("Test 3: Collinear points (degenerate to straight line)\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(3.0f, 0.0f);
        cp2 = CGPointMake(7.0f, 0.0f);
        end = CGPointMake(10.0f, 0.0f);
        original_start = start;
        original_cp1 = cp1;
        original_cp2 = cp2;
        original_end = end;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Collinear reversal: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
               start.x, start.y, end.x, end.y);
        mulle_printf("Control points swapped: cp1(%.1f,%.1f) -> cp2(%.1f,%.1f)\n",
               cp1.x, cp1.y, cp2.x, cp2.y);
        mulle_printf("Reversal correct: %s\n",
               (CGPointEqualToPoint(start, original_end) &&
                CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1) &&
                CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 4: Very large coordinate values
        mulle_printf("Test 4: Large coordinate values\n");
        start = CGPointMake(1000000.0f, -500000.0f);
        cp1 = CGPointMake(-200000.0f, 2000000.0f);
        cp2 = CGPointMake(800000.0f, 1500000.0f);
        end = CGPointMake(-300000.0f, 100000.0f);
        original_start = start;
        original_cp1 = cp1;
        original_cp2 = cp2;
        original_end = end;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Large values handled correctly: %s\n",
               (CGPointEqualToPoint(start, original_end) &&
                CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1) &&
                CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 5: Floating point precision
        mulle_printf("Test 5: Floating point precision\n");
        start = CGPointMake(1.234567f, -9.876543f);
        cp1 = CGPointMake(0.000001f, 123.456789f);
        cp2 = CGPointMake(-0.987654f, 0.123456f);
        end = CGPointMake(99.999999f, -88.888888f);
        original_start = start;
        original_cp1 = cp1;
        original_cp2 = cp2;
        original_end = end;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Precision preserved in reversal: %s\n",
               (fabsf(start.x - original_end.x) < 0.000001f &&
                fabsf(start.y - original_end.y) < 0.000001f &&
                fabsf(cp1.x - original_cp2.x) < 0.000001f &&
                fabsf(cp1.y - original_cp2.y) < 0.000001f &&
                fabsf(cp2.x - original_cp1.x) < 0.000001f &&
                fabsf(cp2.y - original_cp1.y) < 0.000001f &&
                fabsf(end.x - original_start.x) < 0.000001f &&
                fabsf(end.y - original_start.y) < 0.000001f) ? "YES" : "NO");
        mulle_printf("\n");
}

void   test_bezier_reverse_double_reversal(void)
{
        CGPoint start, cp1, cp2, end;
        CGPoint original_start, original_cp1, original_cp2, original_end;

        mulle_printf("=== Cubic Bezier Reversal - Double Reversal ===\n\n");

        mulle_printf("Test 1: Double reversal returns to original\n");
        start = CGPointMake(2.0f, 3.0f);
        cp1 = CGPointMake(8.0f, 12.0f);
        cp2 = CGPointMake(15.0f, -5.0f);
        end = CGPointMake(20.0f, 4.0f);
        original_start = start;
        original_cp1 = cp1;
        original_cp2 = cp2;
        original_end = end;

        mulle_printf("Original: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n",
               original_start.x, original_start.y, original_cp1.x, original_cp1.y,
               original_cp2.x, original_cp2.y, original_end.x, original_end.y);

        // First reversal
        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);
        mulle_printf("After 1st reversal: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n",
               start.x, start.y, cp1.x, cp1.y, cp2.x, cp2.y, end.x, end.y);

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);
        mulle_printf("After 2nd reversal: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n",
               start.x, start.y, cp1.x, cp1.y, cp2.x, cp2.y, end.x, end.y);

        mulle_printf("Returned to original: %s\n",
               (CGPointEqualToPoint(start, original_start) &&
                CGPointEqualToPoint(cp1, original_cp1) &&
                CGPointEqualToPoint(cp2, original_cp2) &&
                CGPointEqualToPoint(end, original_end)) ? "YES" : "NO");
        mulle_printf("\n");
}

void   test_bezier_reverse_geometric_properties(void)
{
        CGPoint start, cp1, cp2, end;
        float original_start_to_cp1_dist, original_cp1_to_cp2_dist, original_cp2_to_end_dist;
        float reversed_start_to_cp1_dist, reversed_cp1_to_cp2_dist, reversed_cp2_to_end_dist;

        mulle_printf("=== Cubic Bezier Reversal - Geometric Properties ===\n\n");

        mulle_printf("Test 1: Distance relationships after reversal\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(10.0f, 15.0f);
        cp2 = CGPointMake(20.0f, 15.0f);
        end = CGPointMake(30.0f, 0.0f);

        // Calculate original distances
        original_start_to_cp1_dist = sqrtf(powf(cp1.x - start.x, 2) + powf(cp1.y - start.y, 2));
        original_cp1_to_cp2_dist = sqrtf(powf(cp2.x - cp1.x, 2) + powf(cp2.y - cp1.y, 2));
        original_cp2_to_end_dist = sqrtf(powf(end.x - cp2.x, 2) + powf(end.y - cp2.y, 2));

        mulle_printf("Original distances: start->cp1=%.2f, cp1->cp2=%.2f, cp2->end=%.2f\n",
               original_start_to_cp1_dist, original_cp1_to_cp2_dist, original_cp2_to_end_dist);

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        // Calculate reversed distances (relationships should be flipped)
        reversed_start_to_cp1_dist = sqrtf(powf(cp1.x - start.x, 2) + powf(cp1.y - start.y, 2));
        reversed_cp1_to_cp2_dist = sqrtf(powf(cp2.x - cp1.x, 2) + powf(cp2.y - cp1.y, 2));
        reversed_cp2_to_end_dist = sqrtf(powf(end.x - cp2.x, 2) + powf(end.y - cp2.y, 2));

        mulle_printf("Reversed distances: start->cp1=%.2f, cp1->cp2=%.2f, cp2->end=%.2f\n",
               reversed_start_to_cp1_dist, reversed_cp1_to_cp2_dist, reversed_cp2_to_end_dist);

        // After reversal: new start->cp1 should equal original cp2->end
        // new cp2->end should equal original start->cp1
        // cp1->cp2 distance should remain the same
        mulle_printf("Distance relationships correctly transformed: %s\n",
               (fabsf(reversed_start_to_cp1_dist - original_cp2_to_end_dist) < 0.001f &&
                fabsf(reversed_cp2_to_end_dist - original_start_to_cp1_dist) < 0.001f &&
                fabsf(reversed_cp1_to_cp2_dist - original_cp1_to_cp2_dist) < 0.001f) ? "YES" : "NO");
        mulle_printf("\n");
}

void   test_bezier_reverse_control_point_behavior(void)
{
        CGPoint start, cp1, cp2, end;
        CGPoint original_cp1, original_cp2;

        mulle_printf("=== Cubic Bezier Reversal - Control Point Behavior ===\n\n");

        // Test 1: Control points far apart
        mulle_printf("Test 1: Control points with large separation\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(-50.0f, 100.0f);
        cp2 = CGPointMake(150.0f, -75.0f);
        end = CGPointMake(10.0f, 0.0f);
        original_cp1 = cp1;
        original_cp2 = cp2;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Control points swapped correctly: cp1(%.1f,%.1f) was cp2, cp2(%.1f,%.1f) was cp1\n",
               cp1.x, cp1.y, cp2.x, cp2.y);
        mulle_printf("Control point swap correct: %s\n",
               (CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1)) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 2: Control points create loop
        mulle_printf("Test 2: Control points creating a loop\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(20.0f, 20.0f);
        cp2 = CGPointMake(-20.0f, 20.0f);
        end = CGPointMake(0.0f, 0.0f);
        original_cp1 = cp1;
        original_cp2 = cp2;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Loop control points swapped: %s\n",
               (CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1)) ? "YES" : "NO");
        mulle_printf("Start and end remain same (closed loop): %s\n",
               (CGPointEqualToPoint(start, CGPointMake(0.0f, 0.0f)) &&
                CGPointEqualToPoint(end, CGPointMake(0.0f, 0.0f))) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 3: One control point same as endpoint
        mulle_printf("Test 3: Control point coincident with endpoint\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(0.0f, 0.0f);  // Same as start
        cp2 = CGPointMake(5.0f, 10.0f);
        end = CGPointMake(10.0f, 0.0f);
        original_cp1 = cp1;
        original_cp2 = cp2;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Coincident control point handling: %s\n",
               (CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1)) ? "YES" : "NO");
        mulle_printf("\n");
}

void   test_bezier_reverse_multiple_curves(void)
{
        typedef struct {
            CGPoint start;
            CGPoint cp1;
            CGPoint cp2;
            CGPoint end;
        } BezierCurve;

        BezierCurve curves[3];
        BezierCurve originals[3];
        int i;

        mulle_printf("=== Cubic Bezier Reversal - Multiple Curves ===\n\n");

        mulle_printf("Test 1: Multiple independent curves\n");

        // Initialize test curves
        curves[0].start = CGPointMake(0.0f, 0.0f);
        curves[0].cp1 = CGPointMake(5.0f, 10.0f);
        curves[0].cp2 = CGPointMake(15.0f, 10.0f);
        curves[0].end = CGPointMake(20.0f, 0.0f);

        curves[1].start = CGPointMake(-10.0f, 5.0f);
        curves[1].cp1 = CGPointMake(-5.0f, -5.0f);
        curves[1].cp2 = CGPointMake(5.0f, -5.0f);
        curves[1].end = CGPointMake(10.0f, 5.0f);

        curves[2].start = CGPointMake(30.0f, 20.0f);
        curves[2].cp1 = CGPointMake(25.0f, 10.0f);
        curves[2].cp2 = CGPointMake(35.0f, 10.0f);
        curves[2].end = CGPointMake(40.0f, 20.0f);

        // Save originals
        for(i = 0; i < 3; i++)
        {
            originals[i] = curves[i];
        }

        mulle_printf("Before reversal:\n");
        for(i = 0; i < 3; i++)
        {
            mulle_printf("  Curve %d: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n", i,
                   curves[i].start.x, curves[i].start.y, curves[i].cp1.x, curves[i].cp1.y,
                   curves[i].cp2.x, curves[i].cp2.y, curves[i].end.x, curves[i].end.y);
        }

        // Reverse all curves
        for(i = 0; i < 3; i++)
        {
            _CGPathReverseBezierSegment(&curves[i].start, &curves[i].cp1, &curves[i].cp2, &curves[i].end);
        }

        mulle_printf("After reversal:\n");
        for(i = 0; i < 3; i++)
        {
            mulle_printf("  Curve %d: start(%.1f,%.1f) -> cp1(%.1f,%.1f) -> cp2(%.1f,%.1f) -> end(%.1f,%.1f)\n", i,
                   curves[i].start.x, curves[i].start.y, curves[i].cp1.x, curves[i].cp1.y,
                   curves[i].cp2.x, curves[i].cp2.y, curves[i].end.x, curves[i].end.y);
        }

        // Verify each curve was reversed correctly
        int all_correct = 1;
        for(i = 0; i < 3; i++)
        {
            if(!CGPointEqualToPoint(curves[i].start, originals[i].end) ||
               !CGPointEqualToPoint(curves[i].cp1, originals[i].cp2) ||
               !CGPointEqualToPoint(curves[i].cp2, originals[i].cp1) ||
               !CGPointEqualToPoint(curves[i].end, originals[i].start))
            {
                all_correct = 0;
                break;
            }
        }

        mulle_printf("All curves reversed correctly: %s\n", all_correct ? "YES" : "NO");
        mulle_printf("\n");

        // Test 2: Connected curve chain
        mulle_printf("Test 2: Connected Bezier curve chain\n");

        BezierCurve chain[2];
        chain[0].start = CGPointMake(0.0f, 0.0f);
        chain[0].cp1 = CGPointMake(5.0f, 5.0f);
        chain[0].cp2 = CGPointMake(15.0f, 5.0f);
        chain[0].end = CGPointMake(20.0f, 0.0f);

        chain[1].start = chain[0].end;  // Connected
        chain[1].cp1 = CGPointMake(25.0f, -5.0f);
        chain[1].cp2 = CGPointMake(35.0f, -5.0f);
        chain[1].end = CGPointMake(40.0f, 0.0f);

        mulle_printf("Original chain connection: curve0.end(%.1f,%.1f) == curve1.start(%.1f,%.1f): %s\n",
               chain[0].end.x, chain[0].end.y, chain[1].start.x, chain[1].start.y,
               CGPointEqualToPoint(chain[0].end, chain[1].start) ? "YES" : "NO");

        // Reverse first curve
        _CGPathReverseBezierSegment(&chain[0].start, &chain[0].cp1, &chain[0].cp2, &chain[0].end);

        mulle_printf("After reversing first curve: connection broken as expected: %s\n",
               CGPointEqualToPoint(chain[0].end, chain[1].start) ? "NO" : "YES");
        mulle_printf("\n");
}

void   test_bezier_reverse_special_shapes(void)
{
        CGPoint start, cp1, cp2, end;

        mulle_printf("=== Cubic Bezier Reversal - Special Shapes ===\n\n");

        // Test 1: Approximate circle arc
        mulle_printf("Test 1: Circular arc approximation\n");
        start = CGPointMake(10.0f, 0.0f);
        cp1 = CGPointMake(10.0f, 5.52f);   // Magic number for circle approximation
        cp2 = CGPointMake(5.52f, 10.0f);
        end = CGPointMake(0.0f, 10.0f);

        mulle_printf("Before: quarter circle from (%.1f,%.1f) to (%.1f,%.1f)\n", start.x, start.y, end.x, end.y);

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("After: quarter circle from (%.1f,%.1f) to (%.1f,%.1f)\n", start.x, start.y, end.x, end.y);
        mulle_printf("Direction reversed correctly: %s\n",
               (start.x == 0.0f && start.y == 10.0f && end.x == 10.0f && end.y == 0.0f) ? "YES" : "NO");
        mulle_printf("\n");

        mulle_printf("Test 2: Heart-like curve\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(-10.0f, -10.0f);
        cp2 = CGPointMake(-10.0f, 10.0f);
        end = CGPointMake(0.0f, 5.0f);

        CGPoint original_start = start;
        CGPoint original_cp1 = cp1;
        CGPoint original_cp2 = cp2;
        CGPoint original_end = end;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Heart curve reversed: start/end and control points swapped: %s\n",
               (CGPointEqualToPoint(start, original_end) &&
                CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1) &&
                CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
        mulle_printf("\n");

        // Test 3: Spiral-like curve
        mulle_printf("Test 3: Spiral-like curve\n");
        start = CGPointMake(0.0f, 0.0f);
        cp1 = CGPointMake(20.0f, 0.0f);
        cp2 = CGPointMake(20.0f, 20.0f);
        end = CGPointMake(0.0f, 20.0f);

        original_start = start;
        original_cp1 = cp1;
        original_cp2 = cp2;
        original_end = end;

        _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

        mulle_printf("Spiral curve reversal maintains shape but reverses direction: %s\n",
               (CGPointEqualToPoint(start, original_end) &&
                CGPointEqualToPoint(cp1, original_cp2) &&
                CGPointEqualToPoint(cp2, original_cp1) &&
                CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
        mulle_printf("\n");
}

void   test_bezier_reverse_extreme_cases(void)
{
    CGPoint start, cp1, cp2, end;

    mulle_printf("=== Cubic Bezier Reversal - Extreme Cases ===\n\n");

    // Test 1: Very sharp curve (control points create extreme curvature)
    mulle_printf("Test 1: Extreme curvature\n");
    start = CGPointMake(0.0f, 0.0f);
    cp1 = CGPointMake(1.0f, 1000.0f);
    cp2 = CGPointMake(9.0f, 1000.0f);
    end = CGPointMake(10.0f, 0.0f);

    CGPoint original_start = start;
    CGPoint original_cp1 = cp1;
    CGPoint original_cp2 = cp2;
    CGPoint original_end = end;

    _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

    mulle_printf("Extreme curvature handled: %s\n",
           (CGPointEqualToPoint(start, original_end) &&
            CGPointEqualToPoint(cp1, original_cp2) &&
            CGPointEqualToPoint(cp2, original_cp1) &&
            CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
    mulle_printf("\n");

    // Test 2: Control points outside the start-end bounding box
    mulle_printf("Test 2: Control points far outside bounding box\n");
    start = CGPointMake(5.0f, 5.0f);
    cp1 = CGPointMake(-100.0f, -100.0f);
    cp2 = CGPointMake(200.0f, 200.0f);
    end = CGPointMake(10.0f, 10.0f);

    original_start = start;
    original_cp1 = cp1;
    original_cp2 = cp2;
    original_end = end;

    _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

    mulle_printf("Far outside control points handled: %s\n",
           (CGPointEqualToPoint(start, original_end) &&
            CGPointEqualToPoint(cp1, original_cp2) &&
            CGPointEqualToPoint(cp2, original_cp1) &&
            CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
    mulle_printf("\n");

    // Test 3: Micro-scale curve (very small coordinates)
    mulle_printf("Test 3: Micro-scale coordinates\n");
    start = CGPointMake(0.000001f, 0.000001f);
    cp1 = CGPointMake(0.000002f, 0.000003f);
    cp2 = CGPointMake(0.000004f, 0.000003f);
    end = CGPointMake(0.000005f, 0.000001f);

    original_start = start;
    original_cp1 = cp1;
    original_cp2 = cp2;
    original_end = end;

    _CGPathReverseBezierSegment(&start, &cp1, &cp2, &end);

    mulle_printf("Micro-scale precision preserved: %s\n",
           (fabsf(start.x - original_end.x) < 0.0000001f &&
            fabsf(start.y - original_end.y) < 0.0000001f &&
            fabsf(cp1.x - original_cp2.x) < 0.0000001f &&
            fabsf(cp1.y - original_cp2.y) < 0.0000001f &&
            fabsf(cp2.x - original_cp1.x) < 0.0000001f &&
            fabsf(cp2.y - original_cp1.y) < 0.0000001f &&
            fabsf(end.x - original_start.x) < 0.0000001f &&
            fabsf(end.y - original_start.y) < 0.0000001f) ? "YES" : "NO");
    mulle_printf("\n");
}

int   main(void)
{
    mulle_printf("CGPath Cubic Bezier Reversal Test\n");
    mulle_printf("=================================\n\n");

    test_bezier_reverse_basic();
    test_bezier_reverse_edge_cases();
    test_bezier_reverse_double_reversal();
    test_bezier_reverse_geometric_properties();
    test_bezier_reverse_control_point_behavior();
    test_bezier_reverse_multiple_curves();
    test_bezier_reverse_special_shapes();
    test_bezier_reverse_extreme_cases();

    mulle_printf("CGPath Cubic Bezier Reversal Test Complete\n");

    return(0);
}