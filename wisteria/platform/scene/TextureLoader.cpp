//
//  TextureLoader.cpp
//  wisteria
//
//  Created by celine on 2026-12-24.
//
#include "TextureLoader.hpp"
#include "stb_image.h"

NS::SharedPtr<MTL::Texture> loadColorTexture(MTL::Device* device, const std::string& path) {
    /*
    decodes img to texture by loading as stbi
    creating a texture descriptor + applying it
    setting up the texture region
    clearing the img
    */
    int width, height, channels;
    // 4 channels for rgba
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (!data) {
        std::cerr << "Failed to load " << path << ": " << stbi_failure_reason() << "\n";
        return nullptr;
    }

    // create tex descriptor and then a texture
    // TODO: make mipping adjustable
    MTL::TextureDescriptor* td = MTL::TextureDescriptor::texture2DDescriptor(
        MTL::PixelFormatRGBA8Unorm_sRGB, width, height, false);
    td->setUsage(MTL::TextureUsageShaderRead);
    td->setStorageMode(MTL::StorageModeShared);
    MTL::Texture* tex = device->newTexture(td);
    if (!tex) {
        std::cerr << "Failed to create texture for " << path << "\n";
        stbi_image_free(data);
        return nullptr;
    }

    // setup the region for the texture
    MTL::Region region = MTL::Region::Make2D(0, 0, width, height);
    NS::UInteger bytesPerRow = static_cast<NS::UInteger>(width) * 4;

    tex->replaceRegion(region, 0, data, bytesPerRow);

    stbi_image_free(data);
    return NS::TransferPtr(tex);
}