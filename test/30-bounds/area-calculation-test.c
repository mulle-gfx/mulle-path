/*
 * Path Area Calculation Test
 */

#include <mulle-path/mulle-path.h>
#include <math.h>
#include <stdio.h>

// Function declarations
float CGPathCalculateArea(CGPath *path);
int CGPathIsClockwise(CGPath *path);
int CGPathIsCounterClockwise(CGPath *path);

void test_rectangle_area()
{
   CGPath *path;
   float area, expected_area;

   mulle_printf("=== Rectangle Area Test ===\n");

   // Create a 100x50 rectangle with clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 50.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = 100.0f * 50.0f;

   mulle_printf("Rectangle (clockwise):\n");
   mulle_printf("  Calculated area: %.2f\n", area);
   mulle_printf("  Expected area: %.2f\n", expected_area);
   mulle_printf("  Is clockwise: %s\n", CGPathIsClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);

   // Create a 100x50 rectangle with counter-clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = -100.0f * 50.0f;

   mulle_printf("Rectangle (counter-clockwise):\n");
   mulle_printf("  Calculated area: %.2f\n", area);
   mulle_printf("  Expected area: %.2f\n", expected_area);
   mulle_printf("  Is counter-clockwise: %s\n", CGPathIsCounterClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);
}

void test_triangle_area()
{
   CGPath *path;
   float area, expected_area;

   mulle_printf("=== Triangle Area Test ===\n");

   // Create a right triangle with clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 100.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = 0.5f * 100.0f * 100.0f;

   mulle_printf("Triangle (clockwise):\n");
   mulle_printf("  Calculated area: %.2f\n", area);
   mulle_printf("  Expected area: %.2f\n", expected_area);
   mulle_printf("  Is clockwise: %s\n", CGPathIsClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);

   // Create a right triangle with counter-clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 100.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = -0.5f * 100.0f * 100.0f;

   mulle_printf("Triangle (counter-clockwise):\n");
   mulle_printf("  Calculated area: %.2f\n", area);
   mulle_printf("  Expected area: %.2f\n", expected_area);
   mulle_printf("  Is counter-clockwise: %s\n", CGPathIsCounterClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);
}

void test_circle_area()
{
   CGPath *path;
   float area, expected_area;
   float radius = 50.0f;

   mulle_printf("=== Circle Area Test ===\n");

   // Create a circle with clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(radius, 0.0f));
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),
                         radius,
                         CARadiansToAngle(0.0f),
                         1.0f);  // Full circle, clockwise
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = M_PI * radius * radius;

   mulle_printf("Circle (clockwise):\n");
   mulle_printf("  Calculated area: %.2f\n", area);
   mulle_printf("  Expected area: %.2f\n", expected_area);
   mulle_printf("  Is clockwise: %s\n", CGPathIsClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);

   // Create a circle with counter-clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(radius, 0.0f));
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),
                         radius,
                         CARadiansToAngle(0.0f),
                         -1.0f);  // Full circle, counter-clockwise
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = -M_PI * radius * radius; // Negative for CCW

   mulle_printf("Circle (counter-clockwise):\n");
   mulle_printf("  Calculated area: %.2f\n", area);
   mulle_printf("  Expected area: %.2f\n", expected_area);
   mulle_printf("  Is counter-clockwise: %s\n", CGPathIsCounterClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);
}

void test_complex_path()
{
   CGPath *path;
   float area;

   mulle_printf("=== Complex Path Test ===\n");

   // Create a complex shape with curves
   path = CGPathCreate(NULL);

   // Start at origin
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));

   // Add a line
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));

   // Add a quadratic curve
   CGPathAddQuadToPoint(path,
                       CGPointMake(150.0f, 50.0f),
                       CGPointMake(100.0f, 100.0f));

   // Add a cubic Bezier curve
   CGPathAddCurveToPoint(path,
                        CGPointMake(75.0f, 125.0f),
                        CGPointMake(25.0f, 125.0f),
                        CGPointMake(0.0f, 100.0f));

   // Close the path
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);

   mulle_printf("Complex path:\n");
   mulle_printf("  Calculated area: %.2f\n", area);
   mulle_printf("  Winding direction: %s\n",
          area > 0 ? "Clockwise" : (area < 0 ? "Counter-clockwise" : "Flat"));

   CGPathDestroy(path);
}

int main(int argc, char *argv[])
{
   test_rectangle_area();
   test_triangle_area();
   test_circle_area();
   test_complex_path();
   return(0);
}