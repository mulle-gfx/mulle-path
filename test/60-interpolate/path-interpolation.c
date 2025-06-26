#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>


void test_path_interpolation(void)
{
    CGPathRef path;
    CGPoint   point;
    CAPose    pose;

    printf("=== CGPath Interpolation Tests ===\n\n");

    // Test 1: Simple line from (0,0) to (6,8)
    printf("Test 1: Line from (0,0) to (6,8)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(6.0f, 8.0f));

    pose = _CGPathGetPoseAtFraction(path, 0.0f);
    point = pose.position;
    printf("t=0.0: Expected (0,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.5f);
    point = pose.position;
    printf("t=0.5: Expected (3,4), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 1.0f);
    point = pose.position;
    printf("t=1.0: Expected (6,8), Got (%.1f,%.1f)\n", point.x, point.y);

    printf("\n");
    CGPathDestroy(path);

    // Test 2: Square path
    printf("Test 2: Square path 4x4\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(4.0f, 0.0f));  // bottom: length 4
    CGPathAddLineToPoint(path, CGPointMake(4.0f, 4.0f));  // right: length 4
    CGPathAddLineToPoint(path, CGPointMake(0.0f, 4.0f));  // top: length 4
    CGPathCloseSubpath(path);                             // left: length 4, total=16

    pose = _CGPathGetPoseAtFraction(path, 0.0f);
    point = pose.position;
    printf("t=0.0: Expected (0,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.25f);  // 1/4 through = end of first side
    point = pose.position;
    printf("t=0.25: Expected (4,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.5f);   // halfway = end of second side
    point = pose.position;
    printf("t=0.5: Expected (4,4), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.75f);  // 3/4 through = end of third side
    point = pose.position;
    printf("t=0.75: Expected (0,4), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 1.0f);
    point = pose.position;
    printf("t=1.0: Expected (0,0), Got (%.1f,%.1f)\n", point.x, point.y);

    printf("\n");
    CGPathDestroy(path);

   // Test 3: Quarter circle arc (positive rotation)
   printf("Test 3: Quarter circle arc (radius=4, positive rotation)\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(4.0f, 0.0f));
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),
                         4.0f,
                         CARadiansToAngle(0.0f),     // start at 0° = (4,0)
                         0.25);                      // +π/2 = +90° clockwise to (0,4)

   pose = _CGPathGetPoseAtFraction(path, 0.0f);
   point = pose.position;
   printf("t=0.0: Expected (4,0), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.5f);   // halfway = +45°
   point = pose.position;
   printf("t=0.5: Expected (2.83,2.83), Got (%.2f,%.2f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 1.0f);   // end = +90°
   point = pose.position;
   printf("t=1.0: Expected (0,4), Got (%.1f,%.1f)\n", point.x, point.y);

    printf("\n");
    CGPathDestroy(path);

   // Test 4: Semicircle arc (positive rotation)
   printf("Test 4: Semicircle arc (radius=3, positive rotation)\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(3.0f, 0.0f));
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),
                         3.0f,
                         CARadiansToAngle(0.0f),     // start at 0° = (3,0)
                         0.5);                       // +π = +180° clockwise to (-3,0)

   pose = _CGPathGetPoseAtFraction(path, 0.0f);
   point = pose.position;
   printf("t=0.0: Expected (3,0), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.33f);  // 1/3 through ≈ +60°
   point = pose.position;
   printf("t=0.33: Expected (1.5,2.6), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.5f);   // halfway = +90°
   point = pose.position;
   printf("t=0.5: Expected (0,3), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.66f);  // 2/3 through ≈ +120°
   point = pose.position;
   printf("t=0.66: Expected (-1.4,2.6), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 1.0f);   // end = +180°
   point = pose.position;
   printf("t=1.0: Expected (-3,0), Got (%.1f,%.1f)\n", point.x, point.y);

    printf("\n");
    CGPathDestroy(path);

    // Test 5: Straight quadratic curve
    printf("Test 5: Straight quadratic curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddQuadToPoint(path,
                        CGPointMake(2.0f, 0.0f),     // control on line
                        CGPointMake(4.0f, 0.0f));    // end point

    pose = _CGPathGetPoseAtFraction(path, 0.0f);
    point = pose.position;
    printf("t=0.0: Expected (0,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.5f);
    point = pose.position;
    printf("t=0.5: Expected (2,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 1.0f);
    point = pose.position;
    printf("t=1.0: Expected (4,0), Got (%.1f,%.1f)\n", point.x, point.y);

    printf("\n");
    CGPathDestroy(path);

    // Test 6: Parabolic quadratic curve
    printf("Test 6: Parabolic quadratic curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddQuadToPoint(path,
                        CGPointMake(2.0f, 2.0f),     // control point above
                        CGPointMake(4.0f, 0.0f));    // end point

    pose = _CGPathGetPoseAtFraction(path, 0.0f);
    point = pose.position;
    printf("t=0.0: Expected (0,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.5f);    // peak of parabola
    point = pose.position;
    printf("t=0.5: Expected (2,1), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 1.0f);
    point = pose.position;
    printf("t=1.0: Expected (4,0), Got (%.1f,%.1f)\n", point.x, point.y);

    printf("\n");
    CGPathDestroy(path);

    // Test 7: Straight bezier curve
    printf("Test 7: Straight bezier curve\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddCurveToPoint(path,
                         CGPointMake(2.0f, 0.0f),     // control1 on line
                         CGPointMake(4.0f, 0.0f),     // control2 on line
                         CGPointMake(6.0f, 0.0f));    // end point

    pose = _CGPathGetPoseAtFraction(path, 0.0f);
    point = pose.position;
    printf("t=0.0: Expected (0,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.33f);
    point = pose.position;
    printf("t=0.33: Expected (2,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.66f);
    point = pose.position;
    printf("t=0.66: Expected (4,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 1.0f);
    point = pose.position;
    printf("t=1.0: Expected (6,0), Got (%.1f,%.1f)\n", point.x, point.y);

    printf("\n");
    CGPathDestroy(path);

    // Test 8: Mixed path
    printf("Test 8: Mixed path (line + quad + arc)\n");
    path = CGPathCreate(NULL);
    CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
    CGPathAddLineToPoint(path, CGPointMake(2.0f, 0.0f));      // length ≈ 2
    CGPathAddQuadToPoint(path,
                         CGPointMake(3.0f, 1.0f),              // control
                         CGPointMake(4.0f, 0.0f));             // quad curve
    CGPathAddArcWithCenter(path,
                          CGPointMake(4.0f, 1.0f),            // center
                          1.0f,                                // radius = 1
                          CARadiansToAngle(-M_PI/2),          // start at -π/2
                          0.25);                              // positive quarter circle

    pose = _CGPathGetPoseAtFraction(path, 0.0f);
    point = pose.position;
    printf("t=0.0: Expected (0,0), Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.33f);   // should be partway through
    point = pose.position;
    printf("t=0.33: Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.5f);    // halfway through total
    point = pose.position;
    printf("t=0.5: Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 0.66f);
    point = pose.position;
    printf("t=0.66: Got (%.1f,%.1f)\n", point.x, point.y);

    pose = _CGPathGetPoseAtFraction(path, 1.0f);    // end of arc
    point = pose.position;
    printf("t=1.0: Expected (5,1), Got (%.1f,%.1f)\n", point.x, point.y);

    printf("\n");


   // Test 9: Quarter circle arc - isolated test (positive rotation)
   printf("Test 9: Quarter circle arc - isolated (radius=2, positive rotation)\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(2.0f, 0.0f));      // start at east
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),         // center at origin
                         2.0f,                            // radius = 2
                         CARadiansToAngle(0.0f),          // start at 0° (east)
                         0.25);                           // +90° clockwise to south

   pose = _CGPathGetPoseAtFraction(path, 0.0f);
   point = pose.position;
   printf("t=0.0: Expected (2,0), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.5f);          // halfway = 45°
   point = pose.position;
   printf("t=0.5: Expected (1.4,1.4), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 1.0f);          // end = 90° (south in screen coords)
   point = pose.position;
   printf("t=1.0: Expected (0,2), Got (%.1f,%.1f)\n", point.x, point.y);

   printf("\n");
   CGPathDestroy(path);

   // Test 10: Half circle arc - isolated test
   printf("Test 10: Half circle arc - isolated (radius=2)\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(2.0f, 0.0f));      // start at east
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),         // center at origin
                         2.0f,                            // radius = 2
                         CARadiansToAngle(0.0f),          // start at 0° (east)
                         0.5);                            // +180° clockwise to west

   pose = _CGPathGetPoseAtFraction(path, 0.0f);
   point = pose.position;
   printf("t=0.0: Expected (2,0), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.25f);         // quarter way = 45°
   point = pose.position;
   printf("t=0.25: Expected (1.4,1.4), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.5f);          // halfway = 90°
   point = pose.position;
   printf("t=0.5: Expected (0,2), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.75f);         // three quarters = 135°
   point = pose.position;
   printf("t=0.75: Expected (-1.4,1.4), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 1.0f);          // end = 180° (west)
   point = pose.position;
   printf("t=1.0: Expected (-2,0), Got (%.1f,%.1f)\n", point.x, point.y);

   printf("\n");
   CGPathDestroy(path);

   // Test 11: Three-quarter circle arc - isolated test
   printf("Test 11: Three-quarter circle arc - isolated (radius=2)\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(2.0f, 0.0f));      // start at east
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),         // center at origin
                         2.0f,                            // radius = 2
                         CARadiansToAngle(0.0f),          // start at 0° (east)
                         0.75);                           // +270° clockwise to north

   pose = _CGPathGetPoseAtFraction(path, 0.0f);
   point = pose.position;
   printf("t=0.0: Expected (2,0), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.33f);         // 1/3 way ≈ 90°
   point = pose.position;
   printf("t=0.33: Expected (0,2), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.66f);         // 2/3 way ≈ 180°
   point = pose.position;
   printf("t=0.66: Expected (-2.0,0.1), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 1.0f);          // end = 270° (north in screen coords)
   point = pose.position;
   printf("t=1.0: Expected (0,-2), Got (%.1f,%.1f)\n", point.x, point.y);

   printf("\n");
   CGPathDestroy(path);

   // Test 12: Counter-clockwise quarter arc - isolated test
   printf("Test 12: Counter-clockwise quarter arc - isolated (radius=2)\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(2.0f, 0.0f));      // start at east
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),         // center at origin
                         2.0f,                            // radius = 2
                         CARadiansToAngle(0.0f),          // start at 0° (east)
                         -0.25);                          // -90° counter-clockwise to north

   pose = _CGPathGetPoseAtFraction(path, 0.0f);
   point = pose.position;
   printf("t=0.0: Expected (2,0), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 0.5f);          // halfway = -45°
   point = pose.position;
   printf("t=0.5: Expected (1.4,-1.4), Got (%.1f,%.1f)\n", point.x, point.y);

   pose = _CGPathGetPoseAtFraction(path, 1.0f);          // end = -90° (north in screen coords)
   point = pose.position;
   printf("t=1.0: Expected (0,-2), Got (%.1f,%.1f)\n", point.x, point.y);

   printf("\n");
   CGPathDestroy(path);

    printf("=== End Interpolation Tests ===\n");
}

// Add this to main():
int main(int argc, char *argv[])
{
    test_path_interpolation();  // Add this line
    return 0;
}
