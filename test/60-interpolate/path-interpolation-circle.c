#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>


void   test_path_interpolation(void)
{
   CGPath         *path;
   CGPoint        point;
   CAPolarPoint   polar;
   CGPoint        check;
   CGFloat        x;

   path = CGPathCreate(NULL);
   CGPathAddArcWithCenter( path,
                           CGPointMake(0.0f, 0.0f),
                           1.0f,
                           CAAngleN,
                           1.0);

   for( x = 0.0; x <= 1.0; x += 1.0f / 16.0f)
   {
      point = CGPathGetPointAtFraction( path, x);
      polar = CAPolarPointMakeWithRotation( 1.0f, x);
      check = CGPointMakeWithPolarPoint( polar);
      mulle_printf("t=%.2f: %.3f, %.3f (CAPolarPoint: %.3f %.3f)\n", x, point.x, point.y, check.x, check.y);

   }
   CGPathDestroy(path);
}


int   main( int argc, char *argv[])
{
    test_path_interpolation();  // Add this line
    return 0;
}
