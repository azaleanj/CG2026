#pragma once

#include "Renderer.h"
#include "CanvasPoint.h"
#include "CanvasTriangle.h"

class RasterisedRenderer: public Renderer
{
public:
    void draw(DrawingWindow& window) override;
    std::vector<CanvasPoint> line(float fromX, float toX, float fromY, float toY);
    void drawLine(DrawingWindow& window, CanvasPoint from, CanvasPoint to, Colour lineColour);
    void drawTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour);
    std::vector<CanvasPoint> interpolateCanvasPoints(CanvasPoint from, CanvasPoint to, int numberOfValues);
    void drawFilledTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour);
};