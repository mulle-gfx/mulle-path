#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>

#include <math.h>

// Helper function to create a star path
static CGPath *createStarPath(CGPoint center, CGFloat radius)
{
   CGFloat   angle;
   int       i;
   CGPath    *path;
   CGPoint   points[10]; // 5 outer points + 5 inner points
   CGFloat   r;

   path = CGPathCreate(NULL);

   // Create a 5-pointed star with TRUE counterclockwise angle progression
   for(i = 0; i < 10; i++)
   {
      angle     = -(i * M_PI_f) / 5.0;  // NEGATIVE angle for CCW
      r         = (i % 2 == 0) ? radius : radius * 0.5;
      points[i] = CGPointMake(
         center.x + r * cos(angle - M_PI_f/2),
         center.y + r * sin(angle - M_PI_f/2)
      );
   }

   // Connect points in natural order (now truly CCW due to angle calculation)
   CGPathMoveToPoint(path, points[0]);
   for(i = 1; i < 10; i++)
   {
      CGPathAddLineToPoint(path, points[i]);
   }
   CGPathCloseSubpath(path);

#ifdef STAR_WITH_HOLE
   CGPathSetSubpathFillStyle(path, CGPathFillStyleHole);
#endif

   return path;
}

void test_star_interpolation(void)
{
   CGPath    *path;
   CAPose    pose;
   CGPoint   center;
   CGFloat   radius;
   float     x;
   CGPoint   points[10];
   int       i;
   CGFloat   angle;
   CGFloat   r;

#ifdef STAR_WITH_HOLE
   printf("=== Star Path Interpolation Test (HOLE) ===\n\n");
#else
   printf("=== Star Path Interpolation Test ===\n\n");
#endif

   center = CGPointMake(0.0f, 0.0f);
   radius = 100.0f;
   path = createStarPath(center, radius);

#ifdef STAR_WITH_HOLE
   printf("Star path: center=(%.1f,%.1f), outer radius=%.1f, inner radius=%.1f (HOLE)\n",
       center.x, center.y, radius, radius * 0.5f);
#else
   printf("Star path: center=(%.1f,%.1f), outer radius=%.1f, inner radius=%.1f\n",
       center.x, center.y, radius, radius * 0.5f);
#endif

   // Calculate and display the star points for reference
   printf("\nStar points (outer=O, inner=I):\n");
   for(i = 0; i < 10; i++)
   {
      angle     = (i * M_PI_f) / 5.0;
      r         = (i % 2 == 0) ? radius : radius * 0.5;
      points[i] = CGPointMake(
         center.x + r * cos(angle - M_PI_f/2),
         center.y + r * sin(angle - M_PI_f/2)
      );
      printf("Point %d (%c): (%.1f, %.1f)\n", i, (i % 2 == 0) ? 'O' : 'I', 
             points[i].x, points[i].y);
   }
   printf("\n");

   for(x = 0.0; x <= 1.0; x += 1.0f / 20.0f)
   {
      pose = CGPathGetPoseAtFraction(path, x);
      printf("t=%.2f: pos=(%.2f, %.2f), normal=(%.3f, %.3f)\n", 
             x, pose.position.x, pose.position.y, pose.normal.dx, pose.normal.dy);
   }

   printf("\nCorrect behavior to verify:\n");
#ifdef STAR_WITH_HOLE
   printf("- t=0.0: Should be at first point of rewound path (29.39, -40.45)\n");
#else
   printf("- t=0.0: Should be at first outer point (0, -100)\n");
#endif
   printf("- Path should alternate between outer and inner points\n");
#ifdef STAR_WITH_HOLE
   printf("- t=1.0: Should return to first point of rewound path (29.39, -40.45)\n");
#else
   printf("- t=1.0: Should return to first outer point (0, -100)\n");
#endif
   printf("- Normals are GEOMETRIC normals (perpendicular to path tangent)\n");

#ifdef STAR_WITH_HOLE
   printf("- For CW star traversal (HOLE): normals point to the LEFT of travel direction\n");
   printf("- Geometry has been REWOUND to CW direction for hole behavior\n");
   printf("- Normals are calculated from the rewound geometry (not flipped from original)\n");
   printf("\nExpected normal verification (HOLE - CW traversal from rewound geometry):\n");
   printf("- t=0.00: normal≈(0.144, -0.990) - from rewound geometry first segment\n");
   printf("- t=0.05: normal≈(0.144, -0.990) - same segment as t=0.00\n");
   printf("- t=0.10: normal≈(0.698, 0.716) - from rewound geometry second segment\n");
   printf("- t=0.15: normal≈(0.698, 0.716) - same segment as t=0.10\n");
   printf("- t=0.20: normal≈(0.986, -0.169) - from rewound geometry third segment\n");
   printf("- t=0.80: normal≈(-0.897, -0.443) - from rewound geometry ninth segment\n");
   printf("- t=0.90: normal≈(0.897, -0.443) - from close subpath segment\n");
   printf("- Normals are calculated from actual rewound path geometry\n");
#else
   printf("- For CCW star traversal: normals point to the RIGHT of travel direction\n");
   printf("- Normals are NOT radial (they don't point toward/away from center)\n");
   printf("- Normal direction is determined by local path geometry, not global star shape\n");
   printf("\nExpected normal verification:\n");
   printf("- t=0.00: normal≈(0.897, -0.443) - perpendicular to first segment\n");
   printf("- t=0.10: normal≈(0.897, -0.443) - same segment as t=0.00\n");
   printf("- t=0.15: normal≈(0.144, -0.990) - perpendicular to second segment\n");
#endif
   printf("- Normal changes occur at segment boundaries, not at star points\n");

   CGPathDestroy(path);
   printf("\n");
}

int main(int argc, char *argv[])
{
   test_star_interpolation();
   return 0;
}