#include "RasterisedRenderer.h"

#include <algorithm>
#include <cmath>
#include <CanvasPoint.h>
#include <Colour.h>
#include <sstream>
#include <fstream>

#include "CanvasTriangle.h"
#include "TextureMap.h"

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
    for (int i = 0; i < numberOfValues; i++){

        float spacingX = (to.x - from.x)/ static_cast<float>(numberOfValues - 1) ;
        float spacingY = (to.y - from.y)/ static_cast<float>(numberOfValues - 1) ;
        float spacingTextureX = (to.texturePoint.x - from.texturePoint.x) / static_cast<float>(numberOfValues -1);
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

void RasterisedRenderer::drawFilledTriangle(DrawingWindow &window, CanvasTriangle canvasTriangle, Colour triangleColour){

    SplitTriangle split = makeSplitTriangle(canvasTriangle);

    for (int i=0; i<=split.rowsAB; i++){
        drawLine(window, split.leftUpperEdge[i],split.rightUpperEdge[i], triangleColour);
    }
    for (int i=0; i<=split.rowsBC; i++){
        drawLine(window, split.leftLowerEdge[i], split.rightLowerEdge[i], triangleColour);
    }
    Colour white("white", 255, 255, 255);
    // drawTriangle(window, canvasTriangle, white);
}
//interpolate top bottom, top right then rake start and end to find texture point


void RasterisedRenderer::drawTextureLine(DrawingWindow &window, const TextureMap &texture, CanvasPoint left, CanvasPoint right)
{
    if (left.x > right.x){
        std::swap(left, right);
    }
    int y = static_cast<int>(std::round(left.y));

    for (int column = static_cast<int>(std::ceil(left.x)); column <= std::floor(right.x); column++)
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

void RasterisedRenderer::drawTextureMapTriangle (DrawingWindow &window, TextureMap texture, CanvasTriangle canvasTriangle){
    SplitTriangle split = makeSplitTriangle(canvasTriangle);

    for (int i = 0; i<= split.rowsAB; i++){
        drawTextureLine(window, texture, split.leftUpperEdge[i], split.rightUpperEdge[i]);
    }
    for (int i = 0; i<= split.rowsBC; i++){
        drawTextureLine(window, texture, split.leftLowerEdge[i], split.rightLowerEdge[i]);
    }
}

std::vector<Colour> RasterisedRenderer::loadMtlFile(std::string filename){
    std::ifstream file(filename);
    std::string lines;
    std::string name;
    std::vector<Colour> palette;

    while (std::getline(file,lines)){
        std::vector<std::string> tokens = split(lines,' ');
        std::string prefix = tokens[0];
        if (prefix == "newmtl"){
            name = tokens[1];
        } else if (prefix == "Kd")
        {
            float r = std::stof(tokens[1]);
            float g = std::stof(tokens[2]);
            float b = std::stof(tokens[3]);

            palette.push_back(Colour(name, static_cast<int>(r*255), static_cast<int>(g*255), static_cast<int>(b*255)));
        }
    }
    return palette;
}

std::vector<ModelTriangle> RasterisedRenderer::loadObjFile (std::string filename, float scale, const std::vector<Colour>& palette){
    std::ifstream file(filename);
    std::string lines;
    std::vector<ModelTriangle> triangles;
    std::vector<glm::vec3> vertices;
    std::vector<TexturePoint> texturePoints;
    Colour currentColour;

    if (!file){
        std::cerr << "Error loading file " << filename << std::endl;
        return triangles;
    }

    while (std::getline(file,lines)){
        std::vector<std::string> tokens = split(lines,' ');
        tokens.erase(std::remove(tokens.begin(), tokens.end(), ""), tokens.end());
        std::string prefix = tokens[0];
        if (prefix == "v"){
            float x = std::stof(tokens[1]) * scale;
            float y = std::stof(tokens[2]) * scale;
            float z = std::stof(tokens[3]) * scale;
            vertices.push_back(glm::vec3(x,y,z)); //3d point
        }
        if (prefix == "usemtl"){
            for (std::size_t i = 0; i < palette.size(); i++){
                if (palette[i].name == tokens[1]){
                    currentColour = palette[i];
                    break;
                }
            }
        }
        if (prefix == "f"){
            int vertexIndices[3];
            int textureIndices[3];

            for (int corner = 0; corner < 3; corner++){ // index assignment loop

                std::stringstream face(tokens[corner + 1]); //start from tokens[1]
                std::string vertexText;
                std::string textureText;

                std::getline(face, vertexText, '/');
                std::getline(face, textureText, '/');

                vertexIndices[corner] = std::stoi(vertexText) - 1;

                if (textureText.empty()) {
                    textureIndices[corner] = -1; // this face corner has no UV
                } else {
                    textureIndices[corner] = std::stoi(textureText) - 1;
                }
            }
            ModelTriangle triangle(vertices[vertexIndices[0]], vertices[vertexIndices[1]], vertices[vertexIndices[2]], currentColour);

            for (int corner = 0; corner < 3; corner++){
                //texture point assignment loop
                if (textureIndices[corner] >= 0){
                    triangle.texturePoints[corner] = texturePoints[textureIndices[corner]];
                }
            }

            triangles.push_back(triangle);
        }
        if (prefix == "vt"){
            texturePoints.push_back(TexturePoint(std::stof(tokens[1]), std::stof(tokens[2])));
        }
    }
    return triangles;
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

void RasterisedRenderer::lookAt(glm::vec3 target){
    glm::vec3 forward = glm::normalize(target - cameraPosition);
    glm::vec3 upright = glm::vec3(0.0, 1.0, 0.0);
    glm::vec3 right = glm::normalize(glm::cross(forward, upright));
    glm::vec3 up = glm::cross(right, forward);
    glm::vec3 back = -forward;

    cameraOrientation = glm::mat3(right, up, back); //x, y, z

}

void RasterisedRenderer::drawRasterisedScene(DrawingWindow &window){
    window.clearPixels();
    //makes each row (height) and keeps the depth of each pixel for that row as 0 for now
    depthBuffer.assign(HEIGHT, std::vector<float>(WIDTH, 0.0));

    static TextureMap floorTexture(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\05 Navigation and Transformation\models\texture.ppm)");
    std::vector<Colour> palette = loadMtlFile(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\05 Navigation and Transformation\models\textured-cornell-box.mtl)");
    std::vector<ModelTriangle> triangles = loadObjFile((R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\05 Navigation and Transformation\models\textured-cornell-box.obj)"), 0.35, palette);

    float focalLength = 250.0;
    // Colour white("white", 255, 255, 255);
    if (orbiting){
        float angle = 0.01;
        glm::vec3 middle(0.0,0.0,0.0);

        glm::mat3 orbit(std::cos(angle), 0,  -std::sin(angle), 0, 1, 0, std::sin(angle),0, std::cos(angle));
        glm::vec3 cameraDistance = cameraPosition - middle;
        cameraPosition = middle + (orbit * cameraDistance);
        lookAt(middle);
    }

    for (ModelTriangle& triangle : triangles) {
        CanvasPoint p0 = projectVertexOntoCanvasPoint(focalLength, triangle.vertices[0]);
        CanvasPoint p1 = projectVertexOntoCanvasPoint(focalLength, triangle.vertices[1]);
        CanvasPoint p2 = projectVertexOntoCanvasPoint(focalLength, triangle.vertices[2]);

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


// for (std::size_t i = 0; i < triangles.size(); i++){
//     CanvasPoint p0 = projectVertexOntoCanvasPoint(focalLength, triangles[i].vertices[0]);
//     CanvasPoint p1 = projectVertexOntoCanvasPoint(focalLength, triangles[i].vertices[1]);
//     CanvasPoint p2 = projectVertexOntoCanvasPoint(focalLength, triangles[i].vertices[2]);
//     int multiplier = 160;
//
//     p0.x = ((p0.x - WIDTH/2)*multiplier) + WIDTH/2;
//     p0.y = ((p0.y - HEIGHT/2)*multiplier) + HEIGHT/2;
//     p1.x = ((p1.x - WIDTH/2)*multiplier) + WIDTH/2;
//     p1.y = ((p1.y - HEIGHT/2)*multiplier) + HEIGHT/2;
//     p2.x = ((p2.x - WIDTH/2)*multiplier) + WIDTH/2;
//     p2.y = ((p2.y - HEIGHT/2)*multiplier) + HEIGHT/2;
//
//     CanvasTriangle triangle(p0, p1, p2);
//     drawFilledTriangle(window, triangle, triangles[i].colour);