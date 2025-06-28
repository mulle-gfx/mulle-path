#define _GNU_SOURCE

#import <MulleUI/MulleUI.h>

// Structure to hold rose curve parameters
typedef struct {
    int n;
    int d;
    const char *name;
} RoseParams;

// Array of interesting rose curve combinations (excluding circles where n==d)
static const RoseParams roseVariations[] = {
    {5, 3, "5/3 rose"},      // Starting curve
    {3, 1, "trifolium"},     // 3 petals
    {4, 1, "quadrifolium"},  // 4 petals
    {5, 1, "pentafolium"},   // 5 petals
    {6, 1, "hexafolium"},    // 6 petals
    {7, 1, "heptafolium"},   // 7 petals
    {8, 1, "octafolium"},    // 8 petals
    {3, 2, "3/2 rose"},      // 3 petals
    {5, 2, "5/2 rose"},      // 5 petals
    {7, 2, "7/2 rose"},      // 7 petals
    {4, 3, "4/3 rose"},      // 4 petals
    {7, 3, "7/3 rose"},      // 7 petals
    {5, 4, "5/4 rose"},      // 5 petals
    {7, 4, "7/4 rose"},      // 7 petals
    {8, 3, "8/3 rose"},      // 8 petals
    {7, 5, "7/5 rose"},      // 7 petals
    {9, 4, "9/4 rose"},      // 9 petals
    {8, 5, "8/5 rose"},      // 8 petals
    {9, 5, "9/5 rose"},      // 9 petals
    {11, 6, "11/6 rose"},    // 11 petals
};

static const int numRoseVariations = sizeof(roseVariations) / sizeof(roseVariations[0]);
static int currentRoseIndex = 0;
static NSUInteger lastCompleteFrame = 0;

// Animation constants
static const CGFloat ANIMATION_DURATION_SECONDS = 10.0f;
static const CGFloat FRAME_RATE = 60.0f;

static CGPath *roseCurvePath(CGFloat amplitude, int n, int d, CGPoint center)
{
    CGPath *path;
    CGFloat k = (CGFloat)n / (CGFloat)d;
    CGFloat max_theta = d * 2.0f * M_PI_f;
    int num_points = d * 360; // Smooth curve with many points

    path = CGPathCreate(NULL);

    BOOL first_point = YES;
    for (int i = 0; i <= num_points; i++) {
        CGFloat theta = i * max_theta / num_points;
        CGFloat r = amplitude * cosf(k * theta);

        // Convert polar to cartesian
        CGFloat x = center.x + r * cosf(theta);
        CGFloat y = center.y + r * sinf(theta);

        if (first_point) {
            CGPathMoveToPoint(path, CGPointMake(x, y));
            first_point = NO;
        } else {
            CGPathAddLineToPoint(path, CGPointMake(x, y));
        }
    }

    return path;
}

static CGPoint getRosePosition(CGFloat amplitude, int n, int d, CGPoint center, CGFloat theta)
{
    CGFloat k = (CGFloat)n / (CGFloat)d;
    CGFloat r = amplitude * cosf(k * theta);

    CGFloat x = center.x + r * cosf(theta);
    CGFloat y = center.y + r * sinf(theta);

    return CGPointMake(x, y);
}


static CGPath *circlePath(CGPoint center, CGFloat radius)
{
    CGPath *path = CGPathCreate(NULL);

    // Create circle using arc
    CGPathMoveToPoint(path, CGPointMake(center.x + radius, center.y));
    CGPathAddArcWithCenter(path, center, radius, CARadiansToAngle(0.0f), 1.0f); // Full circle
    CGPathCloseSubpath(path);

    return path;
}

static BOOL drawStuff( CGGraphicsLayer *layer, CGContext *context)
{
    CGRect               canvas;
    CGRect               rect;
    CGRect               targetRect;
    CGRect               bbox;
    CGAffineTransform    xform;
    CGPath               *rosePath;
    CGPath               *tracingCirclePath;
    CGPath               *transformedRosePath;
    CGColor              fillColor;
    CGColor              strokeColor;
    CGFloat              amplitude;
    CGFloat              circleRadius;
    CGFloat              theta;
    CGFloat              maxTheta;
    CGFloat              progress;
    CGPoint              center;
    CGPoint              circleCenter;
    NSUInteger           frameCount;
    NSUInteger           framesInCurrentAnimation;
    NSUInteger           totalFramesForAnimation;
    int                  n, d;

    frameCount = [context numberOfFrames];

    // Get current rose parameters
    n = roseVariations[currentRoseIndex].n;
    d = roseVariations[currentRoseIndex].d;

    // Calculate animation progress (0.0 to 1.0 over ANIMATION_DURATION_SECONDS)
    framesInCurrentAnimation = frameCount - lastCompleteFrame;
    totalFramesForAnimation = (NSUInteger)(ANIMATION_DURATION_SECONDS * FRAME_RATE);
    progress = (CGFloat)framesInCurrentAnimation / (CGFloat)totalFramesForAnimation;

    // Check if we've completed the current animation
    if (progress >= 1.0f) {
        // Move to next rose curve sequentially
        currentRoseIndex = (currentRoseIndex + 1) % numRoseVariations;
        lastCompleteFrame = frameCount;
        progress = 0.0f;
        framesInCurrentAnimation = 0;
        n = roseVariations[currentRoseIndex].n;
        d = roseVariations[currentRoseIndex].d;

        mulle_fprintf(stderr, ">>> SWITCHING TO: %s (n=%d, d=%d) [%d/%d] <<<\n",
                      roseVariations[currentRoseIndex].name, n, d,
                      currentRoseIndex + 1, numRoseVariations);
    }

    // Calculate theta based on progress through the complete curve
    maxTheta = d * 2.0f * M_PI_f; // Complete curve requires d full rotations
    theta = progress * maxTheta;   // Interpolate from 0 to maxTheta over 10 seconds

    mulle_fprintf(stderr, ">>>>=== DRAW ROSE CURVE %td ===<<< %s (n=%d, d=%d) progress=%.3f [%d/%d]\n",
                  frameCount, roseVariations[currentRoseIndex].name, n, d, progress,
                  currentRoseIndex + 1, numRoseVariations);

    canvas = [layer canvas];

    // Setup drawing area (use full canvas for single rose)
    rect         = CGRectInset(canvas, 40, 40);
    amplitude    = CGFloatMinimum(rect.size.width, rect.size.height) * 0.3f;
    circleRadius = 32.0f;
    center       = CGPointMake(CGRectGetMidX(rect), CGRectGetMidY(rect));

    // Create rose curve path
    rosePath = roseCurvePath(amplitude, n, d, CGPointZero); // Create at origin
    bbox     = CGPathGetBounds(rosePath);

    // Transform to fit in target area
    targetRect = CGRectInset(rect, rect.size.width * 0.05f, rect.size.height * 0.05f);
    xform      = CGAffineTransformMakeWithContentMode( CGContentModeScaleAspectFit,
                                                       bbox,
                                                       0.0f, // sourceRotation
                                                       targetRect,
                                                       0.0f); // destinationRotation

    transformedRosePath = CGPathByApplyingTransform(rosePath, xform, NULL);

    // Draw rose curve
    CGContextBeginPath(context);
    CGContextAddCGPath(context, transformedRosePath);

    strokeColor = CGColorMake(0.4f, 0.6f, 0.4f, 1.0f); // Green
    CGContextStrokeColor(context, strokeColor);
    CGContextStrokeWidth(context, 2.0f);
    CGContextStroke(context);

    // Calculate tracing circle position
    circleCenter = getRosePosition(amplitude, n, d, CGPointZero, theta);

    // Apply same transformation to circle center
    circleCenter = CGPointApplyAffineTransform(circleCenter, xform);

    // Create and draw tracing circle
    tracingCirclePath = circlePath(circleCenter, circleRadius);

    CGContextBeginPath(context);
    CGContextAddCGPath(context, tracingCirclePath);

    // Fill circle
    fillColor = CGColorMake(1.0f, 0.8f, 0.4f, 0.8f); // Orange with alpha
    CGContextFillColor(context, fillColor);
    CGContextFill(context);

    // Stroke circle
    strokeColor = CGColorMake(1.0f, 1.0f, 0.8f, 1.0f); // Light yellow
    CGContextStrokeColor(context, strokeColor);
    CGContextStrokeWidth(context, 2.0f);
    CGContextStroke(context);

    // Draw center point for reference
    CGPath *centerDotPath = circlePath(CGPointApplyAffineTransform(CGPointZero, xform), 3.0f);
    CGContextBeginPath(context);
    CGContextAddCGPath(context, centerDotPath);

    fillColor = CGColorMake(1.0f, 0.2f, 0.2f, 1.0f); // Red
    CGContextFillColor(context, fillColor);
    CGContextFill(context);

    // Cleanup
    CGPathDestroy(rosePath);
    CGPathDestroy(transformedRosePath);
    CGPathDestroy(tracingCirclePath);
    CGPathDestroy(centerDotPath);

    mulle_fprintf(stderr, "Rose curve: %s, r = %.1f * cos(%.1f * θ), θ = %.3f / %.3f, progress = %.1f%%\n",
                  roseVariations[currentRoseIndex].name, amplitude, (float)n/(float)d, theta, maxTheta, progress * 100.0f);

    return YES;
}

int main(int argc, char *argv[])
{
    UIApplication *app;
    UIWindow *window;
    NSUInteger styleMask;

    app = [UIApplication sharedInstance];

    styleMask = UIWindowStyleMaskDefault;
    styleMask = UIWindowStyleMaskBySetting(styleMask, UIWindowStyleRetained, NO);
    window = [UIWindow windowWithFrame:CGRectMake(0, 0, 1200, 800)
                       titleUTF8String:"Rose Curve Demo - Sequential Cycles"
                             styleMask:styleMask];

    [window setDrawCallback:(CGGraphicsLayerDrawCallback_t *)drawStuff];
    [window setBackgroundColor:CGColorMake(0.03f, 0.06f, 0.1f, 1.0f)]; // Dark blue
    [window setFrameRateHz:60.0];
    [app addWindow:window];

    return [app runApp];
}