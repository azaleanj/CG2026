#pragma once

#include "RayTriangleIntersection.h"
#include "Renderer.h"

extern glm::vec3 lightPosition;

class RayTracedRenderer: public Renderer
{
public:
    void draw (DrawingWindow &window) override;
    RayTriangleIntersection getClosestValidIntersection (glm::vec3 camPosition, glm::vec3 rayDirection, std::size_t ignoreTriangles);
    std::vector<ModelTriangle> triangles;
    std::vector<Colour> palette;
    bool checkShadow(RayTriangleIntersection& surfacePoint);

};
