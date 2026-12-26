//
//  TextureLoader.hpp
//  wisteria
//
//  Created by celine on 2026-12-24.
//
#pragma once
#include <Metal/Metal.hpp>
#include <string>
#include <iostream>
// need to convert png to gpu texture
NS::SharedPtr<MTL::Texture> loadColorTexture(MTL::Device* device, const std::string& path);
NS::SharedPtr<MTL::Texture> loadHDRITexture(MTL::Device* device, const std::string& path);