/*
 * KEY LEARNINGS FROM ARC/ANGLE DEBUGGING SESSIONS:
 * ===============================================
 *
 * 🚨 CRITICAL ANGLE NORMALIZATION LESSON:
 * - NEVER normalize angles in arc calculations by adding/subtracting 2π
 * - This turns intended short arcs into long arcs (90° becomes 270°, 360° becomes 0°)
 * - Raw angle differences should be used directly: total_angle = a1 - a0 (no loops!)
 * - Let fabsf() handle absolute values and direction parameter handle CCW vs CW
 *
 * 📐 ARC ARCHITECTURE UNDERSTANDING:
 * - ALL individual arc segments are guaranteed < 180° by design
 * - Arcs >= 180° are automatically split into multiple segments (~120° each)
 * - There is NO "long way vs short way" - the code prevents long segments
 * - Quarter circle (90°) = 1 segment, Full circle (360°) = 3 segments
 *
 * 🎯 ROTATION vs ANGLE CONCEPTS:
 * - CARotation (-0.25) = direction + magnitude (90° counterclockwise)
 * - Negative rotations indicate direction, NOT magnitude problems
 * - CARotationToRadiansAsRotation(-0.25) = -π/2 is CORRECT
 * - The bug was in angle difference calculation, not rotation conversion
 *
 * ⚠️  ANGLE NORMALIZATION ANTI-PATTERNS:
 * - while (angle < 0) angle += 2π  ← DANGEROUS: creates complement angles
 * - while (angle > 2π) angle -= 2π  ← CAN BREAK: removes intended rotations
 * - fmodf(angle, 2π) ← RISKY: can change arc direction/magnitude
 *
 * ✅ CORRECT ARC CALCULATION:
 * - total_angle = a1 - a0 (raw difference, no normalization)
 * - abs_total_angle = fabsf(total_angle) (for segment count)
 * - direction parameter handles CCW/CW rendering
 * - Let the automatic segment splitting handle large arcs
 *
 * 🔧 DEBUGGING METHODOLOGY:
 * - Check total_angle calculation first (should match expected arc length)
 * - Verify segment count: 90° → 1 segment, 180° → 2 segments, 360° → 3 segments
 * - Debug output angle in degrees: angle * 180.0f / M_PI
 * - Test with simple cases: quarter circle, semicircle, full circle
 */

#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>

void   test_path_lengths(void)
{
    CGPathRef path;
    float length;
    
    mulle_printf("=== CGPath Length Tests ===\n\n");
    
    // Test 1: Simple line from (0,0) to (3,4) - should be 5.0
    mulle_printf("Test 1: Line from (0,0) to (3,4)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(3.0f, 4.0f));
    length = CGPathGetLength(path);
    mulle_printf("Expected: 5.0, Got: %.2f\n\n", length);
    CGPathDestroy(path);
    
    // Test 2: Square path - should be 16.0 (4 sides of 4 units each)
    mulle_printf("Test 2: Square 4x4\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(4.0f, 0.0f));  // bottom side
    CGPathAddLineToPoint(path, CGPointMake(4.0f, 4.0f));  // right side
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 4.0f));  // top side
    CGPathCloseSubpath(path);                             // left side back to start
    length = CGPathGetLength(path);
    mulle_printf("Expected: 16.0, Got: %.2f\n\n", length);
    CGPathDestroy(path);
    
    // Test 3: Right triangle 3-4-5
    mulle_printf("Test 3: Right triangle (3-4-5)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(3.0f, 0.0f));  // base = 3
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 4.0f));  // hypotenuse = 5
    CGPathCloseSubpath(path);                             // height = 4
    length = CGPathGetLength(path);
    mulle_printf("Expected: 12.0, Got: %.2f\n\n", length);
    CGPathDestroy(path);
    
    // Test 4: Multi-segment path
    mulle_printf("Test 4: Multi-segment path\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(1.0f, 0.0f));  // length 1
    CGPathAddLineToPoint(path, CGPointMake(1.0f, 1.0f));  // length 1
    CGPathAddLineToPoint(path, CGPointMake(2.0f, 1.0f));  // length 1
    CGPathAddLineToPoint(path, CGPointMake(2.0f, 3.0f));  // length 2
    length = CGPathGetLength(path);
    mulle_printf("Expected: 5.0, Got: %.2f\n\n", length);
    CGPathDestroy(path);
    
    // Test 5: Empty path
    mulle_printf("Test 5: Empty path\n");
    path = CGPathCreate(NULL);
    length = CGPathGetLength(path);
    mulle_printf("Expected: 0.0, Got: %.2f\n\n", length);
    CGPathDestroy(path);
    
    // Test 6: Just a move (no lines)
    mulle_printf("Test 6: Just a move command\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(5.0f, 5.0f));
    length = CGPathGetLength(path);
    mulle_printf("Expected: 0.0, Got: %.2f\n\n", length);
    CGPathDestroy(path);
    
    // Test 7: Diagonal line (√2 ≈ 1.414)
    mulle_printf("Test 7: Unit diagonal\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(1.0f, 1.0f));
    length = CGPathGetLength(path);
    mulle_printf("Expected: 1.414, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    // Test 8: Multiple subpaths
    mulle_printf("Test 8: Multiple subpaths\n");
    path = CGPathCreate(NULL);
    // First subpath: line of length 3
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(3.0f, 0.0f));
    // Second subpath: line of length 4
    CGPathMoveToPoint(path, CGPointMake(10.0f, 10.0f));
    CGPathAddLineToPoint(path, CGPointMake(10.0f, 14.0f));
    length = CGPathGetLength(path);
    mulle_printf("Expected: 7.0, Got: %.2f\n\n", length);
    CGPathDestroy(path);
    
    mulle_printf("=== End Tests ===\n");
}


void test_curve_lengths(void)
{
    CGPathRef path;
    float length;
    
    mulle_printf("=== CGPath Curve Length Tests ===\n\n");
    
    // Test 1: Quarter circle arc - should be (π/2) * radius = π/2 * 4 ≈ 6.283
    mulle_printf("Test 1: Quarter circle arc (radius=4)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(4.0f, 0.0f)); // start at (4,0)
    CGPathAddArcWithCenter(path, 
                          CGPointMake(0.0f, 0.0f),    // center at origin
                          4.0f,                        // radius = 4
                          CARadiansToAngle(0.0f),     // start at 0 radians
                          -0.25);                     // quarter circle
    length = CGPathGetLength(path);
    mulle_printf("Expected: 6.283, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    // Test 2: Semicircle arc - should be π * radius = π * 3 ≈ 9.425
    mulle_printf("Test 2: Semicircle arc (radius=3)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(3.0f, 0.0f));
    CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),    // center
                          3.0f,                        // radius = 3
                          CARadiansToAngle(0.0f),     // start at 0
                          -0.5);                      // semicircle
    length = CGPathGetLength(path);
    mulle_printf("Expected: 9.425, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    // Test 3: Full circle - should be 2π * radius = 2π * 2 ≈ 12.566
    mulle_printf("Test 3: Full circle (radius=2)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(2.0f, 0.0f));
    CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),
                          2.0f,                        // radius = 2
                          CARadiansToAngle(0.0f),     // start at 0
                          -1.0);                      // full circle
    length = CGPathGetLength(path);
    mulle_printf("Expected: 12.566, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    // Test 4: Straight quadratic curve (control point on line) 
    // From (0,0) to (4,0) with control at (2,0) - should be 4.0
    mulle_printf("Test 4: Straight quadratic curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddQuadToPoint(path,
                        CGPointMake(2.0f, 0.0f),     // control point on line
                        CGPointMake(4.0f, 0.0f));    // end point
    length = CGPathGetLength(path);
    mulle_printf("Expected: 4.0, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    // Test 5: Simple quadratic curve - parabolic arc
    // From (0,0) to (4,0) with control at (2,2) - should be > 4.0
    mulle_printf("Test 5: Parabolic quadratic curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddQuadToPoint(path,
                        CGPointMake(2.0f, 2.0f),     // control point above
                        CGPointMake(4.0f, 0.0f));    // end point
    length = CGPathGetLength(path);
    mulle_printf("Expected: >4.0, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    // Test 6: Straight bezier curve (all points on line)
    // Should be exactly 6.0
    mulle_printf("Test 6: Straight bezier curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddCurveToPoint(path,
                         CGPointMake(2.0f, 0.0f),     // control1 on line
                         CGPointMake(4.0f, 0.0f),     // control2 on line  
                         CGPointMake(6.0f, 0.0f));    // end point
    length = CGPathGetLength(path);
    mulle_printf("Expected: 6.0, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    // Test 7: S-curve bezier 
    mulle_printf("Test 7: S-curve bezier\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddCurveToPoint(path,
                         CGPointMake(1.0f, 2.0f),     // control1 up
                         CGPointMake(3.0f, -2.0f),    // control2 down
                         CGPointMake(4.0f, 0.0f));    // end point
    length = CGPathGetLength(path);
    mulle_printf("Expected: >4.0, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    // Test 8: Mixed path with line + curve + arc
    mulle_printf("Test 8: Mixed path (line + quad + arc)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(2.0f, 0.0f));      // length = 2
    CGPathAddQuadToPoint(path, 
                        CGPointMake(3.0f, 1.0f),              // control 
                        CGPointMake(4.0f, 0.0f));             // quad curve
    CGPathAddArcWithCenter(path,
                          CGPointMake(4.0f, 1.0f),            // center
                          1.0f,                                // radius = 1
                          CARadiansToAngle(-M_PI/2),          // start at -π/2
                          -0.25);                             // quarter circle
    length = CGPathGetLength(path);
    mulle_printf("Expected: >4.5, Got: %.3f\n\n", length);
    CGPathDestroy(path);
    
    mulle_printf("=== End Curve Tests ===\n");
}



int   main( int argc, char *argv[])
{
   test_path_lengths();
   test_curve_lengths();

   return( 0);
}
