#include "ColourSpectrumRenderer.h"

#include <list>
#include <vector>

void ColourSpectrumRenderer::draw(DrawingWindow &window) {
   window.clearPixels();
   // Write some drawing code in here !
}


std::vector <float> ColourSpectrumRenderer::interpolateSingleFloats(float from, float to, int numberOfValues){
   float spacing = (to - from)/ (numberOfValues - 1) ;
   std::vector<float> values;
   for (int i = 0; i < numberOfValues; i++) {
      const float num = int (i) * spacing;
      float points = from + num;
      values.push_back(points);
   }
   return values;
   for (int i{0}; i < values.size(); i++)
   {
      std::cout << values[i] << std::endl;

   }
}
