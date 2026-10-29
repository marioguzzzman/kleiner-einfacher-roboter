#include <math.h>

#include "position.h"

static const int16_t anchor_pos_cm[][3] = UWB_ANCHOR_POSITIONS_CM;

static_assert(sizeof(anchor_pos_cm) / sizeof(anchor_pos_cm[0]) >= UWB_NUM_ANCHORS,
              "UWB_ANCHOR_POSITIONS_CM needs one {x, y, z} per anchor");

#define GN_ITERATIONS 5

bool position_solve(const RangingResult &r, Position &out)
{
    float ax[UWB_MAX_ANCHORS];
    float ay[UWB_MAX_ANCHORS];
    float rh[UWB_MAX_ANCHORS]; // horizontal range
    int n = 0;

    for (int i = 0; i < r.num_anchors && i < UWB_NUM_ANCHORS; i++)
    {
        if (!r.ok(i))
        {
            continue;
        }

        float d = r.range_cm[i] / 100.0f;
        float dz = (anchor_pos_cm[i][2] - UWB_TAG_HEIGHT_CM) / 100.0f;
        float h2 = d * d - dz * dz;

        ax[n] = anchor_pos_cm[i][0] / 100.0f;
        ay[n] = anchor_pos_cm[i][1] / 100.0f;
        rh[n] = h2 > 0 ? sqrtf(h2) : 0;
        n++;
    }

    if (n < 3)
    {
        return false;
    }

    // Initial guess: subtract the first anchor's circle equation from the
    // others, which leaves a linear system A [x y]^T = b; solve its normal
    // equations.
    float s_aa = 0, s_ab = 0, s_bb = 0, s_ac = 0, s_bc = 0;

    for (int i = 1; i < n; i++)
    {
        float a = 2 * (ax[i] - ax[0]);
        float b = 2 * (ay[i] - ay[0]);
        float c = rh[0] * rh[0] - rh[i] * rh[i] + ax[i] * ax[i] - ax[0] * ax[0] + ay[i] * ay[i] - ay[0] * ay[0];
        s_aa += a * a;
        s_ab += a * b;
        s_bb += b * b;
        s_ac += a * c;
        s_bc += b * c;
    }

    float det = s_aa * s_bb - s_ab * s_ab;

    // Anchors (nearly) on one line: no unique 2D position.
    if (fabsf(det) < 1e-6f * (s_aa + s_bb) * (s_aa + s_bb))
    {
        return false;
    }

    float x = (s_bb * s_ac - s_ab * s_bc) / det;
    float y = (s_aa * s_bc - s_ab * s_ac) / det;

    // Refine with Gauss-Newton on the actual range residuals; the linear
    // step weights the anchors unevenly.
    for (int it = 0; it < GN_ITERATIONS; it++)
    {
        float j_xx = 0, j_xy = 0, j_yy = 0, g_x = 0, g_y = 0;

        for (int i = 0; i < n; i++)
        {
            float dx = x - ax[i];
            float dy = y - ay[i];
            float dist = sqrtf(dx * dx + dy * dy);

            if (dist < 1e-3f)
            {
                continue;
            }

            float ux = dx / dist;
            float uy = dy / dist;
            float res = dist - rh[i];
            j_xx += ux * ux;
            j_xy += ux * uy;
            j_yy += uy * uy;
            g_x += ux * res;
            g_y += uy * res;
        }

        float jdet = j_xx * j_yy - j_xy * j_xy;

        if (fabsf(jdet) < 1e-6f)
        {
            break;
        }

        x -= (j_yy * g_x - j_xy * g_y) / jdet;
        y -= (j_xx * g_y - j_xy * g_x) / jdet;
    }

    float sum_sq = 0;

    for (int i = 0; i < n; i++)
    {
        float res = sqrtf((x - ax[i]) * (x - ax[i]) + (y - ay[i]) * (y - ay[i])) - rh[i];
        sum_sq += res * res;
    }

    out.x_m = x;
    out.y_m = y;
    out.rms_m = sqrtf(sum_sq / n);
    out.num_anchors = (uint8_t)n;
    return true;
}
