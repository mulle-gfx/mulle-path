//
// arc-bounds-270-sweep.c
//
// Tests bounding box for a 270° clockwise arc that crosses all four
// cardinal angles including -π/2 (the "north" extremum at y = -radius).
//
#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>


int   main( void)
{
   CGPath  *path;
   CGRect   bbox;
   float    radius;
   float    start_angle;

   // Arc: center=(0,0), radius=10, start at 135°, sweep 270° CW.
   // Crosses 0° (x=+10), π/2 (y=+10), and -π/2 (y=-10).
   // Endpoints: (-7.07, 7.07) and (-7.07, -7.07).
   // Correct bbox must include all three cardinal extrema.

   radius      = 10.0f;
   start_angle = 3.0f * M_PI / 4.0f;

   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( radius * cosf( start_angle),
                                         radius * sinf( start_angle)));
   CGPathAddArcWithCenter( path,
                           CGPointMake( 0.0f, 0.0f),
                           radius,
                           CARadiansToAngle( start_angle),
                           -0.75);  // 270° CW

   bbox = CGPathGetBounds( path);

   mulle_printf("origin=(%.2f, %.2f) size=(%.2f, %.2f)\n",
                bbox.origin.x, bbox.origin.y, bbox.size.width, bbox.size.height);

   CGPathDestroy( path);
   return( 0);
}
