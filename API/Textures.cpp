#define STB_IMAGE_IMPLEMENTATION
#include "API/Textures.h"
#include "API/ImageLoader/stb_image.h"
#include <cstdint>
#include <iostream>
#include <map>
#include <string>
#include <vector>



namespace DGL {
    namespace {
        constexpr int ZeroValue = 0;
        constexpr int OneValue = 1;
        constexpr int RgbaChannelCount = 3 + 1;
        constexpr size_t RedOffset = 0;
        constexpr size_t GreenOffset = 1;
        constexpr size_t BlueOffset = 1 + 1;
        constexpr size_t AlphaOffset = 3;

        struct TextureData {
            int Id;
            int Width;
            int Height;
            std::vector<uint32_t> Pixels;
        };

        std::map<std::string, TextureData> LoadedTextures;
        int NextTextureId = OneValue;
    }

    bool LoadTexture(const char* Filepath) {
        if (!Filepath) {
            std::cerr << "Please provide a valid Filepath." << std::endl;
            return false;
        }

        std::string TextureKey = Filepath;
        if (LoadedTextures.find(TextureKey) != LoadedTextures.end()) {
            return true;
        }

        // Decodes the image file as 4-channel RGBA pixels.
        int Width = ZeroValue;
        int Height = ZeroValue;
        int SourceChannels = ZeroValue;
        unsigned char* RawPixels = stbi_load(Filepath, &Width, &Height, &SourceChannels, RgbaChannelCount);
        if (!RawPixels) {
            std::cerr << "Failed to load texture: " << TextureKey << std::endl;
            return false;
        }

        // Converts raw RGBA bytes into packed 32-bit ARGB pixels once on load.
        size_t PixelCount = static_cast<size_t>(Width) * static_cast<size_t>(Height);
        TextureData NewTexture = {};
        NewTexture.Id = NextTextureId;
        NewTexture.Width = Width;
        NewTexture.Height = Height;
        NewTexture.Pixels.resize(PixelCount);

        for (size_t PixelIndex = ZeroValue; PixelIndex < PixelCount; ++PixelIndex) {
            size_t ByteOffset = PixelIndex * static_cast<size_t>(RgbaChannelCount);
            Color PixelColor(
                RawPixels[ByteOffset + RedOffset],
                RawPixels[ByteOffset + GreenOffset],
                RawPixels[ByteOffset + BlueOffset],
                RawPixels[ByteOffset + AlphaOffset]
            );
            NewTexture.Pixels[PixelIndex] = ConvertColorToARGB(PixelColor);
        }

        // Releases the raw stb_image buffer and stores the converted texture.
        stbi_image_free(RawPixels);
        LoadedTextures.emplace(TextureKey, std::move(NewTexture));
        NextTextureId += OneValue;

        return true;
    }

    void FreeTexture(const char* Filepath) {
        if (!Filepath) {
            return;
        }

        auto Entry = LoadedTextures.find(Filepath);
        if (Entry != LoadedTextures.end()) {
            LoadedTextures.erase(Entry);
        }
    }

    void RenderTexture(GraphicsContext* Context, const char* Filepath, int DestX, int DestY) {
        if (!Context || !Filepath) {
            return;
        }

        auto Entry = LoadedTextures.find(Filepath);
        if (Entry == LoadedTextures.end()) {
            return;
        }

        const TextureData& Texture = Entry->second;
        GraphicsBlitPixels(Context, Texture.Pixels.data(), Texture.Width, Texture.Height, DestX, DestY);
    }

    void RenderTexture(GraphicsContext* Context, const char* Filepath, int DestX, int DestY, int DestWidth, int DestHeight) {
        if (!Context || !Filepath) {
            return;
        }

        auto Entry = LoadedTextures.find(Filepath);
        if (Entry == LoadedTextures.end()) {
            return;
        }

        const TextureData& Texture = Entry->second;
        GraphicsBlitPixelsScaled(Context, Texture.Pixels.data(), Texture.Width, Texture.Height, DestX, DestY, DestWidth, DestHeight);
    }
}


