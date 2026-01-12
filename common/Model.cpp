#include "Model.hpp"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <iostream>

bool Model::load(const std::string& path, bool srgb) {
    meshes_.clear();
    loadedTextures_.clear();

    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace |
            aiProcess_JoinIdenticalVertices | aiProcess_ImproveCacheLocality);

    if (!scene || !scene->mRootNode) {
        std::cerr << "Assimp load failed: " << importer.GetErrorString() << "\n";
        return false;
    }

    std::string directory;
    const auto pos = path.find_last_of("/\\");
    if (pos != std::string::npos) {
        directory = path.substr(0, pos);
    }

    processNode(scene->mRootNode, scene, directory, srgb);
    return true;
}

void Model::processNode(aiNode* node, const aiScene* scene, const std::string& directory, bool srgb) {
    for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        meshes_.push_back(processMesh(mesh, scene, directory, srgb));
    }
    for (unsigned int i = 0; i < node->mNumChildren; ++i) {
        processNode(node->mChildren[i], scene, directory, srgb);
    }
}

Mesh Model::processMesh(aiMesh* mesh, const aiScene* scene, const std::string& directory, bool srgb) {
    Mesh m;
    m.vertices.reserve(mesh->mNumVertices);
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
        Vertex v{};
        v.position = {mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z};
        v.normal = mesh->HasNormals() ? glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z)
                                      : glm::vec3(0.0f, 1.0f, 0.0f);
        if (mesh->mTextureCoords[0]) {
            v.texcoord = {mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y};
        } else {
            v.texcoord = glm::vec2(0.0f);
        }
        m.vertices.push_back(v);
    }

    m.indices.reserve(mesh->mNumFaces * 3);
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i) {
        const aiFace& face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; ++j) {
            m.indices.push_back(face.mIndices[j]);
        }
    }

    if (mesh->mMaterialIndex >= 0) {
        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
        Texture diffuse = loadTexture(material, aiTextureType_DIFFUSE, directory, srgb);
        loadedTextures_.push_back(diffuse);
    }

    m.upload();
    return m;
}

Texture Model::loadTexture(const aiMaterial* mat, aiTextureType type, const std::string& directory, bool srgb) {
    if (mat->GetTextureCount(type) == 0) {
        return Texture();
    }

    aiString str;
    mat->GetTexture(type, 0, &str);
    std::string texPath = directory.empty() ? std::string(str.C_Str()) : directory + "/" + str.C_Str();

    Texture tex;
    tex.load2D(texPath, true, srgb);
    return tex;
}

void Model::draw() const {
    for (const auto& m : meshes_) {
        m.draw();
    }
}

void Model::destroy() {
    for (auto& m : meshes_) {
        m.destroy();
    }
    meshes_.clear();
    loadedTextures_.clear();
}
