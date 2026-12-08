/*
 * Regression test: CGPointDistanceToArc must honor the rotation direction.
 * A clockwise arc from 0 to -90 degrees is the short arc through -45 degrees.
 */

#include <mulle-path/mulle-path.h>
#include <mulle-path/CGPoint+Distance.h>
#include <math.h>
#include <stdio.h>

static void   report( char *name, int ok)
{
   mulle_printf( "%s: %s\n", name, ok ? "PASS" : "FAIL");
}

int   main( int argc, char *argv[])
{
   CGPoint   center;
   CGPoint   closest;
   CGPoint   off_arc;
   CGPoint   on_arc;
   CGFloat   distance;

   center = CGPointMake( 0.0f, 0.0f);

   on_arc = CGPointMake( 5.0f * cosf( -M_PI / 4.0f),
                         5.0f * sinf( -M_PI / 4.0f));
   distance = CGPointDistanceToArc( on_arc, center, 5.0f,
                                    0.0f, -M_PI / 2.0f,
                                    CARotationDirectionClockWise,
                                    &closest);
   report( "cw-arc-point-on-arc", distance < 0.01f);

   off_arc = CGPointMake( 5.0f * cosf( M_PI / 4.0f),
                          5.0f * sinf( M_PI / 4.0f));
   distance = CGPointDistanceToArc( off_arc, center, 5.0f,
                                    0.0f, -M_PI / 2.0f,
                                    CARotationDirectionClockWise,
                                    &closest);
   report( "cw-arc-point-off-arc", distance > 3.0f);

   return( 0);
}
