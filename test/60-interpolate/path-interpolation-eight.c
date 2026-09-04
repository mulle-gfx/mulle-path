#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>

// Helper function to create a figure-8 path using two connected arcs
static CGPath *createFigure8Path(CGPoint center, CGFloat radius)
{
   CGPoint   lowerCenter;
   CGPath    *path;
   CGPoint   upperCenter;

   path = CGPathCreate(NULL);

   // Calculate centers for the two loops of the figure-8
   upperCenter = CGPointMake(center.x, center.y - radius/2);
   lowerCenter = CGPointMake(center.x, center.y + radius/2);

   // Start at the center intersection point
   CGPathMoveToPoint(path, center);

   // First arc - upper loop, starting from bottom going clockwise
   CGPathAddArcWithCenter(path, upperCenter, radius/2, CARadiansToAngle(M_PI_f/2), 1.0);

   // Second arc - lower loop, starting from top going counter-clockwise
   CGPathAddArcWithCenter(path, lowerCenter, radius/2, CARadiansToAngle(-M_PI_f/2), -1.0);

   return path;
}

void test_figure8_interpolation(void)
{
   CGPath    *path;
   CAPose    pose;
   CGPoint   center;
   CGFloat   radius;
   float     x;

   mulle_printf("=== Figure-8 Path Interpolation Test ===\n\n");

   center = CGPointMake(0.0f, 0.0f);
   radius = 100.0f;
   path = createFigure8Path(center, radius);

   mulle_printf("Figure-8 path: center=(%.1f,%.1f), radius=%.1f\n", center.x, center.y, radius);
   mulle_printf("Upper loop center: (%.1f,%.1f)\n", center.x, center.y - radius/2);
   mulle_printf("Lower loop center: (%.1f,%.1f)\n", center.x, center.y + radius/2);
   mulle_printf("Expected path: start at center, upper arc (CW), lower arc (CCW)\n\n");

   for(x = 0.0; x <= 1.0; x += 1.0f / 16.0f)
   {
      pose = _CGPathGetPoseAtFraction(path, x);
      mulle_printf("t=%.2f: pos=(%.2f, %.2f), normal=(%.3f, %.3f)\n", 
             x, pose.position.x, pose.position.y, pose.normal.dx, pose.normal.dy);
   }

   mulle_printf("\nKey points to verify:\n");
   mulle_printf("- t=0.0: Should be at center intersection (0,0)\n");
   mulle_printf("- t=0.5: Should be at transition between upper and lower loops\n");
   mulle_printf("- t=1.0: Should return to center intersection (0,0)\n");
   mulle_printf("- Normals should point outward from the figure-8 shape\n");

   CGPathDestroy(path);
   mulle_printf("\n");
}

int main(int argc, char *argv[])
{
   test_figure8_interpolation();
   return 0;
}
