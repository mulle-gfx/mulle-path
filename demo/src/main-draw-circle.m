#define _GNU_SOURCE

#import <MulleUI/MulleUI.h>


static void   debug_mvgAddCGPath( NVGcontext *vg, CGPath *path)
{
   unsigned int    n;
   float           *f;
   float           *sentinel;
   float           x, y;
   float           x1, y1;
   float           x2, y2;
   float           r;
   float           dir;
   float           a0, a1;
   int             cmd;
#ifndef NDEBUG
   int             prev;
   int             prevprev;

   cmd      = -1;
   prevprev = -1;
#endif
   CGPoint               center, end_point, current_point;
   CACircle              circle;
   CAAngle               start_angle, end_angle;
   CARotationDirection   rotation_dir;
   int                   nvg_dir;

   if( ! vg || ! path)
      return;

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wenum-compare"
#endif

   assert( CARotationDirectionCounterClockWise == NVG_CCW);
   assert( CARotationDirectionClockWise == NVG_CW);

   n        = _mulle_floatarray_get_count( &path->_floats);
   f        = _mulle_floatarray_get_floats( &path->_floats);
   sentinel = &f[ n];
   while( f < sentinel)
   {
#ifndef NDEBUG
      prevprev = prev;
      prev     = cmd;
#endif
      cmd  = (int) *f++;

      switch( cmd)
      {
      case CGPathMoveCommand:
         x = *f++;
         y = *f++;
         nvgMoveTo( vg, x, y);
         current_point = CGPointMake( x, y);
         break;

      case CGPathLineCommand:
         x = *f++;
         y = *f++;
         nvgLineTo( vg, x, y);
         current_point = CGPointMake( x, y);
         break;

      case CGPathBezierCommand:
         x1 = *f++;
         y1 = *f++;
         x2 = *f++;
         y2 = *f++;
         x  = *f++;
         y  = *f++;
         nvgBezierTo( vg, x1, y1, x2, y2, x, y);
         current_point = CGPointMake( x, y);
         break;

      case CGPathQuadCommand :
         x1 = *f++;
         y1 = *f++;
         x  = *f++;
         y  = *f++;
         nvgQuadTo( vg, x1, y1, x, y);
         current_point = CGPointMake( x, y);
         break;

      case CGPathCircleSegmentCommand:
         // Extract data
         x1     = *f++;
         y1     = *f++;
         x      = *f++;
         y      = *f++;

         mulle_fprintf( stderr, "=== CGPathCircleSegmentCommand DEBUG ===\n");
         mulle_fprintf( stderr, "Input - Center: (%.3f, %.3f), End: (%.3f, %.3f)\n", x1, y1, x, y);
         mulle_fprintf( stderr, "Current point: (%.3f, %.3f)\n", current_point.x, current_point.y);

         circle = CACircleMakeWithCenterAndPerimeter(CGPointMake(x1, y1), CGPointMake(x, y));
         mulle_fprintf( stderr, "Circle - Center: (%.3f, %.3f), Radius: %.3f\n", x1, y1, circle.radius);

         // Get angles using CACircle functions
         start_angle = CACircleAngleAtPoint( circle, current_point);
         end_angle   = CACircleAngleAtPoint( circle, CGPointMake(x, y)); // Fixed: was end_point

         mulle_fprintf( stderr, "Angles - Start: %.3f rad (%.1f°), End: %.3f rad (%.1f°)\n",
                                start_angle, start_angle * 180.0f / M_PI_f,
                                end_angle, end_angle * 180.0f / M_PI_f);

         // Use existing function to determine rotation direction
         rotation_dir = CAAngleGetRotationDirection(start_angle, end_angle);
         nvg_dir      = (rotation_dir == CARotationDirectionCounterClockWise) ? NVG_CCW : NVG_CW;

         mulle_fprintf( stderr, "Direction - CARotation: %s, NVG: %s\n",
                                (rotation_dir == CARotationDirectionCounterClockWise) ? "CCW" : "CW",
                                (nvg_dir == NVG_CCW) ? "NVG_CCW" : "NVG_CW");

         mulle_fprintf( stderr, "Calling nvgArc(vg, %.3f, %.3f, %.3f, %.3f, %.3f, %s)\n",
                                x1, y1, circle.radius, start_angle, end_angle,
                                (nvg_dir == NVG_CCW) ? "NVG_CCW" : "NVG_CW");
         mulle_fprintf( stderr, "==========================================\n\n");

         nvgArc(vg, x1, y1, circle.radius, start_angle, end_angle, nvg_dir);
         current_point = CGPointMake( x, y);
         break;


      case CGPathFillStyleCommand :
         x = *f++;
         if( x == CGPathFillStyleSolid)
            x = NVG_SOLID;
         else
            x = NVG_HOLE;
         nvgPathWinding( vg, (int) x);
         break;

      case CGPathCloseSubpathCommand:
         assert( prev != CGPathCloseSubpathCommand);
         assert( prevprev != CGPathCloseSubpathCommand);
         nvgClosePath( vg);
         break;
      }
   }
}

static inline void   debug_CGContextAddCGPath( CGContext *context, CGPathRef path)
{
   if( context)
      debug_mvgAddCGPath( CGContextGetNVGContext( context), path);
}

static CGPath   *circlePath( BOOL solid, BOOL clockwise) // Circle with nested bezier hole, quad, rect hole, and filled quad
{
   CGPath *path;
   float cx = 1.5f, cy = 1.5f;  // center

   path = CGPathCreate( NULL);

   // 1. Outer circle (solid) - keep same size
   CGPathMoveToPoint(path, CGPointMake(cx + 1.2f, cy));
   CGPathAddArcWithCenter( path,
                           CGPointMake(cx, cy),    // center
                           1.2f,                   // radius
                           CARadiansToAngle(0.0f), // start angle
                           clockwise ? +1.0 : -1.0);
   CGPathCloseSubpath( path);
   CGPathSetSubpathFillStyle( path, solid ? CGPathFillStyleSolid : CGPathFillStyleHole);  // Solid

   return(path);
}


static BOOL   drawStuff( CGGraphicsLayer *layer, CGContext *context)
{
     CGRect              canvas;
     CGRect              rect;
     CGRect              imageRect;
     CGRect              bbox;
     CGRect              zoomedBbox;
     CGRect              targetRect;
     CGAffineTransform   xform;
     CGPath              *path;
     CGPath              *zoomedPath;
     CGFloat             length;
     CGFloat             zoomedLength;
     CGFloat             fraction;
     CGPoint             center;
     CGPoint             strokePoint;
     CGColor             strokeColor;
     CGColor             fillColor;
     CGPoint             mouseLocation;
     NSUInteger          index;
     CGRect              rects[ 2][ 2];
     NSUInteger          i;
     NSUInteger          j;
     BOOL                clockwise;
     BOOL                solid;

     mulle_fprintf( stderr, ">>>>=== DRAWSTUFF %td ===<<<\n", [context numberOfFrames]);

     canvas        = [layer canvas];

     CGRectPartition2x2( CGRectInset( canvas, 4, 4), CGSizeMake( 4, 4), rects);
     for( i = 0; i < 2; i++)
     {
         clockwise = ! i;
         for( j = 0; j < 2; j++)
         {
            solid = ! j;
            rect  = rects[ i][ j];

            path       = circlePath( solid, clockwise);
            bbox       = CGPathGetBounds( path);

            targetRect = CGRectInset( rect, rect.size.width * 0.05, rect.size.height * 0.05);
            xform      = CGAffineTransformMakeWithContentMode( CGContentModeScaleAspectFit,
                                                              bbox,
                                                              0.0,  // sourceRotation
                                                              targetRect,
                                                              0.0); // destinationRotation

            zoomedPath = CGPathByApplyingTransform( path, xform, NULL);
            zoomedBbox = CGPathGetBounds( zoomedPath);

            // Apply to your drawing context
            CGContextStrokeRectWithColor( context, zoomedBbox, 0.5f, CGColorMakeRed());

            fillColor = CGColorMakeWithHSB( (i + j * 2) / 4.0, 1.0, 1.0);
            fillColor = CGColorBySettingAlpha( fillColor, 0.5f);

            CGContextBeginPath( context);
            debug_CGContextAddCGPath( context, zoomedPath);
            CGContextFillColor( context, fillColor);
            CGContextFill( context);

            strokeColor = CGColorMakePapaya();
            strokeColor = CGColorBySettingAlpha( strokeColor, 0.5f);

            CGContextStrokeColor( context, strokeColor);
            CGContextStrokeWidth( context, 6.0f);
            CGContextStroke( context);

            CGPathDestroy( zoomedPath);
            CGPathDestroy( path);
         }
      }
     mulle_fprintf( stderr, "\n\n\n\n");

     return( YES);
}


int   main( int argc, char *argv[])
{
     UIApplication   *app;
     UIWindow        *window;
     CGSize          imageSize;
     NSUInteger      styleMask;

     app       = [UIApplication sharedInstance];

     styleMask = UIWindowStyleMaskDefault;
     styleMask = UIWindowStyleMaskBySetting( styleMask, UIWindowStyleRetained, NO);
     window    = [UIWindow windowWithFrame:CGRectMake( 0, 0, 640, 400)
                           titleUTF8String:"Demo"
                                 styleMask:styleMask];

     [window setDrawCallback:(CGGraphicsLayerDrawCallback_t *) drawStuff];
     [window setBackgroundColor:CGColorMakeWhite()];

     [app addWindow:window];

     return( [app runApp]);
}


//
//                           ,╓≤æKª╨╙╙▓█D"╙╙╙*╨¥W▄╓,
//                      ╓▄ª╙└╧▓        █           ⁿ▓▓ª╦w
//                  ╓#╜^*█⌐   `╕       █           ╓▌    `╙%w
//               ╓ΦΓ      █    ╙⌐     ,█,,,Φ      ╓▌         ╙¥▄
//            ,▄▀ █▄       █µ,╓╝,╓≤╗≡≡ª╨╨╨¥≡∞╗w╓,ª█,  ,       ]▄▀V,
//          ,Φ└   ║"▀▄     ,▄▀╨"                 "╙¥▓▓       ▄▀  º▄¥,
//        ,#▌Φ▓▄╓  Φ `█Q▄M╙                           ╙¥▄ ,▄▀ ╙▄⌐`  `Φ
//       ▄▀   `V,"▀▀¼╓╩└                                 ╙¥▓╗ ,       ╙▄
//      Φ       `¥═▄▀                            ╒          ▀▄          ▓
//    .▓         ╓▓]V▄H       ▓                 ,Å            ▀,         ▀
//    █      ,-ª▓╛  `██▀½      "▄  ,╓╓╓╓;╓▄▄▄▄╗▄█,             ╙▄         ▀
//   █  `██▄   ▓. - Φ█═.~     ,≤█▄▀-      `   █└"▀▀▀▀▄╓╓╓╓       ▌    ██▄, █
//  ║⌐  " ▀   ▓╨⌐   }▀`      ,█  `           █      .█▀▄▄███▄     ▌  ` ▀    ▌
//  ▌        ▐M A   '┴      ▌                ▀        ╙█▌████▌    ╙▄        ║⌐
// ║⌐        █⌐'║▄ Γr2«    ║▀                 ▄▄▄      ╙▌▄███      █         ▌
// █]     ,▄▐H  ██████═ª  ╓` ▄█▀▀▀▀█▄        ████     ╓███` `╙╙║█  ▐H        █
// █ "% ,▄▀ ║░╠K█═╣███^   ╛╓█▀      ▐█         ,╓╓═ª╙└   █      ╙█▄▐▌▓######▌╫
// █║▄▄▄█▄▄▄║H:  "╙▀███▄╓▄,█▌╓▄,,▄∩  ██p$ΦΦ▀▀▀▀▀ΦΦΦR≡≥▄╓ ║▄       ╙j▌` ▄▀╙╗ `╫
// █"      ╙▐H-═M ▄███████¥█H "^╙    '█, ,«^``     `     ║▌        ▓ `       █
// ║        !█▄▄████≤═^`╓█ █▌╓▀╦▄▀█   ╙█⌐               ╓█▌        ▓ `       █
//  ▌      ,▄██╫██ ▄█═╜" █▌▐█╣Hj⌐ █    █▌╙¥w,           ██▄       ╓▌        ▐M
//  ╢"▄▄#▀▀╙╟█Ü███▀`▀█  ║██J█▄▌jH █    ██    ╙▀W▄;    ,██  `╙w,   █▄     ,╓ █
//   █╙     ▐███▌▀█w ▀█ ╠██████j▌║█▌   ▀██▄       `╙▓██▀w,     ╙╗█'`"▀█▀╙"`║`
//   ╙▌     Φ████████▄██ ███████████    ═██▀W▄,   ╓█▀└         ╓▀ "    ╙▄ ╓▀
//    ╙▄     ╙▀███╙█▄▐██▄,╙▀█████▄▀▄▀▄   ,█M╗ ▀▄██▀╙""*ⁿ═─≈-,,▄▌,        ▄▀
//     `▌╙µ,▄Φ▀x███▄██████████▀V███▀╙└ ,▄#▌████▀`"*«,      .█▀▄▀▄,      ▄╛
//       ▀Ö█  ;▓████████▄▄█▀▄╙W "V▄██▀▀│▄███▀└ ▀╦     "*═╥▄▀ ║,  ║▀▄  ,▓
//        ╙W▀ '█████╨▀▀█████████   "▀▀████└      ╙▄   ,▄▀'   `▀▀╣H ▐▀▄▀
//          ╙▄  ▀▀Γ╓▌  ▄▀ⁿ`╙▀███      ██▌         ╓█R▀▄A█        ▀▀▄▀
//            ╙W,Φ╙  ║█        ▄╙╙ª%≡╦██≤≤╗╗≡≡╜▀▀   ╣▌   █╕     ,▄▀
//              `▀▄M█┘        ║▀▌   ╫"    *Φ▄  █       Φ` ▀▌, ▄M╙
//                 "▀╦,       M ╙▌  ▀       `█W▐▌       wæQ▄▀╙
//                     ╙▀W╥,╓╣   ╙█║        ╫M  █    ,╓▄╝╙`
//                          ╙╙▀%▄▄▄▌,≤▄_▄≡,▐▓▓▄▄#ª▀"`
