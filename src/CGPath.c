//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


void   _CGPathInit( struct CGPath *path, struct mulle_allocator *allocator)
{
   path->_bbox   = CGRectNull;
   path->_length = 0.0;
   _mulle_floatarray_init( &path->_floats, 32, allocator);
}


void   _CGPathInitWithCapacity( struct CGPath *path,
                                unsigned int n,
                                struct mulle_allocator *allocator)
{
   path->_bbox   = CGRectNull;
   path->_length = 0.0;
   _mulle_floatarray_init( &path->_floats, n, allocator);
}


struct CGPath   *CGPathCreate( struct mulle_allocator *allocator)
{
   CGMutablePathRef   path;

   path = mulle_allocator_malloc( allocator, sizeof( struct CGPath));
   _CGPathInit( path, allocator);
   return( path);
}

struct CGPath   *CGPathCreateWithCapacity( unsigned int n, struct mulle_allocator *allocator)
{
   CGMutablePathRef   path;

   path = mulle_allocator_malloc( allocator, sizeof( struct CGPath));
   _CGPathInitWithCapacity( path, n, allocator);
   return( path);
}


struct CGPath   *CGPathCopy( struct CGPath *path, struct mulle_allocator *allocator)
{
   struct CGPath   *copy;

   if( ! path)
      return( path);

   copy = mulle_allocator_malloc( allocator, sizeof( struct CGPath));
   _CGPathInitWithCapacity( copy, mulle_floatarray_get_count( &path->_floats), allocator);
   copy->_bbox = path->_bbox;
   mulle_floatarray_copy( &copy->_floats, &path->_floats);
   return( copy);
}


void   _CGPathDone( struct CGPath *path)
{
   _mulle_floatarray_done( &path->_floats);
}


void   CGPathDestroy( struct CGPath *path)
{
   struct mulle_allocator *allocator;

   if( ! path)
      return;

   allocator = _mulle_floatarray_get_allocator( &path->_floats);
   _CGPathDone( path);
   mulle_allocator_free( allocator, path);
}


//
// rotation can be 1.0 for a full circle
// A 0.0 rotation is just not added
//
void   CGPathAddArcWithCenter( CGPath *path,
                               CGPoint point,
                               CGFloat radius,
                               CAAngle a0,
                               CARotation r0) // CW or CCW
{
   CAPolarPoint          polar;
   CARotationDirection   winding;
   CGFloat               radians0;
   CGFloat               radians1;

   if( r0 == 0.0f)
   {
      // this is just a move without drawing anything
      polar = CAPolarPointMakeWithPoint( point);
      polar = CAPolarPointAddRadius( polar, radius);
      CGPathMoveToPoint( path, CGPointMakeWithPolarPoint( polar));
      return;
   }

   _mulle_floatarray_guarantee( &path->_floats, 7);
   _mulle_floatarray_add_guaranteed( &path->_floats, CGPathArcCommand);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.x);
   _mulle_floatarray_add_guaranteed( &path->_floats, point.y);
   _mulle_floatarray_add_guaranteed( &path->_floats, radius);

   winding  = CARotationGetRotationDirection( r0);
   radians0 = CAAngleToRadians( a0);
   radians1 = radians0 + CARotationToRadiansAsRotation( r0);
   assert( radians0 != radians1);

   _mulle_floatarray_add_guaranteed( &path->_floats, radians0);
   _mulle_floatarray_add_guaranteed( &path->_floats, radians1);
   _mulle_floatarray_add_guaranteed( &path->_floats, (float) winding);
}


void  CGPathAddArcWithCenterAndAngles( CGPath *path,
                                       CGPoint point,
                                       CGFloat radius,
                                       CAAngle a0,
                                       CAAngle a1,
                                       CARotationDirection dir)
{
   CARotation   r0;

   r0 = CAAngleGetRotationTowardsAngle( a0, a1, dir);
   return( CGPathAddArcWithCenter( path, point, radius, a0, r0));
}



//
// we funnel everything through CGPathAddArcWithCenter because that makes
// further checks. And we don't want crap data in our CGPath
//
void  CGPathAddArc( CGPath *path,
                    CGAffineTransform *xform,
                    float cx, float cy,
                    float radius,
                    float radians0, float radians1,
                    CARotationDirection direction)
{
   CARotation   r0, r1;
   CAAngle      a0;
   CARotation   rotation;

   assert( direction == CARotationDirectionCounterClockWise || direction == CARotationDirectionClockWise);

   a0 = CARadiansToAngle( radians0);

   r0 = CAAngleToRotation( a0);
   r1 = CARadiansAsAngleToRotation( radians1);

   if( direction == CARotationDirectionClockWise)
   {
      rotation = r1 - r0;
      if( rotation < 0.0)
         rotation = 1.0 + rotation;
   }
   else
   {
      rotation = r0 - r1;
      if( rotation > 0.0)
         rotation = -1.0 + rotation;
   }

   return( CGPathAddArcWithCenter( path, CGPointMake( cx, cy), radians0, a0, rotation));
}


CGPath  *CGPathByApplyingTransform( CGPath *path,
                                    CGAffineTransform transform,
                                    struct mulle_allocator *allocator)
{
    float          a0;
    float          a1;
    float          avg_scale;
    CGPoint        center;
    int            cmd;
    CGPoint        cp;
    CGPoint        cp1;
    CGPoint        cp2;
    float          dir;
    CGPoint        end;
    float          *f;
    unsigned int   n;
    CGPath         *new_path;
    CGPoint        pt;
    float          radius;
    float          rotation;
    float          scale_x;
    float          scale_y;
    float          *sentinel;
    int            winding;

    if( ! path)
       return( NULL);

    new_path = CGPathCreateWithCapacity( mulle_floatarray_get_count( &path->_floats),
                                         allocator);
    n        = _mulle_floatarray_get_count( &path->_floats);
    f        = _mulle_floatarray_get_floats( &path->_floats);
    sentinel = &f[n];
    while( f < sentinel)
    {
       cmd  = (int) *f++;

       switch( cmd)
       {
       case CGPathMoveCommand:
          pt  = CGPointMake( *f, *(f+1));
          f  += 2;
          pt  = CGPointApplyAffineTransform( pt, transform);
          CGPathMoveToPoint( new_path, pt);
          break;

       case CGPathLineCommand:
          pt  = CGPointMake( *f, *(f+1));
          f  += 2;
          pt  = CGPointApplyAffineTransform( pt, transform);
          CGPathAddLineToPoint( new_path, pt);
          break;

       case CGPathArcCommand:
          center = CGPointMake( *f, *(f+1));
          radius = *(f+2);
          a0     = *(f+3);
          a1     = *(f+4);
          dir    = *(f+5);
          f     += 6;

          // Transform center point
          center = CGPointApplyAffineTransform( center, transform);

          // For uniform scaling, transform radius
          // Note: This is a simplification - non-uniform transforms would distort the arc
          scale_x   = sqrtf( transform.a * transform.a + transform.c * transform.c);
          scale_y   = sqrtf( transform.b * transform.b + transform.d * transform.d);
          avg_scale = (scale_x + scale_y) * 0.5f;
          radius   *= avg_scale;

          // Transform angles for rotation and calculate rotation amount
          rotation = atan2f( transform.b, transform.a);
          a0      += rotation;

          // Calculate the rotation amount from the angle difference
          float angle_diff = a1 - (a0 - rotation); // a1 is the original end angle
          CARotation r0 = (dir == CARotationDirectionCounterClockWise) ? -angle_diff / CA_2xPI : angle_diff / CA_2xPI;

          CGPathAddArcWithCenter( new_path, center, radius, CARadiansToAngle(a0), r0);
          break;

       case CGPathQuadCommand:
          cp  = CGPointMake( *f, *(f+1));
          end = CGPointMake( *(f+2), *(f+3));
          f  += 4;

          cp  = CGPointApplyAffineTransform( cp, transform);
          end = CGPointApplyAffineTransform( end, transform);

          CGPathAddQuadToPoint( new_path, cp, end);
          break;

       case CGPathBezierCommand:
          cp1 = CGPointMake( *f, *(f+1));
          cp2 = CGPointMake( *(f+2), *(f+3));
          end = CGPointMake( *(f+4), *(f+5));
          f  += 6;

          cp1 = CGPointApplyAffineTransform( cp1, transform);
          cp2 = CGPointApplyAffineTransform( cp2, transform);
          end = CGPointApplyAffineTransform( end, transform);

          CGPathAddCurveToPoint( new_path, cp1, cp2, end);
          break;

       case CGPathCloseSubpathCommand:
          CGPathCloseSubpath( new_path);
          break;

       case CGPathFillStyleCommand:
          winding = (int) *f++;
          CGPathSetSubpathFillStyle( new_path, winding);
          break;
       }
    }

    return( new_path);
}



