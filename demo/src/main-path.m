#define _GNU_SOURCE

#import <MulleUI/MulleUI.h>


static float   _CGPathDistanceToLineSegment( CGPoint point, CGPoint start, CGPoint end, CGPoint *closest_point)
{
   float   dx;
   float   dy;
   float   length_sq;
   float   t;

   dx        = end.x - start.x;
   dy        = end.y - start.y;
   length_sq = dx * dx + dy * dy;

   if( length_sq == 0.0f)
   {
      *closest_point = start;
      dx = point.x - start.x;
      dy = point.y - start.y;
      return( sqrtf( dx * dx + dy * dy));
   }

   t = ((point.x - start.x) * dx + (point.y - start.y) * dy) / length_sq;
   t = fmaxf( 0.0f, fminf( 1.0f, t));

   closest_point->x = start.x + t * dx;
   closest_point->y = start.y + t * dy;

   dx = point.x - closest_point->x;
   dy = point.y - closest_point->y;

   return( sqrtf( dx * dx + dy * dy));
}


static float   _CGPathDistanceToArc( CGPoint point, CGPoint center, float radius, float startAngle, float endAngle, float direction, CGPoint *closest_point)
{
   float   angle;
   float   distance_to_center;
   float   dx;
   float   dy;
   float   normalized_angle;
   CGPoint point_on_arc;

   dx                = point.x - center.x;
   dy                = point.y - center.y;
   distance_to_center = sqrtf( dx * dx + dy * dy);

   // Get angle from center to point
   angle = atan2f( dy, dx);

   // Normalize angles to 0-2π range
   while( startAngle < 0.0f)
      startAngle += CA_2xPI;
   while( endAngle < 0.0f)
      endAngle += CA_2xPI;
   while( angle < 0.0f)
      angle += CA_2xPI;

   normalized_angle = angle;

   // Check if angle is within arc range
   if( direction == NVG_CW)
   {
      if( startAngle > endAngle)
      {
         if( normalized_angle >= startAngle || normalized_angle <= endAngle)
         {
            // Point angle is within arc, closest point is on circumference
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
      else
      {
         if( normalized_angle >= startAngle && normalized_angle <= endAngle)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
   }
   else // CCW
   {
      if( endAngle > startAngle)
      {
         if( normalized_angle >= startAngle && normalized_angle <= endAngle)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
      else
      {
         if( normalized_angle >= startAngle || normalized_angle <= endAngle)
         {
            closest_point->x = center.x + radius * cosf( normalized_angle);
            closest_point->y = center.y + radius * sinf( normalized_angle);
            return( fabsf( distance_to_center - radius));
         }
      }
   }

   // Point is outside arc range, check distance to endpoints
   point_on_arc.x = center.x + radius * cosf( startAngle);
   point_on_arc.y = center.y + radius * sinf( startAngle);
   dx             = point.x - point_on_arc.x;
   dy             = point.y - point_on_arc.y;
   float dist_to_start = sqrtf( dx * dx + dy * dy);

   CGPoint end_point;
   end_point.x = center.x + radius * cosf( endAngle);
   end_point.y = center.y + radius * sinf( endAngle);
   dx          = point.x - end_point.x;
   dy          = point.y - end_point.y;
   float dist_to_end = sqrtf( dx * dx + dy * dy);

   if( dist_to_start < dist_to_end)
   {
      *closest_point = point_on_arc;
      return( dist_to_start);
   }
   else
   {
      *closest_point = end_point;
      return( dist_to_end);
   }
}


static float   _CGPathDistanceToBezier( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, CGPoint *closest_point)
{
   float   distance;
   float   min_distance;
   int     i;
   CGPoint sample_point;
   float   t;

   min_distance   = INFINITY;
   *closest_point = p0;

   // Sample the curve at multiple points
   for( i = 0; i <= 20; i++)
   {
      t = (float) i / 20.0f;

      // Cubic Bezier formula: (1-t)³P₀ + 3(1-t)²tP₁ + 3(1-t)t²P₂ + t³P₃
      float one_minus_t = 1.0f - t;
      float one_minus_t_sq = one_minus_t * one_minus_t;
      float one_minus_t_cu = one_minus_t_sq * one_minus_t;
      float t_sq = t * t;
      float t_cu = t_sq * t;

      sample_point.x = one_minus_t_cu * p0.x +
                       3.0f * one_minus_t_sq * t * p1.x +
                       3.0f * one_minus_t * t_sq * p2.x +
                       t_cu * p3.x;

      sample_point.y = one_minus_t_cu * p0.y +
                       3.0f * one_minus_t_sq * t * p1.y +
                       3.0f * one_minus_t * t_sq * p2.y +
                       t_cu * p3.y;

      float dx = point.x - sample_point.x;
      float dy = point.y - sample_point.y;
      distance = sqrtf( dx * dx + dy * dy);

      if( distance < min_distance)
      {
         min_distance   = distance;
         *closest_point = sample_point;
      }
   }

   return( min_distance);
}


static float   _CGPathDistanceToQuad( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint *closest_point)
{
   float   distance;
   float   min_distance;
   int     i;
   CGPoint sample_point;
   float   t;

   min_distance   = INFINITY;
   *closest_point = p0;

   // Sample the curve at multiple points
   for( i = 0; i <= 15; i++)
   {
      t = (float) i / 15.0f;

      // Quadratic Bezier formula: (1-t)²P₀ + 2(1-t)tP₁ + t²P₂
      float one_minus_t = 1.0f - t;
      float one_minus_t_sq = one_minus_t * one_minus_t;
      float t_sq = t * t;

      sample_point.x = one_minus_t_sq * p0.x +
                       2.0f * one_minus_t * t * p1.x +
                       t_sq * p2.x;

      sample_point.y = one_minus_t_sq * p0.y +
                       2.0f * one_minus_t * t * p1.y +
                       t_sq * p2.y;

      float dx = point.x - sample_point.x;
      float dy = point.y - sample_point.y;
      distance = sqrtf( dx * dx + dy * dy);

      if( distance < min_distance)
      {
         min_distance   = distance;
         *closest_point = sample_point;
      }
   }

   return( min_distance);
}


CGPoint   CGPathHitTest( CGPathRef path, CGPoint point, CGFloat radiusFuzz)
{
   CGPoint      candidate_point;
   CGPoint      closest_point;
   CGPoint      current_point;
   float        distance;
   float       *f;
   float        min_distance;
   unsigned int n;
   CGPoint      previous_point;
   float       *sentinel;
   CGPoint      subpath_start;

   if( ! path)
      return( CGPointNull);

   closest_point  = CGPointMake( 0.0f, 0.0f);
   current_point  = CGPointMake( 0.0f, 0.0f);
   min_distance   = INFINITY;
   n              = _mulle_floatarray_get_count( &path->_floats);
   f              = _mulle_floatarray_get_floats( &path->_floats);
   previous_point = CGPointMake( 0.0f, 0.0f);
   sentinel       = &f[n];
   subpath_start  = CGPointMake( 0.0f, 0.0f);

   while( f < sentinel)
   {
      switch( (int) *f++)
      {
      case CGPathMoveCommand:
         current_point.x = *f++;
         current_point.y = *f++;
         previous_point  = current_point;
         subpath_start   = current_point;
         break;

      case CGPathLineCommand:
         previous_point = current_point;
         current_point.x = *f++;
         current_point.y = *f++;

         distance = _CGPathDistanceToLineSegment( point, previous_point, current_point, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }
         break;

      case CGPathBezierCommand:
      {
         CGPoint   cp1;
         CGPoint   cp2;
         CGPoint   end_point;

         previous_point = current_point;
         cp1.x = *f++;
         cp1.y = *f++;
         cp2.x = *f++;
         cp2.y = *f++;
         end_point.x = *f++;
         end_point.y = *f++;

         distance = _CGPathDistanceToBezier( point, previous_point, cp1, cp2, end_point, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }

         current_point = end_point;
         break;
      }

      case CGPathQuadCommand:
      {
         CGPoint   cp;
         CGPoint   end_point;

         previous_point = current_point;
         cp.x = *f++;
         cp.y = *f++;
         end_point.x = *f++;
         end_point.y = *f++;

         distance = _CGPathDistanceToQuad( point, previous_point, cp, end_point, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }

         current_point = end_point;
         break;
      }

      case CGPathArcCommand:
      {
         float     a0;
         float     a1;
         CGPoint   center;
         float     dir;
         float     radius;

         center.x = *f++;
         center.y = *f++;
         radius   = *f++;
         a0       = *f++;
         a1       = *f++;
         dir      = *f++;

         distance = _CGPathDistanceToArc( point, center, radius, a0, a1, dir, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }

         // Update current point to end of arc
         current_point.x = center.x + radius * cosf( a1);
         current_point.y = center.y + radius * sinf( a1);
         break;
      }

      case CGPathWindingCommand:
         (void) *f++;
         break;

      case CGPathCloseSubpathCommand:
         distance = _CGPathDistanceToLineSegment( point, current_point, subpath_start, &candidate_point);
         if( distance < min_distance)
         {
            min_distance  = distance;
            closest_point = candidate_point;
         }
         current_point = subpath_start;
         break;
      }
   }

   if( min_distance <= radiusFuzz)
      return( closest_point);
   else
      return( CGPointNull);
}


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

   // Inner hole (clockwise - CORRECTED)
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

     canvas = [layer canvas];

     path = examplePath4( YES);
     bbox = CGPathGetBounds( path);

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

     CGContextBeginPath( context);
     CGContextAddCGPath( context, zoomedPath);
     CGContextFillColor( context, CGColorMakeChartreuse());
     CGContextFill( context);

     CGContextStrokeColor( context, CGColorMakeIndigo());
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
     CGPathDestroy( zoomedPath);
     CGPathDestroy( path);

     return( YES);
}


int   main( int argc, char *argv[])
{
     UIApplication   *app;
     UIWindow        *window;
     CGSize          imageSize;

     app    = [UIApplication sharedInstance];

     window = [UIWindow windowWithFrame:CGRectMake( 0, 0, 640, 400)];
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
