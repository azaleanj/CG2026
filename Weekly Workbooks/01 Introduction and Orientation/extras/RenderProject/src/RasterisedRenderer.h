#pragma once

#include "Renderer.h"
#include "CanvasPoint.h"
#include "CanvasTriangle.h"
#include "TextureMap.h"
#include <vector>

class RasterisedRenderer: public Renderer
{
public:
    void draw(DrawingWindow &window) override;
    void drawRasterisedScene(DrawingWindow &window);
    std::vector<CanvasPoint> line(float fromX, float toX, float fromY, float toY);
    void drawLine(DrawingWindow& window, CanvasPoint from, CanvasPoint to, Colour lineColour);
    void drawTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour);
    std::vector<CanvasPoint> interpolateCanvasPoints(CanvasPoint from, CanvasPoint to, int numberOfValues);
    void drawFilledTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour);
    std::vector<std::vector<float>> depthBuffer;
    glm::vec3 cameraPosition{0.0,0.0,4.0};
    glm::mat3 cameraOrientation{1, 0, 0, 0, 1, 0, 0, 0, 1};
    CanvasPoint projectVertexOntoCanvasPoint(float focalLength, glm::vec3 vertexPosition);
    void lookAt(glm::vec3 target);
    bool orbiting = false;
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
    void drawTextureMapTriangle (DrawingWindow &window, TextureMap texture, CanvasTriangle canvasTriangle);
    static std::vector<Colour> loadMtlFile (std::string filename);
    static std::vector<ModelTriangle> loadObjFile (std::string filename, float scale, const std::vector<Colour>& palette);

};
