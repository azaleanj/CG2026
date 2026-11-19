#pragma once

#include <string>
#include <vector>
#include "Colour.h"
#include "ModelTriangle.h"

std::vector<Colour> loadMtlFile(std::string filename);

std::vector<ModelTriangle> loadObjFile (std::string filename, float scale, const std::vector<Colour>& palette, std::vector<std::array<int,3>>& triangleVertexIndices);
