#pragma once
#include "RasterisedRenderer.h"
#include "FileLoader.h"

class WireframeRenderer : public RasterisedRenderer {
public:
    void draw(DrawingWindow& window) override;
    bool loadScene = false;
};