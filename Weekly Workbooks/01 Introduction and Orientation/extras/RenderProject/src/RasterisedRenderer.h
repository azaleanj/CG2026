#pragma once

#include "Renderer.h"
#include "CanvasPoint.h"
#include "CanvasTriangle.h"
#include "TextureMap.h"
#include "FileLoader.h"
#include <vector>

class RasterisedRenderer: public Renderer
{
public:
    void draw(DrawingWindow &window) override;
    std::vector<Colour> palette;
    std::vector<ModelTriangle> triangles;

    void drawRasterisedScene(DrawingWindow &window);
    std::vector<CanvasPoint> line(float fromX, float toX, float fromY, float toY);
    void drawLine(DrawingWindow& window, CanvasPoint from, CanvasPoint to, Colour lineColour);
    void drawTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour);
    std::vector<CanvasPoint> interpolateCanvasPoints(CanvasPoint from, CanvasPoint to, int numberOfValues);
    void drawFilledTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour);
    std::vector<std::vector<float>> depthBuffer;
    CanvasPoint projectVertexOntoCanvasPoint(float focalLength, glm::vec3 vertexPosition);
    void drawTextureLine(DrawingWindow& window,const TextureMap& texture,CanvasPoint left, CanvasPoint right);

    struct SplitTriangle{
        std::vector<CanvasPoint> leftUpperEdge;
        std::vector<CanvasPoint> rightUpperEdge;
        std::vector<CanvasPoint> leftLowerEdge;
        std::vector<CanvasPoint> rightLowerEdge;
        int rowsAB;
        int rowsBC;
        CanvasPoint a;
        CanvasPoint b;
        CanvasPoint c;
        CanvasPoint d;
    };
    SplitTriangle makeSplitTriangle(CanvasTriangle canvasTriangle);
    void drawTextureMapTriangle (DrawingWindow &window, const TextureMap &texture, CanvasTriangle canvasTriangle);
    bool loadScene = false;

    std::size_t sphereFirstTriangle = 0;
    std::size_t bunnyFirstTriangle = 0;
    std::vector<Colour> boxPalette;
    std::vector<Colour> spherePalette;
    std::vector<Colour> bunnyPalette;


    void drawHorizontalSpan(DrawingWindow &window, CanvasPoint left, CanvasPoint right, uint32_t pixelColour);
};
