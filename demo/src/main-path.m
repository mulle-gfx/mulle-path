#define _GNU_SOURCE

#import <MulleUI/MulleUI.h>




static CGPath   *examplePath0( BOOL close)
{
   CGPath   *path;

   path = CGPathCreate( NULL);

   CGPathMoveToPoint( path,   CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 1.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 1.0f, 1.0f));
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 1.0f));
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 3.0f));
   if( close)
      CGPathCloseSubpath( path);

   return( path);
}


static CGPath   *examplePath1( BOOL close) // 5-pointed star - FIX WINDING
{
   CGPath *path;

   path = CGPathCreate( NULL);

   // 5-pointed star - make it counter-clockwise
   CGPathMoveToPoint( path, CGPointMake( 1.5f, 2.5f));   // top point
   CGPathAddLineToPoint( path, CGPointMake( 1.22f, 1.78f)); // inner left
   CGPathAddLineToPoint( path, CGPointMake( 0.5f, 1.85f));  // left point
   CGPathAddLineToPoint( path, CGPointMake( 1.07f, 1.43f)); // inner point
   CGPathAddLineToPoint( path, CGPointMake( 0.88f, 0.65f)); // bottom left
   CGPathAddLineToPoint( path, CGPointMake( 1.5f, 1.1f));   // inner point
   CGPathAddLineToPoint( path, CGPointMake( 2.12f, 0.65f)); // bottom right
   CGPathAddLineToPoint( path, CGPointMake( 1.93f, 1.43f)); // inner point
   CGPathAddLineToPoint( path, CGPointMake( 2.5f, 1.85f));  // right point
   CGPathAddLineToPoint( path, CGPointMake( 1.78f, 1.78f)); // inner right

   if( close)
      CGPathCloseSubpath( path);

   return( path);
}


static CGPath   *examplePath2( BOOL close) // box with square hole - FIX INNER WINDING
{
   CGPath *path;

   path = CGPathCreate( NULL);

   // Outer box (counter-clockwise) ✓
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 3.0f, 0.0f));   // right
   CGPathAddLineToPoint( path, CGPointMake( 3.0f, 3.0f));   // up
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 3.0f));   // left
   CGPathCloseSubpath( path);
   CGPathSetSubpathWinding( path, CGPathWindingCCW);

//   CGPathWinding( path, CGPathWindingCW);
   CGPathMoveToPoint( path, CGPointMake( 1.0f, 1.0f));
   CGPathAddLineToPoint( path, CGPointMake( 1.0f, 2.0f));   // up
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 2.0f));   // right
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 1.0f));   // down
   CGPathCloseSubpath( path);
   CGPathSetSubpathWinding( path, CGPathWindingCW);

   return( path);
}


static CGPath   *examplePath3( BOOL close) // box with square hole - FIX INNER WINDING
{
   CGPath *path;

   path = CGPathCreate( NULL);

   // Outer box (counter-clockwise) ✓
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 3.0f, 0.0f));   // right
   CGPathAddLineToPoint( path, CGPointMake( 3.0f, 3.0f));   // up
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 3.0f));   // left
   CGPathCloseSubpath( path);

   CGPathMoveToPoint( path, CGPointMake( 1.0f, 1.0f));
   CGPathAddLineToPoint( path, CGPointMake( 1.0f, 2.0f));   // up
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 2.0f));   // right
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 1.0f));   // down
   CGPathCloseSubpath( path);

   return( path);
}


static CGPath   *examplePath4( BOOL close) // mixed curves - FIX WINDING
{
   CGPath *path;

   path = CGPathCreate( NULL);

   // Make the overall shape counter-clockwise
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 1.5f));

   // Go counter-clockwise around the shape
   CGPathAddCurveToPoint( path,
                         CGPointMake( 1.0f, 0.0f),       // control point 1
                         CGPointMake( 2.5f, 0.0f),       // control point 2
                         CGPointMake( 3.0f, 1.0f));      // end point

   CGPathAddQuadToPoint( path,
                        CGPointMake( 2.8f, 1.5f),        // control point
                        CGPointMake( 2.0f, 2.0f));       // end point

   CGPathAddCurveToPoint( path,
                         CGPointMake( 1.7f, 2.8f),       // control point 1
                         CGPointMake( 1.3f, 0.2f),       // control point 2
                         CGPointMake( 1.0f, 1.0f));      // end point

   CGPathAddQuadToPoint( path,
                         CGPointMake( 0.5f, 2.5f),        // control point
                         CGPointMake( 0.0f, 1.5f));       // back to start

   if( close)
      CGPathCloseSubpath( path);

   return( path);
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

     canvas        = [layer canvas];
     mouseLocation = [context mouseLocation];

     switch( ([context numberOfFrames] >> 8) % 5)
     {
     default : path = examplePath4( YES); break;
     case 1  : path = examplePath3( YES); break;
     case 2  : path = examplePath2( YES); break;
     case 3  : path = examplePath1( YES); break;
     case 4  : path = examplePath0( YES); break;
     }

     bbox       = CGPathGetBounds( path);

     // Scale to fit with 90% of canvas size
     targetRect = CGRectInset( canvas, canvas.size.width * 0.05, canvas.size.height * 0.05);
     xform      = CGAffineTransformMakeWithContentMode( CGContentModeScaleAspectFit,
                                                        bbox,
                                                        0.0,  // sourceRotation
                                                        targetRect,
                                                        0.0); // destinationRotation

     zoomedPath = CGPathByApplyingTransform( path, xform, NULL);
     zoomedBbox = CGPathGetBounds( zoomedPath);

     // Apply to your drawing context
     CGContextStrokeRectWithColor( context, zoomedBbox, 0.5f, CGColorMakeRed());


     // use different stroke color if mouse is over it
     strokePoint = CGPathNearestStrokePoint( zoomedPath, mouseLocation, 6.0f);
     if( CGPointIsNull( strokePoint))
        strokeColor = CGColorMakeIndigo();
     else
        strokeColor = CGColorMakeMagenta();

     // use different fill color if mouse is over it
     if( CGPathContainsFillPoint( zoomedPath, mouseLocation))
        fillColor = CGColorMakePapaya();
     else
        fillColor = CGColorMakeChartreuse();

     CGContextBeginPath( context);
     CGContextAddCGPath( context, zoomedPath);
     CGContextFillColor( context, fillColor);
     CGContextFill( context);

     CGContextStrokeColor( context, strokeColor);
     CGContextStrokeWidth( context, 6.0f);
     CGContextStroke( context);

     length       = CGPathComputeLength( path);
     zoomedLength = CGPathComputeLength( zoomedPath);
     CGContextFontSize( context, 18.0f);
     CGContextTextColor( context, CGColorMakeBlack());
     CGContextTextBackgroundColor( context, CGColorMakeWhite());
     CGContextFormatInRect( context, CGRectInset( canvas, 2.0f, 2.0f),
                                     CGContentModeTopLeft,
                                     0,
                                     "%g -> %g",
                                     length, zoomedLength);;

     // draw circle gliding along path
     fraction = ([context numberOfFrames] & 0xFF) / (float) 0xFF;

     center = CGPathGetPointAtFraction( zoomedPath, fraction);
     CGContextBeginPath( context);
     CGContextCircle( context, CACircleMakeWithCenterAndRadius( center, 7.0f));
     CGContextFillColor( context, CGColorMakeRed());
     CGContextFill( context);

     CGPathDestroy( zoomedPath);
     CGPathDestroy( path);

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
     styleMask = UIWindowStyleMaskBySetting( styleMask, UIWindowStyleMousePolling, YES);

     window    = [UIWindow windowWithFrame:CGRectMake( 0, 0, 640, 400)
                           titleUTF8String:"Demo"
                                 styleMask:styleMask];

     [window setDrawCallback:(CGGraphicsLayerDrawCallback_t *) drawStuff];
     [window setBackgroundColor:CGColorMakeWhite()];
     [window setFrameRateHz:60.0];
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
