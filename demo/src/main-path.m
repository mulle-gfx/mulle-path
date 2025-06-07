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


static CGPath   *examplePath3( BOOL close) // box with no  hole
{
   CGPath *path;

   path = CGPathCreate( NULL);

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


static CGPath   *examplePath5( BOOL close) // Self-intersecting pentagram with explicit winding
{
   CGPath *path;
   float cx = 1.5f, cy = 1.5f;  // center - same as examplePath1
   float outer_radius = 1.0f;   // matches examplePath1's top point distance

   // For a pentagram, the inner pentagon has radius ≈ outer_radius * 0.38
   float inner_circle_radius = outer_radius * 0.38f;  // Inscribed in central pentagon

   // Calculate the 5 outer points of the star
   CGPoint outer_points[5];

   for(int i = 0; i < 5; i++) {
      float angle = -M_PI/2 + i * 2*M_PI/5; // Start at top, go clockwise
      outer_points[i] = CGPointMake(cx + outer_radius * cosf(angle),
                                   cy + outer_radius * sinf(angle));
   }

   path = CGPathCreate(NULL);

   // Draw the pentagram by connecting every second outer point
   CGPathMoveToPoint(path, outer_points[0]);   // top point (1.5, 2.5)
   CGPathAddLineToPoint(path, outer_points[2]); // bottom left
   CGPathAddLineToPoint(path, outer_points[4]); // bottom right
   CGPathAddLineToPoint(path, outer_points[1]); // upper left
   CGPathAddLineToPoint(path, outer_points[3]); // upper right

   if(close)
      CGPathCloseSubpath(path);

   // Make the star solid (CCW winding)
   CGPathSetSubpathWinding(path, CGPathWindingCCW);

   // Add inscribed circle in the central pentagon
   CGPathMoveToPoint(path, CGPointMake(cx + inner_circle_radius, cy));
   CGPathAddArcWithCenter(path,
                         CGPointMake(cx, cy),    // center
                         inner_circle_radius,    // properly sized for central pentagon
                         CARadiansToAngle(0.0f), // start angle
                         -1.0);                  // full circle CCW
   CGPathCloseSubpath(path);

   // Try to make the center circle a hole (CW winding)
   CGPathSetSubpathWinding(path, CGPathWindingCW);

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

     canvas        = [layer canvas];
     mouseLocation = [context mouseLocation];

     switch( ([context numberOfFrames] >> 8) % 6)  // Changed from 5 to 6
     {
     default : path = examplePath5( YES); break;  // New default
     case 1  : path = examplePath1( YES); break;
     case 2  : path = examplePath3( YES); break;
     case 3  : path = examplePath2( YES); break;
     case 4  : path = examplePath4( YES); break;
     case 5  : path = examplePath0( YES); break;
     }

     path = examplePath5( YES);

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
     fillColor = CGColorBySettingAlpha( fillColor, 0.5f);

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
