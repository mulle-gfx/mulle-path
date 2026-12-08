/*
 * Regression test: an arc whose start and end angle are equal is a full
 * circle, not an empty arc.
 */

#include <mulle-path/mulle-path.h>
#include <math.h>
#include <stdio.h>

static void   report( char *name, int ok)
{
   mulle_printf( "%s: %s\n", name, ok ? "PASS" : "FAIL");
}

int   main( int argc, char *argv[])
{
   CGPath    *path;
   CGFloat    expected;
   CGFloat    length;

   expected = 2.0f * (CGFloat) M_PI * 10.0f;

   path = CGPathCreate( NULL);
   CGPathAddArcWithCenterAndAngles( path, CGPointMake( 0.0f, 0.0f), 10.0f,
                                    CARadiansToAngle( 0.0f),
                                    CARadiansToAngle( 0.0f),
                                    CARotationDirectionClockWise);
   length = CGPathGetLength( path);
   report( "center-angles-full-circle-length", fabsf( length - expected) < 1.0f);
   CGPathDestroy( path);

   path = CGPathCreate( NULL);
   CGPathAddArc( path, NULL, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f,
                 CARotationDirectionClockWise);
   length = CGPathGetLength( path);
   report( "radians-full-circle-length", fabsf( length - expected) < 1.0f);
   CGPathDestroy( path);

   return( 0);
}
