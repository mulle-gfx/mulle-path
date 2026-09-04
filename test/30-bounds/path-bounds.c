#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>


CGRect   _CGPathComputeFineBounds( CGPath *path);


void   test_path_bounds(void)
{
    CGPathRef path;
    CGRect bounds;

    mulle_printf("=== CGPath Bounds Tests ===\n\n");

    // Test 1: Simple line from (1,2) to (5,6) - bounds should be (1,2,4,4)
    mulle_printf("Test 1: Line from (1,2) to (5,6)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(1.0f, 2.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 6.0f));
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (1.00, 2.00, 4.00, 4.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 2: Square path - bounds should be (0,0,4,4)
    mulle_printf("Test 2: Square 4x4\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(4.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(4.0f, 4.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 4.0f));
    CGPathCloseSubpath(path);
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (0.00, 0.00, 4.00, 4.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 3: Right triangle - bounds should be (0,0,3,4)
    mulle_printf("Test 3: Right triangle\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(3.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 4.0f));
    CGPathCloseSubpath(path);
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (0.00, 0.00, 3.00, 4.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 4: Multi-segment path with negative coordinates
    mulle_printf("Test 4: Multi-segment path with negative coords\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(-2.0f, -1.0f));
    CGPathAddLineToPoint(path, CGPointMake(1.0f, -1.0f));
    CGPathAddLineToPoint(path, CGPointMake(1.0f, 3.0f));
    CGPathAddLineToPoint(path, CGPointMake(-1.0f, 3.0f));
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (-2.00, -1.00, 3.00, 4.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 5: Empty path - should return null rect
    mulle_printf("Test 5: Empty path\n");
    path = CGPathCreate(NULL);
    bounds = _CGPathComputeFineBounds(path);
    if (CGRectIsNull(bounds)) {
        mulle_printf("Expected: null rect, Got: null rect ✓\n\n");
    } else {
        mulle_printf("Expected: null rect, Got: (%.2f, %.2f, %.2f, %.2f) ✗\n\n",
               bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    }
    CGPathDestroy(path);

    // Test 6: Single point (just a move)
    mulle_printf("Test 6: Single point at (5,7)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(5.0f, 7.0f));
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (5.00, 7.00, 0.00, 0.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 7: Multiple subpaths
    mulle_printf("Test 7: Multiple subpaths\n");
    path = CGPathCreate(NULL);
    // First subpath: line from (0,0) to (2,1)
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(2.0f, 1.0f));
    // Second subpath: line from (5,3) to (8,7)
    CGPathMoveToPoint(path, CGPointMake(5.0f, 3.0f));
    CGPathAddLineToPoint(path, CGPointMake(8.0f, 7.0f));
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (0.00, 0.00, 8.00, 7.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 8: Vertical and horizontal lines
    mulle_printf("Test 8: Vertical and horizontal lines\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(3.0f, 1.0f));
    CGPathAddLineToPoint(path, CGPointMake(3.0f, 5.0f));  // vertical line
    CGPathAddLineToPoint(path, CGPointMake(7.0f, 5.0f));  // horizontal line
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (3.00, 1.00, 4.00, 4.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    mulle_printf("=== End Basic Tests ===\n");
}

void test_curve_bounds(void)
{
    CGPathRef path;
    CGRect bounds;

    mulle_printf("=== CGPath Curve Bounds Tests ===\n\n");

    // Test 1: Circle centered at origin with radius 3 - bounds should be (-3,-3,6,6)
    mulle_printf("Test 1: Full circle (radius=3, center at origin)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(3.0f, 0.0f));
    CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),    // center
                          3.0f,                        // radius
                          CARadiansToAngle(0.0f),     // start at 0
                          1.0);                       // full circle CW (positive rotation)
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (-3.00, -3.00, 6.00, 6.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 2: Quarter circle (radius=2, fourth quadrant)
    mulle_printf("Test 2: Quarter circle (radius=2, fourth quadrant)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(2.0f, 0.0f));
    CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),
                          2.0f,                        // radius
                          CARadiansToAngle(0.0f),     // start at 0°
                          0.25);                      // quarter circle CW (0° to 90°)
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (0.00, 0.00, 2.00, 2.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 3: Arc that doesn't include extrema points
    mulle_printf("Test 3: Arc from 30° to 60° (radius=4)\n");
    path = CGPathCreate(NULL);
    float start_angle = M_PI / 6.0f;  // 30°
    float end_angle = M_PI / 3.0f;    // 60°
    CGPathMoveToPoint(path, CGPointMake(4.0f * cosf(start_angle), 4.0f * sinf(start_angle)));
    CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),
                          4.0f,
                          CARadiansToAngle(start_angle),
                          CARadiansAsRotationToRotation( end_angle - start_angle));
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected bounds from endpoints only, Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 4: Straight quadratic curve (control point on line)
    mulle_printf("Test 4: Straight quadratic curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(1.0f, 1.0f));
    CGPathAddQuadToPoint(path,
                        CGPointMake(3.0f, 2.0f),     // control point on line
                        CGPointMake(5.0f, 3.0f));    // end point
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (1.00, 1.00, 4.00, 2.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 5: Quadratic curve with extremum (parabolic arc)
    mulle_printf("Test 5: Parabolic quadratic curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddQuadToPoint(path,
                        CGPointMake(2.0f, 4.0f),     // control point creates extremum
                        CGPointMake(4.0f, 0.0f));    // end point
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected Y to extend beyond endpoints, Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 6: Straight cubic bezier curve (all control points on line)
    mulle_printf("Test 6: Straight cubic bezier curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 2.0f));
    CGPathAddCurveToPoint(path,
                         CGPointMake(2.0f, 2.0f),     // control1 on line
                         CGPointMake(4.0f, 2.0f),     // control2 on line
                         CGPointMake(6.0f, 2.0f));    // end point
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (0.00, 2.00, 6.00, 0.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 7: S-curve bezier with extrema
    mulle_printf("Test 7: S-curve bezier with extrema\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddCurveToPoint(path,
                         CGPointMake(1.0f, 3.0f),     // control1 up
                         CGPointMake(3.0f, -3.0f),    // control2 down
                         CGPointMake(4.0f, 0.0f));    // end point
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected bounds to include extrema, Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 8: Circle offset from origin
    mulle_printf("Test 8: Circle centered at (5,5) with radius 2\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(7.0f, 5.0f));
    CGPathAddArcWithCenter(path,
                          CGPointMake(5.0f, 5.0f),    // center at (5,5)
                          2.0f,                        // radius = 2
                          CARadiansToAngle(0.0f),     // start at 0
                          -1.0);                      // full circle
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (3.00, 3.00, 4.00, 4.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 9: Mixed path with line + curve + arc
    mulle_printf("Test 9: Mixed path (line + quad + arc)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(2.0f, 0.0f));      // horizontal line
    CGPathAddQuadToPoint(path,
      CGPointMake(3.0f, 1.0f),              // control creates curve up
      CGPointMake(4.0f, 0.0f));             // back to x-axis
    CGPathAddArcWithCenter(path,
      CGPointMake(4.0f, 1.0f),            // center above endpoint
      1.0f,                                // radius = 1
      CARadiansToAngle(-M_PI/2),          // start at bottom (-π/2)
      -0.25);                             // quarter circle
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected complex bounds, Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 10: Bezier curve with loop (self-intersecting)
    mulle_printf("Test 10: Self-intersecting bezier curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddCurveToPoint(path,
       CGPointMake(4.0f, 4.0f),     // control1
       CGPointMake(-2.0f, 4.0f),    // control2 (creates loop)
       CGPointMake(2.0f, 0.0f));    // end point
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected bounds to include loop extrema, Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 5: Counter-clockwise arc (positive rotation)
    mulle_printf("Test 5: Counter-clockwise quarter arc (0° to 90°)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(2.0f, 0.0f));
    CGPathAddArcWithCenter(path,
        CGPointMake(0.0f, 0.0f),
        2.0f,                        // radius = 2
        CARadiansToAngle(0.0f),     // start at 0°
        0.25);                      // quarter circle CW (positive rotation)
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (0.00, 0.00, 2.00, 2.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    // Test 6: Clockwise arc (negative rotation)
    mulle_printf("Test 6: Clockwise quarter arc (0° to 270°)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(2.0f, 0.0f));
    CGPathAddArcWithCenter(path,
        CGPointMake(0.0f, 0.0f),
        2.0f,                        // radius = 2
        CARadiansToAngle(0.0f),     // start at 0°
        -0.25);                     // quarter circle CW (negative rotation)
    bounds = _CGPathComputeFineBounds(path);
    mulle_printf("Expected: (0.00, -2.00, 2.00, 2.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
           bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
    CGPathDestroy(path);

    mulle_printf("=== End Curve Tests ===\n");
}

void test_edge_cases(void)
{
CGPathRef path;
CGRect bounds;

mulle_printf("=== CGPath Edge Case Tests ===\n\n");

// Test 1: Path with only move commands
mulle_printf("Test 1: Multiple moves without lines\n");
path = CGPathCreate(NULL);
CGPathMoveToPoint(path, CGPointMake(1.0f, 1.0f));
CGPathMoveToPoint(path, CGPointMake(5.0f, 3.0f));
CGPathMoveToPoint(path, CGPointMake(2.0f, 7.0f));
bounds = _CGPathComputeFineBounds(path);
mulle_printf("Expected: (1.00, 1.00, 4.00, 6.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
CGPathDestroy(path);

// Test 2: Zero-length line (move to same point)
mulle_printf("Test 2: Zero-length line\n");
path = CGPathCreate(NULL);
CGPathMoveToPoint(path, CGPointMake(3.0f, 4.0f));
CGPathAddLineToPoint(path, CGPointMake(3.0f, 4.0f));
bounds = _CGPathComputeFineBounds(path);
mulle_printf("Expected: (3.00, 4.00, 0.00, 0.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
CGPathDestroy(path);

// Test 3: Very small arc (nearly zero angle)
mulle_printf("Test 3: Very small arc\n");
path = CGPathCreate(NULL);
CGPathMoveToPoint(path, CGPointMake(1.0f, 0.0f));
CGPathAddArcWithCenter(path,
    CGPointMake(0.0f, 0.0f),
    1.0f,                        // radius = 1
    CARadiansToAngle(0.0f),     // start at 0
    -0.001);                    // very small angle
bounds = _CGPathComputeFineBounds(path);
mulle_printf("Expected very small bounds, Got: (%.3f, %.3f, %.3f, %.3f)\n\n",
bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
CGPathDestroy(path);

// Test 4: Large coordinates
mulle_printf("Test 4: Large coordinate values\n");
path = CGPathCreate(NULL);
CGPathMoveToPoint(path, CGPointMake(1000.0f, 2000.0f));
CGPathAddLineToPoint(path, CGPointMake(3000.0f, 4000.0f));
bounds = _CGPathComputeFineBounds(path);
mulle_printf("Expected: (1000.00, 2000.00, 2000.00, 2000.00), Got: (%.2f, %.2f, %.2f, %.2f)\n\n",
bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
CGPathDestroy(path);

// Removed the duplicate/incorrect clockwise arc test since we have proper arc tests in curve section

mulle_printf("=== End Edge Case Tests ===\n");
}


int   main( int argc, char *argv[])
{
test_path_bounds();
test_curve_bounds();
test_edge_cases();

return( 0);
}
