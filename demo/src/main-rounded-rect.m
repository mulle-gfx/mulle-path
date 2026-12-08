#define _GNU_SOURCE

#import <MulleUIOS/MulleUIOS.h>

#define NVGcolor_defined__
#include <mulle-nanovg/nanovg.h>
#import <MulleCGNanovg/MulleCGNanovg.h>


//
// Minimal CGPath to nanovg converter, just enough for the command types
// this demo produces.
//
static void   addCGPath( NVGcontext *vg, CGPath *path)
{
   CAAngle               end_angle;
   CARotationDirection   rotation_dir;
   CAAngle               start_angle;
   CACircle              circle;
   CGPoint               current_point;
   int                   cmd;
   float                 *f;
   unsigned int          n;
   int                   nvg_dir;
   float                 *sentinel;
   float                 x;
   float                 x1;
   float                 y;
   float                 y1;

   if( ! vg || ! path)
      return;

   n        = _mulle_floatarray_get_count( &path->_floats);
   f        = _mulle_floatarray_get_floats( &path->_floats);
   sentinel = &f[ n];

   while( f < sentinel)
   {
      cmd = (int) *f++;

      switch( cmd)
      {
      case CGPathMoveCommand:
         x             = *f++;
         y             = *f++;
         nvgMoveTo( vg, x, y);
         current_point = CGPointMake( x, y);
         break;

      case CGPathLineCommand:
         x             = *f++;
         y             = *f++;
         nvgLineTo( vg, x, y);
         current_point = CGPointMake( x, y);
         break;

      case CGPathCircleSegmentCommand:
         x1 = *f++;
         y1 = *f++;
         x  = *f++;
         y  = *f++;

         circle      = CACircleMakeWithCenterAndPerimeter( CGPointMake( x1, y1),
                                                           CGPointMake( x, y));
         start_angle = CACircleAngleAtPoint( circle, current_point);
         end_angle   = CACircleAngleAtPoint( circle, CGPointMake( x, y));

         rotation_dir = CAAngleGetRotationDirection( start_angle, end_angle);
         nvg_dir      = (rotation_dir == CARotationDirectionCounterClockWise) ? NVG_CCW : NVG_CW;

         nvgArc( vg, x1, y1, circle.radius, start_angle, end_angle, nvg_dir);
         current_point = CGPointMake( x, y);
         break;

      case CGPathFillStyleCommand:
         x = *f++;
         nvgPathWinding( vg, (x == CGPathFillStyleSolid) ? NVG_SOLID : NVG_HOLE);
         break;

      case CGPathCloseSubpathCommand:
         nvgClosePath( vg);
         break;
      }
   }
}


//
// A rectangle with rounded corners. The corners are real tangent arcs,
// which is what CGPathAddArcToPoint is for.
//
static CGPath   *roundedRectPath( CGRect rect, CGFloat radius)
{
   CGFloat   x0;
   CGFloat   x1;
   CGFloat   y0;
   CGFloat   y1;
   CGPath    *path;

   x0 = CGRectGetMinX( rect);
   x1 = CGRectGetMaxX( rect);
   y0 = CGRectGetMinY( rect);
   y1 = CGRectGetMaxY( rect);

   path = CGPathCreate( NULL);

   CGPathMoveToPoint( path, CGPointMake( x0 + radius, y0));

   CGPathAddLineToPoint( path, CGPointMake( x1 - radius, y0));
   CGPathAddArcToPoint( path, CGPointMake( x1, y0),
                              CGPointMake( x1, y0 + radius),
                              radius);

   CGPathAddLineToPoint( path, CGPointMake( x1, y1 - radius));
   CGPathAddArcToPoint( path, CGPointMake( x1, y1),
                              CGPointMake( x1 - radius, y1),
                              radius);

   CGPathAddLineToPoint( path, CGPointMake( x0 + radius, y1));
   CGPathAddArcToPoint( path, CGPointMake( x0, y1),
                              CGPointMake( x0, y1 - radius),
                              radius);

   CGPathAddLineToPoint( path, CGPointMake( x0, y0 + radius));
   CGPathAddArcToPoint( path, CGPointMake( x0, y0),
                              CGPointMake( x0 + radius, y0),
                              radius);

   CGPathCloseSubpath( path);
   return( path);
}


//
// A disc with a concentric hole. A rotation of 0.0 is a full circle, so
// both subpaths are complete rings.
//
static CGPath   *discWithHolePath( CGPoint center, CGFloat radius, CGFloat holeRadius)
{
   CGPath   *path;

   path = CGPathCreate( NULL);

   CGPathMoveToPoint( path, CGPointMake( center.x + radius, center.y));
   CGPathAddArcWithCenter( path, center, radius, CARadiansToAngle( 0.0f), 0.0f);
   CGPathCloseSubpath( path);
   CGPathSetSubpathFillStyle( path, CGPathFillStyleSolid);

   CGPathMoveToPoint( path, CGPointMake( center.x + holeRadius, center.y));
   CGPathAddArcWithCenter( path, center, holeRadius, CARadiansToAngle( 0.0f), 0.0f);
   CGPathCloseSubpath( path);
   CGPathSetSubpathFillStyle( path, CGPathFillStyleHole);

   return( path);
}


//
// Prints what the demo geometry actually is, so the drawing can be checked
// against numbers instead of just eyeballing it.
//
static void   report( void)
{
   CGPath   *disc;
   CGPath   *rect;
   CGPoint  hit;
   CGPoint  miss;
   CGRect   bbox;
   CGPoint  center;

   rect = roundedRectPath( CGRectMake( 0.0f, 0.0f, 100.0f, 60.0f), 15.0f);
   bbox = CGPathGetBounds( rect);

   mulle_fprintf( stderr, "rounded rect bounds: (%.2f,%.2f) %.2fx%.2f\n",
                  bbox.origin.x, bbox.origin.y, bbox.size.width, bbox.size.height);
   mulle_fprintf( stderr, "rounded rect length: %.2f (plain rect: %.2f)\n",
                  CGPathGetLength( rect),
                  2.0f * 100.0f + 2.0f * 60.0f);
   mulle_fprintf( stderr, "rounded rect area:   %.2f (plain rect: %.2f)\n",
                  CGPathCalculateArea( rect),
                  100.0f * 60.0f);

   // the stroke width is the full width, so 1.0 reaches 0.5 to either side
   hit  = CGPathNearestStrokePoint( rect, CGPointMake( 50.0f, 0.2f), 1.0f);
   miss = CGPathNearestStrokePoint( rect, CGPointMake( 50.0f, 2.0f), 1.0f);

   mulle_fprintf( stderr, "stroke hit at (50,0.2):  (%.2f,%.2f)\n", hit.x, hit.y);
   mulle_fprintf( stderr, "stroke at (50,2.0):       %s\n",
                  CGPointIsNull( miss) ? "no hit" : "hit");

   CGPathDestroy( rect);

   center = CGPointMake( 50.0f, 50.0f);
   disc   = discWithHolePath( center, 40.0f, 20.0f);

   mulle_fprintf( stderr, "disc length: %.2f (expected: %.2f)\n",
                  CGPathGetLength( disc),
                  2.0f * M_PI_f * 40.0f + 2.0f * M_PI_f * 20.0f);
   mulle_fprintf( stderr, "center in hole: %d ring: %d\n",
                  CGPathContainsFillPoint( disc, center),
                  CGPathContainsFillPoint( disc, CGPointMake( 80.0f, 50.0f)));

   CGPathDestroy( disc);
}


static BOOL   drawStuff( CGGraphicsLayer *layer, CGContext *context)
{
   CGRect               bbox;
   CGRect               canvas;
   CGRect               rect;
   CGRect               rects[ 1][ 2];
   CGAffineTransform    xform;
   NSUInteger           i;
   CGPath               *path;
   CGPath               *zoomedPath;

   canvas = [layer canvas];

   // left and right half of the canvas
   rects[ 0][ 0] = CGRectMake( canvas.origin.x, canvas.origin.y,
                               canvas.size.width / 2.0f, canvas.size.height);
   rects[ 0][ 1] = CGRectMake( canvas.origin.x + canvas.size.width / 2.0f, canvas.origin.y,
                               canvas.size.width / 2.0f, canvas.size.height);

   for( i = 0; i < 2; i++)
   {
      rect = CGRectInset( rects[ 0][ i], 8.0f, 8.0f);

      if( i == 0)
         path = roundedRectPath( CGRectMake( 0.0f, 0.0f, 100.0f, 60.0f), 15.0f);
      else
         path = discWithHolePath( CGPointMake( 50.0f, 50.0f), 40.0f, 20.0f);

      bbox = CGPathGetBounds( path);
      xform = CGAffineTransformMakeWithContentMode( CGContentModeScaleAspectFit,
                                                    bbox,
                                                    0.0,
                                                    rect,
                                                    0.0);
      zoomedPath = CGPathByApplyingTransform( path, xform, NULL);

      CGContextBeginPath( context);
      addCGPath( CGContextGetNVGContext( context), zoomedPath);
      CGContextFillColor( context, CGColorBySettingAlpha( CGColorMakeWithHSB( i ? 0.55 : 0.08, 0.8, 1.0), 0.6f));
      CGContextFill( context);

      CGContextStrokeColor( context, CGColorMakePapaya());
      CGContextStrokeWidth( context, 2.0f);
      CGContextStroke( context);

      CGPathDestroy( zoomedPath);
      CGPathDestroy( path);
   }

   return( YES);
}


int   main( int argc, char *argv[])
{
   UIApplication   *app;
   NSUInteger      styleMask;
   UIWindow        *window;

   report();

   app       = [UIApplication sharedInstance];

   styleMask = UIWindowStyleMaskDefault;
   styleMask = UIWindowStyleMaskBySetting( styleMask, UIWindowStyleRetained, NO);
   window    = [UIWindow windowWithFrame:CGRectMake( 0, 0, 640, 400)
                         titleUTF8String:"Rounded Rect"
                               styleMask:styleMask];

   [window setDrawCallback:(CGGraphicsLayerDrawCallback_t *) drawStuff];
   [window setBackgroundColor:CGColorMakeWhite()];

   [app addWindow:window];

   return( [app runApp]);
}
