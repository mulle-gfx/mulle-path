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

   printf("=== Rectangle Area Test ===\n");

   // Create a 100x50 rectangle with clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 50.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = 100.0f * 50.0f;

   printf("Rectangle (clockwise):\n");
   printf("  Calculated area: %.2f\n", area);
   printf("  Expected area: %.2f\n", expected_area);
   printf("  Is clockwise: %s\n", CGPathIsClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);

   // Create a 100x50 rectangle with counter-clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = -100.0f * 50.0f; // Negative for CCW

   printf("Rectangle (counter-clockwise):\n");
   printf("  Calculated area: %.2f\n", area);
   printf("  Expected area: %.2f\n", expected_area);
   printf("  Is counter-clockwise: %s\n", CGPathIsCounterClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);
}

void test_triangle_area()
{
   CGPath *path;
   float area, expected_area;

   printf("=== Triangle Area Test ===\n");

   // Create a right triangle with clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 100.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = 0.5f * 100.0f * 100.0f;

   printf("Triangle (clockwise):\n");
   printf("  Calculated area: %.2f\n", area);
   printf("  Expected area: %.2f\n", expected_area);
   printf("  Is clockwise: %s\n", CGPathIsClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);

   // Create a right triangle with counter-clockwise winding
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 100.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   expected_area = -0.5f * 100.0f * 100.0f; // Negative for CCW

   printf("Triangle (counter-clockwise):\n");
   printf("  Calculated area: %.2f\n", area);
   printf("  Expected area: %.2f\n", expected_area);
   printf("  Is counter-clockwise: %s\n", CGPathIsCounterClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);
}

void test_circle_area()
{
   CGPath *path;
   float area, expected_area;
   float radius = 50.0f;

   printf("=== Circle Area Test ===\n");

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

   printf("Circle (clockwise):\n");
   printf("  Calculated area: %.2f\n", area);
   printf("  Expected area: %.2f\n", expected_area);
   printf("  Is clockwise: %s\n", CGPathIsClockwise(path) ? "Yes" : "No");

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

   printf("Circle (counter-clockwise):\n");
   printf("  Calculated area: %.2f\n", area);
   printf("  Expected area: %.2f\n", expected_area);
   printf("  Is counter-clockwise: %s\n", CGPathIsCounterClockwise(path) ? "Yes" : "No");

   CGPathDestroy(path);
}

void test_complex_path()
{
   CGPath *path;
   float area;

   printf("=== Complex Path Test ===\n");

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

   printf("Complex path:\n");
   printf("  Calculated area: %.2f\n", area);
   printf("  Winding direction: %s\n",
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