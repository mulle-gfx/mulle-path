#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>

// Helper function to create a sine wave path
static CGPath *createSineWavePath(CGRect bounds)
{
   CGFloat          amplitude;
   CGFloat          frequency;
   CGFloat          height;
   int              i;
   CGPath           *path;
   CGPoint          point;
   CGPoint          startPoint;
   CGFloat          width;
   CGFloat          x;
   CGFloat          y;

   path      = CGPathCreate(NULL);
   width     = CGRectGetWidth(bounds);
   height    = CGRectGetHeight(bounds);
   amplitude = height * 0.3;
   frequency = 2.0;

   startPoint = CGPointMake(bounds.origin.x, bounds.origin.y + height/2);
   CGPathMoveToPoint(path, startPoint);

   for(i = 1; i <= 100; i++)
   {
      x     = bounds.origin.x + (width * i / 100.0);
      y     = bounds.origin.y + height/2 + amplitude * sin(frequency * M_PI_f * i / 100.0);
      point = CGPointMake(x, y);
      CGPathAddLineToPoint(path, point);
   }

   return path;
}

void test_sine_wave_interpolation(void)
{
   CGPath    *path;
   CAPose    pose;
   CGRect    bounds;
   float     x;
   CGFloat   amplitude;
   CGFloat   frequency;

   printf("=== Sine Wave Path Interpolation Test ===\n\n");

   bounds = CGRectMake(0.0f, 0.0f, 400.0f, 200.0f);
   amplitude = bounds.size.height * 0.3;  // 60.0
   frequency = 2.0;

   path = createSineWavePath(bounds);

   printf("Sine wave path: bounds=(%.1f,%.1f,%.1f,%.1f)\n", 
       bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
   printf("Amplitude: %.1f, Frequency: %.1f\n", amplitude, frequency);
   printf("Expected: 2 complete sine cycles from x=0 to x=400\n\n");

   for(x = 0.0; x <= 1.0; x += 1.0f / 16.0f)
   {
      pose = _CGPathGetPoseAtFraction(path, x);
      printf("t=%.2f: pos=(%.2f, %.2f), normal=(%.3f, %.3f)\n", 
             x, pose.position.x, pose.position.y, pose.normal.dx, pose.normal.dy);
   }

   printf("\nKey points to verify:\n");
   printf("- t=0.0: Should be at start (0, 100) - center height\n");
   printf("- t=0.125: Should be at first peak (50, 160)\n");
   printf("- t=0.25: Should be back at center (100, 100)\n");
   printf("- t=0.375: Should be at first trough (150, 40)\n");
   printf("- t=0.5: Should be at center (200, 100)\n");
   printf("- t=1.0: Should be at end (400, 100)\n");
   printf("- Normals should be perpendicular to sine wave tangent\n");

   CGPathDestroy(path);
   printf("\n");
}

int main(int argc, char *argv[])
{
   test_sine_wave_interpolation();
   return 0;
}
