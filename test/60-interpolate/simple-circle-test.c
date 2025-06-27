#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

void test_simple_quarter_circle(void)
{
    CGPathRef path;
    CGPoint point;

    printf("=== Simple Quarter Circle Test ===\n\n");

    // Test: Quarter circle arc (radius=4)
    printf("Quarter circle arc (radius=4)\n");
    path = CGPathCreate(NULL);

    // Start at (4,0) and go counter-clockwise to (0,-4)
    CGPathMoveToPoint(path, CGPointMake(4.0f, 0.0f));

    CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),   // center at origin
                         4.0f,                      // radius = 4
                         CARadiansToAngle(0.0f),    // start at 0° = (4,0)
                         -0.25);                    // -π/2 = -90° = (0,-4) in screen coords

    // Start point should be (4,0)
    point = _CGPathGetPointAtFraction(path, 0.0f);
    printf("t=0.0: Expected (4,0), Got (%.1f,%.1f)\n", point.x, point.y);

    // Mid-point should be approximately (2.83,-2.83)
    point = _CGPathGetPointAtFraction(path, 0.5f);
    printf("t=0.5: Expected (2.83,-2.83), Got (%.2f,%.2f)\n", point.x, point.y);

    // End point should be (0,-4)
    point = _CGPathGetPointAtFraction(path, 1.0f);
    printf("t=1.0: Expected (0,-4), Got (%.1f,%.1f)\n", point.x, point.y);

    // Add debug info to help understand the calculations
    printf("\nDEBUG INFORMATION:\n");
    printf("Path length: %.2f\n", CGPathGetLength(path));
    printf("Path bounds: (%.1f,%.1f,%.1f,%.1f)\n",
           CGPathGetBounds(path).origin.x, CGPathGetBounds(path).origin.y,
           CGPathGetBounds(path).size.width, CGPathGetBounds(path).size.height);

    // Get multiple points to see the progression
    printf("\nFiner interpolation steps:\n");
    for(int i = 0; i <= 10; i++) {
        float t = i / 10.0f;
        point = _CGPathGetPointAtFraction(path, t);
        printf("t=%.1f: (%.2f,%.2f)\n", t, point.x, point.y);
    }

    CGPathDestroy(path);
}

int main(int argc, char *argv[])
{
    test_simple_quarter_circle();
    return 0;
}