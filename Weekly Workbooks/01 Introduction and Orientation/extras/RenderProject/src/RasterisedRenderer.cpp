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

void drawTextureLine(DrawingWindow &window, TextureMap &texture, CanvasPoint left, CanvasPoint right){

    if (left.x > right.x){
        std::swap(left, right);
    }
    int y = static_cast<int>(std::round(left.y));

    for (int column = static_cast<int>(std::ceil(left.x)); column <= std::floor(right.x); column++){

        float proportion = 0.0;

        if (right.x != left.x){
            proportion = (column - left.x) / (right.x - left.x);}

        // if proportion is 0 just use left texture point
        float textureX = left.texturePoint.x + (proportion * (right.texturePoint.x - left.texturePoint.x));
        float textureY = left.texturePoint.y + (proportion * (right.texturePoint.y - left.texturePoint.y));

        //finding index of the pixel in the continuous row of pixels using width of texture map
        int PixelIndex = std::round(textureX) + (std::round(textureY) * texture.width);

        //draw one line
        window.setPixelColour(column, y, texture.pixels[PixelIndex]);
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

std::vector<Colour> loadMtlFile (std::string filename){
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

std::vector<ModelTriangle> loadObjFile (std::string filename, float scale, const std::vector<Colour>& palette){
    std::ifstream file(filename);
    std::string lines;
    std::vector<ModelTriangle> triangles;
    std::vector<glm::vec3> vertices;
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
            //rmbr obj index starts with 1 and vector starts with 0
            int i0 = std::stoi(tokens[1])-1;
            int i1 = std::stoi(tokens[2])-1;
            int i2 = std::stoi(tokens[3])-1;
            triangles.push_back(ModelTriangle(vertices[i0], vertices[i1], vertices[i2], currentColour));
        }
    }
    return triangles;
}

CanvasPoint projectVertexOntoCanvasPoint (glm::vec3 cameraPosition, float focalLength, glm::vec3 vertexPosition){
    glm::vec3 relativePosition = vertexPosition - cameraPosition;
    float depth = 1/(-relativePosition.z);
    //front of the camera has negative v value (into the screen, away from us)
    float x = ((focalLength * relativePosition.x)/ -relativePosition.z)+ WIDTH/2;
    float y = (-(focalLength * relativePosition.y)/ -relativePosition.z)+ HEIGHT/2;

    CanvasPoint canvasPoint(x, y, depth);
    return canvasPoint;
}


void RasterisedRenderer::draw(DrawingWindow &window){
    //makes each row (height) and keeps the depth of each pixel for that row as 0 for now
    depthBuffer.assign(HEIGHT, std::vector<float>(WIDTH, 0.0));

    std::vector<Colour> palette = loadMtlFile(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\04 Wireframes and Rasterising\models\cornell-box.mtl)");
    std::vector<ModelTriangle> triangles = loadObjFile((R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\04 Wireframes and Rasterising\models\cornell-box.obj)"), 0.35, palette);

    glm::vec3 cameraPosition (0, 0, 4);
    float focalLength = 2.0;
    // Colour white("white", 255, 255, 255);

    for (std::size_t i = 0; i < triangles.size(); i++){
        CanvasPoint p0 = projectVertexOntoCanvasPoint(cameraPosition, focalLength, triangles[i].vertices[0]);
        CanvasPoint p1 = projectVertexOntoCanvasPoint(cameraPosition, focalLength, triangles[i].vertices[1]);
        CanvasPoint p2 = projectVertexOntoCanvasPoint(cameraPosition, focalLength, triangles[i].vertices[2]);
        int multiplier = 160;

        p0.x = ((p0.x - WIDTH/2)*multiplier) + WIDTH/2;
        p0.y = ((p0.y - HEIGHT/2)*multiplier) + HEIGHT/2;
        p1.x = ((p1.x - WIDTH/2)*multiplier) + WIDTH/2;
        p1.y = ((p1.y - HEIGHT/2)*multiplier) + HEIGHT/2;
        p2.x = ((p2.x - WIDTH/2)*multiplier) + WIDTH/2;
        p2.y = ((p2.y - HEIGHT/2)*multiplier) + HEIGHT/2;

        CanvasTriangle triangle(p0, p1, p2);
        drawFilledTriangle(window, triangle, triangles[i].colour);

    }
}

// CanvasPoint p1(160,10);
// p1.texturePoint = TexturePoint(195,5);
// CanvasPoint p2(300,230);
// p2.texturePoint = TexturePoint(395,380);
// CanvasPoint p3(10,150);
// p3.texturePoint = TexturePoint(65,330);
// CanvasTriangle triangle (p1,p2,p3);
// static TextureMap texture(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\03 Triangles and Textures\texture.ppm)");
// drawTextureMapTriangle(window, texture, triangle);
//     std::vector<Colour> palette = loadMtlFile(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\04 Wireframes and Rasterising\models\cornell-box.mtl)");
//     static bool loaded = false;
//     if (!loaded){
//         std::vector<ModelTriangle> triangles;
//         triangles = loadObjFile((R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\04 Wireframes and Rasterising\models\cornell-box.obj)"), 0.35, palette);
//         for (std::size_t i=0; i<triangles.size(); i++){
//             std::cout << triangles[i] << std::endl;
//         }
//         std::cout << std::flush;
//         loaded = true;
//         for (const ModelTriangle& triangle : triangles) {
//             std::cout << triangle << '\n';
//             std::cout << "Material: " << triangle.colour.name
//                       << " RGB: (" << triangle.colour.red << ", "
//                       << triangle.colour.green << ", "
//                       << triangle.colour.blue << ")\n\n";
//         }
//     }