#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>


//
// Interpolation is sampled by arc length, so expectations are computed
// analytically from the geometry rather than transcribed from a previous run.
// Comparisons use a tolerance, because trig residue and the segment-wise arc
// parametrization both introduce error that is geometrically irrelevant but
// would otherwise show up as golden noise (e.g. sinf( float_pi) * 3 is
// -2.6e-7, which prints as "-0.0" and flips with unrelated changes).
//
#define TOLERANCE   0.05f

static unsigned int   failures;


static CGPoint   position_at( CGPath *path, float fraction)
{
   return( _CGPathGetPoseAtFraction( path, fraction).position);
}


static void   expect_point( const char *label, CGPoint got, CGFloat x, CGFloat y)
{
   if( CGFloatEqualWithTolerance( got.x, x, TOLERANCE) &&
       CGFloatEqualWithTolerance( got.y, y, TOLERANCE))
   {
      mulle_printf( "%s: ok\n", label);
      return;
   }

   ++failures;
   mulle_printf( "%s: FAIL want (%.3f, %.3f) got (%.3f, %.3f) delta (%.3e, %.3e)\n",
                 label, x, y, got.x, got.y, got.x - x, got.y - y);
}


//
// Point on a circle at "rotation" turns clockwise from angle 0 (East).
// Angle 0 is East, positive rotation increases the angle towards +y (South).
//
static void   expect_arc_point( const char *label,
                                CGPoint got,
                                CGPoint center,
                                CGFloat radius,
                                CGFloat turns)
{
   CGFloat   radians = turns * CA_2xPI;

   expect_point( label,
                 got,
                 center.x + radius * cosf( radians),
                 center.y + radius * sinf( radians));
}


void   test_path_interpolation( void)
{
   CGPath   *path;
   CGPoint   origin = CGPointMake( 0.0f, 0.0f);

   mulle_printf( "=== CGPath Interpolation Tests ===\n\n");

   // Test 1: Simple line from (0,0) to (6,8), length 10
   mulle_printf( "Test 1: Line from (0,0) to (6,8)\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 6.0f, 8.0f));

   expect_point( "t=0.0", position_at( path, 0.0f), 0.0f, 0.0f);
   expect_point( "t=0.5", position_at( path, 0.5f), 3.0f, 4.0f);
   expect_point( "t=1.0", position_at( path, 1.0f), 6.0f, 8.0f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 2: Square path, 4 sides of length 4, total 16
   mulle_printf( "Test 2: Square path 4x4\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 4.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 4.0f, 4.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 4.0f));
   CGPathCloseSubpath( path);

   expect_point( "t=0.0",  position_at( path, 0.0f),  0.0f, 0.0f);
   expect_point( "t=0.25", position_at( path, 0.25f), 4.0f, 0.0f);
   expect_point( "t=0.5",  position_at( path, 0.5f),  4.0f, 4.0f);
   expect_point( "t=0.75", position_at( path, 0.75f), 0.0f, 4.0f);
   expect_point( "t=1.0",  position_at( path, 1.0f),  0.0f, 0.0f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 3: Quarter circle arc, radius 4, 0 -> +90 degrees
   mulle_printf( "Test 3: Quarter circle arc (radius=4, positive rotation)\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 4.0f, 0.0f));
   CGPathAddArcWithCenter( path, origin, 4.0f, CARadiansToAngle( 0.0f), 0.25f);

   expect_arc_point( "t=0.0", position_at( path, 0.0f), origin, 4.0f, 0.0f);
   expect_arc_point( "t=0.5", position_at( path, 0.5f), origin, 4.0f, 0.125f);
   expect_arc_point( "t=1.0", position_at( path, 1.0f), origin, 4.0f, 0.25f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 4: Semicircle arc, radius 3, 0 -> +180 degrees
   mulle_printf( "Test 4: Semicircle arc (radius=3, positive rotation)\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 3.0f, 0.0f));
   CGPathAddArcWithCenter( path, origin, 3.0f, CARadiansToAngle( 0.0f), 0.5f);

   expect_arc_point( "t=0.0",  position_at( path, 0.0f),  origin, 3.0f, 0.0f);
   expect_arc_point( "t=0.33", position_at( path, 0.33f), origin, 3.0f, 0.33f * 0.5f);
   expect_arc_point( "t=0.5",  position_at( path, 0.5f),  origin, 3.0f, 0.25f);
   expect_arc_point( "t=0.66", position_at( path, 0.66f), origin, 3.0f, 0.66f * 0.5f);
   expect_arc_point( "t=1.0",  position_at( path, 1.0f),  origin, 3.0f, 0.5f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 5: Quadratic with control on the line, degenerates to a straight
   //         segment (0,0) -> (4,0)
   mulle_printf( "Test 5: Straight quadratic curve\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddQuadToPoint( path, CGPointMake( 2.0f, 0.0f), CGPointMake( 4.0f, 0.0f));

   expect_point( "t=0.0", position_at( path, 0.0f), 0.0f, 0.0f);
   expect_point( "t=0.5", position_at( path, 0.5f), 2.0f, 0.0f);
   expect_point( "t=1.0", position_at( path, 1.0f), 4.0f, 0.0f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 6: Parabolic quadratic. Symmetric, so the arc-length midpoint is
   //         the parametric midpoint B(0.5) = (2, 1)
   mulle_printf( "Test 6: Parabolic quadratic curve\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddQuadToPoint( path, CGPointMake( 2.0f, 2.0f), CGPointMake( 4.0f, 0.0f));

   expect_point( "t=0.0", position_at( path, 0.0f), 0.0f, 0.0f);
   expect_point( "t=0.5", position_at( path, 0.5f), 2.0f, 1.0f);
   expect_point( "t=1.0", position_at( path, 1.0f), 4.0f, 0.0f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 7: Cubic with all control points on the line, degenerates to a
   //         straight segment (0,0) -> (6,0), so x = 6 * fraction
   mulle_printf( "Test 7: Straight bezier curve\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddCurveToPoint( path,
                          CGPointMake( 2.0f, 0.0f),
                          CGPointMake( 4.0f, 0.0f),
                          CGPointMake( 6.0f, 0.0f));

   expect_point( "t=0.0",  position_at( path, 0.0f),  0.0f,        0.0f);
   expect_point( "t=0.33", position_at( path, 0.33f), 6.0f * 0.33f, 0.0f);
   expect_point( "t=0.66", position_at( path, 0.66f), 6.0f * 0.66f, 0.0f);
   expect_point( "t=1.0",  position_at( path, 1.0f),  6.0f,        0.0f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 8: Mixed path (line + quad + arc). Only the endpoints have a closed
   //         form here, the interior samples depend on the quad's arc length
   //         which the implementation approximates.
   mulle_printf( "Test 8: Mixed path (line + quad + arc)\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 2.0f, 0.0f));
   CGPathAddQuadToPoint( path, CGPointMake( 3.0f, 1.0f), CGPointMake( 4.0f, 0.0f));
   CGPathAddArcWithCenter( path,
                           CGPointMake( 4.0f, 1.0f),
                           1.0f,
                           CARadiansToAngle( -M_PI / 2),
                           0.25f);

   expect_point( "t=0.0", position_at( path, 0.0f), 0.0f, 0.0f);
   expect_point( "t=1.0", position_at( path, 1.0f), 5.0f, 1.0f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 9: Quarter circle arc, radius 2, 0 -> +90 degrees
   mulle_printf( "Test 9: Quarter circle arc - isolated (radius=2, positive rotation)\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 2.0f, 0.0f));
   CGPathAddArcWithCenter( path, origin, 2.0f, CARadiansToAngle( 0.0f), 0.25f);

   expect_arc_point( "t=0.0", position_at( path, 0.0f), origin, 2.0f, 0.0f);
   expect_arc_point( "t=0.5", position_at( path, 0.5f), origin, 2.0f, 0.125f);
   expect_arc_point( "t=1.0", position_at( path, 1.0f), origin, 2.0f, 0.25f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 10: Half circle arc, radius 2, 0 -> +180 degrees
   mulle_printf( "Test 10: Half circle arc - isolated (radius=2)\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 2.0f, 0.0f));
   CGPathAddArcWithCenter( path, origin, 2.0f, CARadiansToAngle( 0.0f), 0.5f);

   expect_arc_point( "t=0.0",  position_at( path, 0.0f),  origin, 2.0f, 0.0f);
   expect_arc_point( "t=0.25", position_at( path, 0.25f), origin, 2.0f, 0.125f);
   expect_arc_point( "t=0.5",  position_at( path, 0.5f),  origin, 2.0f, 0.25f);
   expect_arc_point( "t=0.75", position_at( path, 0.75f), origin, 2.0f, 0.375f);
   expect_arc_point( "t=1.0",  position_at( path, 1.0f),  origin, 2.0f, 0.5f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 11: Three-quarter circle arc, radius 2, 0 -> +270 degrees
   mulle_printf( "Test 11: Three-quarter circle arc - isolated (radius=2)\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 2.0f, 0.0f));
   CGPathAddArcWithCenter( path, origin, 2.0f, CARadiansToAngle( 0.0f), 0.75f);

   expect_arc_point( "t=0.0",  position_at( path, 0.0f),  origin, 2.0f, 0.0f);
   expect_arc_point( "t=0.33", position_at( path, 0.33f), origin, 2.0f, 0.33f * 0.75f);
   expect_arc_point( "t=0.66", position_at( path, 0.66f), origin, 2.0f, 0.66f * 0.75f);
   expect_arc_point( "t=1.0",  position_at( path, 1.0f),  origin, 2.0f, 0.75f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   // Test 12: Counter-clockwise quarter arc, radius 2, 0 -> -90 degrees
   mulle_printf( "Test 12: Counter-clockwise quarter arc - isolated (radius=2)\n");
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 2.0f, 0.0f));
   CGPathAddArcWithCenter( path, origin, 2.0f, CARadiansToAngle( 0.0f), -0.25f);

   expect_arc_point( "t=0.0", position_at( path, 0.0f), origin, 2.0f,  0.0f);
   expect_arc_point( "t=0.5", position_at( path, 0.5f), origin, 2.0f, -0.125f);
   expect_arc_point( "t=1.0", position_at( path, 1.0f), origin, 2.0f, -0.25f);

   mulle_printf( "\n");
   CGPathDestroy( path);

   mulle_printf( "=== End Interpolation Tests: %u failures ===\n", failures);
}


int   main( int argc, char *argv[])
{
   test_path_interpolation();
   return( failures ? 1 : 0);
}
