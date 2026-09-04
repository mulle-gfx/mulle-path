//
// transform-preserves-hole.c
//
// Applying an identity transform must produce a path that fills identically.
// A hole subpath has to stay a hole.
//
#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>


static CGPath   *make_square_with_hole( void)
{
   CGPath   *path;

   path = CGPathCreate( NULL);

   // outer square 0,0 - 10,10 (solid)
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 10.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 10.0f));
   CGPathCloseSubpath( path);

   // inner square 3,3 - 7,7 (hole)
   CGPathMoveToPoint( path, CGPointMake( 3.0f, 3.0f));
   CGPathAddLineToPoint( path, CGPointMake( 7.0f, 3.0f));
   CGPathAddLineToPoint( path, CGPointMake( 7.0f, 7.0f));
   CGPathAddLineToPoint( path, CGPointMake( 3.0f, 7.0f));
   CGPathCloseSubpath( path);
   CGPathSetSubpathFillStyle( path, CGPathFillStyleHole);

   return( path);
}


int   main( void)
{
   CGPath   *path;
   CGPath   *xformed;

   path    = make_square_with_hole();
   xformed = CGPathByApplyingTransform( path, CGAffineTransformIdentity, NULL);

   // (5,5) is in the hole -> not filled.  (1,1) is in the ring -> filled.
   mulle_printf( "original  center-in-hole=%d ring=%d\n",
                 CGPathContainsFillPoint( path, CGPointMake( 5.0f, 5.0f)),
                 CGPathContainsFillPoint( path, CGPointMake( 1.0f, 1.0f)));
   mulle_printf( "identity  center-in-hole=%d ring=%d\n",
                 CGPathContainsFillPoint( xformed, CGPointMake( 5.0f, 5.0f)),
                 CGPathContainsFillPoint( xformed, CGPointMake( 1.0f, 1.0f)));

   CGPathDestroy( xformed);
   CGPathDestroy( path);
   return( 0);
}
