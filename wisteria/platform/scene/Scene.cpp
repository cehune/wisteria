//
//  Scene.cpp
//  wisteria
//
//  Created by celine on 2026-03-21.
//

#include "Scene.hpp"

Scene::Scene(std::unique_ptr<IGeometryPool> pool): _pool(std::move(pool)) {}

void Scene::buildMaterialBuffer(MTL::Device* device) {
    if (_materials.empty()) return;
    if (_materialBuffer) _materialBuffer->release();
    _materialBuffer = device->newBuffer(_materials.data(),
                                        _materials.size() * sizeof(Material),
                                        MTL::ResourceStorageModeShared);
}

void Scene::buildTextureBuffer(MTL::Device* device) {
    //builds texture buffer storing the resource ids of each
    if (_textureBuffer) _textureBuffer->release();
    std::vector<MTL::ResourceID> ids(std::max<size_t>(1, _textures.size()));
    for (size_t i = 0; i < _textures.size(); ++i)
        ids[i] = _textures[i]->gpuResourceID();

    _textureBuffer = device->newBuffer(ids.data(),
                                       ids.size() * sizeof(MTL::ResourceID),
                                       MTL::ResourceStorageModeShared);
}

uint32_t Scene::addLight(const Light& L, uint32_t instanceIndex) {
    uint32_t id = (uint32_t)_lights.size();
    _lights.push_back(L);
    _lights.back().instanceID = instanceIndex;
    _meshInstances[instanceIndex].lightID = (int32_t)id;
    return id;
}

void Scene::buildLightBuffer(MTL::Device* device) {
    if (_lightBuffer) _lightBuffer->release();
    if (_lights.empty()) { // add empty light to prevent a zero byte buffer
        // don't change the _lights array though, because we're just trying to trick the GPU here
        const Light dummy{};
        _lightBuffer = device->newBuffer(&dummy, sizeof(Light), MTL::ResourceStorageModeShared);
    } else {
        _lightBuffer = device->newBuffer(_lights.data(),
                                     _lights.size() * sizeof(Light),
                                     MTL::ResourceStorageModeShared);
    }
}

void Scene::buildMediumBuffer(MTL::Device* device) {
    if (_mediumBuffer) _mediumBuffer->release();
    if (_media.empty()) { // prevent zero byte buffer
        const Medium dummy{};
        _mediumBuffer = device->newBuffer(&dummy, sizeof(Medium), MTL::ResourceStorageModeShared);
    } else {
        _mediumBuffer = device->newBuffer(_media.data(),
                                          _media.size() * sizeof(Medium),
                                          MTL::ResourceStorageModeShared);
    }
}

uint32_t Scene::addMesh(const std::vector<Vertex>& verts,
                        const std::vector<uint32_t>& indices,
                        MTL::Device* device) {
    Mesh mesh;
    mesh.name = "mesh";
    _pool->uploadMesh(mesh, verts, indices, device);   // sets offsets / counts / bounds
    mesh.index = (uint32_t)_meshes.size();
    _meshes.push_back(mesh);
    return (uint32_t)mesh.index;
}

uint32_t Scene::addInstance(uint32_t meshIndex,
                            const simd::float4x4& transform,
                            uint32_t materialID) {
    const Mesh& mesh = _meshes[meshIndex];   // reused across instances -> no re-upload

    MeshInstance instance;
    instance.index        = (uint32_t)_meshInstances.size();
    instance.meshIndex    = meshIndex;
    instance.materialID   = materialID;
    instance.lightID      = -1;
    instance.pipelineID   = 0;
    instance.boundsMin    = mesh.localBoundsMin;
    instance.boundsMax    = mesh.localBoundsMax;
    instance.transform    = transform;
    instance.vertexOffset = mesh.vertexOffset;
    instance.indexOffset  = mesh.indexOffset;
    instance.indexCount   = mesh.indexCount;

    _meshes[meshIndex].meshInstanceIndexes.push_back(instance.index);
    _meshInstances.push_back(instance);
    return instance.index;
}

uint32_t Scene::addMeshFromData(const std::vector<Vertex>& verts,
                                const std::vector<uint32_t>& indices,
                                const simd::float4x4& transform,
                                uint32_t materialID, MTL::Device* device) {
    return addInstance(addMesh(verts, indices, device), transform, materialID);
}

void Scene::loadObjScene(const std::string& path,
                         const simd::float4x4& transform, MTL::Device* device) {
    std::vector<ObjSubmesh> submeshes;
    // loads the data into the submeshes
    obj::loadSubmeshes(path, submeshes);

    for (const ObjSubmesh& s : submeshes) {
        // create mat
        Material material;
        buildMaterial(material, s, device);
        applyTexture(material, s, path, device);
        
        uint32_t materialID = addMaterial(material);
        // upload the geometry and create the instance
        uint32_t instanceID = addMeshFromData(s.vertices, s.indices, transform, materialID, device);

        if (simd_length(s.emission) > 0.0f) { // is emitter
            Light light{};
            light.type     = LIGHT_AREA;
            light.radiance = s.emission;
            light.twoSided = 0;   // one-sided (Cornell ceiling faces down)
            addLight(light, instanceID);
        }
    }
}

void Scene::buildMaterial(Material& material, const ObjSubmesh& s, MTL::Device* device) {
    material.eta           = 1.0f;
    material.hasComplexIOR = 0;
    material.conductorEta  = simd_float3{0, 0, 0};
    material.conductorK    = simd_float3{0, 0, 0};
    material.mediumID      = -1;
    if (s.metallic > 0.5f) {                 // metallic -> conductor (Kd reused as F0, Pr as roughness)
        material.type      = MATERIAL_CONDUCTOR;
        material.albedo    = s.albedo;
        material.roughness = s.roughness;

        // can use fresnel if ior is known, else just use schlick
        if (auto it = conductorPresets.find(s.materialName); it != conductorPresets.end()) {
            material.hasComplexIOR = 1;
            material.conductorEta  = it->second.eta;
            material.conductorK    = it->second.k;
        }
    } else if (s.dissolve < 1.0f) {
        // TODO: do a pbr thing with better material selection (new field or sumn)
        material.type      = MATERIAL_DIELECTRIC;
        material.albedo    = s.albedo;
        material.roughness = s.roughness;
        material.eta       = s.ior;

        // lookup medium by name
        if (auto it = mediumPresets.find(s.materialName); it != mediumPresets.end())
            material.mediumID = (int32_t)addMedium(it->second);
    } else {
        material.type      = MATERIAL_LAMBERTIAN;
        material.albedo    = s.albedo;
        material.roughness = 0.0f;
    }    
}

void Scene::applyTexture(Material& material, const ObjSubmesh& s, const std::string& path, MTL::Device* device) {
    material.baseColorTex = -1;
    if (!s.baseTexture.empty()) {
        std::filesystem::path texPath =
        std::filesystem::path(path).parent_path() / s.baseTexture;

        // get gpu texture and store
        NS::SharedPtr<MTL::Texture> tex = loadColorTexture(device, texPath.string());
        if (tex) {
            material.baseColorTex = (int)_textures.size();
            _textures.push_back(tex);
        }
    }
}
