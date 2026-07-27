#pragma once

// Axis-aligned bounding box in world space.
// (x, y) is the top-left corner; (w, h) are width/height.
struct Wall {
    float x, y, w, h;
};
