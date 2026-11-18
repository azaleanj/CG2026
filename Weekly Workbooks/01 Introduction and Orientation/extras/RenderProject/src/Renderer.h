#pragma once

#include <DrawingWindow.h>
#include <ModelTriangle.h>
#include <glm/glm.hpp>
#include <Colour.h>
#include <Utils.h>

// Use the external WIDTH and HEIGHT values defined in the MainApplication file
extern const int WIDTH;
extern const int HEIGHT;

extern float focalLength;

extern glm::vec3 cameraPosition;
extern glm::mat3 cameraOrientation;
extern bool orbiting;

class Renderer {
   public:
      virtual void draw(DrawingWindow& window);
};
