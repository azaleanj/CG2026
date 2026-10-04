#include "ColourSpectrumRenderer.h"

#include <list>
#include <vector>
#include <glm/glm.hpp>

void ColourSpectrumRenderer::draw(DrawingWindow &window){
   window.clearPixels();
   // std::vector<float> gradient = interpolateSingleFloats(255, 0, window.width);
   // for (size_t y = 0; y < window.height; y++){
   //    for (size_t x = 0; x < window.width; x++){
   //       int brightness = static_cast<int>(gradient[x]);
   //       uint32_t colour = (255<<24) + (brightness << 16) + (brightness<<8) + brightness;
   //       window.setPixelColour(x,y,colour);
   //    }
   // }

   // glm::vec3 topLeft(255,0,0); //red
   // glm::vec3 topRight(0,0,255); //blue
   // glm::vec3 bottomRight(0,255,0); //green
   // glm::vec3 bottomLeft(255,255,0); //yellow
   // std::vector<glm::vec3> redYellow = interpolateThreeElementValues(topLeft, bottomLeft, window.height);
   // std::vector<glm::vec3> blueGreen = interpolateThreeElementValues(topRight, bottomRight, window.height);
   // for (size_t y = 0; y< window.height; y++){
   //    for (size_t x = 0; x< window.width; x++){
   //       glm::vec3 leftColumn = redYellow[y];
   //       glm::vec3 rightColumn = blueGreen[y];
   //       std::vector<glm::vec3> gradient = interpolateThreeElementValues(leftColumn, rightColumn, window.width);
   //       glm::vec3 combo = gradient[x];
   //       uint32_t red = static_cast<uint32_t>(combo.r);
   //       uint32_t green = static_cast<uint32_t>(combo.g);
   //       uint32_t blue = static_cast<uint32_t>(combo.b);
   //       uint32_t colour = (255<<24) + (red << 16) + (green << 8) + blue;
   //       window.setPixelColour(x,y,colour);
   //    }
   // }

   for (int y = 0; y < window.height; y++){
      for (int x = 0; x < window.width; x++){
         glm::vec2 point (x,y);
         glm::vec2 v0 (0,window.height-1);
         glm::vec2 v1 ((window.width / 2),0);
         glm::vec2 v2 ((window.width-1), window.height-1);

         glm::vec3 bary = convertToBarycentricCoordinates(v0, v1, v2, point);

         //returns x(v1-green),y(v2-blue), z(v0-red)
         if (bary.x < 0 || bary.y < 0 || bary.z < 0){
            continue;
         }
         glm::vec3 colour0(255,0,0);
         glm::vec3 colour1(0,255,0);
         glm::vec3 colour2(0,0,255);

         glm::vec3 combo= bary.z * colour0 + bary.x * colour1 + bary.y * colour2;


         uint32_t red = static_cast<uint32_t> (combo.r);
         uint32_t green = static_cast<uint32_t> (combo.g);
         uint32_t blue = static_cast<uint32_t> (combo.b);

         uint32_t colour = (255<<24) + (red << 16) + (green << 8) + blue;

         window.setPixelColour(x,y,colour);

      }
   }


}

std::vector <float> ColourSpectrumRenderer::interpolateSingleFloats( float from, float to, int numberOfValues){
   const float spacing = (to - from)/ (numberOfValues - 1) ;
   std::vector<float> values;
   for (int i = 0; i < numberOfValues; i++) {
      const float num = int (i) * spacing;
      float points = from + num;
      values.push_back(points);
   }
   return values;
}

std::vector<glm::vec3> ColourSpectrumRenderer::interpolateThreeElementValues(glm::vec3 from, glm::vec3 to, int numberOfValues)
{
   std::vector<glm::vec3> values;
   for (int i = 0; i < numberOfValues; i++){
         glm::vec3 spacing = (to - from)/ static_cast<float>(numberOfValues - 1) ;
         glm::vec3 num = float(i) * spacing;
         glm::vec3 points = from + num;
         values.push_back(points);
      }
   return values;
}


