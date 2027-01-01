//
//  Scene.hpp 
//  wisteria
//
//  Created by celine on 2026-03-20.
//

#pragma once
#include <Metal/Metal.hpp>
#include "engine/scene/Mesh.hpp"
#include "engine/scene/Core.hpp"
#include "engine/shading/common/SharedTypes.h"
#include "engine/io/MeshLoader.hpp"
#include "engine/scene/Presets.hpp"
#include "SceneGeometryPool.hpp"
#include "SceneEnvironment.hpp"
#include "TextureLoader.hpp"
#include <simd/simd.h>
#include <unordered_map>
#include <memory>
#include <exception>
#include <iostream>
#include <filesystem>

class Scene {
public:
    explicit Scene(std::unique_ptr<IGeometryPool> pool);
    ~Scene() {
        if (_materialBuffer) _materialBuffer->release();
        if (_lightBuffer)    _lightBuffer->release();
        if (_textureBuffer) _textureBuffer->release();
        if (_mediumBuffer)  _mediumBuffer->release();
    }

    // Register geometry in the pool once; returns a mesh index. Instance it any
    // number of times with addInstance
    uint32_t addMesh(const std::vector<Vertex>& verts,
                     const std::vector<uint32_t>& indices,
                     MTL::Device* device);

    // Place an instance of an already-registered mesh. Returns the instance index
    uint32_t addInstance(uint32_t meshIndex,
                         const simd::float4x4& transform,
                         uint32_t materialID);

    // addMesh + a single addInstance Returns the new instance index
    uint32_t addMeshFromData(const std::vector<Vertex>& verts,
                             const std::vector<uint32_t>& indices,
                             const simd::float4x4& transform,
                             uint32_t materialID, MTL::Device* device);

    // Load an OBJ as a scene: one instance per material submesh, albedo from Kd,
    // and any Ke>0 submesh becomes an area light
    void loadObjScene(const std::string& path,
                      const simd::float4x4& transform, MTL::Device* device);

    // Materials (descriptions). materialBuffer() is (re)built by buildMaterialBuffer()
    uint32_t addMaterial(const Material& m) { _materials.push_back(m); return (uint32_t)_materials.size() - 1; }
    std::vector<Material>& materials() { return _materials; }
    void buildMaterialBuffer(MTL::Device* device);
    void buildTextureBuffer(MTL::Device* device);
    const std::vector<NS::SharedPtr<MTL::Texture>>& textures() const { return _textures; }
    MTL::Buffer* textureBuffer() { return _textureBuffer; }

    IGeometryPool& geometryPool() { return *_pool; }
    MTL::Buffer* materialBuffer()     { return _materialBuffer; }
    std::vector<Mesh>& meshes() { return _meshes; }
    std::vector<MeshInstance>& instances() { return _meshInstances; }
    
    // Getters mainly for testing
    const Mesh& mesh(size_t i) const { return _meshes[i]; }
    const MeshInstance& instance(size_t i) const { return _meshInstances[i]; }
    const size_t numMeshes() { return _meshes.size(); }
    const size_t numMeshInstances() { return _meshInstances.size(); }
    
    // lights
    uint32_t addLight(const Light& light, uint32_t instanceIndex);
    std::vector<Light>& lights() { return _lights; }
    uint32_t numLights() const { return (uint32_t)_lights.size(); }
    MTL::Buffer* lightBuffer() { return _lightBuffer; }
    void buildLightBuffer(MTL::Device* device);

    // mediums
    uint32_t addMedium(const Medium& m) { _media.push_back(m); return (uint32_t)_media.size() - 1; }
    std::vector<Medium>& media() { return _media; }
    MTL::Buffer* mediumBuffer() { return _mediumBuffer; }
    void buildMediumBuffer(MTL::Device* device);

    // env
    SceneEnvironment& environment() { return _environment; }
    
private:
    void buildMaterial(Material& material, const ObjSubmesh& s, MTL::Device* device);
    void applyTexture(Material& material, const ObjSubmesh& s, const std::string& path, MTL::Device* device);

    std::vector<Mesh>                        _meshes;
    std::vector<MeshInstance>                _meshInstances;
    std::vector<Material>                    _materials;
    std::vector<NS::SharedPtr<MTL::Texture>> _textures;

    // materials
    std::unique_ptr<IGeometryPool>  _pool;
    MTL::Buffer*                    _materialBuffer = nil;
    MTL::Buffer*                    _textureBuffer = nil;
    
    // lights
    std::vector<Light> _lights;
    MTL::Buffer* _lightBuffer = nil;

    // mediums
    std::vector<Medium> _media;
    MTL::Buffer* _mediumBuffer = nil;

    SceneEnvironment _environment;
};
