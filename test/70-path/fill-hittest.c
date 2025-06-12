#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>

void   test_fill_hittest_basic_shapes(void)
{
    CGPathRef path;
    int result;
    CGPoint test_point;

    printf("=== CGPath Fill Hit Test - Basic Shapes ===\n\n");

    // Test 1: Simple square (0,0) to (10,10)
    printf("Test 1: Square fill test\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 10.0f));
    CGPathCloseSubpath(path);

    // Point inside
    test_point = CGPointMake(5.0f, 5.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (5,5) inside square: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Point outside
    test_point = CGPointMake(15.0f, 5.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (15,5) outside square: Expected NO, Got: %s\n", result ? "YES" : "NO");

    // Test boundary behavior with both modes
    printf("\n--- Boundary Behavior Tests ---\n");

    // Point on edge - Standard mode (exclude boundaries)
    test_point = CGPointMake(0.0f, 5.0f);
    result = CGPathContainsFillPointWithBoundaryRule(path, test_point, CGPathFillBoundaryExclude);
    printf("Point (0,5) on edge [EXCLUDE boundaries]: Expected NO, Got: %s\n", result ? "YES" : "NO");

    // Point on edge - Legacy mode (include boundaries)
    result = CGPathContainsFillPointWithBoundaryRule(path, test_point, CGPathFillBoundaryInclude);
    printf("Point (0,5) on edge [INCLUDE boundaries]: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Point at corner - Standard mode (exclude boundaries)
    test_point = CGPointMake(0.0f, 0.0f);
    result = CGPathContainsFillPointWithBoundaryRule(path, test_point, CGPathFillBoundaryExclude);
    printf("Point (0,0) at corner [EXCLUDE boundaries]: Expected NO, Got: %s\n", result ? "YES" : "NO");

    // Point at corner - Legacy mode (include boundaries)
    result = CGPathContainsFillPointWithBoundaryRule(path, test_point, CGPathFillBoundaryInclude);
    printf("Point (0,0) at corner [INCLUDE boundaries]: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Test that default function uses standard behavior
    test_point = CGPointMake(0.0f, 5.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (0,5) using default function: Expected NO, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);
    printf("\n");

    // Test 2: Triangle
    printf("Test 2: Triangle fill test\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 10.0f));
    CGPathCloseSubpath(path);

    // Point inside triangle
    test_point = CGPointMake(5.0f, 3.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (5,3) inside triangle: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Point outside triangle
    test_point = CGPointMake(1.0f, 8.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (1,8) outside triangle: Expected NO, Got: %s\n", result ? "YES" : "NO");

    // Boundary test for triangle
    printf("--- Triangle Boundary Tests ---\n");
    test_point = CGPointMake(5.0f, 0.0f); // On bottom edge
    result = CGPathContainsFillPointWithBoundaryRule(path, test_point, CGPathFillBoundaryExclude);
    printf("Point (5,0) on triangle edge [EXCLUDE]: Expected NO, Got: %s\n", result ? "YES" : "NO");

    result = CGPathContainsFillPointWithBoundaryRule(path, test_point, CGPathFillBoundaryInclude);
    printf("Point (5,0) on triangle edge [INCLUDE]: Expected YES, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);
    printf("\n");

    // Test 3: Circle (approximated with arc)
    printf("Test 3: Circle fill test\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(5.0f, 0.0f));
    CGPathAddArcWithCenter(path, CGPointMake(0.0f, 0.0f), 5.0f, 0.0f, -1.0f); // Full circle
    CGPathCloseSubpath(path);

    // Point inside circle
    test_point = CGPointMake(0.0f, 0.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (0,0) at center: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Point outside circle
    test_point = CGPointMake(6.0f, 0.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (6,0) outside circle: Expected NO, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);
    printf("\n");
}

void   test_fill_hittest_winding_rules(void)
{
    CGPathRef path;
    int result;
    CGPoint test_point;

    printf("=== CGPath Fill Hit Test - Winding Rules ===\n\n");

    // Test 1: Clockwise square
    printf("Test 1: Clockwise winding\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 10.0f));
    CGPathCloseSubpath(path);
    CGPathSetSubpathWinding(path, CGPathWindingCW);

    test_point = CGPointMake(5.0f, 5.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("CW square, point inside: Expected YES, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);

    // Test 2: Counter-clockwise square
    printf("Test 2: Counter-clockwise winding\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
    CGPathCloseSubpath(path);
    CGPathSetSubpathWinding(path, CGPathWindingCCW);

    test_point = CGPointMake(5.0f, 5.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("CCW square, point inside: Expected YES, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);
    printf("\n");
}

void   test_fill_hittest_complex_shapes(void)
{
    CGPathRef path;
    int result;
    CGPoint test_point;

    printf("=== CGPath Fill Hit Test - Complex Shapes ===\n\n");

    // Test 1: Shape with hole (square with square hole)
    printf("Test 1: Square with square hole\n");
    path = CGPathCreate(NULL);

    // Outer square (CCW)
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 20.0f));
    CGPathAddLineToPoint(path, CGPointMake(20.0f, 20.0f));
    CGPathAddLineToPoint(path, CGPointMake(20.0f, 0.0f));
    CGPathCloseSubpath(path);
    CGPathSetSubpathWinding(path, CGPathWindingCCW);

    // Inner square hole (CW)
    CGPathMoveToPoint(path, CGPointMake(5.0f, 5.0f));
    CGPathAddLineToPoint(path, CGPointMake(15.0f, 5.0f));
    CGPathAddLineToPoint(path, CGPointMake(15.0f, 15.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 15.0f));
    CGPathCloseSubpath(path);
    CGPathSetSubpathWinding(path, CGPathWindingCW);

    // Point in outer area
    test_point = CGPointMake(2.0f, 2.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (2,2) in outer area: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Point in hole
    test_point = CGPointMake(10.0f, 10.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (10,10) in hole: Expected NO, Got: %s\n", result ? "YES" : "NO");

    // Point outside everything
    test_point = CGPointMake(25.0f, 10.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (25,10) outside: Expected NO, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);
    printf("\n");

    // Test 2: L-shaped path
    printf("Test 2: L-shaped path\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(5.0f, 5.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 5.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
    CGPathCloseSubpath(path);

    // Point in vertical part
    test_point = CGPointMake(2.0f, 7.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (2,7) in vertical part: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Point in horizontal part
    test_point = CGPointMake(7.0f, 2.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (7,2) in horizontal part: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Point in concave area
    test_point = CGPointMake(7.0f, 7.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (7,7) in concave area: Expected NO, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);
    printf("\n");
}

void   test_fill_hittest_curves(void)
{
    CGPathRef path;
    int result;
    CGPoint test_point;

    printf("=== CGPath Fill Hit Test - Curves ===\n\n");

    // Test 1: Shape with quadratic curve
    printf("Test 1: Path with quadratic curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
    CGPathAddQuadToPoint(path, CGPointMake(15.0f, 5.0f), CGPointMake(10.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 10.0f));
    CGPathCloseSubpath(path);

    // Point definitely inside
    test_point = CGPointMake(3.0f, 5.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (3,5) inside curved shape: Expected YES, Got: %s\n", result ? "YES" : "NO");

    // Point near curve
    test_point = CGPointMake(12.0f, 5.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (12,5) near curve: Expected YES, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);
    printf("\n");

    // Test 2: Shape with cubic bezier
    printf("Test 2: Path with cubic bezier\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
    CGPathAddCurveToPoint(path, CGPointMake(15.0f, 3.0f), CGPointMake(15.0f, 7.0f), CGPointMake(10.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 10.0f));
    CGPathCloseSubpath(path);

    // Point inside
    test_point = CGPointMake(5.0f, 5.0f);
    result = CGPathContainsFillPoint(path, test_point);
    printf("Point (5,5) inside bezier shape: Expected YES, Got: %s\n", result ? "YES" : "NO");

    CGPathDestroy(path);
    printf("\n");
}

void   test_fill_hittest_edge_cases(void)
{
    CGPathRef path;
    int result;
    CGPoint test_point;

    printf("=== CGPath Fill Hit Test - Edge Cases ===\n\n");

    // Test 1: Empty path
    printf("Test 1: Empty path\n");
    path = CGPathCreate(NULL);
    test_point = CGPointMake(0.0f, 0.0f);
    result = CGPathContainsFillPoint(path, test_point);
    CGPathDestroy(path);
    printf("\n");

    // Test 2: NULL path
    printf("Test 2: NULL path\n");
    result = CGPathContainsFillPoint(NULL, CGPointMake(0.0f, 0.0f));
    printf("NULL path test: Expected NO, Got: %s\n", result ? "YES" : "NO");
    printf("\n");

    // Test 3: Unclosed path
    printf("Test 3: Unclosed path\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(10.0f, 10.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 10.0f));
   // No close command

   test_point = CGPointMake(5.0f, 5.0f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Unclosed path test: Expected NO, Got: %s\n", result ? "YES" : "NO");
   CGPathDestroy(path);
   printf("\n");

   // Test 4: Path with only move command
   printf("Test 4: Path with only move command\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(5.0f, 5.0f));
   test_point = CGPointMake(5.0f, 5.0f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Move-only path test: Expected NO, Got: %s\n", result ? "YES" : "NO");
   CGPathDestroy(path);
   printf("\n");

   // Test 5: Degenerate shapes
   printf("Test 5: Degenerate triangle (all points collinear)\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(5.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
   CGPathCloseSubpath(path);

   test_point = CGPointMake(5.0f, 0.0f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point on degenerate triangle: Expected NO, Got: %s\n", result ? "YES" : "NO");

   test_point = CGPointMake(5.0f, 1.0f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point near degenerate triangle: Expected NO, Got: %s\n", result ? "YES" : "NO");
   CGPathDestroy(path);
   printf("\n");

   // Test 6: Self-intersecting path
   printf("Test 6: Self-intersecting path (figure-8 like)\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(10.0f, 10.0f));
   CGPathAddLineToPoint(path, CGPointMake(10.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 10.0f));
   CGPathCloseSubpath(path);

   // Point in center where lines cross
   test_point = CGPointMake(5.0f, 5.0f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point at self-intersection: Got: %s\n", result ? "YES" : "NO");

   // Point clearly in one of the triangular areas
   test_point = CGPointMake(2.0f, 2.0f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point in triangular area: Got: %s\n", result ? "YES" : "NO");
   CGPathDestroy(path);
   printf("\n");
}

void   test_fill_hittest_multiple_subpaths(void)
{
   CGPathRef path;
   int result;
   CGPoint test_point;

   printf("=== CGPath Fill Hit Test - Multiple Subpaths ===\n\n");

   // Test 1: Two separate squares
   printf("Test 1: Two separate closed squares\n");
   path = CGPathCreate(NULL);

   // First square
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(5.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(5.0f, 5.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 5.0f));
   CGPathCloseSubpath(path);

   // Second square
   CGPathMoveToPoint(path, CGPointMake(10.0f, 10.0f));
   CGPathAddLineToPoint(path, CGPointMake(15.0f, 10.0f));
   CGPathAddLineToPoint(path, CGPointMake(15.0f, 15.0f));
   CGPathAddLineToPoint(path, CGPointMake(10.0f, 15.0f));
   CGPathCloseSubpath(path);

   // Point in first square
   test_point = CGPointMake(2.5f, 2.5f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point in first square: Expected YES, Got: %s\n", result ? "YES" : "NO");

   // Point in second square
   test_point = CGPointMake(12.5f, 12.5f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point in second square: Expected YES, Got: %s\n", result ? "YES" : "NO");

   // Point between squares
   test_point = CGPointMake(7.5f, 7.5f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point between squares: Expected NO, Got: %s\n", result ? "YES" : "NO");

   CGPathDestroy(path);
   printf("\n");

   // Test 2: Mixed closed and unclosed subpaths
   printf("Test 2: Mixed closed and unclosed subpaths\n");
   path = CGPathCreate(NULL);

   // Closed square
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(5.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(5.0f, 5.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 5.0f));
   CGPathCloseSubpath(path);

   // Unclosed triangle
   CGPathMoveToPoint(path, CGPointMake(10.0f, 10.0f));
   CGPathAddLineToPoint(path, CGPointMake(15.0f, 10.0f));
   CGPathAddLineToPoint(path, CGPointMake(12.5f, 15.0f));
   // No close command

   // Point in closed square should work
   test_point = CGPointMake(2.5f, 2.5f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point in closed square: Expected YES, Got: %s\n", result ? "YES" : "NO");

   // Point in unclosed triangle should not work
   test_point = CGPointMake(12.5f, 12.0f);
   result = CGPathContainsFillPoint(path, test_point);
   printf("Point in unclosed triangle: Expected NO, Got: %s\n", result ? "YES" : "NO");

   CGPathDestroy(path);
   printf("\n");
}

int   main(void)
{
   printf("CGPath Fill Hit Test\n");
   printf("====================\n\n");

   test_fill_hittest_basic_shapes();
   test_fill_hittest_winding_rules();
   test_fill_hittest_complex_shapes();
   test_fill_hittest_curves();
   test_fill_hittest_edge_cases();
   test_fill_hittest_multiple_subpaths();

   printf("CGPath Fill Hit Test Complete\n");

   return( 0);
}
