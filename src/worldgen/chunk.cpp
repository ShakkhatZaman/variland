#include "chunk.hpp"
#include "noise.hpp"

//NOTE: better to have an unrolled loop since most of the graph won't use smoothstep in the future
f32 UseSpline(f32 x, const SplineGraph &spline) {
    vec2 start = {0};
    vec2 end = {0};

    if (x < spline.Points[0].x) {
        end = spline.Points[0];
    }
    else if (x < spline.Points[1].x) {
        start = spline.Points[0];
        end = spline.Points[1]; //NOTE: maybe use only lerp
    }
    else if (x < spline.Points[2].x) {
        start = spline.Points[1];
        end = spline.Points[2];
    }
    else if (x < spline.Points[3].x) {
        start = spline.Points[2];
        end = spline.Points[3];
    }
    else if (x < spline.Points[4].x) {
        start = spline.Points[3];
        end = spline.Points[4];
    }
    else if (x < spline.Points[5].x) {
        start = spline.Points[4];
        end = spline.Points[5];
    }
    else if (x < spline.Points[6].x) {
        start = spline.Points[5];
        end = spline.Points[6];
    }
    else {
        start = spline.Points[6];
        end = {1, 200};
    }

    f32 t = (x - start.x) / (end.x - start.x);
    return Lerp(start.y, end.y, SmoothStep(t));
}
