#include "RasterisedRenderer.h"

#include <algorithm>
#include <cmath>
#include <CanvasPoint.h>
#include <Colour.h>

#include "CanvasTriangle.h"

std::vector<CanvasPoint> RasterisedRenderer::line(float fromX, float fromY, float toX, float toY){
    std::vector<CanvasPoint> lineValues;
    float xDiff = toX - fromX;
    float yDiff = toY - fromY;
    float biggestDiff= std::max(std::abs(xDiff), std::abs(yDiff));
    if (biggestDiff == 0){ //tip of triangle
        lineValues.push_back(CanvasPoint(fromX, fromY));
        return lineValues;
    }
    int numberOfSteps = static_cast<int>(std::ceil(biggestDiff));

    float xStepSize = xDiff/numberOfSteps;
    float yStepSize = yDiff/numberOfSteps;

    for (float i=0.0; i<=numberOfSteps; i++){
        float x = fromX + (xStepSize * i);
        float y = fromY + (yStepSize * i);
        lineValues.push_back(CanvasPoint(x, y));
    }
    return lineValues;
}


//
void RasterisedRenderer::drawLine(DrawingWindow &window, CanvasPoint from, CanvasPoint to, Colour lineColour){
    uint32_t pixelColour = static_cast<uint32_t>(lineColour.red << 16) + static_cast<uint32_t>(lineColour.green << 8) + static_cast<uint32_t>(lineColour.blue);
    float x1 = from.x;
    float y1 = from.y;
    float x2 = to.x;
    float y2 = to.y;
    std::vector<CanvasPoint> lineValues = line(x1, y1, x2, y2);
    for (int i=0; i<lineValues.size(); i++){
        window.setPixelColour(lineValues[i].x, lineValues[i].y, pixelColour);
    }
}

void RasterisedRenderer::drawTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour){
    CanvasPoint p1 = canvasTriangle.vertices[0];
    CanvasPoint p2 = canvasTriangle.vertices[1];
    CanvasPoint p3 = canvasTriangle.vertices[2];

    drawLine(window, p1, p2, triangleColour);
    drawLine(window, p2, p3, triangleColour);
    drawLine(window, p3, p1, triangleColour);
}

void RasterisedRenderer::draw(DrawingWindow &window){
  // window.clearPixels();
    Colour white("white", 255, 255, 255);
    // CanvasPoint a (2, 200);
    // CanvasPoint b (100, 150);
    // CanvasPoint c (150, 225);
    // CanvasTriangle demoTriangle (a, b, c);
    // drawFilledTriangle(window, demoTriangle, white );
    // drawLine(window, 0, 0, window.width/2, window.height/2, white);
    // drawLine(window, window.width-1, 0, window.width/2, window.height/2, white);
    // drawLine(window, window.width/2, 0, window.width/2, window.height-1, white);
    // drawLine(window, window.width/3, window.height/2, (window.width/3)*2, window.height/2, white);
}

std::vector<CanvasPoint> RasterisedRenderer::interpolateCanvasPoints(CanvasPoint from, CanvasPoint to, int numberOfValues){
    std::vector<CanvasPoint> triangleEdge;
    for (int i = 0; i < numberOfValues; i++){
        float spacingX = (to.x - from.x)/ static_cast<float>(numberOfValues - 1) ;
        float spacingY = (to.y - from.y)/ static_cast<float>(numberOfValues - 1) ;
        float numX = float(i) * spacingX;
        float numY = float(i) * spacingY;
        float pointsX = from.x + numX;
        float pointsY = from.y + numY;
        CanvasPoint points (pointsX, pointsY);
        triangleEdge.push_back(points);
    }
    return triangleEdge;
}

void RasterisedRenderer::drawFilledTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour)
{
    CanvasPoint a = canvasTriangle.vertices[0];
    CanvasPoint b = canvasTriangle.vertices[1];
    CanvasPoint c = canvasTriangle.vertices[2];
    if (a.y>b.y) std::swap(a,b);
    if (a.y>c.y) std::swap(a,c);
    if (b.y>c.y) std::swap(b,c);

    // up to down: a,b,c ; c has largest y value

    CanvasPoint d;
    float proportion = (b.y - a.y) / (c.y - a.y);
    d.x = a.x + (proportion * (c.x-a.x));
    d.y = b.y;

    int rowsAB = std::round(d.y) - std::round(a.y);
    int rowsBC = std::round(c.y) - std::round(b.y);

    std::vector<CanvasPoint> leftUpperEdge = interpolateCanvasPoints(d, a, rowsAB+1);
    std::vector<CanvasPoint> rightUpperEdge = interpolateCanvasPoints(b, a, rowsAB+1);
    std::vector<CanvasPoint> leftLowerEdge = interpolateCanvasPoints(c, d, rowsBC+1);
    std::vector<CanvasPoint> rightLowerEdge = interpolateCanvasPoints(c, b, rowsBC+1);

    for (int i=0; i<rowsAB; i++){
        drawLine(window, leftUpperEdge[i], rightUpperEdge[i], triangleColour);
    }
    for (int i=0; i<rowsBC; i++){
        drawLine(window, leftLowerEdge[i], rightLowerEdge[i], triangleColour);
    }
    Colour white("white", 255, 255, 255);
    drawTriangle(window, canvasTriangle, white);
}
//interpolate top bottom, top right then rake start and end to find texture point

