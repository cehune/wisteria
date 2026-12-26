//
//  TextureLoader.cpp
//  wisteria
//
//  Created by celine on 2026-12-24.
//
#include "TextureLoader.hpp"
#include "stb_image.h"

/*
main texture workflow
1.decodes img to texture by loading as stbi
2.creating a texture descriptor + applying it
3.setting up the texture region
4.clearing the img

from any load texture function, they all use uploadTexture for 2, 3
1 is free game, clearing is just stbi_image_free
*/

NS::SharedPtr<MTL::Texture> uploadTexture(MTL::Device* device, const void* pixels,
                                                 int width, int height,
                                                 MTL::PixelFormat format,
                                                 NS::UInteger bytesPerPixel) {
    // sets up texture descriptor and region to MTL
    // TODO: make mipping adjustable
    MTL::TextureDescriptor* td = MTL::TextureDescriptor::texture2DDescriptor(
        format, width, height, false);
    td->setUsage(MTL::TextureUsageShaderRead);
    td->setStorageMode(MTL::StorageModeShared);

    MTL::Texture* tex = device->newTexture(td);
    if (!tex) {
        std::cerr << "Failed to create texture\n";
        return nullptr;
    }
    // setup the region for the texture
    tex->replaceRegion(MTL::Region::Make2D(0, 0, width, height), 0, pixels,
                       static_cast<NS::UInteger>(width) * bytesPerPixel);
    return NS::TransferPtr(tex);
}

NS::SharedPtr<MTL::Texture> load8BitTexture(MTL::Device* device, const std::string& path,
                                            MTL::PixelFormat format) {
    // loads for any texture that converts to chars with an 8 bit pixel format
    int width, height, channels;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (!data) {
        std::cerr << "Failed to load " << path << ": " << stbi_failure_reason() << "\n";
        return nullptr;
    }
    auto tex = uploadTexture(device, data, width, height, format, 4);
    stbi_image_free(data);
    return tex;
}

NS::SharedPtr<MTL::Texture> loadColorTexture(MTL::Device* device, const std::string& path) {
    return load8BitTexture(device, path, MTL::PixelFormatRGBA8Unorm_sRGB);
}

NS::SharedPtr<MTL::Texture> loadHDRITexture(MTL::Device* device, const std::string& path) {
    // load texture, but uploading in a float format for HDRI's larger intensity range
    int width, height, channels;
    float* data = stbi_loadf(path.c_str(), &width, &height, &channels, 4);
    if (!data) {
        std::cerr << "Failed to load " << path << ": " << stbi_failure_reason() << "\n";
        return nullptr;
    }

    auto tex = uploadTexture(device, data, width, height,
                             MTL::PixelFormatRGBA32Float, 4 * sizeof(float));
    stbi_image_free(data);
    return tex;
}
