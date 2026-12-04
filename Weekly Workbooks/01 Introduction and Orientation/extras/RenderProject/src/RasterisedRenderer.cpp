#include "RasterisedRenderer.h"

#include <algorithm>
#include <cmath>
#include <CanvasPoint.h>
#include <Colour.h>
#include <sstream>
#include <fstream>

#include "CanvasTriangle.h"
#include "TextureMap.h"
#include "FileLoader.h"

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
    for (std::size_t i = 0; i < lineValues.size(); i++) {
        int x = static_cast<int>(std::lround(lineValues[i].x));
        int y = static_cast<int>(std::lround(lineValues[i].y));
        float depthProportion = 0.0f;
        if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
            if (lineValues.size()>1){
                depthProportion = static_cast<float>(i)/ static_cast<float>(lineValues.size() - 1);
            }

            float depth = from.depth + (depthProportion * (to.depth - from.depth));

            if (depth > depthBuffer[y][x]){
                depthBuffer[y][x] = depth;
                window.setPixelColour(x,y,pixelColour);
            }
        }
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


std::vector<CanvasPoint> RasterisedRenderer::interpolateCanvasPoints(CanvasPoint from, CanvasPoint to, int numberOfValues){
    std::vector<CanvasPoint> triangleEdge;
    if (numberOfValues <= 0) return triangleEdge;
    if (numberOfValues == 1) {
        triangleEdge.push_back(from);
        return triangleEdge;
    }
    for (int i = 0; i < numberOfValues; i++){

        float spacingX = (to.x - from.x)/ static_cast<float>(numberOfValues - 1) ;
        float spacingY = (to.y - from.y)/ static_cast<float>(numberOfValues - 1) ;
        float spacingTextureX = (to.texturePoint.x - from.texturePoint.x) / static_cast<float>(numberOfValues-1);
        float spacingTextureY = (to.texturePoint.y - from.texturePoint.y) / static_cast<float>(numberOfValues-1);
        float pointsX = from.x + (float(i) * spacingX);
        float pointsY = from.y + (float(i) * spacingY);
        float texturePointsX = from.texturePoint.x + (float(i) * spacingTextureX);
        float texturePointsY = from.texturePoint.y + (float(i) * spacingTextureY);

        float spacingDepth = (to.depth - from.depth)/ static_cast<float>(numberOfValues - 1);

        CanvasPoint points (pointsX, pointsY);
        points.texturePoint.x = texturePointsX;
        points.texturePoint.y = texturePointsY;
        points.depth = from.depth + (i * spacingDepth);

        triangleEdge.push_back(points);
    }
    return triangleEdge;
}

RasterisedRenderer::SplitTriangle RasterisedRenderer::makeSplitTriangle(CanvasTriangle canvasTriangle){
    CanvasPoint a = canvasTriangle.vertices[0]; //this will come with everyth inc texturepoint!
    CanvasPoint b = canvasTriangle.vertices[1];
    CanvasPoint c = canvasTriangle.vertices[2];
    if (a.y>b.y) std::swap(a,b);
    if (a.y>c.y) std::swap(a,c);
    if (b.y>c.y) std::swap(b,c);

    // up to down: a,b,c ; c has largest y value

    CanvasPoint d;
    float proportion = (b.y - a.y) / (c.y - a.y);
    d.x = a.x + (proportion * (c.x-a.x));
    d.texturePoint.x = a.texturePoint.x + (proportion * (c.texturePoint.x - a.texturePoint.x));
    d.texturePoint.y = a.texturePoint.y + (proportion * (c.texturePoint.y - a.texturePoint.y));
    d.y = b.y;
    d.depth = a.depth + (proportion * (c.depth - a.depth));
    SplitTriangle split;

    split.rowsAB = std::round(d.y) - std::round(a.y);
    split.rowsBC = std::round(c.y) - std::round(b.y);

    split.leftUpperEdge = interpolateCanvasPoints(d, a, split.rowsAB+1);
    split.rightUpperEdge = interpolateCanvasPoints(b, a, split.rowsAB+1);
    split.leftLowerEdge = interpolateCanvasPoints(c, d, split.rowsBC+1);
    split.rightLowerEdge = interpolateCanvasPoints(c, b, split.rowsBC+1);

    split.a = a;
    split.b = b;
    split.c = c;
    split.d = d;

    return split;
}

void RasterisedRenderer::drawHorizontalSpan(DrawingWindow &window, CanvasPoint left, CanvasPoint right, uint32_t pixelColour) {//optimise

    if (!std::isfinite(left.x) || !std::isfinite(right.x) || !std::isfinite(left.y)) {
        return;
        }

    if (left.x > right.x) std::swap(left, right);
    const float row = std::round(left.y);
    if (row < 0.0f || row >= HEIGHT) return;

    const int y = static_cast<int>(row);

    const float first = std::max(0.0f, std::ceil(left.x));
    const float last = std::min(static_cast<float>(WIDTH - 1), std::floor(right.x));

    if (first > last) return;

    const int firstX = static_cast<int>(first);
    const int lastX = static_cast<int>(last);
    const float spanWidth = right.x - left.x;
    const float depthChange = right.depth - left.depth;

    for (int x = firstX; x <= lastX; ++x) {
        //use ori endpoints
        const float t = spanWidth > 0.0f ? (x - left.x) / spanWidth : 0.0f;
        const float depth = left.depth + t * depthChange;

        if (depth > depthBuffer[y][x]) {
            depthBuffer[y][x] = depth;
            window.setPixelColour(x, y, pixelColour);
        }
    }
}

void RasterisedRenderer::drawFilledTriangle(
    DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour) {

    const uint32_t pixelColour = (static_cast<uint32_t>(triangleColour.red) << 16) + (static_cast<uint32_t>(triangleColour.green) << 8) + static_cast<uint32_t>(triangleColour.blue);
    const SplitTriangle split = makeSplitTriangle(canvasTriangle);

    for (int i = 0; i <= split.rowsAB; ++i) {
        drawHorizontalSpan(window, split.leftUpperEdge[i], split.rightUpperEdge[i], pixelColour);
    }
    for (int i = 0; i <= split.rowsBC; ++i) {
        drawHorizontalSpan(window, split.leftLowerEdge[i], split.rightLowerEdge[i], pixelColour);
    }
}
//interpolate top bottom, top right then rake start and end to find texture point


void RasterisedRenderer::drawTextureLine(DrawingWindow &window, const TextureMap &texture, CanvasPoint left, CanvasPoint right)
{
    if (left.x > right.x){
        std::swap(left, right);
    }
    int y = static_cast<int>(std::round(left.y));

    if (y<0 || y>=HEIGHT){return;}
    const int firstColumn = std::max(0, static_cast<int>(std::ceil(left.x)));
    const int lastColumn = std::min(WIDTH - 1, static_cast<int>(std::floor(right.x)));

    for (int column = firstColumn; column <= lastColumn; column++)
    {
        float proportion = 0.0;

        if (right.x != left.x){
            proportion = (column - left.x) / (right.x - left.x);}

        // if proportion is 0 just use left texture point
        int textureX = static_cast<int>(std::lround(left.texturePoint.x + proportion * (right.texturePoint.x - left.texturePoint.x)));
        textureX = ((textureX % texture.width) + texture.width) % texture.width;
          //double modulo handles -ve values

        int textureY = static_cast<int>(std::lround(left.texturePoint.y + proportion * (right.texturePoint.y - left.texturePoint.y)));
        textureY = ((textureY % texture.height) + texture.height) % texture.height;

        float depth = left.depth + (proportion * (right.depth - left.depth));

        if (depth > depthBuffer[y][column]){
            depthBuffer[y][column] = depth;

            //finding index of the pixel in the continuous row of pixels using width of texture map
            int pixelIndex = std::round(textureX) + (std::round(textureY) * texture.width);

            //draw one line
            window.setPixelColour(column, y, texture.pixels[pixelIndex]);
        }
    }
}

void RasterisedRenderer::drawTextureMapTriangle (DrawingWindow &window, const TextureMap &texture, CanvasTriangle canvasTriangle){
    SplitTriangle split = makeSplitTriangle(canvasTriangle);

    for (int i = 0; i<= split.rowsAB; i++){
        drawTextureLine(window, texture, split.leftUpperEdge[i], split.rightUpperEdge[i]);
    }
    for (int i = 0; i<= split.rowsBC; i++){
        drawTextureLine(window, texture, split.leftLowerEdge[i], split.rightLowerEdge[i]);
    }
}


CanvasPoint RasterisedRenderer::projectVertexOntoCanvasPoint (float focalLength, glm::vec3 vertexPosition){
    glm::vec3 cameraToVertex = vertexPosition - cameraPosition;
    glm::vec3 adjustedVector = cameraToVertex * cameraOrientation;
    float depth = 1/(-adjustedVector.z);
    //front of the camera has negative v value (into the screen, away from us)
    float x = ((focalLength * adjustedVector.x)/ -adjustedVector.z)+ WIDTH/2;
    float y = (-(focalLength * adjustedVector.y)/ -adjustedVector.z)+ HEIGHT/2;

    CanvasPoint canvasPoint(x, y, depth);
    return canvasPoint;
}


void RasterisedRenderer::drawRasterisedScene(DrawingWindow &window)
{
    std::vector<std::array<int, 3>> boxIds;
    std::vector<std::array<int, 3>> sphereIds;
    std::vector<std::array<int, 3>> bunnyIds;


    if (!loadScene)
    {
        boxPalette = loadMtlFile(R"(models/textured-cornell-box.mtl)");
        spherePalette = loadMtlFile(R"(models/sphere/sphere.mtl)");
        bunnyPalette = loadMtlFile(R"(models/bunny/bunny.mtl)");

        std::vector<ModelTriangle> boxTriangles = loadObjFile((R"(models/textured-cornell-box.obj)"), 0.35, boxPalette, boxIds);
        std::vector<ModelTriangle> sphereTriangles = loadObjFile((R"(models/sphere/sphere.obj)"), 0.35, spherePalette, sphereIds);
        std::vector<ModelTriangle> bunnyTriangles = loadObjFile(R"(models/bunny/bunny.obj)", 0.25, bunnyPalette, bunnyIds);

        //boxIds = long list of the lists of 3 item sets representing all the boxes
        triangles = boxTriangles;
        sphereFirstTriangle = triangles.size();

        int nextVertexIndex = 0;
        for (const std::array<int,3>& indices : boxIds) {
            for (int index : indices) {
                nextVertexIndex = std::max(nextVertexIndex, index + 1);
            }
        }

        // one sphere
        int sphereVertexCount = 0;
        for (const std::array<int,3>& indices : sphereIds) {
            for (int index : indices) {
                sphereVertexCount = std::max(sphereVertexCount, index + 1);
            }
        }
        std::vector<glm::vec3> spherePositions =
        {{-0.5, -0.8, 0.4}, //the sphere in the box
        {-4.2, -0.8, 3.5},
        {-3.8, -1.0, 0.5},
        {-3.4, -0.5, 4.0},
    };
        std::vector<Colour> sphereMaterials ={
            Colour("Mirror", 255, 255, 255),
            Colour("Silver", 192, 192, 192),
            Colour("Gold", 255, 215, 0),
            Colour("Mirror", 255, 255, 255),
        };

        for (std::size_t sphereIndex = 0; sphereIndex < spherePositions.size(); sphereIndex++){
            const glm::vec3& position = spherePositions[sphereIndex];
            std::vector<ModelTriangle> placedTriangles = sphereTriangles;

            for (ModelTriangle& triangle : placedTriangles) {
                for (glm::vec3& vertex : triangle.vertices) {
                    vertex += position;
                }
                triangle.colour = sphereMaterials[sphereIndex];
            }

            std::vector<std::array<int, 3>> placedIds = sphereIds;
            for (std::array<int, 3>& indices : placedIds) {
                for (int& index : indices) {
                    index += nextVertexIndex;
                }
            }

            triangles.insert(triangles.end(), placedTriangles.begin(), placedTriangles.end());
            nextVertexIndex += sphereVertexCount;
        }

        glm::vec3 bunnyPosition(0.02, -0.1, 0);
        for (ModelTriangle& triangle : bunnyTriangles){
            for (glm::vec3& vertex : triangle.vertices){
                vertex += bunnyPosition;
            }
        }

        bunnyFirstTriangle = triangles.size();
        triangles.insert(triangles.end(), bunnyTriangles.begin(), bunnyTriangles.end());
        loadScene = true;
    }
    window.clearPixels();


    //makes each row (height) and keeps the depth of each pixel for that row as 0 for now
    depthBuffer.assign(HEIGHT, std::vector<float>(WIDTH, 0.0));

    static TextureMap floorTexture(R"(models/texture.ppm)");

    for (const ModelTriangle& triangle : triangles) {
        bool tooClose = false;
        for (const glm::vec3& vertex : triangle.vertices) {
            const glm::vec3 view = (vertex - cameraPosition) * cameraOrientation;
            if (!std::isfinite(view.z) || view.z >= -0.05f) {
                tooClose = true;
                break;
            }
        }
        if (tooClose) continue;
        CanvasPoint p0 = projectVertexOntoCanvasPoint(500.0f, triangle.vertices[0]);
        CanvasPoint p1 = projectVertexOntoCanvasPoint(500.0f, triangle.vertices[1]);
        CanvasPoint p2 = projectVertexOntoCanvasPoint(500.0f, triangle.vertices[2]);

        //make sure finite
        if (p0.depth <= 0.0f || p1.depth <= 0.0f || p2.depth <= 0.0f || !std::isfinite(p0.depth) || !std::isfinite(p1.depth) || !std::isfinite(p2.depth)) {
            continue;
            }
        const float area2 = (p1.x - p0.x) * (p2.y - p0.y) - (p1.y - p0.y) * (p2.x - p0.x);
        if (!std::isfinite(area2) || std::abs(area2) < 0.001f) continue;


        if (triangle.colour.name == "Cobbles") {
            p0.texturePoint.x = triangle.texturePoints[0].x * (floorTexture.width - 1);
            p0.texturePoint.y = (1.0 - triangle.texturePoints[0].y) * (floorTexture.height - 1);

            p1.texturePoint.x = triangle.texturePoints[1].x * (floorTexture.width - 1);
            p1.texturePoint.y = (1.0 - triangle.texturePoints[1].y) * (floorTexture.height - 1);

            p2.texturePoint.x = triangle.texturePoints[2].x * (floorTexture.width - 1);
            p2.texturePoint.y = (1.0 - triangle.texturePoints[2].y) * (floorTexture.height - 1);
        }

        CanvasTriangle canvasTriangle(p0, p1, p2);

        if (triangle.colour.name == "Cobbles") {
            drawTextureMapTriangle(window, floorTexture, canvasTriangle);
        } else {
            drawFilledTriangle(window, canvasTriangle, triangle.colour);
        }
    }
}
void RasterisedRenderer::draw(DrawingWindow &window)
{
    drawRasterisedScene(window);
}


