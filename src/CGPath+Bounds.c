//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


static void _addBezierBounds(CGRect *bbox, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3)
{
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
    float       norm_a0;
    float       norm_a1;
    float       norm_cardinal;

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

       // Check if this cardinal angle is within the arc
       crosses = 0;

       if( dir == CARotationDirectionCounterClockWise)
       {
          // Normalize angles for CCW comparison
          norm_a0       = a0;
          norm_a1       = a1;
          norm_cardinal = cardinal_angle;

          while( norm_a1 < norm_a0)
             norm_a1 += CA_2xPI;
          while( norm_cardinal < norm_a0)
             norm_cardinal += CA_2xPI;

          crosses = (norm_cardinal >= norm_a0 && norm_cardinal <= norm_a1);
       }
       else
       {
          // Normalize angles for CW comparison
          norm_a0       = a0;
          norm_a1       = a1;
          norm_cardinal = cardinal_angle;

          while( norm_a1 > norm_a0)
             norm_a1 -= CA_2xPI;
          while( norm_cardinal > norm_a0)
             norm_cardinal -= CA_2xPI;

          crosses = (norm_cardinal <= norm_a0 && norm_cardinal >= norm_a1);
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
           CGPoint end_point = CGPointMake(*f, *(f+1)); f += 2;
           float radius = *f++;
           float direction = *f++;

           float chord_dx = end_point.x - current_point.x;
           float chord_dy = end_point.y - current_point.y;
           float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

           if(chord_length <= 2.0f * radius && chord_length > 1e-6f)
           {
              // Normal arc case - calculate center using perpendicular bisector
              CGPoint mid_point = CGPointMake((current_point.x + end_point.x) / 2.0f,
                                          (current_point.y + end_point.y) / 2.0f);

              float h = sqrtf(radius * radius - (chord_length * chord_length) / 4.0f);

              float perp_x = -chord_dy / chord_length;
              float perp_y = chord_dx / chord_length;

              if(direction == CARotationDirectionClockWise) {
                 perp_x = -perp_x;
                 perp_y = -perp_y;
              }

              CGPoint center = CGPointMake(mid_point.x + h * perp_x,
                                         mid_point.y + h * perp_y);

              float a0 = atan2f(current_point.y - center.y, current_point.x - center.x);
              float a1 = atan2f(end_point.y - center.y, end_point.x - center.x);

              _addArcBounds(&bbox, center, radius, a0, a1, direction);
           }
           else
           {
              // Degenerate case: include both endpoints
              bbox = CGRectEnclosePoint(bbox, current_point);
              bbox = CGRectEnclosePoint(bbox, end_point);
           }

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
           point.x = *f++;  // end_point.x
           point.y = *f++;  // end_point.y
           radius  = *f++;
           dir     = *f++;  // direction

           // For coarse bounds, just include a circle around both current_point and end_point
           // This is conservative but fast
           bbox = CGRectEnclosePoint(bbox, CGPointMake(current_point.x - radius, current_point.y - radius));
           bbox = CGRectEnclosePoint(bbox, CGPointMake(current_point.x + radius, current_point.y + radius));
           bbox = CGRectEnclosePoint(bbox, CGPointMake(point.x - radius, point.y - radius));
           bbox = CGRectEnclosePoint(bbox, CGPointMake(point.x + radius, point.y + radius));

           current_point = point;  // Update to end_point
           break;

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

