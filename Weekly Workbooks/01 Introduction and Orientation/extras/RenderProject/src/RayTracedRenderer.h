#pragma once

#include "RayTriangleIntersection.h"
#include "Renderer.h"
#include "FileLoader.h"
#include "TextureMap.h"

extern glm::vec3 lightPosition;

class RayTracedRenderer: public Renderer
{
public:
    void draw (DrawingWindow &window) override;
    RayTriangleIntersection getClosestValidIntersection (glm::vec3 camPosition, glm::vec3 rayDirection, std::size_t ignoreTriangles, float& uOut, float& vOut);
    std::vector<ModelTriangle> triangles;
    std::vector<Colour> boxPalette;
    std::vector<Colour> spherePalette;
    std::vector<Colour> bunnyPalette;

    bool loadScene = false;
    bool checkShadow(RayTriangleIntersection& surfacePoint);
    bool softShadows = false;

    std::vector<std::array<int,3>> triangleVertexIndices;
    std::vector<glm::vec3> vertexNormals;
    void calculateVertexNormals();

    static float calculateLighting(glm::vec3 point, glm::vec3 normal);

    void setShadingMode(int mode){
        shadingMode = mode;
    }
    int shadingMode = 3; //set flat as initial shading system

    void appendObj(const std::string& objPath, float scale, const std::vector<Colour>& paletteObj, glm::vec3 translation = glm::vec3(0.0f));
    std::size_t sphereFirstTriangle = 0;
    std::size_t bunnyFirstTriangle = 0;

    float calculateSoftShadows (const RayTriangleIntersection& surfaceLight);

    glm::vec3 calculateReflectionVector(glm::vec3 incidence, glm::vec3 normal);

    uint32_t getSurfaceColour(const ModelTriangle& triangle, float u, float v);
    uint32_t makeEnvironmentMap(glm::vec3 direction);

private:
    TextureMap floorTexture;
    TextureMap environmentMap;

};
