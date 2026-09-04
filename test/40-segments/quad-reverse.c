#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

void   test_quad_reverse_basic(void)
{
       CGPoint start, control, end;
       CGPoint original_start, original_control, original_end;

       mulle_printf("=== Quadratic Curve Reversal - Basic Tests ===\n\n");

       // Test 1: Simple quadratic curve reversal
       mulle_printf("Test 1: Basic quadratic curve reversal\n");
       start = CGPointMake(0.0f, 0.0f);
       control = CGPointMake(5.0f, 10.0f);
       end = CGPointMake(10.0f, 0.0f);
       original_start = start;
       original_control = control;
       original_end = end;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Original: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n",
              original_start.x, original_start.y, original_control.x, original_control.y,
              original_end.x, original_end.y);
       mulle_printf("Reversed: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n",
              start.x, start.y, control.x, control.y, end.x, end.y);
       mulle_printf("Start swapped correctly: %s\n",
              (CGPointEqualToPoint(start, original_end)) ? "YES" : "NO");
       mulle_printf("Control point unchanged: %s\n",
              (CGPointEqualToPoint(control, original_control)) ? "YES" : "NO");
       mulle_printf("End swapped correctly: %s\n",
              (CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
       mulle_printf("\n");

       // Test 2: Quadratic curve with negative coordinates
       mulle_printf("Test 2: Negative coordinate handling\n");
       start = CGPointMake(-5.0f, -10.0f);
       control = CGPointMake(0.0f, 15.0f);
       end = CGPointMake(8.0f, -3.0f);
       original_start = start;
       original_control = control;
       original_end = end;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Original: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n",
              original_start.x, original_start.y, original_control.x, original_control.y,
              original_end.x, original_end.y);
       mulle_printf("Reversed: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n",
              start.x, start.y, control.x, control.y, end.x, end.y);
       mulle_printf("Reversal correct: %s\n",
              (CGPointEqualToPoint(start, original_end) &&
               CGPointEqualToPoint(control, original_control) &&
               CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
       mulle_printf("\n");

       // Test 3: Control point at origin
       mulle_printf("Test 3: Control point at origin\n");
       start = CGPointMake(10.0f, 20.0f);
       control = CGPointMake(0.0f, 0.0f);
       end = CGPointMake(-10.0f, 20.0f);
       original_start = start;
       original_control = control;
       original_end = end;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Control at origin preserved: %s\n",
              (CGPointEqualToPoint(control, CGPointMake(0.0f, 0.0f))) ? "YES" : "NO");
       mulle_printf("Endpoints swapped: %s\n",
              (CGPointEqualToPoint(start, original_end) && CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
       mulle_printf("\n");
}

void   test_quad_reverse_edge_cases(void)
{
       CGPoint start, control, end;
       CGPoint original_start, original_control, original_end;

       mulle_printf("=== Quadratic Curve Reversal - Edge Cases ===\n\n");

       // Test 1: All points identical
       mulle_printf("Test 1: All points identical (degenerate curve)\n");
       start = CGPointMake(5.0f, 5.0f);
       control = CGPointMake(5.0f, 5.0f);
       end = CGPointMake(5.0f, 5.0f);

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("All points remain (5,5): %s\n",
              (CGPointEqualToPoint(start, CGPointMake(5.0f, 5.0f)) &&
               CGPointEqualToPoint(control, CGPointMake(5.0f, 5.0f)) &&
               CGPointEqualToPoint(end, CGPointMake(5.0f, 5.0f))) ? "YES" : "NO");
       mulle_printf("\n");

       // Test 2: Start and end identical (control point different)
       mulle_printf("Test 2: Start and end identical, control point different\n");
       start = CGPointMake(10.0f, 10.0f);
       control = CGPointMake(15.0f, 5.0f);
       end = CGPointMake(10.0f, 10.0f);
       original_control = control;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Start and end remain same: %s\n",
              (CGPointEqualToPoint(start, CGPointMake(10.0f, 10.0f)) &&
               CGPointEqualToPoint(end, CGPointMake(10.0f, 10.0f))) ? "YES" : "NO");
       mulle_printf("Control point unchanged: %s\n",
              (CGPointEqualToPoint(control, original_control)) ? "YES" : "NO");
       mulle_printf("\n");

       // Test 3: Collinear points (straight line as quad curve)
       mulle_printf("Test 3: Collinear points (degenerate to straight line)\n");
       start = CGPointMake(0.0f, 0.0f);
       control = CGPointMake(5.0f, 0.0f);
       end = CGPointMake(10.0f, 0.0f);
       original_start = start;
       original_control = control;
       original_end = end;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Collinear reversal: start(%.1f,%.1f) -> end(%.1f,%.1f), control unchanged\n",
              start.x, start.y, end.x, end.y);
       mulle_printf("Reversal correct: %s\n",
              (CGPointEqualToPoint(start, original_end) &&
               CGPointEqualToPoint(control, original_control) &&
               CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
       mulle_printf("\n");

       // Test 4: Very large coordinate values
       mulle_printf("Test 4: Large coordinate values\n");
       start = CGPointMake(1000000.0f, -500000.0f);
       control = CGPointMake(0.0f, 2000000.0f);
       end = CGPointMake(-800000.0f, 300000.0f);
       original_start = start;
       original_control = control;
       original_end = end;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Large values handled correctly: %s\n",
              (CGPointEqualToPoint(start, original_end) &&
               CGPointEqualToPoint(control, original_control) &&
               CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
       mulle_printf("\n");

       // Test 5: Floating point precision
       mulle_printf("Test 5: Floating point precision\n");
       start = CGPointMake(1.234567f, -9.876543f);
       control = CGPointMake(0.000001f, 123.456789f);
       end = CGPointMake(-0.987654f, 0.123456f);
       original_start = start;
       original_control = control;
       original_end = end;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Precision preserved in reversal: %s\n",
              (fabsf(start.x - original_end.x) < 0.000001f &&
               fabsf(start.y - original_end.y) < 0.000001f &&
               fabsf(control.x - original_control.x) < 0.000001f &&
               fabsf(control.y - original_control.y) < 0.000001f &&
               fabsf(end.x - original_start.x) < 0.000001f &&
               fabsf(end.y - original_start.y) < 0.000001f) ? "YES" : "NO");
       mulle_printf("\n");
}

void   test_quad_reverse_double_reversal(void)
{
       CGPoint start, control, end;
       CGPoint original_start, original_control, original_end;

       mulle_printf("=== Quadratic Curve Reversal - Double Reversal ===\n\n");

       mulle_printf("Test 1: Double reversal returns to original\n");
       start = CGPointMake(2.0f, 3.0f);
       control = CGPointMake(8.0f, 12.0f);
       end = CGPointMake(15.0f, 4.0f);
       original_start = start;
       original_control = control;
       original_end = end;

       mulle_printf("Original: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n",
              original_start.x, original_start.y, original_control.x, original_control.y,
              original_end.x, original_end.y);

       // First reversal
       _CGPathReverseQuadSegment(&start, &control, &end);
       mulle_printf("After 1st reversal: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n",
              start.x, start.y, control.x, control.y, end.x, end.y);

       // Second reversal
       _CGPathReverseQuadSegment(&start, &control, &end);
       mulle_printf("After 2nd reversal: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n",
              start.x, start.y, control.x, control.y, end.x, end.y);

       mulle_printf("Returned to original: %s\n",
              (CGPointEqualToPoint(start, original_start) &&
               CGPointEqualToPoint(control, original_control) &&
               CGPointEqualToPoint(end, original_end)) ? "YES" : "NO");
       mulle_printf("\n");
}

void   test_quad_reverse_geometric_properties(void)
{
       CGPoint start, control, end;
       float original_start_to_control_dist, original_control_to_end_dist;
       float reversed_start_to_control_dist, reversed_control_to_end_dist;

       mulle_printf("=== Quadratic Curve Reversal - Geometric Properties ===\n\n");

       mulle_printf("Test 1: Distance relationships preserved\n");
       start = CGPointMake(0.0f, 0.0f);
       control = CGPointMake(10.0f, 15.0f);
       end = CGPointMake(20.0f, 0.0f);

       // Calculate original distances
       original_start_to_control_dist = sqrtf(powf(control.x - start.x, 2) + powf(control.y - start.y, 2));
       original_control_to_end_dist = sqrtf(powf(end.x - control.x, 2) + powf(end.y - control.y, 2));

       mulle_printf("Original distances: start->control=%.2f, control->end=%.2f\n",
              original_start_to_control_dist, original_control_to_end_dist);

       _CGPathReverseQuadSegment(&start, &control, &end);

       // Calculate reversed distances (should be swapped)
       reversed_start_to_control_dist = sqrtf(powf(control.x - start.x, 2) + powf(control.y - start.y, 2));
       reversed_control_to_end_dist = sqrtf(powf(end.x - control.x, 2) + powf(end.y - control.y, 2));

       mulle_printf("Reversed distances: start->control=%.2f, control->end=%.2f\n",
              reversed_start_to_control_dist, reversed_control_to_end_dist);

       // After reversal: new start->control should equal original control->end
       // and new control->end should equal original start->control
       mulle_printf("Distance relationships swapped correctly: %s\n",
              (fabsf(reversed_start_to_control_dist - original_control_to_end_dist) < 0.001f &&
               fabsf(reversed_control_to_end_dist - original_start_to_control_dist) < 0.001f) ? "YES" : "NO");
       mulle_printf("\n");
}

void   test_quad_reverse_multiple_curves(void)
{
       typedef struct {
           CGPoint start;
           CGPoint control;
           CGPoint end;
       } QuadCurve;

       QuadCurve curves[3];
       QuadCurve originals[3];
       int i;

       mulle_printf("=== Quadratic Curve Reversal - Multiple Curves ===\n\n");


       // Initialize test curves
       curves[0].start = CGPointMake(0.0f, 0.0f);
       curves[0].control = CGPointMake(5.0f, 10.0f);
       curves[0].end = CGPointMake(10.0f, 0.0f);

       curves[1].start = CGPointMake(-5.0f, 5.0f);
       curves[1].control = CGPointMake(0.0f, -5.0f);
       curves[1].end = CGPointMake(15.0f, 8.0f);

       curves[2].start = CGPointMake(20.0f, 20.0f);
       curves[2].control = CGPointMake(25.0f, 10.0f);
       curves[2].end = CGPointMake(30.0f, 20.0f);

       // Save originals
       for(i = 0; i < 3; i++)
       {
           originals[i] = curves[i];
       }

       mulle_printf("Before reversal:\n");
       for(i = 0; i < 3; i++)
       {
           mulle_printf("  Curve %d: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n", i,
                  curves[i].start.x, curves[i].start.y,
                  curves[i].control.x, curves[i].control.y,
                  curves[i].end.x, curves[i].end.y);
       }

       // Reverse all curves
       for(i = 0; i < 3; i++)
       {
           _CGPathReverseQuadSegment(&curves[i].start, &curves[i].control, &curves[i].end);
       }

       mulle_printf("After reversal:\n");
       for(i = 0; i < 3; i++)
       {
           mulle_printf("  Curve %d: start(%.1f,%.1f) -> control(%.1f,%.1f) -> end(%.1f,%.1f)\n", i,
                  curves[i].start.x, curves[i].start.y,
                  curves[i].control.x, curves[i].control.y,
                  curves[i].end.x, curves[i].end.y);
       }

       // Verify each curve was reversed correctly
       int all_correct = 1;
       for(i = 0; i < 3; i++)
       {
           if(!CGPointEqualToPoint(curves[i].start, originals[i].end) ||
              !CGPointEqualToPoint(curves[i].control, originals[i].control) ||
              !CGPointEqualToPoint(curves[i].end, originals[i].start))
           {
               all_correct = 0;
               break;
           }
       }

       mulle_printf("All curves reversed correctly: %s\n", all_correct ? "YES" : "NO");
       mulle_printf("\n");

       // Test 2: Chain of connected curves (end of one = start of next)
       mulle_printf("Test 2: Connected curve chain\n");

       QuadCurve chain[2];
       chain[0].start = CGPointMake(0.0f, 0.0f);
       chain[0].control = CGPointMake(5.0f, 5.0f);
       chain[0].end = CGPointMake(10.0f, 0.0f);

       chain[1].start = chain[0].end;  // Connected
       chain[1].control = CGPointMake(15.0f, -5.0f);
       chain[1].end = CGPointMake(20.0f, 0.0f);

       mulle_printf("Original chain connection: curve0.end(%.1f,%.1f) == curve1.start(%.1f,%.1f): %s\n",
              chain[0].end.x, chain[0].end.y, chain[1].start.x, chain[1].start.y,
              CGPointEqualToPoint(chain[0].end, chain[1].start) ? "YES" : "NO");

       // Reverse first curve
       _CGPathReverseQuadSegment(&chain[0].start, &chain[0].control, &chain[0].end);

       mulle_printf("After reversing first curve: connection broken as expected: %s\n",
              CGPointEqualToPoint(chain[0].end, chain[1].start) ? "NO" : "YES");
       mulle_printf("\n");
}

void   test_quad_reverse_control_point_behavior(void)
{
       CGPoint start, control, end;
       CGPoint original_control;

       mulle_printf("=== Quadratic Curve Reversal - Control Point Behavior ===\n\n");

       // Test 1: Control point far from curve endpoints
       mulle_printf("Test 1: Control point far from endpoints\n");
       start = CGPointMake(0.0f, 0.0f);
       control = CGPointMake(100.0f, 100.0f);
       end = CGPointMake(10.0f, 0.0f);
       original_control = control;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Control point (%.1f,%.1f) remains unchanged: %s\n",
              original_control.x, original_control.y,
              CGPointEqualToPoint(control, original_control) ? "YES" : "NO");
       mulle_printf("\n");

       // Test 2: Control point between endpoints
       mulle_printf("Test 2: Control point between endpoints\n");
       start = CGPointMake(0.0f, 0.0f);
       control = CGPointMake(5.0f, 2.0f);
       end = CGPointMake(10.0f, 0.0f);
       original_control = control;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Control point between endpoints preserved: %s\n",
              CGPointEqualToPoint(control, original_control) ? "YES" : "NO");
       mulle_printf("\n");

       // Test 3: Control point creates sharp curve
       mulle_printf("Test 3: Control point creates sharp curve\n");
       start = CGPointMake(0.0f, 0.0f);
       control = CGPointMake(1.0f, 20.0f);  // Creates sharp peak
       end = CGPointMake(2.0f, 0.0f);
       original_control = control;

       _CGPathReverseQuadSegment(&start, &control, &end);

       mulle_printf("Sharp curve control point unchanged: %s\n",
              CGPointEqualToPoint(control, original_control) ? "YES" : "NO");
       mulle_printf("Curve direction reversed (start/end swapped): %s\n",
              (start.x == 2.0f && start.y == 0.0f && end.x == 0.0f && end.y == 0.0f) ? "YES" : "NO");
       mulle_printf("\n");
}

int   main(void)
{
       mulle_printf("CGPath Quadratic Curve Reversal Test\n");
       mulle_printf("====================================\n\n");

       test_quad_reverse_basic();
       test_quad_reverse_edge_cases();
       test_quad_reverse_double_reversal();
       test_quad_reverse_geometric_properties();
       test_quad_reverse_multiple_curves();
       test_quad_reverse_control_point_behavior();

       mulle_printf("CGPath Quadratic Curve Reversal Test Complete\n");

       return(0);
}