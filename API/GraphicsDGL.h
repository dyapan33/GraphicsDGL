#pragma once
#include <cstdint>
#include <vector>



namespace DGL {
    constexpr uint8_t DefaultChannelValue = 0;
    constexpr uint8_t DefaultAlphaValue = 255;

    struct Point {
        int X;
        int Y;
    };
    struct Rect {
        int X;
        int Y;
        int Width;
        int Height;
    };
    struct Color {
        uint8_t R; // Red component (0-255).
        uint8_t G; // Green component (0-255).
        uint8_t B; // Blue component (0-255).
        uint8_t A; // Alpha component (0-255).

        // Initialises a Color with optional RGBA components.
        Color(
            uint8_t Red = DefaultChannelValue,
            uint8_t Green = DefaultChannelValue,
            uint8_t Blue = DefaultChannelValue,
            uint8_t Alpha = DefaultAlphaValue
        ) : R(Red), G(Green), B(Blue), A(Alpha) {}
    };
    struct TexturedVertex { // Used to get a Vertex' coordinates so we can properly make a Bounding Box
        // X, Y: makes rotating things on screen easier 
        float X;
        float Y;

        // UV coordinates
        float U;
        float V;
    };

    struct GraphicsContext; // Forward declaration.

    GraphicsContext* GraphicsInit(int Width, int Height); // Initialises a graphics context and allocates its framebuffer.

    void GraphicsSetPixel(GraphicsContext* Context, int X, int Y, Color PixelColor); // Sets a single pixel inside the active clip region.

    void GraphicsDrawLine(GraphicsContext* Context, Point StartPoint, Point EndPoint, Color LineColor); // Draws a line between two points using Bresenham's algorithm.
    void GraphicsDrawRect(GraphicsContext* Context, Point TopLeft, Point TopRight, Point BottomLeft, Point BottomRight, Color BorderColor, Color FillColor); // Draws a filled rectangle with a border.
    void GraphicsDrawTriangle(GraphicsContext* Context, Point VertexOne, Point VertexTwo, Point VertexThree, Color BorderColor, Color FillColor); // Draws a filled triangle with a border.
    void GraphicsDrawPolygon(GraphicsContext* Context, const std::vector<Point>& Vertices, Color BorderColor, Color FillColor); // Draws a filled polygon with a border.
    void GraphicsDrawCircle(GraphicsContext* Context, Point Center, int Radius, Color BorderColor, Color FillColor); // Draws a filled circle with a border.
    void GraphicsDrawBezier(GraphicsContext* Context, Point ControlZero, Point ControlOne, Point ControlTwo, Point ControlThree, Color CurveColor, int Steps); // Draws a cubic Bezier curve sampled across the given number of steps.
    void GraphicsClear(GraphicsContext* Context, Color ClearColor); // Clears the active clip region of the framebuffer with the given color.
    void GraphicsSetClipRect(GraphicsContext* Context, Rect ClipArea); // Restricts subsequent drawing and clearing to the given clip rectangle.
    void GraphicsResetClipRect(GraphicsContext* Context); // Resets the clip rectangle to cover the full framebuffer.

    void GraphicsBlit(GraphicsContext* DestContext, const GraphicsContext* SrcContext, int DestX, int DestY); // Copies pixels from a source graphics context into a destination graphics context.
    void GraphicsBlitPixels(GraphicsContext* DestContext, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight, int DestX, int DestY); // Copies packed ARGB pixels into a destination graphics context.
    void GraphicsBlitPixelsScaled(GraphicsContext* DestContext, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight, int DestX, int DestY, int DestWidth, int DestHeight); // Scales and copies packed ARGB pixels into a destination graphics context.
    void GraphicsDrawTexturedCircle(GraphicsContext* Context, Point Center, int Radius, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight); // Draws a texture masked inside a circle using bounding-box UVs.
    void GraphicsDrawTexturedRoundedRect(GraphicsContext* Context, Rect Bounds, int CornerRadius, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight); // Draws a texture masked inside a rounded rectangle using bounding-box UVs.
    void GraphicsDrawTexturedTriangle(GraphicsContext* Context, TexturedVertex VertexZero, TexturedVertex VertexOne, TexturedVertex VertexTwo, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight); // Draws a textured triangle using per-vertex UV interpolation.
    void GraphicsDrawTexturedQuad(GraphicsContext* Context, TexturedVertex TopLeft, TexturedVertex TopRight, TexturedVertex BottomRight, TexturedVertex BottomLeft, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight); // Draws a textured quad as two textured triangles.
    void GraphicsDrawTexturedPolygon(GraphicsContext* Context, const std::vector<TexturedVertex>& Vertices, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight); // Draws a convex textured polygon using a triangle fan.
    const void* GraphicsGetFramebufferData(const GraphicsContext* Context); // Returns a pointer to the raw ARGB framebuffer pixel data.    
    int GraphicsGetFramebufferWidth(const GraphicsContext* Context); // Returns the width of the framebuffer in pixels.

    
    int GraphicsGetFramebufferHeight(const GraphicsContext* Context); // Returns the height of the framebuffer in pixels.
    uint32_t ConvertColorToARGB(const Color& InputColor); // Packs an RGBA Color into a 32-bit ARGB value (0xAARRGGBB).

    void GraphicsShutdown(GraphicsContext* Context); // Frees the graphics context and its framebuffer.
}
