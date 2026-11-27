#include "RayTracedRenderer.h"

#include "RasterisedRenderer.h"
#include "RayTriangleIntersection.h"
#include "FileLoader.h"

RayTriangleIntersection RayTracedRenderer::getClosestValidIntersection(glm::vec3 cameraPosition, glm::vec3 rayDirection, std::size_t ignoreTriangle, float& uOut, float& vOut){
    const std::size_t noTriangle = std::numeric_limits<std::size_t>::max();

    rayDirection = glm::normalize(rayDirection);
    float closestTValue = std::numeric_limits<float>::max();
    RayTriangleIntersection closestIntersection;
    closestIntersection.distanceFromCamera = std::numeric_limits<float>::max();
    closestIntersection.triangleIndex = noTriangle;


    for (std::size_t i = 0; i < triangles.size(); i++){
        if (i == ignoreTriangle){continue;} //skip over surface triangle

        const ModelTriangle& triangle = triangles[i];
        glm::vec3 e0 = triangle.vertices[1] - triangle.vertices[0];
        glm::vec3 e1 = triangle.vertices[2] - triangle.vertices[0];
        glm::vec3 SPVector = cameraPosition - triangle.vertices[0];
        glm::mat3 DEMatrix(-rayDirection, e0, e1);
        glm::vec3 possibleSolution = glm::inverse(DEMatrix) * SPVector;

        float t = possibleSolution.x;
        float u = possibleSolution.y;
        float v = possibleSolution.z;

        bool inTriangle = (u >= 0.0) && (u <= 1.0) && (v >= 0.0) && (v <= 1.0) && (u + v) <= 1.0;

        if (!inTriangle || t<0){continue;}

        if (t < closestTValue){
            closestTValue = t;

            glm::vec3 intersectionPoint = cameraPosition + t * rayDirection;

            closestIntersection = RayTriangleIntersection(intersectionPoint, t, triangle, i);

            uOut = u; //reference variables
            vOut = v;
        }
    }
    return closestIntersection;
}

bool RayTracedRenderer::checkShadow(RayTriangleIntersection& surfaceTriangle){
    float tinySpace = 0.001;
    glm::vec3 surfaceToLight = lightPosition - surfaceTriangle.intersectionPoint;
    glm::vec3 shadowDirection = glm::normalize(surfaceToLight);

    glm::vec3 shadowOrigin = surfaceTriangle.intersectionPoint + shadowDirection * tinySpace;//so it doesnt hit itself

    float distanceToLight = glm::length(lightPosition - shadowOrigin);
    float u, v;
    RayTriangleIntersection blocked = getClosestValidIntersection(shadowOrigin, shadowDirection, surfaceTriangle.triangleIndex, u, v);

    const std::size_t noTriangle = std::numeric_limits<std::size_t>::max();

    return blocked.triangleIndex != noTriangle && blocked.distanceFromCamera < distanceToLight;
}

float calculateProximityLighting (glm::vec3 surfacePoint){
    float pi = 3.14159265358979323846;
    float lightStrength = 4;

    float distanceToLight = glm::length(lightPosition - surfacePoint);
    if (distanceToLight == 0) {distanceToLight = 0.001;}


    float brightness = lightStrength / (pi * distanceToLight * distanceToLight);

    if (brightness > 1){brightness = 1;} //make max brightness

    return brightness;
}

float calculateIncidenceLighting (glm::vec3 surfacePoint, glm::vec3 normal){
    glm::vec3 lightDirectionVector = lightPosition - surfacePoint;
    if (glm::length(lightDirectionVector) == 0.0f) return 0.0f;
    float lightIntensity = glm::dot (glm::normalize(normal), glm::normalize(lightDirectionVector));
    return std::max(0.0f, lightIntensity);
}


float calculateSpecularLighting (glm::vec3 surfacePoint, glm::vec3 normal, float exponent){
    glm::vec3 N = glm::normalize(normal);
    glm::vec3 incidence = glm::normalize(surfacePoint - lightPosition);
    glm::vec3 view = glm::normalize(cameraPosition - surfacePoint);

    if (glm::length(incidence) == 0.0f) return 0.0f;
    if (glm::length(view) == 0.0f)return 0.0f;

    glm::vec3 reflection = incidence - ((2.0f * N)* (glm::dot(incidence, N)));

    float reflectionView = glm::dot(reflection, view);
    float specular = glm::pow(reflectionView, exponent);

    return specular;
}

void RayTracedRenderer::calculateVertexNormals(){
    //find how many vertices are there
    std::size_t vertexCount = 0;
    for (std::array<int, 3> indices : triangleVertexIndices){
        for (int index : indices){
            vertexCount = std::max(vertexCount, static_cast<std::size_t>(index + 1));
        }
    }
    vertexNormals.resize(vertexCount);

    for (std::size_t i =0; i< triangles.size(); i++){
        glm::vec3 faceNormal = glm::normalize(triangles[i].normal);

        for (int corner = 0; corner < 3; corner++){
            int vertexIndex = triangleVertexIndices[i][corner];
            //if more than 1 triangle share the same corner obj index, the normals are added up
            vertexNormals[vertexIndex] += faceNormal;
        }
    }
    for (glm::vec3& vertexNormal : vertexNormals){
        if (glm::length(vertexNormal) > 0){
            vertexNormal = glm::normalize(vertexNormal);
        }
    }
}

float RayTracedRenderer::calculateLighting(glm::vec3 point, glm::vec3 normal){
    float proximity = calculateProximityLighting(point);
    float incidence = calculateIncidenceLighting(point, normal);
    float specular = calculateSpecularLighting(point, normal, 200);
    float brightness = glm::clamp(proximity * (incidence + specular), 0.0f, 1.0f);

    return brightness;
}

float RayTracedRenderer::calculateSoftShadows(const RayTriangleIntersection& surfaceTriangle){
    int lightGridSize = softShadows? 6 : 1; // if yes, give more light points : if no
    float lightRadius = softShadows? 0.2: 0.0; //bigger radius, softer shadows
    float tinySpace = 0.001;
    int visibleLightPoint = 0;
    const std::size_t noTriangle = std::numeric_limits<std::size_t>::max();

    for (int row = 0; row < lightGridSize; row++){
        for (int column = 0; column < lightGridSize; column++){
            //we want a flat light
            float softRadiusX = (column - (lightGridSize - 1)/ 2.0) * lightRadius;
            float softRadiusZ = (row - (lightGridSize - 1)/ 2.0) * lightRadius;

            glm::vec3 lightPoint = lightPosition + glm::vec3(softRadiusX, 0.0, softRadiusZ);

            glm::vec3 surfaceToLightPoint = lightPoint - surfaceTriangle.intersectionPoint;
            float distanceToLight = glm::length(surfaceToLightPoint);
            glm::vec3 lightDirection = glm::normalize(surfaceToLightPoint);
            glm::vec3 shadowOrigin = surfaceTriangle.intersectionPoint + (lightDirection * tinySpace);//so it doesnt hit itself

            float u,v;
            RayTriangleIntersection shadowToLightRay = getClosestValidIntersection(shadowOrigin, lightDirection, surfaceTriangle.triangleIndex, u, v );

            if (shadowToLightRay.triangleIndex == noTriangle || shadowToLightRay.distanceFromCamera >= distanceToLight - tinySpace){
                visibleLightPoint++;
            }
        }
    }
    return static_cast<float>(visibleLightPoint)/ (lightGridSize * lightGridSize);
}


void RayTracedRenderer::draw (DrawingWindow &window){
    std::vector<std::array<int, 3>> boxIds;
    std::vector<std::array<int, 3>> sphereIds;
    if (!loadScene){
        boxPalette = loadMtlFile(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\05 Navigation and Transformation\models\textured-cornell-box.mtl)");
        spherePalette = boxPalette; //temp
        std::vector<ModelTriangle> boxTriangles = triangles = loadObjFile((R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\05 Navigation and Transformation\models\textured-cornell-box.obj)"), 0.35, boxPalette, boxIds);
        std::vector<ModelTriangle> sphereTriangles = loadObjFile((R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\07 Lighting and Shading\resources\sphere.obj)"), 0.35, spherePalette, sphereIds);

        floorTexture = TextureMap(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\05 Navigation and Transformation\models\texture.ppm)");

        //boxIds = long list of the lists of 3 item sets representing all the boxes
        int sphereIndexOffset = 0;
        for (std::array<int, 3>& boxIndices: boxIds){
            for (int index : boxIndices){
                sphereIndexOffset = std::max(sphereIndexOffset, index + 1);
            }
        }
        for (std::array<int,3>& sphereIndices: sphereIds){
            for (int& index : sphereIndices){
                index += sphereIndexOffset;
            }
        }
        glm::vec3 spherePosition(-0.5, -0.8, 0.4);
        for (ModelTriangle& triangle : sphereTriangles){
            for (glm::vec3& vertex : triangle.vertices){
                vertex += spherePosition;
            }
        }

        sphereFirstTriangle = boxTriangles.size();

        triangles = boxTriangles;
        triangles.insert(triangles.end(), sphereTriangles.begin(), sphereTriangles.end());

        triangleVertexIndices = boxIds;
        triangleVertexIndices.insert(triangleVertexIndices.end(), sphereIds.begin(), sphereIds.end());

        calculateVertexNormals();
        loadScene = true;
    }
    const std::size_t noTriangle = std::numeric_limits<std::size_t>::max();
    window.clearPixels();


    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            glm::vec3 cameraRay(x-WIDTH/2,HEIGHT/2 - y,-focalLength); //rmbr y is opposite

            //to make camera-ray to world-ray, times with inverse of camera orientation

            glm::vec3 rayDirection = cameraRay * glm::inverse(cameraOrientation);
            rayDirection = glm::normalize(rayDirection);

            float u, v;
            RayTriangleIntersection closestIntersection = getClosestValidIntersection(cameraPosition, rayDirection, noTriangle, u, v);

            if (closestIntersection.triangleIndex == noTriangle){continue;}

            const std::size_t& triangleIndex = closestIntersection.triangleIndex;
            const ModelTriangle& triangle = closestIntersection.intersectedTriangle;

            float w = 1.0f - u - v;

            glm::vec3 normalv0 = vertexNormals[triangleVertexIndices[triangleIndex][0]];
            glm::vec3 normalv1 = vertexNormals[triangleVertexIndices[triangleIndex][1]];
            glm::vec3 normalv2 = vertexNormals[triangleVertexIndices[triangleIndex][2]];

            float brightness;
            const bool validSphere = triangleIndex >= sphereFirstTriangle;

            if (!validSphere || shadingMode == 3){ //flat
                brightness = calculateLighting(closestIntersection.intersectionPoint, closestIntersection.intersectedTriangle.normal);
            }
            else if (validSphere && shadingMode == 4){ //guaraud
                float brightnessv0 = calculateLighting(triangle.vertices[0], normalv0);
                float brightnessv1 = calculateLighting(triangle.vertices[1], normalv1);
                float brightnessv2 = calculateLighting(triangle.vertices[2], normalv2);

                brightness = w * brightnessv0 + u * brightnessv1 + v * brightnessv2;
            }
            else if (validSphere && shadingMode == 5){ //phong
                glm::vec3 pixelNormal = glm::normalize(w * normalv0 + u * normalv1 + v * normalv2);
                brightness = calculateLighting(closestIntersection.intersectionPoint, pixelNormal);
            }

            float softShadow = calculateSoftShadows(closestIntersection);
            float ambient = 0.1f;

            brightness = std::max(ambient, brightness * softShadow);
            brightness = glm::clamp(brightness, 0.0f, 1.0f);

            int baseRed = triangle.colour.red;
            int baseGreen = triangle.colour.green;
            int baseBlue = triangle.colour.blue;

            if (triangle.colour.name == "Cobbles"){
                float texX = w * triangle.texturePoints[0].x + u * triangle.texturePoints[1].x + v * triangle.texturePoints[2].x;
                float texY = w * triangle.texturePoints[0].y + u * triangle.texturePoints[1].y + v * triangle.texturePoints[2].y;

                int textureX = static_cast<int>(texX * (floorTexture.width -1));
                textureX = ((textureX % floorTexture.width) + floorTexture.width) % floorTexture.width;
                int textureY = static_cast<int>((1.0 - texY) * (floorTexture.height -1));
                textureY = ((textureY % floorTexture.height) + floorTexture.height) % floorTexture.height;

                uint32_t texturePixel = floorTexture.pixels[textureY * floorTexture.width + textureX];
                baseRed = (texturePixel >> 16) & 0xFF; //unpack colors
                baseGreen = (texturePixel >> 8) & 0xFF;
                baseBlue = (texturePixel >> 0) & 0xFF;
            }

            int red = glm::clamp((baseRed) * brightness, 0.0f, 250.0f);
            int green = glm::clamp((baseGreen) * brightness, 0.0f, 250.0f);
            int blue = glm::clamp((baseBlue) * brightness, 0.0f, 250.0f);

            uint32_t pixelColour = static_cast<uint32_t>(red << 16) + static_cast<uint32_t>(green << 8) + static_cast<uint32_t>(blue);
            window.setPixelColour(x, y, pixelColour);

        }
    }
}


// r = p0 + u(p1-p0) + v(p2-p0), r is point in triangle
    // any position along ray is r = camPosition + scalar * rayDirection(unit vector)
//[t, u, v] = glm::inverse[-d.x, -d.y, -d.z, e0.x, e0.y, e0.z, e1.x, e1.y, e1.z ] . [s.x - p0.x, s.y - p0.y, s.z - p0.z],


//n = (v1-v0) x (v2-v0)
//compare normal and vector to _daylight
// if parallel = 1, perpendicular = 0, normal points away = negative

//specular spread. see how far view angle is from perfect mirror light reflection R. closer it is, brighter the pixel
//calculate dot product between reflection r and view v ( 1 identical, full brightness. 0 perpendicular, no brightness)
// (r.v)^n where n is how glossy or matte we want it to appear. large n, less spread
//reflection vector = incidence vector - 2 N(incidence vector . N )


//calculate vertex normals = average of surface normal of the adjacent faces
//now we have two brightnesses. we interpolate between the brightnesses of the two
//within triangle, interpolate


//later we change the parsing function to append so that we can build multiple obj files


// instead of interpolating the colors and brightness we interpolate the vertex normal themselves
// now every point on the triangle has a unique normal

