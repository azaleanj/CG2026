#pragma once
#include "RasterisedRenderer.h"

class WireframeRenderer : public RasterisedRenderer {
public:
    void draw(DrawingWindow& window) override;
};