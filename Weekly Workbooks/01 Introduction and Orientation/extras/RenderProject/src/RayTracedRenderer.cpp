#include "RayTracedRenderer.h"

#include "RasterisedRenderer.h"
#include "RayTriangleIntersection.h"
#include "FileLoader.h"

RayTriangleIntersection RayTracedRenderer::getClosestValidIntersection(glm::vec3 cameraPosition, glm::vec3 rayDirection, std::size_t ignoreTriangle, float& uOut, float& vOut, bool glassOnly){
    const std::size_t noTriangle = std::numeric_limits<std::size_t>::max();

    rayDirection = glm::normalize(rayDirection);
    float closestTValue = std::numeric_limits<float>::max();
    RayTriangleIntersection closestIntersection;
    closestIntersection.distanceFromCamera = std::numeric_limits<float>::max();
    closestIntersection.triangleIndex = noTriangle;


    for (std::size_t i = 0; i < triangles.size(); i++){
        if (i == ignoreTriangle){continue;} //skip over surface triangle

        if (ignoreTriangle >= sphereFirstTriangle && ignoreTriangle < bunnyFirstTriangle && i>=sphereFirstTriangle && i<bunnyFirstTriangle){
            continue; //when checking through sphere triangles, ignore other sphere triangles
        }

        const ModelTriangle& triangle = triangles[i];

        if (glassOnly && triangle.colour.name != "Red"){continue;}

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
    float lightStrength = 8;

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

glm::vec3 RayTracedRenderer::calculateReflectionVector(glm::vec3 incidence, glm::vec3 normal){
    //angle of incidence = angle of reflection relative to the normal
    // cast ray hits mirrored surface, color of pixel on image plane depends on what the bounced ray hits

    //vector of reflection (Rr) = Ri - 2 N ( Ri . N )
    float incidenceNormal = glm::dot(incidence, normal);

    glm::vec3 reflection = incidence - 2.0f * normal * incidenceNormal;

    return reflection;
}

uint32_t RayTracedRenderer::getSurfaceColour(const ModelTriangle& triangle, float u, float v){ //make into reusable function for mirror to use
    if (triangle.colour.name != "Cobbles"){ //everything, normal colours
        return static_cast<uint32_t>(triangle.colour.red << 16) + static_cast<uint32_t>(triangle.colour.green << 8) + static_cast<uint32_t>(triangle.colour.blue);
    }
    float w = 1.0f - u - v;

    float texX = w * triangle.texturePoints[0].x + u * triangle.texturePoints[1].x + v * triangle.texturePoints[2].x;
    float texY = w * triangle.texturePoints[0].y + u * triangle.texturePoints[1].y + v * triangle.texturePoints[2].y;

    int textureX = static_cast<int>(texX * (floorTexture.width -1));
    textureX = ((textureX % floorTexture.width) + floorTexture.width) % floorTexture.width;
    int textureY = static_cast<int>((1.0 - texY) * (floorTexture.height -1));
    textureY = ((textureY % floorTexture.height) + floorTexture.height) % floorTexture.height;

    return floorTexture.pixels[textureY * floorTexture.width + textureX];
}

uint32_t RayTracedRenderer::makeEnvironmentMap(glm::vec3 direction){
    if (!environmentMapEnabled) return 0x000000u;
    direction = glm::normalize(direction);
    float pi = 3.14159265358979323846;
    float latitude = 0.5 - (asin(direction.y/ pi));
    float longitude = (-(atan2(direction.z,direction.x)))/ (2.0 * pi);

    int width = static_cast<int>(environmentMap.width);
    int height = static_cast<int>(environmentMap.height);

    int pixelX = static_cast<int>(longitude * width);
    int x = ((pixelX % width) + width) % width;

    int pixelY = static_cast<int>(latitude * height); //top and bottom of map has an ending, thus we have to clamp
    int y = glm::clamp(pixelY, 0, height-1);

    return environmentMap.pixels[y * width + x];
}

std::vector<glm::vec2> makeMaskPoints (const TextureMap& mask){
    std::vector<glm::vec2> points;

    for (int y = 0; y < mask.height; y++){
        for (int x = 0; x < mask.width; x++){
            uint32_t colour = mask.pixels[y * mask.width + x];
            //unpack
            int red = (colour >> 16) & 0xFF; //unpack colors
            int green = (colour >> 8) & 0xFF;
            int blue = (colour >> 0) & 0xFF;

            int brightness = (red + green + blue) / 3;
            if (brightness > 200){ //random i want it to be white but might not work
                float centerX = (mask.width - 1.0)/2.0;
                float centerY = (mask.height - 1.0)/2.0;

                float lensX = (x - centerX)/centerX;
                float lensY = (centerY - y)/centerY;

                points.push_back(glm::vec2(lensX, lensY));
            }
        }
    }
    return points;
}
bool refractRay(glm::vec3 incident, glm::vec3 normal, float glassRefractionIndex, glm::vec3& refractedDirection)
{
    incident = glm::normalize(incident);
    normal = glm::normalize(normal);

    //if incident normal facing same direction, flip normal
    if (glm::dot(incident, normal) > 0.0f) {
        normal = -normal;
    }

    float cosIncident = glm::clamp(-glm::dot(incident, normal), 0.0f, 1.0f);
    float k = 1.0f - glassRefractionIndex * glassRefractionIndex * (1.0f - cosIncident * cosIncident);

    if (k < 0.0f){
        return false;
    } //total internal reflection

    glm::vec3 result = glm::refract(incident, normal, glassRefractionIndex);

    if (!std::isfinite(result.x) ||!std::isfinite(result.y) ||!std::isfinite(result.z)) {return false;}
    if (glm::dot(result, result) < 0.000001f) {
        return false;
    }
    refractedDirection = glm::normalize(result);
    return true;
}

uint32_t RayTracedRenderer::findReflection(glm::vec3 origin, glm::vec3 direction, std::size_t ignoreTriangle){
    //use for either mirror OR metals
    const std::size_t noTriangle = std::numeric_limits<std::size_t>::max();
    float u = 0.0f;
    float v = 0.0f;

    RayTriangleIntersection intersection = getClosestValidIntersection(origin, direction, ignoreTriangle, u, v);

    if (intersection.triangleIndex == noTriangle) {
        return makeEnvironmentMap(direction);
    }
    //if its a scene surface shade it
    uint32_t colour = getSurfaceColour(intersection.intersectedTriangle, u, v);
    float brightness = calculateLighting(intersection.intersectionPoint, intersection.intersectedTriangle.normal);

    brightness *= calculateSoftShadows(intersection);
    brightness = glm::clamp(std::max(0.2f,brightness), 0.0f, 1.0f);

    int red = (colour >> 16) & 0xFF;
    int green = (colour >> 8) & 0xFF;
    int blue = colour & 0xFF;

    red   = static_cast<int>(red * brightness);
    green = static_cast<int>(green * brightness);
    blue  = static_cast<int>(blue * brightness);

    return (static_cast<uint32_t>(red)<< 16) + (static_cast<uint32_t>(green) <<8) + static_cast<uint32_t>(blue);
}

uint32_t RayTracedRenderer::drawRay(glm::vec3 rayOrigin, glm::vec3 rayDirection){
    const std::size_t noTriangle = std::numeric_limits<std::size_t>::max();
    float tinySpace = 0.001;
    float glassRefractionIndex = 2.0;

    rayDirection = glm::normalize(rayDirection);

    float u, v;
    RayTriangleIntersection closestIntersection = getClosestValidIntersection(rayOrigin, rayDirection, noTriangle, u, v);

    if (closestIntersection.triangleIndex == noTriangle){
        return makeEnvironmentMap(rayDirection);
    }

    const bool glassBox = glassEnabled && closestIntersection.intersectedTriangle.colour.name == "Red";
    uint32_t glassReflectionColour = 0;

    if (glassBox){
        glm::vec3 glassNormal = glm::normalize(closestIntersection.intersectedTriangle.normal);
        glm::vec3 reflectedDirection = glm::normalize(glm::reflect(rayDirection,glassNormal));
        glm::vec3 reflectedOrigin = closestIntersection.intersectionPoint + reflectedDirection * tinySpace;

        float reflectedU;
        float reflectedV;
        RayTriangleIntersection reflectedIntersection = getClosestValidIntersection(reflectedOrigin, reflectedDirection, closestIntersection.triangleIndex, reflectedU, reflectedV);

        if (reflectedIntersection.triangleIndex == noTriangle){
            glassReflectionColour = makeEnvironmentMap(reflectedDirection);
        } else{
            glassReflectionColour = getSurfaceColour(reflectedIntersection.intersectedTriangle, reflectedU, reflectedV);

            float reflectedBrightness = calculateLighting(reflectedIntersection.intersectionPoint, reflectedIntersection.intersectedTriangle.normal);
            reflectedBrightness = glm::clamp(reflectedBrightness, 0.0f, 1.0f);

            int r = ((glassReflectionColour >> 16) & 0xFF) * reflectedBrightness;
            int g = ((glassReflectionColour >> 8) & 0xFF) * reflectedBrightness;
            int b = (glassReflectionColour & 0xFF) * reflectedBrightness;

            glassReflectionColour = (static_cast<uint32_t>(r)<<16) + (static_cast<uint32_t>(g)<<8) + static_cast<uint32_t>(b);
        }

        glm::vec3 internalDirection;
        //go from air to glass
        if (!refractRay(rayDirection, closestIntersection.intersectedTriangle.normal, 1.0/glassRefractionIndex, internalDirection)){
            return makeEnvironmentMap(rayDirection);
        }

        glm::vec3 internalOrigin = closestIntersection.intersectionPoint + internalDirection *tinySpace;
        std::size_t previousGlassTriangle = closestIntersection.triangleIndex;
        bool gotExit = false;

        for (int bounce = 0; bounce<6; bounce++){
            float glassU = 0.0;
            float glassV = 0.0;

            RayTriangleIntersection glassIntersection = getClosestValidIntersection(internalOrigin, internalDirection, previousGlassTriangle, glassU, glassV, true);
            if (glassIntersection.triangleIndex == noTriangle) {
                float openU = 0.0f;
                float openV = 0.0f;

                RayTriangleIntersection openingHit = getClosestValidIntersection(internalOrigin, internalDirection, previousGlassTriangle,openU, openV);
                if (openingHit.triangleIndex == noTriangle) {
                    return makeEnvironmentMap(internalDirection);
                }

                closestIntersection = openingHit;
                rayDirection = internalDirection;
                u = openU;
                v = openV;
                gotExit = true;
                break;
            }
            glm::vec3 externalDirection;
            //go from glass to air!
            if (!refractRay(internalDirection, glassIntersection.intersectedTriangle.normal, glassRefractionIndex, externalDirection)){
                glm::vec3 normal = glm::normalize(glassIntersection.intersectedTriangle.normal); //total internal refleciton
                if (glm::dot(internalDirection, normal) > 0.0){
                    normal = -normal;
                }
                internalDirection = glm::normalize(glm::reflect(internalDirection, normal));
                internalOrigin = glassIntersection.intersectionPoint + internalDirection * tinySpace;

                previousGlassTriangle = glassIntersection.triangleIndex;
                continue;
            }
            //after exit glass, find next intersection point
            glm::vec3 externalOrigin = glassIntersection.intersectionPoint + externalDirection * tinySpace;

            closestIntersection = getClosestValidIntersection(externalOrigin, externalDirection, glassIntersection.triangleIndex, u, v);

            if (closestIntersection.triangleIndex == noTriangle){
                return makeEnvironmentMap(externalDirection);
            }
            rayDirection = externalDirection;
            gotExit = true;
            break;
        }
        if (!gotExit){ return makeEnvironmentMap(internalDirection); }
    }

    const std::size_t& triangleIndex = closestIntersection.triangleIndex;
    const ModelTriangle& triangle = closestIntersection.intersectedTriangle;

    float w = 1.0f - u - v;

    glm::vec3 normalv0 = vertexNormals[triangleVertexIndices[triangleIndex][0]];
    glm::vec3 normalv1 = vertexNormals[triangleVertexIndices[triangleIndex][1]];
    glm::vec3 normalv2 = vertexNormals[triangleVertexIndices[triangleIndex][2]];

    float brightness;
    const bool validSphere = triangleIndex >= sphereFirstTriangle && triangleIndex < bunnyFirstTriangle;
    const bool tallBox = triangle.colour.name == "Blue";

    uint32_t baseColour = getSurfaceColour(triangle, u, v);
    float ambient = 0.2f;

    const std::string& material = triangle.colour.name;
    const bool usesReflection = validSphere && ((material == "Mirror" && mirrorReflections) || ((material == "Gold" || material == "Silver") && metallicEnabled));

    if (usesReflection) {
    glm::vec3 reflectionNormal = glm::normalize(w * normalv0 + u * normalv1 + v * normalv2);
    glm::vec3 reflectionDirection = glm::normalize(calculateReflectionVector(rayDirection, reflectionNormal));

    glm::vec3 reflectionOrigin = closestIntersection.intersectionPoint + reflectionDirection * tinySpace;

    const std::string& finish = triangle.colour.name;

    if (finish == "Mirror") {
        baseColour = findReflection(reflectionOrigin, reflectionDirection, triangleIndex);
    } else{
        glm::vec3 helper = std::fabs(reflectionDirection.y) < 0.95 ? glm::vec3(0.0, 1.0, 0.0) : glm::vec3(1.0, 0.0, 0.0);
        //choose one that is not nearly parallel
        glm::vec3 tangent = glm::normalize(glm::cross(reflectionDirection, helper));
        glm::vec3 bitangent = glm::normalize(glm::cross(reflectionDirection, tangent));

        const glm::vec2 offsets[4] = {{-1.0, -1.0}, {-1.0, 1.0},{ 1.0, -1.0}, { 1.0, 1.0}};

        float roughness = (finish == "Gold") ? 0.05 : 0.08; //if not then silver

        int sumRed = 0;
        int sumGreen = 0;
        int sumBlue = 0;

        for (const glm::vec2& offset : offsets) {
            glm::vec3 perturbedDirection = glm::normalize(reflectionDirection + roughness * (offset.x * tangent + offset.y * bitangent));
            uint32_t sample = findReflection(reflectionOrigin, perturbedDirection, triangleIndex);

            sumRed += (sample >> 16) & 0xFF;
            sumGreen += (sample >> 8) & 0xFF;
            sumBlue += sample & 0xFF;
        }

        //average it out then tint
        int red = (sumRed / 4) * triangle.colour.red / 255;
        int green = (sumGreen / 4) * triangle.colour.green / 255;
        int blue = (sumBlue / 4) * triangle.colour.blue / 255;

        baseColour = (static_cast<uint32_t>(red) << 16) + (static_cast<uint32_t>(green) << 8) + static_cast<uint32_t>(blue);
    }
}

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

    if (!validSphere && !tallBox){ // not putting shadows on sphere and mirrored tall box
        brightness *= calculateSoftShadows(closestIntersection);
    }

    brightness = std::max(ambient, brightness);
    brightness = glm::clamp(brightness, 0.0f, 1.0f);

    int baseRed = (baseColour >> 16) & 0xFF; //unpack colors
    int baseGreen = (baseColour >> 8) & 0xFF;
    int baseBlue = (baseColour >> 0) & 0xFF;

    //sphere colour alrd reflected frm our helper
    const float outputBrightness = usesReflection ? 1.0f : brightness;

    int red = glm::clamp(baseRed * outputBrightness, 0.0f, 255.0f);
    int green = glm::clamp(baseGreen * outputBrightness, 0.0f, 255.0f);
    int blue = glm::clamp(baseBlue * outputBrightness, 0.0f, 255.0f);

    uint32_t pixelColour = static_cast<uint32_t>(red << 16) + static_cast<uint32_t>(green << 8) + static_cast<uint32_t>(blue);

    if (glassBox){
        float reflectionAmount = 0.2;

        int transmittedRed   = (pixelColour >> 16) & 0xFF;
        int transmittedGreen = (pixelColour >> 8) & 0xFF;
        int transmittedBlue  = pixelColour & 0xFF;

        int reflectedRed   = (glassReflectionColour >> 16) & 0xFF;
        int reflectedGreen = (glassReflectionColour >> 8) & 0xFF;
        int reflectedBlue  = glassReflectionColour & 0xFF;

        int finalRed = static_cast<int>(transmittedRed * (1.0f - reflectionAmount) + reflectedRed * reflectionAmount);
        int finalGreen = static_cast<int>(transmittedGreen * (1.0f - reflectionAmount) + reflectedGreen * reflectionAmount);
        int finalBlue = static_cast<int>(transmittedBlue * (1.0f - reflectionAmount) + reflectedBlue * reflectionAmount);

        pixelColour =(static_cast<uint32_t>(finalRed) << 16) + (static_cast<uint32_t>(finalGreen) << 8) + static_cast<uint32_t>(finalBlue);
    }

    return pixelColour;
}


void RayTracedRenderer::draw (DrawingWindow &window){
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

        floorTexture = TextureMap(R"(models/texture.ppm)");
        environmentMap = TextureMap(R"(models/braustuble_alley_8k.ppm)");

        starMask = TextureMap(R"(models/starmask.ppm)");
        circleMask = TextureMap(R"(models/circlemask.ppm)");

        starMaskPoints = makeMaskPoints(starMask);
        circleMaskPoints = makeMaskPoints(circleMask);

        //boxIds = long list of the lists of 3 item sets representing all the boxes
        triangles = boxTriangles;
        triangleVertexIndices = boxIds;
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
                const Colour& finish = sphereMaterials[sphereIndex];

                if (finish.name == "Mirror") {
                    triangle.colour.name = finish.name;//mark as mirror
                } else {
                    triangle.colour = finish;
                }
            }

            std::vector<std::array<int, 3>> placedIds = sphereIds;
            for (std::array<int, 3>& indices : placedIds) {
                for (int& index : indices) {
                    index += nextVertexIndex;
                }
            }

            triangles.insert(triangles.end(), placedTriangles.begin(), placedTriangles.end());
            triangleVertexIndices.insert(triangleVertexIndices.end(), placedIds.begin(), placedIds.end());

            nextVertexIndex += sphereVertexCount;
        }

        int bunnyIndexOffset = 0;
        for (std::array<int, 3>& indices: triangleVertexIndices){
            for (int index : indices){
                bunnyIndexOffset = std::max(bunnyIndexOffset, index + 1);
            }
        }
        for (std::array<int,3>& bunnyIndices: bunnyIds){
            for (int& index: bunnyIndices){
                index += bunnyIndexOffset;
            }
        }
        glm::vec3 bunnyPosition(0.02, -0.1, 0);
        for (ModelTriangle& triangle : bunnyTriangles){
            for (glm::vec3& vertex : triangle.vertices){
                vertex += bunnyPosition;
            }
        }

        bunnyFirstTriangle = triangles.size();
        triangles.insert(triangles.end(), bunnyTriangles.begin(), bunnyTriangles.end());
        triangleVertexIndices.insert(triangleVertexIndices.end(), bunnyIds.begin(), bunnyIds.end());

        calculateVertexNormals();
        loadScene = true;
    }
    window.clearPixels();
    glm::mat3 inverseCameraOrientation = glm::inverse(cameraOrientation);
    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            glm::vec3 cameraRay(x-WIDTH/2,HEIGHT/2 - y,-focalLength); //rmbr y is opposite

            //to make camera-ray to world-ray, times with inverse of camera orientation

            glm::vec3 rayDirection = cameraRay * inverseCameraOrientation;
            rayDirection = glm::normalize(rayDirection);

            if (depthOfField)
            {
                glm::vec3 forward = glm::normalize(glm::vec3(0,0,-1) * inverseCameraOrientation);
                glm::vec3 right = glm::normalize(glm::vec3(1,0,0) * inverseCameraOrientation);
                glm::vec3 up = glm::normalize(glm::vec3(0,1,0) * inverseCameraOrientation);

                float focusDistance = 3.0;

                float rayDistanceToFocusPlane = focusDistance/ glm::dot(rayDirection, forward);//cosine
                glm::vec3 focusPoint = cameraPosition + (rayDirection * rayDistanceToFocusPlane);

                const std::vector<glm::vec2>& maskPoints = apertureMask == 0? circleMaskPoints : starMaskPoints;
                int focusRays = 8;
                float apertureRadius = 0.05;
                glm::vec3 colourPool (0);

                for (int ray = 0; ray < focusRays; ray++){
                    std::size_t index = ray * maskPoints.size() / focusRays;

                    glm::vec2 point = maskPoints[index];

                    glm::vec3 maskOrigin = cameraPosition + (point.x *right + point.y * up) * apertureRadius;
                    glm::vec3 maskRayDirection = glm::normalize(focusPoint - maskOrigin);

                    uint32_t colour = drawRay(maskOrigin, maskRayDirection);

                    colourPool += glm::vec3((colour >> 16) & 0xff, (colour >> 8) & 0xff, colour & 0xff);
                }
                int red = static_cast<int>(colourPool.r / focusRays);//AVERAGE COLORS FOR THE BLUR
                int green = static_cast<int>(colourPool.g / focusRays);
                int blue = static_cast<int>(colourPool.b / focusRays);

                uint32_t finalColour = static_cast<uint32_t>(red << 16) + static_cast<uint32_t>(green << 8) + static_cast<uint32_t>(blue);
                window.setPixelColour(x, y, finalColour);

            } else{
                uint32_t pixelColour = drawRay(cameraPosition, rayDirection);
                window.setPixelColour(x, y, pixelColour);
            }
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

//angle of incidence = angle of reflection relative to the normal
// cast ray hits mirrored surface, color of pixel on image plane depends on what the bounced ray hits

//vector of reflection (Rr) = Ri - 2 N ( Ri . N )

// bounce ray off mirror, onto cube map
//cube map pretty close to the mirrored surface, but colors of other objs take precedence

//bokeh: higher aperture, higher blurring effect. lower it is, lower blurring effect until none at all, which is
//depth of field doesnt matter, will remain focused

// glm::vec3 spherePosition(-4, -0.8, 3 );
// for (ModelTriangle& triangle : sphereTriangles){
//     for (glm::vec3& vertex : triangle.vertices){
//         vertex += spherePosition;
//     }
// }

//METAL PERTURBATION mirrors if else, average out colors.