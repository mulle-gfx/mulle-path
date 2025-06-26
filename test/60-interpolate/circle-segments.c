#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

void test_circle_segment_endpoints(void)
{
   CGPath *path;

   mulle_printf("=== Circle Segment Endpoint Verification ===\n\n");

   // Create the same full circle as in the failing test
   path = CGPathCreate(NULL);
   CGPathAddArcWithCenter( path,
                           CGPointMake(0.0f, 0.0f),     // center
                           1.0f,                        // radius
                           CAAngleN,                    // start angle (270°)
                           1.0);                        // full circle CCW

   mulle_printf("Expected vs Actual - 16 sectors:\n");
   mulle_printf("t      Expected         Actual           Difference\n");
   mulle_printf("----   -------------    -------------    -----------\n");

   // Test 16 evenly spaced points around the circle
   for(int i = 0; i <= 16; i++)
   {
     float t = (float)i / 16.0f;

     // Expected using CAPolarPoint
     CAPolarPoint polar = CAPolarPointMakeWithRotation(1.0f, t);
     CGPoint expected = CGPointMakeWithPolarPoint(polar);

     // Actual from path interpolation
     CGPoint actual = _CGPathGetPointAtFraction(path, t);

     // Calculate difference
     float dx = actual.x - expected.x;
     float dy = actual.y - expected.y;
     float diff = sqrtf(dx*dx + dy*dy);

     mulle_printf("%.3f  (%6.3f,%6.3f)  (%6.3f,%6.3f)  %8.5f %s\n",
                 t, expected.x, expected.y, actual.x, actual.y, diff,
                 (diff > 0.01f) ? "✗" : "✓");
   }

   mulle_printf("\nKey segment boundaries:\n");
   mulle_printf("1/3 boundary (t=0.333): Expected (0.866, 0.500)\n");
   CGPoint pt_third = _CGPathGetPointAtFraction(path, 1.0f/3.0f);
   mulle_printf("                         Actual   (%.3f, %.3f)\n", pt_third.x, pt_third.y);

   mulle_printf("2/3 boundary (t=0.667): Expected (-0.866, 0.500)\n");
   CGPoint pt_two_thirds = _CGPathGetPointAtFraction(path, 2.0f/3.0f);
   mulle_printf("                         Actual   (%.3f, %.3f)\n", pt_two_thirds.x, pt_two_thirds.y);

   mulle_printf("Full circle (t=1.000):  Expected (0.000, -1.000)\n");
   CGPoint pt_end = _CGPathGetPointAtFraction(path, 1.0f);
   mulle_printf("                         Actual   (%.3f, %.3f)\n", pt_end.x, pt_end.y);

   CGPathDestroy(path);
}


int main(void)
{
   test_circle_segment_endpoints();
   return 0;
}