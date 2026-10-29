// 2D position of a tag from its anchor ranges (display node).
//
// Anchor coordinates come from UWB_ANCHOR_POSITIONS_CM in config.h. Needs
// at least 3 good ranges from anchors that are not on one line; with 4 the
// fix is a least-squares fit and rms_m shows how well the ranges agree.
#pragma once

#include <stdint.h>

#include "ranging_result.h"

struct Position
{
    float x_m;
    float y_m;
    float rms_m;          // root mean square of range residuals
    uint8_t num_anchors;  // ranges used
};

// Returns false if fewer than 3 usable ranges or the geometry is degenerate.
bool position_solve(const RangingResult &r, Position &out);
