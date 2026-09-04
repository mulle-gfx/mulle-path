#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

// Helper function to create a sine wave path
/*
 * Creates an open sinusoidal path for testing normal vector calculations.
 *
 * FILL BEHAVIOR AND NORMAL ORIENTATION:
 *
 * Surface normals are oriented outward from the enclosed region:
 * - At local maxima (peaks): normals point away from centroid (upward)
 * - At local minima (troughs): normals point away from centroid (downward)
 * - At inflection points: normals are approximately horizontal
 *
 * This orientation follows standard polygon winding conventions where
 * outward-pointing normals are perpendicular to the boundary and directed
 * away from the interior of the filled region.
 */
static CGPath *createSineWavePath( CGRect bounds)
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

   path      = CGPathCreate( NULL);
   width     = CGRectGetWidth( bounds);
   height    = CGRectGetHeight( bounds);
   amplitude = height * 0.3f;
   frequency = 2.0f;

   startPoint = CGPointMake( bounds.origin.x, bounds.origin.y + height/2.0f);
   CGPathMoveToPoint( path, startPoint);

   for( i = 1; i <= 100; i++)
   {
      x     = bounds.origin.x + (width * i / 100.0f);
      y     = bounds.origin.y + height/2.0f + amplitude * sinf( frequency * M_PI_f * i / 100.0f);
      point = CGPointMake( x, y);

      CGPathAddLineToPoint( path, point);
   }

   // Close the path explicitly to create a filled shape
   // CGPathCloseSubpath( path);
   return( path);
}

void   test_sine_wave_interpolation(void)
{
   CGPath     *path;
   CGRect     bounds;
   CAPose     pose;
   CGPoint    point;
   CARotation rotation;
   float      angle_degrees;
   float      frequency;
   int        i;

   mulle_printf("=== Sine Wave Path Interpolation Test ===\n\n");

   // Create sine wave in a 200x100 rectangle
   bounds = CGRectMake(0.0f, 0.0f, 200.0f, 100.0f);
   path = createSineWavePath(bounds);
   frequency = 2.0f; // Match the frequency used in createSineWavePath

   mulle_printf("Path created with bounds: (%.1f,%.1f,%.1f,%.1f)\n",
          bounds.origin.x, bounds.origin.y, bounds.size.width, bounds.size.height);
   mulle_printf("Path length: %.2f\n", CGPathGetLength(path));
   mulle_printf("Path bounds: (%.1f,%.1f,%.1f,%.1f)\n\n",
          CGPathGetBounds(path).origin.x, CGPathGetBounds(path).origin.y,
          CGPathGetBounds(path).size.width, CGPathGetBounds(path).size.height);

   // Test interpolation at key points
   mulle_printf("Interpolation Points and Normals:\n");
   mulle_printf("t     | Point           | Rotation | Angle°   | Expected Behavior\n");
   mulle_printf("------|-----------------|----------|----------|------------------\n");

   for( i = 0; i <= 10; i++)
   {
      float t = i / 10.0f;

      pose     = CGPathGetPoseAtFraction(path, t);
      point    = CAPoseGetPosition(pose);
      rotation = CAPoseGetRotation(pose);
      angle_degrees = CARotationToAngle(rotation) * 180.0f / M_PI_f;

      mulle_printf("%.1f   | (%6.1f,%6.1f) | %7.3f  | %7.1f° | ",
             t, point.x, point.y, rotation, angle_degrees);

      // Analyze expected behavior based on position in sine wave
      if( t < 0.25f)
      {
         mulle_printf("Rising slope\n");
      }
      else if( t < 0.5f)
      {
         mulle_printf("Falling slope\n");
      }
      else if( t < 0.75f)
      {
         mulle_printf("Rising slope\n");
      }
      else
      {
         mulle_printf("Falling slope\n");
      }
   }

   mulle_printf("\n");

   // Test specific problematic areas
   mulle_printf("Detailed Analysis at Critical Points:\n");

   float critical_points[] = {0.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.625f, 0.75f, 0.875f, 1.0f};
   int num_points = sizeof(critical_points) / sizeof(critical_points[0]);

   for( i = 0; i < num_points; i++)
   {
      float t = critical_points[i];
      pose          = CGPathGetPoseAtFraction(path, t);
      point         = CAPoseGetPosition( pose);
      rotation      = CAPoseGetRotation( pose);
      angle_degrees = CARotationToAngle(rotation) * 180.0f / M_PI_f;

      // Calculate expected sine wave properties at this point
      float phase = frequency * M_PI_f * t;
      float sine_value = sinf(phase);
      float cosine_value = cosf(phase); // This is the derivative (slope)
      float expected_slope_angle = atan2f(cosine_value * bounds.size.height * 0.3f * frequency * M_PI_f / bounds.size.width, 1.0f);
      float expected_angle_degrees = expected_slope_angle * 180.0f / M_PI_f;

      mulle_printf("t=%.3f: pos(%.1f,%.1f) rot=%.3f angle=%.1f° | Expected slope angle: %.1f°\n",
             t, point.x, point.y, rotation, angle_degrees, expected_angle_degrees);
   }

   CGPathDestroy(path);
   mulle_printf("\n");
}

void   test_sine_wave_fill_behavior(void)
{
   CGPath     *path;
   CGRect     bounds;
   CGPoint    test_points[6];
   int        i;
   int        result;

   mulle_printf("=== Sine Wave Fill Test ===\n\n");

   bounds = CGRectMake(0.0f, 0.0f, 200.0f, 100.0f);
   path = createSineWavePath(bounds);

   // Test points: some inside the sine wave area, some outside
   test_points[0] = CGPointMake(50.0f, 50.0f);   // Center-left area
   test_points[1] = CGPointMake(100.0f, 50.0f);  // Center-middle
   test_points[2] = CGPointMake(150.0f, 50.0f);  // Center-right area
   test_points[3] = CGPointMake(100.0f, 20.0f);  // Above center
   test_points[4] = CGPointMake(100.0f, 80.0f);  // Below center
   test_points[5] = CGPointMake(300.0f, 50.0f);  // Outside bounds

   mulle_printf("Fill Hit Test Results:\n");
   for( i = 0; i < 6; i++)
   {
      result = CGPathContainsFillPoint(path, test_points[i]);
      mulle_printf("Point (%.1f,%.1f): %s\n",
             test_points[i].x, test_points[i].y,
             result ? "INSIDE" : "OUTSIDE");
   }

   CGPathDestroy(path);
   mulle_printf("\n");
}

int   main(void)
{
   mulle_printf("Sine Wave Path Test\n");
   mulle_printf("===================\n\n");

   test_sine_wave_interpolation();
   test_sine_wave_fill_behavior();

   mulle_printf("Sine Wave Path Test Complete\n");
   return(0);
}