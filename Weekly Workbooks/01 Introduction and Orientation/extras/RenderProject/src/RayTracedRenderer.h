#pragma once

#include "RayTriangleIntersection.h"
#include "Renderer.h"

extern glm::vec3 lightPosition;

class RayTracedRenderer: public Renderer
{
public:
    void draw (DrawingWindow &window) override;
    RayTriangleIntersection getClosestValidIntersection (glm::vec3 camPosition, glm::vec3 rayDirection, std::size_t ignoreTriangles);
    glm::vec3 cameraPosition{0.0,0.0,4.0};
    glm::mat3 cameraOrientation{1, 0, 0, 0, 1, 0, 0, 0, 1};
    std::vector<ModelTriangle> triangles;
    std::vector<Colour> palette;
    bool checkShadow(RayTriangleIntersection& surfacePoint);

};
