//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


static float _CGPathBezierLength(CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, int depth)
{
    if (depth > 8) {
        // Fallback to chord length at max recursion
        float dx = p3.x - p0.x;
        float dy = p3.y - p0.y;
        return sqrtf(dx * dx + dy * dy);
    }

    // Calculate chord length and control polygon length
    float chord_dx = p3.x - p0.x;
    float chord_dy = p3.y - p0.y;
    float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

    float control_length = 0.0f;
    float dx, dy;

    dx = p1.x - p0.x; dy = p1.y - p0.y;
    control_length += sqrtf(dx * dx + dy * dy);
    dx = p2.x - p1.x; dy = p2.y - p1.y;
    control_length += sqrtf(dx * dx + dy * dy);
    dx = p3.x - p2.x; dy = p3.y - p2.y;
    control_length += sqrtf(dx * dx + dy * dy);

    // If the difference is small enough, use average
    if (fabsf(control_length - chord_length) < 0.5f) {
        return (control_length + chord_length) * 0.5f;
    }

    // Subdivide the curve
    CGPoint q0, q1, q2, q3, r0, r1, r2, r3;

    // Left half
    q0.x = p0.x;
    q0.y = p0.y;
    q1.x = (p0.x + p1.x) * 0.5f;
    q1.y = (p0.y + p1.y) * 0.5f;
    q2.x = (p0.x + 2*p1.x + p2.x) * 0.25f;
    q2.y = (p0.y + 2*p1.y + p2.y) * 0.25f;
    q3.x = (p0.x + 3*p1.x + 3*p2.x + p3.x) * 0.125f;
    q3.y = (p0.y + 3*p1.y + 3*p2.y + p3.y) * 0.125f;

    // Right half
    r0 = q3;
    r1.x = (p1.x + 2*p2.x + p3.x) * 0.25f;
    r1.y = (p1.y + 2*p2.y + p3.y) * 0.25f;
    r2.x = (p2.x + p3.x) * 0.5f;
    r2.y = (p2.y + p3.y) * 0.5f;
    r3.x = p3.x;
    r3.y = p3.y;

    return _CGPathBezierLength(q0, q1, q2, q3, depth + 1) +
           _CGPathBezierLength(r0, r1, r2, r3, depth + 1);
}

static float _CGPathQuadLength(CGPoint p0, CGPoint p1, CGPoint p2, int depth)
{
    if (depth > 8) {
        // Fallback to chord length at max recursion
        float dx = p2.x - p0.x;
        float dy = p2.y - p0.y;
        return sqrtf(dx * dx + dy * dy);
    }

    // Calculate chord length and control polygon length
    float chord_dx = p2.x - p0.x;
    float chord_dy = p2.y - p0.y;
    float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

    float dx1 = p1.x - p0.x, dy1 = p1.y - p0.y;
    float dx2 = p2.x - p1.x, dy2 = p2.y - p1.y;
    float control_length = sqrtf(dx1 * dx1 + dy1 * dy1) + sqrtf(dx2 * dx2 + dy2 * dy2);

    // If the difference is small enough, use average
    if (fabsf(control_length - chord_length) < 0.5f) {
        return (control_length + chord_length) * 0.5f;
    }

    // Subdivide the curve
    CGPoint q0, q1, q2, r0, r1, r2;

    // Left half
    q0 = p0;
    q1.x = (p0.x + p1.x) * 0.5f;
    q1.y = (p0.y + p1.y) * 0.5f;
    q2.x = (p0.x + 2*p1.x + p2.x) * 0.25f;
    q2.y = (p0.y + 2*p1.y + p2.y) * 0.25f;

    // Right half
    r0 = q2;
    r1.x = (p1.x + p2.x) * 0.5f;
    r1.y = (p1.y + p2.y) * 0.5f;
    r2 = p2;

    return _CGPathQuadLength(q0, q1, q2, depth + 1) +
           _CGPathQuadLength(r0, r1, r2, depth + 1);
}

CGPoint   CGPathGetPointAtFraction(CGPath *path, float fraction)
{
    if( ! path)
      return CGPointZero;
    if (fraction < 0.0f) return CGPointMake( -INFINITY, -INFINITY);
    if (fraction > 1.0f) return CGPointMake( INFINITY, INFINITY);

    // First pass: get total length
    float total_length = CGPathGetLength(path);
    if (total_length == 0.0f) return CGPointZero;

    float target_distance = fraction * total_length;

    // Second pass: walk commands until we reach target distance
    unsigned int n = _mulle_floatarray_get_count(&path->_floats);
    float *f = _mulle_floatarray_get_floats(&path->_floats);
    float *sentinel = &f[n];

    CGPoint current_point = CGPointZero;
    CGPoint subpath_start = CGPointZero;  // Track subpath start for close
    float accumulated_length = 0.0f;

    while (f < sentinel) {
        int cmd = (int)*f++;

        switch (cmd) {
        case CGPathMoveCommand:
            current_point.x = *f++;
            current_point.y = *f++;
            subpath_start = current_point;  // Remember subpath start
            break;

        case CGPathLineCommand: {
            CGPoint end_point;
            end_point.x = *f++;
            end_point.y = *f++;

            float dx = end_point.x - current_point.x;
            float dy = end_point.y - current_point.y;
            float segment_length = sqrtf(dx*dx + dy*dy);

            if (accumulated_length + segment_length >= target_distance) {
                // Target is in this segment
                float t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
                return CGPointMake(current_point.x + t * dx,
                                  current_point.y + t * dy);
            }

            accumulated_length += segment_length;
            current_point = end_point;
            break;
        }

        case CGPathArcCommand: {
            CGPoint center;
            center.x = *f++;
            center.y = *f++;
            float radius = *f++;
            float a0 = *f++;
            float a1 = *f++;
            float dir = *f++;

            float angle_diff = a1 - a0;

            // Handle angle wrapping based on direction
            if (dir == CGPathWindingCW && angle_diff > 0) {
                angle_diff -= 2 * M_PI_f;  // Go the long way for CW
            } else if (dir == CGPathWindingCCW && angle_diff < 0) {
                angle_diff += 2 * M_PI_f;  // Go the long way for CCW
            }

            float segment_length = radius * fabsf(angle_diff);

            if (accumulated_length + segment_length >= target_distance) {
                // Target is in this arc
                float t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
                float angle = a0 + t * angle_diff;

                // Debug output
#if 0
                printf("ARC DEBUG: target=%.3f, accum=%.3f, seg_len=%.3f, t=%.3f\n",
                       target_distance, accumulated_length, segment_length, t);
                printf("  a0=%.3f, a1=%.3f, angle_diff=%.3f, dir=%.1f, final_angle=%.3f\n",
                       a0, a1, angle_diff, dir, angle);
#endif
                return CGPointMake(center.x + radius * cosf(angle),
                                  center.y + radius * sinf(angle));
            }

            accumulated_length += segment_length;
            current_point.x = center.x + radius * cosf(a1);
            current_point.y = center.y + radius * sinf(a1);
            break;
        }

        case CGPathQuadCommand: {
            CGPoint cp, end;
            cp.x = *f++;
            cp.y = *f++;
            end.x = *f++;
            end.y = *f++;

            float segment_length = _CGPathQuadLength(current_point, cp, end, 0);

            if (accumulated_length + segment_length >= target_distance) {
                // Target is in this quad curve
                float segment_t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;

                // Parametric interpolation
                float t = segment_t;
                float u = 1.0f - t;
                return CGPointMake(u*u*current_point.x + 2*u*t*cp.x + t*t*end.x,
                                  u*u*current_point.y + 2*u*t*cp.y + t*t*end.y);
            }

            accumulated_length += segment_length;
            current_point = end;
            break;
        }

        case CGPathBezierCommand: {
            CGPoint cp1, cp2, end;
            cp1.x = *f++;
            cp1.y = *f++;
            cp2.x = *f++;
            cp2.y = *f++;
            end.x = *f++;
            end.y = *f++;

            float segment_length = _CGPathBezierLength(current_point, cp1, cp2, end, 0);

            if (accumulated_length + segment_length >= target_distance) {
                // Target is in this bezier curve
                float segment_t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;

                // Parametric interpolation
                float t = segment_t;
                float u = 1.0f - t;
                float u2 = u * u;
                float u3 = u2 * u;
                float t2 = t * t;
                float t3 = t2 * t;
                return CGPointMake(u3*current_point.x + 3*u2*t*cp1.x + 3*u*t2*cp2.x + t3*end.x,
                                  u3*current_point.y + 3*u2*t*cp1.y + 3*u*t2*cp2.y + t3*end.y);
            }

            accumulated_length += segment_length;
            current_point = end;
            break;
        }

        case CGPathCloseSubpathCommand: {
            // Handle close as a line back to subpath start
            float dx = subpath_start.x - current_point.x;
            float dy = subpath_start.y - current_point.y;
            float segment_length = sqrtf(dx*dx + dy*dy);

            if (accumulated_length + segment_length >= target_distance) {
                // Target is in this closing segment
                float t = (segment_length > 0) ? (target_distance - accumulated_length) / segment_length : 0.0f;
                return CGPointMake(current_point.x + t * dx,
                                  current_point.y + t * dy);
            }

            accumulated_length += segment_length;
            current_point = subpath_start;
            break;
        }

        case CGPathWindingCommand:
            (void)*f++;  // Just skip the winding value
            break;
        }
    }

    return current_point; // Return last point if we somehow didn't find it
}

