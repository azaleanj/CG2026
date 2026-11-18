#include "RayTracedRenderer.h"

#include "RasterisedRenderer.h"
#include "RayTriangleIntersection.h"

RayTriangleIntersection RayTracedRenderer::getClosestValidIntersection(glm::vec3 cameraPosition, glm::vec3 rayDirection, std::size_t ignoreTriangle){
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
    RayTriangleIntersection blocked = getClosestValidIntersection(shadowOrigin, shadowDirection, surfaceTriangle.triangleIndex);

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

void RayTracedRenderer::draw (DrawingWindow &window){
    const std::size_t noTriangle = std::numeric_limits<std::size_t>::max();
    window.clearPixels();
    palette = RasterisedRenderer::loadMtlFile(R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\04 Wireframes and Rasterising\models\cornell-box.mtl)");
    triangles = RasterisedRenderer::loadObjFile((R"(C:\Users\azale\Documents\CG2026\Weekly Workbooks\04 Wireframes and Rasterising\models\cornell-box.obj)"), 0.35, palette);


    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++){

            glm::vec3 cameraRay(x-WIDTH/2,HEIGHT/2 - y,-focalLength); //rmbr y is opposite

            //to make camera-ray to world-ray, times with inverse of camera orientation

            glm::vec3 rayDirection = cameraRay * glm::inverse(cameraOrientation);
            rayDirection = glm::normalize(rayDirection);

            RayTriangleIntersection closestIntersection = getClosestValidIntersection(cameraPosition, rayDirection, noTriangle);

            if (closestIntersection.triangleIndex == noTriangle){continue;}

            float proximity = calculateProximityLighting(closestIntersection.intersectionPoint);
            float incidence = calculateIncidenceLighting(closestIntersection.intersectionPoint, closestIntersection.intersectedTriangle.normal);
            float brightness = glm::clamp(proximity * incidence, 0.0f, 1.0f);


            if (checkShadow(closestIntersection)){
                brightness = 0;
            }

            const Colour& colour = closestIntersection.intersectedTriangle.colour;

            int red = glm::clamp(static_cast<int>(colour.red) * brightness, 0.0f, 250.0f);
            int green = glm::clamp(static_cast<int>(colour.green) * brightness, 0.0f, 250.0f);
            int blue = glm::clamp(static_cast<int>(colour.blue) * brightness, 0.0f, 250.0f);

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


