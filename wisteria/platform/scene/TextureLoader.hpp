//
//  TextureLoader.hpp
//  wisteria
//
//  Created by celine on 2026-12-24.
//
#pragma once
#include <Metal/Metal.hpp>
#include "stb_image.h"
#include "engine/shading/common/Cdf.h"
#include "platform/scene/SceneEnvironment.hpp"
#include <iostream>
#include <string>
#include <vector>
// need to convert png to gpu texture
NS::SharedPtr<MTL::Texture> loadColorTexture(MTL::Device* device, const std::string& path);
EnvironmentMap loadHDRITexture(MTL::Device* device, const std::string& path);
