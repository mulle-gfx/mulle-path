#define _GNU_SOURCE

#import <MulleUI/MulleUI.h>

//#define DEBUG_NORMAL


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


static CGPath   *examplePath1( BOOL close) // 5-pointed star - same geometry as examplePath5
{
   CGPath *path;
   float cx = 1.5f, cy = 1.5f;  // center - same as examplePath5
   float outer_radius = 1.0f;   // same as examplePath5
   float inner_radius = 0.4f;   // inner points for traditional star

   // Calculate the 5 outer points (same as examplePath5)
   CGPoint outer_points[5];
   CGPoint inner_points[5];

   for(int i = 0; i < 5; i++) {
      float angle = -M_PI/2 + i * 2*M_PI/5; // Start at top, same as examplePath5
      outer_points[i] = CGPointMake(cx + outer_radius * cosf(angle),
                                   cy + outer_radius * sinf(angle));

      float inner_angle = angle + M_PI/5; // Offset for inner points
      inner_points[i] = CGPointMake(cx + inner_radius * cosf(inner_angle),
                                   cy + inner_radius * sinf(inner_angle));
   }

   path = CGPathCreate(NULL);

   // Draw traditional star: outer → inner → outer → inner...
   CGPathMoveToPoint(path, outer_points[0]);    // top point
   CGPathAddLineToPoint(path, inner_points[0]); // inner right
   CGPathAddLineToPoint(path, outer_points[1]); // upper left
   CGPathAddLineToPoint(path, inner_points[1]); // inner point
   CGPathAddLineToPoint(path, outer_points[2]); // bottom left
   CGPathAddLineToPoint(path, inner_points[2]); // inner point
   CGPathAddLineToPoint(path, outer_points[3]); // bottom right
   CGPathAddLineToPoint(path, inner_points[3]); // inner point
   CGPathAddLineToPoint(path, outer_points[4]); // upper right
   CGPathAddLineToPoint(path, inner_points[4]); // inner left

   if(close)
      CGPathCloseSubpath(path);

   return(path);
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
   CGPathSetSubpathFillStyle( path, CGPathFillStyleSolid);

   CGPathMoveToPoint( path, CGPointMake( 1.0f, 1.0f));
   CGPathAddLineToPoint( path, CGPointMake( 1.0f, 2.0f));   // up
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 2.0f));   // right
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 1.0f));   // down
   CGPathCloseSubpath( path);
   CGPathSetSubpathFillStyle( path, CGPathFillStyleHole);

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

   // Make the star solid
   CGPathSetSubpathFillStyle(path, CGPathFillStyleSolid);

   // Add inscribed circle in the central pentagon
   CGPathMoveToPoint(path, CGPointMake(cx + inner_circle_radius, cy));
   CGPathAddArcWithCenter(path,
                         CGPointMake(cx, cy),    // center
                         inner_circle_radius,    // properly sized for central pentagon
                         CARadiansToAngle(0.0f), // start angle
                         -1.0);                  // full circle
   CGPathCloseSubpath(path);

   // Try to make the center circle a hole
   CGPathSetSubpathFillStyle(path, CGPathFillStyleHole);

   return(path);
}


static CGPath   *examplePath6( BOOL close) // Circle with nested bezier hole, quad, rect hole, and filled quad
{
   CGPath *path;
   float cx = 1.5f, cy = 1.5f;  // center

   path = CGPathCreate(NULL);

   // 1. Outer circle (solid) - keep same size
   CGPathMoveToPoint(path, CGPointMake(cx + 1.2f, cy));
   CGPathAddArcWithCenter(path,
                         CGPointMake(cx, cy),    // center
                         1.2f,                   // radius
                         CARadiansToAngle(0.0f), // start angle
                         -1.0);                  // full circle
   CGPathCloseSubpath(path);
   CGPathSetSubpathFillStyle(path, CGPathFillStyleSolid);  // Solid

   // 2. Bezier curve hole (even larger, almost touching circle)
   CGPathMoveToPoint(path, CGPointMake(cx + 1.05f, cy));
   CGPathAddCurveToPoint(path,
                        CGPointMake(cx + 1.05f, cy - 0.7f),   // control 1 - up
                        CGPointMake(cx - 1.05f, cy - 0.7f),   // control 2 - up left
                        CGPointMake(cx - 1.05f, cy));          // end left
   CGPathAddCurveToPoint(path,
                        CGPointMake(cx - 1.05f, cy + 0.7f),   // control 1 - down
                        CGPointMake(cx + 1.05f, cy + 0.7f),   // control 2 - down right
                        CGPointMake(cx + 1.05f, cy));          // back to start
   CGPathCloseSubpath(path);
   CGPathSetSubpathFillStyle(path, CGPathFillStyleHole);   // Hole

   // 3. Quadratic curve inside (much larger - ~4x area)
   CGPathMoveToPoint(path, CGPointMake(cx + 0.7f, cy));
   CGPathAddQuadToPoint(path,
                       CGPointMake(cx, cy - 0.5f),          // control point up
                       CGPointMake(cx - 0.7f, cy));         // end left
   CGPathAddQuadToPoint(path,
                       CGPointMake(cx, cy + 0.5f),          // control point down
                       CGPointMake(cx + 0.7f, cy));         // back to start
   CGPathCloseSubpath(path);
   CGPathSetSubpathFillStyle(path, CGPathFillStyleSolid);  // Solid again
#ifndef DEBUG_NORMAL
   // 4. Rectangular hole (smaller, more space)
   CGPathMoveToPoint(path, CGPointMake(cx - 0.15f, cy - 0.12f));
   CGPathAddLineToPoint(path, CGPointMake(cx + 0.15f, cy - 0.12f));  // right
   CGPathAddLineToPoint(path, CGPointMake(cx + 0.15f, cy + 0.12f));  // down
   CGPathAddLineToPoint(path, CGPointMake(cx - 0.15f, cy + 0.12f));  // left
   CGPathCloseSubpath(path);
   CGPathSetSubpathFillStyle(path, CGPathFillStyleHole);   // Hole

   // 5. Small filled quad in the center (tiny)
   CGPathMoveToPoint(path, CGPointMake(cx + 0.08f, cy));
   CGPathAddQuadToPoint(path,
                       CGPointMake(cx, cy - 0.06f),         // control point up
                       CGPointMake(cx - 0.08f, cy));        // end left
   CGPathAddQuadToPoint(path,
                       CGPointMake(cx, cy + 0.06f),         // control point down
                       CGPointMake(cx + 0.08f, cy));        // back to start
   CGPathCloseSubpath(path);
   CGPathSetSubpathFillStyle(path, CGPathFillStyleSolid);  // Solid
#endif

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
     CAQuadratic         quadratic;

     canvas        = [layer canvas];
     mouseLocation = [context mouseLocation];
     quadratic     = CAQuadraticLinear;

#ifndef DEBUG_NORMAL
     index = ([context numberOfFrames] >> 8) % 7;
     switch( index)  // Changed from 6 to 7
     {
     case 0  : path = examplePath0( YES); break;  // stairs
     case 1  : path = examplePath4( YES); break;  // blanket
     case 2  : path = examplePath2( YES); break;  // squares
     case 3  : path = examplePath3( YES); break;  // squares + hole
     case 4  : path = examplePath1( YES); break;  // star
     case 5  : path = examplePath5( YES); break;  // star + hole
     case 6  : path = examplePath6( YES); quadratic = CAQuadraticMake( 0.0f, 0.7f, 0.96f, 1.0f); break;  // shapes in shapes
     }
#else
     path       = examplePath6( YES);
#endif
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

     length       = CGPathGetLength( path);
     zoomedLength = CGPathGetLength( zoomedPath);
     CGContextFontSize( context, 18.0f);
     CGContextTextColor( context, CGColorMakeBlack());
     CGContextTextBackgroundColor( context, CGColorMakeWhite());
     CGContextFormatInRect( context, CGRectInset( canvas, 2.0f, 2.0f),
                                     CGContentModeTopLeft,
                                     0,
                                     "%td: %g -> %g",
                                     index, length, zoomedLength);;

     // draw circle gliding along path with hair
     fraction = ([context numberOfFrames] & 0xFF) / (float) 0xFF;
     fraction = _CAQuadraticGetValue( quadratic, fraction);

     CAPose pointAndNormal = CGPathGetPoseAtFraction( zoomedPath, fraction);
     center = pointAndNormal.position;

     // Draw the circle
     CGContextBeginPath( context);
     CGContextCircle( context, CACircleMakeWithCenterAndRadius( center, 7.0f));
     CGContextFillColor( context, CGColorMakeRed());
     CGContextFill( context);

     // Draw the "hair" - a line pointing outward from the path
     float hairLength = 30.0f;
     CGPoint hairEnd = CGPointMake(center.x + pointAndNormal.normal.dx * hairLength,
                                   center.y + pointAndNormal.normal.dy * hairLength);

     CGContextBeginPath( context);
     CGContextMoveTo( context, center);
     CGContextLineTo( context, hairEnd);
     CGContextStrokeColor( context, CGColorMakeBlue());
     CGContextStrokeWidth( context, 2.0f);
     CGContextStroke( context);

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
     styleMask = UIWindowStyleMaskBySetting( styleMask, UIWindowStyleRetained, NO);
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
