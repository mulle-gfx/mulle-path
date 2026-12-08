/*
 * Regression test: CGPathAddArc must apply its transform argument.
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
   CGAffineTransform   xform;
   CGPath             *path;
   CGRect              bounds;

   xform = CGAffineTransformMakeTranslation( CGPointMake( 100.0f, 0.0f));

   path = CGPathCreate( NULL);
   CGPathAddArc( path, &xform, 0.0f, 0.0f, 10.0f, 0.0f, (float) M_PI,
                 CARotationDirectionClockWise);

   bounds = CGPathGetBounds( path);
   report( "arc-transform-translation",
           fabsf( CGRectGetMidX( bounds) - 100.0f) < 1.0f);

   CGPathDestroy( path);

   return( 0);
}
