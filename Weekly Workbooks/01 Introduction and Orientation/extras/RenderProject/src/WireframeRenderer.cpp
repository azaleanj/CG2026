#include "WireframeRenderer.h"
#include "FileLoader.h"


void WireframeRenderer::draw(DrawingWindow& window) {
    if (!loadScene) {
        std::vector<std::array<int, 3>> dummyIndex;

        std::vector<Colour> palette = loadMtlFile(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\05 Navigation and Transformation\models\textured-cornell-box.mtl)");
        std::vector<ModelTriangle> triangles = loadObjFile((R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\05 Navigation and Transformation\models\textured-cornell-box.obj)"), 0.35, palette, dummyIndex);

        loadScene = true;
    }
    window.clearPixels();

    depthBuffer.assign(HEIGHT, std::vector<float>(WIDTH, 0.0f));

    std::vector<std::array<int, 3>> dummyIndex;

    for (const ModelTriangle& triangle : triangles) {
        CanvasPoint p0 = projectVertexOntoCanvasPoint(focalLength, triangle.vertices[0]);
        CanvasPoint p1 =projectVertexOntoCanvasPoint(focalLength, triangle.vertices[1]);
        CanvasPoint p2 =projectVertexOntoCanvasPoint(focalLength, triangle.vertices[2]);

        CanvasTriangle canvasTriangle(p0, p1, p2);

        drawTriangle(window, canvasTriangle, triangle.colour);
    }
}