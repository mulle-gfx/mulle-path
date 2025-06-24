//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


static void _addBezierBounds(CGRect *bbox, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3)
{
      // DEBUG: Print inputs for Test 10
      static int call_count = 0;
      call_count++;
      fprintf(stderr, "BEZIER_DEBUG %d: p0=(%.2f,%.2f) p1=(%.2f,%.2f) p2=(%.2f,%.2f) p3=(%.2f,%.2f)\n",
              call_count, p0.x, p0.y, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y);

      CGRect bbox_before = *bbox;

      // Always include endpoints
      *bbox = CGRectEnclosePoint(*bbox, p0);
      *bbox = CGRectEnclosePoint(*bbox, p3);

      // Find extrema by solving derivative = 0
      // For cubic Bezier: B'(t) = 3(1-t)²(P1-P0) + 6(1-t)t(P2-P1) + 3t²(P3-P2)
      // Rearranged: at² + bt + c = 0 where:
      // a = 3(P3 - 3P2 + 3P1 - P0)
      // b = 6(P2 - 2P1 + P0)
      // c = 3(P1 - P0)

      // Check X extrema
      float ax = 3.0f * (p3.x - 3.0f*p2.x + 3.0f*p1.x - p0.x);
      float bx = 6.0f * (p2.x - 2.0f*p1.x + p0.x);
      float cx = 3.0f * (p1.x - p0.x);

      if (fabsf(ax) > 1e-6f) { // quadratic case
          float discriminant = bx*bx - 4.0f*ax*cx;
          if (discriminant >= 0.0f) {
              float sqrt_disc = sqrtf(discriminant);
              float t1 = (-bx + sqrt_disc) / (2.0f * ax);
              float t2 = (-bx - sqrt_disc) / (2.0f * ax);

              if (t1 >= 0.0f && t1 <= 1.0f) {
                  float x = p0.x*(1-t1)*(1-t1)*(1-t1) + 3*p1.x*(1-t1)*(1-t1)*t1 + 3*p2.x*(1-t1)*t1*t1 + p3.x*t1*t1*t1;
                  float y = p0.y*(1-t1)*(1-t1)*(1-t1) + 3*p1.y*(1-t1)*(1-t1)*t1 + 3*p2.y*(1-t1)*t1*t1 + p3.y*t1*t1*t1;
                  *bbox = CGRectEnclosePoint(*bbox, CGPointMake(x, y));
              }
              if (t2 >= 0.0f && t2 <= 1.0f) {
                  float x = p0.x*(1-t2)*(1-t2)*(1-t2) + 3*p1.x*(1-t2)*(1-t2)*t2 + 3*p2.x*(1-t2)*t2*t2 + p3.x*t2*t2*t2;
                  float y = p0.y*(1-t2)*(1-t2)*(1-t2) + 3*p1.y*(1-t2)*(1-t2)*t2 + 3*p2.y*(1-t2)*t2*t2 + p3.y*t2*t2*t2;
                  *bbox = CGRectEnclosePoint(*bbox, CGPointMake(x, y));
              }
          }
      } else if (fabsf(bx) > 1e-6f) { // linear case
          float t = -cx / bx;
          if (t >= 0.0f && t <= 1.0f) {
              float x = p0.x*(1-t)*(1-t)*(1-t) + 3*p1.x*(1-t)*(1-t)*t + 3*p2.x*(1-t)*t*t + p3.x*t*t*t;
              float y = p0.y*(1-t)*(1-t)*(1-t) + 3*p1.y*(1-t)*(1-t)*t + 3*p2.y*(1-t)*t*t + p3.y*t*t*t;
              *bbox = CGRectEnclosePoint(*bbox, CGPointMake(x, y));
          }
      }

      // Check Y extrema (same logic for Y coordinates)
      float ay = 3.0f * (p3.y - 3.0f*p2.y + 3.0f*p1.y - p0.y);
      float by = 6.0f * (p2.y - 2.0f*p1.y + p0.y);
      float cy = 3.0f * (p1.y - p0.y);

      if (fabsf(ay) > 1e-6f) {
          float discriminant = by*by - 4.0f*ay*cy;
          if (discriminant >= 0.0f) {
              float sqrt_disc = sqrtf(discriminant);
              float t1 = (-by + sqrt_disc) / (2.0f * ay);
              float t2 = (-by - sqrt_disc) / (2.0f * ay);

              if (t1 >= 0.0f && t1 <= 1.0f) {
                  float x = p0.x*(1-t1)*(1-t1)*(1-t1) + 3*p1.x*(1-t1)*(1-t1)*t1 + 3*p2.x*(1-t1)*t1*t1 + p3.x*t1*t1*t1;
                  float y = p0.y*(1-t1)*(1-t1)*(1-t1) + 3*p1.y*(1-t1)*(1-t1)*t1 + 3*p2.y*(1-t1)*t1*t1 + p3.y*t1*t1*t1;
                  *bbox = CGRectEnclosePoint(*bbox, CGPointMake(x, y));
              }
              if (t2 >= 0.0f && t2 <= 1.0f) {
                  float x = p0.x*(1-t2)*(1-t2)*(1-t2) + 3*p1.x*(1-t2)*(1-t2)*t2 + 3*p2.x*(1-t2)*t2*t2 + p3.x*t2*t2*t2;
                  float y = p0.y*(1-t2)*(1-t2)*(1-t2) + 3*p1.y*(1-t2)*(1-t2)*t2 + 3*p2.y*(1-t2)*t2*t2 + p3.y*t2*t2*t2;
                  *bbox = CGRectEnclosePoint(*bbox, CGPointMake(x, y));
              }
          }
      } else if (fabsf(by) > 1e-6f) {
          float t = -cy / by;
          if (t >= 0.0f && t <= 1.0f) {
              float x = p0.x*(1-t)*(1-t)*(1-t) + 3*p1.x*(1-t)*(1-t)*t + 3*p2.x*(1-t)*t*t + p3.x*t*t*t;
              float y = p0.y*(1-t)*(1-t)*(1-t) + 3*p1.y*(1-t)*(1-t)*t + 3*p2.y*(1-t)*t*t + p3.y*t*t*t;
              *bbox = CGRectEnclosePoint(*bbox, CGPointMake(x, y));
          }
      }

      // DEBUG: Print what changed
      if (!CGRectEqualToRect(*bbox, bbox_before)) {
          fprintf(stderr, "BEZIER_DEBUG %d: bbox changed from (%.2f,%.2f,%.2f,%.2f) to (%.2f,%.2f,%.2f,%.2f)\n",
                  call_count, bbox_before.origin.x, bbox_before.origin.y, bbox_before.size.width, bbox_before.size.height,
                  bbox->origin.x, bbox->origin.y, bbox->size.width, bbox->size.height);
      }
}

static void _addQuadBounds(CGRect *bbox, CGPoint p0, CGPoint p1, CGPoint p2)
{
      // Always include endpoints
      *bbox = CGRectEnclosePoint(*bbox, p0);
      *bbox = CGRectEnclosePoint(*bbox, p2);

      // For quadratic Bezier: B'(t) = 2(1-t)(P1-P0) + 2t(P2-P1)
      // Setting to 0: t = (P0-P1)/(P0-2P1+P2)

      // Check X extrema
      float denomX = p0.x - 2.0f*p1.x + p2.x;
      if (fabsf(denomX) > 1e-6f) {
          float t = (p0.x - p1.x) / denomX;
          if (t >= 0.0f && t <= 1.0f) {
              float x = (1-t)*(1-t)*p0.x + 2*(1-t)*t*p1.x + t*t*p2.x;
              float y = (1-t)*(1-t)*p0.y + 2*(1-t)*t*p1.y + t*t*p2.y;
              *bbox = CGRectEnclosePoint(*bbox, CGPointMake(x, y));
          }
      }

      // Check Y extrema
      float denomY = p0.y - 2.0f*p1.y + p2.y;
      if (fabsf(denomY) > 1e-6f) {
          float t = (p0.y - p1.y) / denomY;
          if (t >= 0.0f && t <= 1.0f) {
              float x = (1-t)*(1-t)*p0.x + 2*(1-t)*t*p1.x + t*t*p2.x;
              float y = (1-t)*(1-t)*p0.y + 2*(1-t)*t*p1.y + t*t*p2.y;
              *bbox = CGRectEnclosePoint(*bbox, CGPointMake(x, y));
          }
      }
}

static void _addArcBounds(CGRect *bbox, CGPoint center, float radius, float a0, float a1, float dir)
{
    CGPoint     arc_end;
    CGPoint     arc_start;
    float       cardinal_angle;
    float       cardinals[4];
    int         crosses;
    CGPoint     extrema;
    int         i;

    // Always include endpoints
    arc_start.x = center.x + radius * cosf( a0);
    arc_start.y = center.y + radius * sinf( a0);
    arc_end.x   = center.x + radius * cosf( a1);
    arc_end.y   = center.y + radius * sinf( a1);

    *bbox = CGRectEnclosePoint( *bbox, arc_start);
    *bbox = CGRectEnclosePoint( *bbox, arc_end);

    // Check if arc crosses cardinal directions and include extrema
    cardinals[0] = 0.0f;                  // 0°
    cardinals[1] = M_PI / 2.0f;          // 90°
    cardinals[2] = M_PI;                 // 180°
    cardinals[3] = 3.0f * M_PI / 2.0f;   // 270°

    for( i = 0; i < 4; i++)
    {
       cardinal_angle = cardinals[i];
       crosses = 0;

       if( (int)dir == CARotationDirectionCounterClockWise)
       {
          // For CCW: normalize all angles to [a0, a0+2π] range
          float norm_a1 = a1;
          float norm_cardinal = cardinal_angle;

          // Bring a1 into [a0, a0+2π] range
          while( norm_a1 < a0) norm_a1 += CA_2xPI;

          // Bring cardinal into [a0, a0+2π] range - both directions!
          while( norm_cardinal < a0) norm_cardinal += CA_2xPI;
          while( norm_cardinal > a0 + CA_2xPI) norm_cardinal -= CA_2xPI;

          crosses = (norm_cardinal >= a0 && norm_cardinal <= norm_a1);
       }
       else
       {
          // For CW: normalize all angles to [a0-2π, a0] range
          float norm_a1 = a1;
          float norm_cardinal = cardinal_angle;

          // Bring a1 into [a0-2π, a0] range
          while( norm_a1 > a0) norm_a1 -= CA_2xPI;

          // Bring cardinal into [a0-2π, a0] range
          while( norm_cardinal > a0) norm_cardinal -= CA_2xPI;

          crosses = (norm_cardinal <= a0 && norm_cardinal >= norm_a1);
       }

       if( crosses)
       {
          extrema = CGPointMake( center.x + radius * cosf( cardinal_angle),
                                center.y + radius * sinf( cardinal_angle));
          *bbox = CGRectEnclosePoint( *bbox, extrema);
       }
    }
}

CGRect   CGPathComputeFineBounds( CGPath *path)
{
     unsigned int    n;
     float           *f;
     float           *sentinel;
     CGPoint         point;
     CGPoint         current_point;
     CGRect          bbox;

     bbox          = CGRectNull; // sic!
     current_point = CGPointMake(0.0f, 0.0f);
     n             = _mulle_floatarray_get_count( &path->_floats);
     f             = _mulle_floatarray_get_floats( &path->_floats);
     sentinel      = &f[ n];

     while( f < sentinel)
     {
        switch( (int) *f++)
        {
        case CGPathMoveCommand:
           point.x = *f++;
           point.y = *f++;
           current_point = point;
           bbox    = CGRectEnclosePoint( bbox, point);
           break;

        case CGPathLineCommand:
           point.x = *f++;
           point.y = *f++;
           current_point = point;
           bbox    = CGRectEnclosePoint( bbox, point);
           break;

           case CGPathBezierCommand: {
               CGPoint cp1 = CGPointMake(*f, *(f+1)); f += 2;
               CGPoint cp2 = CGPointMake(*f, *(f+1)); f += 2;
               CGPoint end = CGPointMake(*f, *(f+1)); f += 2;
               _addBezierBounds(&bbox, current_point, cp1, cp2, end);
               current_point = end;
               break;
           }

           case CGPathQuadCommand: {
               CGPoint cp = CGPointMake(*f, *(f+1)); f += 2;
               CGPoint end = CGPointMake(*f, *(f+1)); f += 2;
               _addQuadBounds(&bbox, current_point, cp, end);
               current_point = end;
               break;
           }

  //         // TODO: this is crap angles are ignored
  //      case CGPathArcCommand: {
  //         CGPoint center = CGPointMake(*f, *(f+1)); f += 2;
  //         float radius = *f++;
  //         float a0 = *f++;      // start angle
  //         float a1 = *f++;      // end angle
  //         float dir = *f++;     // direction
//
  //         _addArcBounds(&bbox, center, radius, a0, a1, dir);
//
  //         // Update current point to end of arc
  //         current_point.x = center.x + radius * cosf(a1);
  //         current_point.y = center.y + radius * sinf(a1);
  //         break;
  //      }

        case CGPathCircleSegmentCommand: {
           CGPoint center_point;
           CGPoint end_point;

           // Read center and end point from storage
           center_point.x = *f++;
           center_point.y = *f++;
           end_point.x = *f++;
           end_point.y = *f++;

           // Calculate radius and angles
           float dx_start = current_point.x - center_point.x;
           float dy_start = current_point.y - center_point.y;
           float radius = sqrtf(dx_start * dx_start + dy_start * dy_start);

           float a0 = atan2f(current_point.y - center_point.y, current_point.x - center_point.x);
           float a1 = atan2f(end_point.y - center_point.y, end_point.x - center_point.x);

           fprintf(stderr, "DEBUG BOUNDS: center=(%.2f,%.2f), current=(%.2f,%.2f), end=(%.2f,%.2f), radius=%.2f, a0=%.3f, a1=%.3f\n",
                   center_point.x, center_point.y, current_point.x, current_point.y,
                   end_point.x, end_point.y, radius, a0, a1);

           // Since our segments are always < 180°, determine direction by shorter path
           float diff_ccw = a1 - a0;
           if (diff_ccw < 0) diff_ccw += CA_2xPI;

           float diff_cw = a0 - a1;
           if (diff_cw < 0) diff_cw += CA_2xPI;

           int direction = (diff_ccw <= diff_cw) ? CARotationDirectionCounterClockWise : CARotationDirectionClockWise;

           fprintf(stderr, "DEBUG BOUNDS: diff_ccw=%.3f, diff_cw=%.3f, direction=%d\n", diff_ccw, diff_cw, direction);

           _addArcBounds(&bbox, center_point, radius, a0, a1, direction);

           current_point = end_point;
           break;
        }

        case CGPathFillStyleCommand :
           (void)    *f++;
           break;

        case CGPathCloseSubpathCommand :
           break;
        }
     }
     return( bbox);
}


CGRect   CGPathComputeCoarseBounds( CGPathRef path)
{
     unsigned int    n;
     float           *f;
     float           *sentinel;
     float           a0;
     float           a1;
     float           dir;
     float           tmp;
     float           radius;
     CGPoint         point;
     CGPoint         current_point;
     CGRect          bbox;

     bbox         = CGRectNull; // sic!
     current_point = CGPointMake(0.0f, 0.0f);
     n            = _mulle_floatarray_get_count( &path->_floats);
     f            = _mulle_floatarray_get_floats( &path->_floats);
     sentinel     = &f[ n];

     while( f < sentinel)
     {
        switch( (int) *f++)
        {
        case CGPathMoveCommand:
           point.x = *f++;
           point.y = *f++;
           current_point = point;
           bbox    = CGRectEnclosePoint( bbox, point);
           break;

        case CGPathLineCommand:
           point.x = *f++;
           point.y = *f++;
           current_point = point;
           bbox    = CGRectEnclosePoint( bbox, point);
           break;

           // TODO: this is probably OK for coarse
           // https://stackoverflow.com/questions/2587751/an-algorithm-to-find-bounding-box-of-closed-bezier-curves/2588205#2588205
        case CGPathBezierCommand:
           point.x = *f++;
           point.y = *f++;
           bbox    = CGRectEnclosePoint( bbox, point);
           point.x = *f++;
           point.y = *f++;
           bbox    = CGRectEnclosePoint( bbox, point);
           point.x = *f++;
           point.y = *f++;
           bbox    = CGRectEnclosePoint( bbox, point);
           break;

           // TODO: this is maybe crap, cubic is likely different
        case CGPathQuadCommand :
           point.x = *f++;
           point.y = *f++;
           bbox    = CGRectEnclosePoint( bbox, point);
           point.x = *f++;
           point.y = *f++;
           bbox    = CGRectEnclosePoint( bbox, point);
           break;

           // TODO: this is crap angles are ignored
         case CGPathCircleSegmentCommand :
           {
              CGPoint center_point;
              CGPoint end_point;
              float radius;

              // Read center and end point directly from storage
              center_point.x = *f++;
              center_point.y = *f++;
              end_point.x = *f++;
              end_point.y = *f++;

              // Calculate radius from center to current point
              float dx_start = current_point.x - center_point.x;
              float dy_start = current_point.y - center_point.y;
              radius = sqrtf(dx_start * dx_start + dy_start * dy_start);

              // For coarse bounds, just include a circle around both center and endpoints
              // This is conservative but fast
              bbox = CGRectEnclosePoint(bbox, CGPointMake(center_point.x - radius, center_point.y - radius));
              bbox = CGRectEnclosePoint(bbox, CGPointMake(center_point.x + radius, center_point.y + radius));
              bbox = CGRectEnclosePoint(bbox, CGPointMake(current_point.x, current_point.y));
              bbox = CGRectEnclosePoint(bbox, CGPointMake(end_point.x, end_point.y));

              current_point = end_point;
              break;
           }

        case CGPathFillStyleCommand:
           (void) *f++;
           break;

        case CGPathCloseSubpathCommand :
           break;
        }
     }
     return( bbox);
}


CGRect   CGPathComputeBounds( CGPathRef path)
{
     if( ! path)
        return( CGRectNull);

     if( ! CGRectIsNull( path->_bbox))
        return( path->_bbox);

     path->_bbox = CGPathComputeFineBounds( path);
     return( path->_bbox);
}

//

