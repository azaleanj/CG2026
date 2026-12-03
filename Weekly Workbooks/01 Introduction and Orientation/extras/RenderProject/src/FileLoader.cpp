#include "FileLoader.h"
#include <sstream>
#include <fstream>
#include <algorithm>

#include "Utils.h"

std::vector<Colour> loadMtlFile(std::string filename){
    std::ifstream file(filename);
    std::string lines;
    std::string name;
    std::vector<Colour> palette;

    Colour currentColour("red",255,0,0);

    while (std::getline(file,lines)){
        std::vector<std::string> tokens = split(lines,' ');
        if (tokens.empty()){continue;}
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

std::vector<ModelTriangle> loadObjFile (std::string filename, float scale, const std::vector<Colour>& palette, std::vector<std::array<int,3>>& triangleVertexIndices){
    triangleVertexIndices.clear();

    std::ifstream file(filename);
    std::string lines;
    std::vector<ModelTriangle> triangles;
    std::vector<glm::vec3> vertices;
    std::vector<TexturePoint> texturePoints;
    Colour currentColour("red",255,0,0);

    if (!file){
        std::cerr << "Error loading file " << filename << std::endl;
        return triangles;
    }

    while (std::getline(file,lines)){
        std::vector<std::string> tokens = split(lines,' ');
        tokens.erase(std::remove(tokens.begin(), tokens.end(), ""), tokens.end());
        if (tokens.empty()){continue;}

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

            triangle.normal = glm::cross((triangle.vertices[1] - triangle.vertices[0]), (triangle.vertices[2] - triangle.vertices[0]));
            triangles.push_back(triangle);
            triangleVertexIndices.push_back({vertexIndices[0], vertexIndices[1], vertexIndices[2]});
        }
        if (prefix == "vt"){
            texturePoints.push_back(TexturePoint(std::stof(tokens[1]), std::stof(tokens[2])));
        }
    }
    return triangles;
}