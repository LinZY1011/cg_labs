#pragma once

#include "Mesh.hpp"
#include "Texture.hpp"

#include <assimp/scene.h>
#include <string>
#include <vector>

struct MaterialTextures {
    Texture diffuse;
    Texture specular;
};

class Model {
public:
    bool load(const std::string& path, bool srgb = true);
    void draw() const;
    void destroy();

    const std::vector<Mesh>& meshes() const { return meshes_; }

private:
    void processNode(aiNode* node, const aiScene* scene, const std::string& directory, bool srgb);
    Mesh processMesh(aiMesh* mesh, const aiScene* scene, const std::string& directory, bool srgb);
    Texture loadTexture(const aiMaterial* mat, aiTextureType type, const std::string& directory, bool srgb);

    std::vector<Mesh> meshes_;
    std::vector<Texture> loadedTextures_;
};
