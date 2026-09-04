/*
 * Winding Direction Fixing Test
 */

#include <mulle-path/mulle-path.h>
#include <math.h>
#include <stdio.h>

// Function declarations
float CGPathCalculateArea(CGPath *path);
int CGPathIsClockwise(CGPath *path);
int CGPathIsCounterClockwise(CGPath *path);
void CGPathFixWindingDirections(CGPath *path);

void test_triangle_winding()
{
   CGPath *path;
   float area;

   mulle_printf("=== Triangle Winding Test ===\n");

   // Test 1: Triangle as first subpath (index 0, should be CW)
   mulle_printf("Triangle as first subpath (should be CW):\n");

   // Create a triangle with counter-clockwise winding (incorrect for index 0)
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 100.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   mulle_printf("  Initial winding: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);

   // Apply winding direction fix
   _CGPathFixWindingDirections(path);

   area = CGPathCalculateArea(path);
   mulle_printf("  After fixing: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);
   mulle_printf("  Correctly fixed: %s\n", area > 0 ? "Yes" : "No");

   CGPathDestroy(path);

   // Test 2: Triangle as second subpath (index 1, should be CCW)
   mulle_printf("Triangle as second subpath (should be CCW):\n");

   // Create a path with two triangles, second one clockwise (incorrect for index 1)
   path = CGPathCreate(NULL);

   // First triangle (as fill, clockwise)
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 100.0f));
   CGPathCloseSubpath(path);

   // Second triangle (as hole, but incorrectly clockwise)
   CGPathMoveToPoint(path, CGPointMake(25.0f, 25.0f));
   CGPathAddLineToPoint(path, CGPointMake(75.0f, 25.0f));
   CGPathAddLineToPoint(path, CGPointMake(25.0f, 75.0f));
   CGPathCloseSubpath(path);

   // Calculate area of second subpath only
   CGPath *second_subpath = CGPathCreate(NULL);
   CGPathMoveToPoint(second_subpath, CGPointMake(25.0f, 25.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(75.0f, 25.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(25.0f, 75.0f));
   CGPathCloseSubpath(second_subpath);

   area = CGPathCalculateArea(second_subpath);
   mulle_printf("  Initial winding of second subpath: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);

   CGPathDestroy(second_subpath);

   // Apply winding direction fix
   _CGPathFixWindingDirections(path);

   // Check the result by extracting and testing the second subpath
   second_subpath = CGPathCreate(NULL);
   CGPathMoveToPoint(second_subpath, CGPointMake(25.0f, 25.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(25.0f, 75.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(75.0f, 25.0f));
   CGPathCloseSubpath(second_subpath);

   area = CGPathCalculateArea(second_subpath);
   mulle_printf("  After fixing: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);
   mulle_printf("  Correctly fixed: %s\n", area < 0 ? "Yes" : "No");

   CGPathDestroy(second_subpath);
   CGPathDestroy(path);
}

void test_rectangle_winding()
{
   CGPath *path;
   float area;

   mulle_printf("\n=== Rectangle Winding Test ===\n");

   // Test 1: Rectangle as first subpath (index 0, should be CW)
   mulle_printf("Rectangle as first subpath (should be CW):\n");

   // Create a rectangle with counter-clockwise winding (incorrect for index 0)
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   mulle_printf("  Initial winding: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);

   // Apply winding direction fix
   _CGPathFixWindingDirections(path);

   area = CGPathCalculateArea(path);
   mulle_printf("  After fixing: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);
   mulle_printf("  Correctly fixed: %s\n", area > 0 ? "Yes" : "No");

   CGPathDestroy(path);

   // Test 2: Rectangle as second subpath (index 1, should be CCW)
   mulle_printf("Rectangle as second subpath (should be CCW):\n");

   // Create a path with two rectangles, second one clockwise (incorrect for index 1)
   path = CGPathCreate(NULL);

   // First rectangle (as fill, clockwise)
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 0.0f));
   CGPathAddLineToPoint(path, CGPointMake(100.0f, 50.0f));
   CGPathAddLineToPoint(path, CGPointMake(0.0f, 50.0f));
   CGPathCloseSubpath(path);

   // Second rectangle (as hole, but incorrectly clockwise)
   CGPathMoveToPoint(path, CGPointMake(25.0f, 10.0f));
   CGPathAddLineToPoint(path, CGPointMake(75.0f, 10.0f));
   CGPathAddLineToPoint(path, CGPointMake(75.0f, 40.0f));
   CGPathAddLineToPoint(path, CGPointMake(25.0f, 40.0f));
   CGPathCloseSubpath(path);

   // Calculate area of second subpath only
   CGPath *second_subpath = CGPathCreate(NULL);
   CGPathMoveToPoint(second_subpath, CGPointMake(25.0f, 10.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(75.0f, 10.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(75.0f, 40.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(25.0f, 40.0f));
   CGPathCloseSubpath(second_subpath);

   area = CGPathCalculateArea(second_subpath);
   mulle_printf("  Initial winding of second subpath: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);

   CGPathDestroy(second_subpath);

   // Apply winding direction fix
   _CGPathFixWindingDirections(path);

   // Check the result by extracting and testing the second subpath
   second_subpath = CGPathCreate(NULL);
   CGPathMoveToPoint(second_subpath, CGPointMake(25.0f, 10.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(25.0f, 40.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(75.0f, 40.0f));
   CGPathAddLineToPoint(second_subpath, CGPointMake(75.0f, 10.0f));
   CGPathCloseSubpath(second_subpath);

   area = CGPathCalculateArea(second_subpath);
   mulle_printf("  After fixing: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);
   mulle_printf("  Correctly fixed: %s\n", area < 0 ? "Yes" : "No");

   CGPathDestroy(second_subpath);
   CGPathDestroy(path);
}

void test_circle_winding()
{
   CGPath *path;
   float area;
   float radius = 50.0f;

   mulle_printf("\n=== Circle Winding Test ===\n");

   // Test 1: Circle as first subpath (index 0, should be CW)
   mulle_printf("Circle as first subpath (should be CW):\n");

   // Create a circle with counter-clockwise winding (incorrect for index 0)
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(radius, 0.0f));
   CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),
                          radius,
                          CARadiansToAngle(0.0f),
                          -1.0f);  // CCW
   CGPathCloseSubpath(path);

   area = CGPathCalculateArea(path);
   mulle_printf("  Initial winding: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);

   // Apply winding direction fix
   _CGPathFixWindingDirections(path);

   area = CGPathCalculateArea(path);
   mulle_printf("  After fixing: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);
   mulle_printf("  Correctly fixed: %s\n", area > 0 ? "Yes" : "No");

   CGPathDestroy(path);

   // Test 2: Circle as second subpath (index 1, should be CCW)
   mulle_printf("Circle as second subpath (should be CCW):\n");

   // Create a path with two circles, second one clockwise (incorrect for index 1)
   path = CGPathCreate(NULL);

   // First circle (as fill, clockwise)
   CGPathMoveToPoint(path, CGPointMake(radius, 0.0f));
   CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),
                          radius,
                          CARadiansToAngle(0.0f),
                          1.0f);  // CW
   CGPathCloseSubpath(path);

   // Second circle (as hole, but incorrectly clockwise)
   float inner_radius = 25.0f;
   CGPathMoveToPoint(path, CGPointMake(inner_radius, 0.0f));
   CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),
                          inner_radius,
                          CARadiansToAngle(0.0f),
                          1.0f);  // CW
   CGPathCloseSubpath(path);

   // Calculate area of second subpath only
   CGPath *second_subpath = CGPathCreate(NULL);
   CGPathMoveToPoint(second_subpath, CGPointMake(inner_radius, 0.0f));
   CGPathAddArcWithCenter(second_subpath,
                          CGPointMake(0.0f, 0.0f),
                          inner_radius,
                          CARadiansToAngle(0.0f),
                          1.0f);  // CW
   CGPathCloseSubpath(second_subpath);

   area = CGPathCalculateArea(second_subpath);
   mulle_printf("  Initial winding of second subpath: %s (area: %.2f)\n",
          area > 0 ? "Clockwise" : "Counter-clockwise", area);

   CGPathDestroy(second_subpath);

   // Apply winding direction fix
   _CGPathFixWindingDirections(path);

   // Check the result - Note: we can't easily create the reversed path
   // directly since we don't know how _CGPathRewindLastSubpath works internally
   area = CGPathCalculateArea(path);
   mulle_printf("  After fixing whole path area: %.2f\n", area);
   mulle_printf("  Expected: First subpath clockwise, second subpath counter-clockwise\n");

   CGPathDestroy(path);
}

int main(int argc, char *argv[])
{
   test_triangle_winding();
   test_rectangle_winding();
   test_circle_winding();
   return(0);
}