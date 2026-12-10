#ifndef TEXTURES_H
#define TEXTURES_H
#include "API/GraphicsDGL.h"



namespace DGL {
    bool LoadTexture(const char* Filepath); // Loads an image file into memory and caches its packed ARGB pixels.
    void FreeTexture(const char* Filepath); // Releases a previously loaded texture from memory.
    void RenderTexture(GraphicsContext* Context, const char* Filepath, int DestX, int DestY); // Draws a loaded texture at its native size.
    void RenderTexture(GraphicsContext* Context, const char* Filepath, int DestX, int DestY, int DestWidth, int DestHeight); // Draws a loaded texture scaled to the given width and height.
}

#endif
