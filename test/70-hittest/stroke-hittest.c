#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>

void   test_stroke_hittest_lines(void)
{
    CGPathRef path;
    CGPoint result;
    CGPoint test_point;

    printf("=== CGPath Stroke Hit Test - Lines ===\n\n");

    // Test 1: Simple horizontal line from (0,0) to (10,0)
    printf("Test 1: Horizontal line hit test\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));

    // Point on the line
    test_point = CGPointMake(5.0f, 0.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point (5,0) on line: Expected hit at (5,0), Got: (%.2f,%.2f)\n", result.x, result.y);

    // Point near the line within fuzz
    test_point = CGPointMake(5.0f, 0.5f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point (5,0.5) near line: Expected hit at (5,0), Got: (%.2f,%.2f)\n", result.x, result.y);

    // Point too far from line
    test_point = CGPointMake(5.0f, 2.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    if( CGPointIsNull(result))
        printf("Point (5,2) far from line: Expected no hit, Got: no hit\n");
    else
        printf("Point (5,2) far from line: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");

    // Test 2: Diagonal line
    printf("Test 2: Diagonal line hit test\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 10.0f));

    // Point on diagonal
    test_point = CGPointMake(5.0f, 5.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point (5,5) on diagonal: Expected hit at (5,5), Got: (%.2f,%.2f)\n", result.x, result.y);

    // Point near diagonal
    test_point = CGPointMake(5.0f, 6.0f);
    result = CGPathNearestStrokePoint(path, test_point, 2.0f);
    printf("Point (5,6) near diagonal: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");

    // Test 3: Multi-segment path
    printf("Test 3: Multi-segment path\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 5.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 5.0f));
    CGPathCloseSubpath(path);

    // Point on first segment
    test_point = CGPointMake(2.5f, 0.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point (2.5,0) on first segment: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    // Point on corner (should hit one of the segments)
    test_point = CGPointMake(5.0f, 0.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point (5,0) on corner: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    // Point inside the square (should not hit stroke)
    test_point = CGPointMake(2.5f, 2.5f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    if( CGPointIsNull(result))
        printf("Point (2.5,2.5) inside square: Expected no hit, Got: no hit\n");
    else
        printf("Point (2.5,2.5) inside square: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");
}

void   test_stroke_hittest_curves(void)
{
    CGPathRef path;
    CGPoint result;
    CGPoint test_point;

    printf("=== CGPath Stroke Hit Test - Curves ===\n\n");

    // Test 1: Simple quadratic curve
    printf("Test 1: Quadratic curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddQuadToPoint(path, CGPointMake(5.0f, 10.0f), CGPointMake(10.0f, 0.0f));

    // Point near start of curve
    test_point = CGPointMake(1.0f, 1.0f);
    result = CGPathNearestStrokePoint(path, test_point, 2.0f);
    printf("Point (1,1) near curve start: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    // Point near end of curve
    test_point = CGPointMake(9.0f, 1.0f);
    result = CGPathNearestStrokePoint(path, test_point, 2.0f);
    printf("Point (9,1) near curve end: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");

    // Test 2: Cubic Bezier curve
    printf("Test 2: Cubic Bezier curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddCurveToPoint(path, CGPointMake(3.0f, 6.0f), CGPointMake(7.0f, 6.0f), CGPointMake(10.0f, 0.0f));

    // Point near middle of curve
    test_point = CGPointMake(5.0f, 4.0f);
    result = CGPathNearestStrokePoint(path, test_point, 3.0f);
    printf("Point (5,4) near curve middle: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");

    // Test 3: Arc
    printf("Test 3: Arc\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(5.0f, 0.0f));
    CGPathAddArcWithCenter(path, CGPointMake(0.0f, 0.0f), 5.0f, 0.0f, -0.25f); // Quarter circle

    // Point on the arc
    test_point = CGPointMake(3.54f, 3.54f); // Approximately (5*cos(45°), 5*sin(45°))
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point (3.54,3.54) on arc: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    // Point inside the arc
    test_point = CGPointMake(2.0f, 2.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    if( CGPointIsNull(result))
        printf("Point (2,2) inside arc: Expected no hit, Got: no hit\n");
    else
        printf("Point (2,2) inside arc: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");
}

void   test_stroke_hittest_edge_cases(void)
{
    CGPathRef path;
    CGPoint result;
    CGPoint test_point;

    printf("=== CGPath Stroke Hit Test - Edge Cases ===\n\n");

    // Test 1: Empty path
    printf("Test 1: Empty path\n");
    path = CGPathCreate(NULL);
    test_point = CGPointMake(0.0f, 0.0f);
    result = CGPathNearestStrokePoint(path, test_point, 10.0f);
    if( CGPointIsNull(result))
        printf("Empty path test: Expected no hit, Got: no hit\n");
    else
        printf("Empty path test: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);
    CGPathDestroy(path);
    printf("\n");

    // Test 2: NULL path
    printf("Test 2: NULL path\n");
    result = CGPathNearestStrokePoint(NULL, CGPointMake(0.0f, 0.0f), 1.0f);
    if( CGPointIsNull(result))
        printf("NULL path test: Expected no hit, Got: no hit\n");
    else
        printf("NULL path test: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);
    printf("\n");

    // Test 3: Just a move command
    printf("Test 3: Path with only move command\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(5.0f, 5.0f));
    test_point = CGPointMake(5.0f, 5.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    if( CGPointIsNull(result))
        printf("Move-only path test: Expected no hit, Got: no hit\n");
    else
        printf("Move-only path test: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);
    CGPathDestroy(path);
    printf("\n");

    // Test 4: Zero-length line (point to same point)
    printf("Test 4: Zero-length line\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(5.0f, 5.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 5.0f));
    test_point = CGPointMake(5.0f, 5.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Zero-length line at (5,5): Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);
    CGPathDestroy(path);
    printf("\n");

    // Test 5: Very small fuzz radius
    printf("Test 5: Very small fuzz radius\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
    test_point = CGPointMake(5.0f, 0.1f);
    result = CGPathNearestStrokePoint(path, test_point, 0.05f);
    if( CGPointIsNull(result))
        printf("Small fuzz test: Expected no hit, Got: no hit\n");
    else
        printf("Small fuzz test: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);
    CGPathDestroy(path);
    printf("\n");

    // Test 6: Multiple subpaths
    printf("Test 6: Multiple subpaths\n");
    path = CGPathCreate(NULL);
    // First subpath
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 0.0f));
    // Second subpath
    CGPathMoveToPoint(path, CGPointMake(10.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(15.0f, 10.0f));

    // Test point near first subpath
    test_point = CGPointMake(2.5f, 0.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point near first subpath: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    // Test point near second subpath
    test_point = CGPointMake(12.5f, 10.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point near second subpath: Expected hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    // Test point between subpaths
    test_point = CGPointMake(7.5f, 5.0f);
    result = CGPathNearestStrokePoint(path, test_point, 2.0f);
    if( CGPointIsNull(result))
        printf("Point between subpaths: Expected no hit, Got: no hit\n");
    else
        printf("Point between subpaths: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");
}

void   test_stroke_hittest_precision(void)
{
    CGPathRef path;
    CGPoint result;
    CGPoint test_point;

    printf("=== CGPath Stroke Hit Test - Precision ===\n\n");

    // Test 1: Precise point on line endpoint
    printf("Test 1: Line endpoint precision\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));

    // Test exact endpoint
    test_point = CGPointMake(0.0f, 0.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point (0,0) at start: Expected hit at (0,0), Got: (%.2f,%.2f)\n", result.x, result.y);

    test_point = CGPointMake(10.0f, 0.0f);
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    printf("Point (10,0) at end: Expected hit at (10,0), Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");

    // Test 2: Different fuzz radii
    printf("Test 2: Fuzz radius variations\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));

    test_point = CGPointMake(5.0f, 1.5f);

    // Should miss with small fuzz
    result = CGPathNearestStrokePoint(path, test_point, 1.0f);
    if( CGPointIsNull(result))
        printf("Point (5,1.5) with fuzz 1.0: Expected no hit, Got: no hit\n");
    else
        printf("Point (5,1.5) with fuzz 1.0: Expected no hit, Got: (%.2f,%.2f)\n", result.x, result.y);

    // Should hit with larger fuzz
    result = CGPathNearestStrokePoint(path, test_point, 2.0f);
    printf("Point (5,1.5) with fuzz 2.0: Expected hit at (5,0), Got: (%.2f,%.2f)\n", result.x, result.y);

    CGPathDestroy(path);
    printf("\n");
}

int   main(void)
{
    printf("CGPath Stroke Hit Test\n");
    printf("======================\n\n");

    test_stroke_hittest_lines();
    test_stroke_hittest_curves();
    test_stroke_hittest_edge_cases();
    test_stroke_hittest_precision();

    printf("CGPath Stroke Hit Test Complete\n");

    return( 0);
}
