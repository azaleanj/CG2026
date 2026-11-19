#pragma once

#include "RayTriangleIntersection.h"
#include "Renderer.h"
#include "FileLoader.h"

extern glm::vec3 lightPosition;

class RayTracedRenderer: public Renderer
{
public:
    void draw (DrawingWindow &window) override;
    RayTriangleIntersection getClosestValidIntersection (glm::vec3 camPosition, glm::vec3 rayDirection, std::size_t ignoreTriangles, float& uOut, float& vOut);
    std::vector<ModelTriangle> triangles;
    std::vector<Colour> palette;
    bool loadScene = false;
    bool checkShadow(RayTriangleIntersection& surfacePoint);

    std::vector<std::array<int,3>> triangleVertexIndices;
    std::vector<glm::vec3> vertexNormals;
    void calculateVertexNormals();

    static float calculateLighting(glm::vec3 point, glm::vec3 normal);

    void setShadingMode(int mode){
        shadingMode = mode;
    }
    int shadingMode = 3; //set flat as initial shading system

};
