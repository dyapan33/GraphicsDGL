#include "API/GraphicsDGL.h"
#include "API/FontRender.h"
#include "API/Textures.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>



namespace DGL {
    namespace {
        constexpr int ZeroValue = 0;
        constexpr int OneValue = 1;
        constexpr int NegativeOneValue = -1;
        constexpr int PairStride = 1 + 1;
        constexpr int DoubleFactor = 1 + 1;
        constexpr int MinPolygonVertices = 3;
        constexpr int TriangleVertexCount = 3;
        constexpr int BezierWeight = 3;
        constexpr uint32_t BitsPerByte = 7 + 1;
        constexpr uint32_t GreenShift = BitsPerByte;
        constexpr uint32_t RedShift = BitsPerByte + BitsPerByte;
        constexpr uint32_t AlphaShift = BitsPerByte * 3;
        constexpr uint8_t BlackChannel = 0;
        constexpr uint8_t FullAlpha = 255;
        constexpr float ZeroFloat = 0;
        constexpr float HalfFloat = 0.5f;
        constexpr float OneFloat = 1;
        constexpr int HalfDivisor = 1 + 1;
    }

    struct PackedColor {
        uint32_t Value;
    };

    struct GraphicsContext {
        int Width;
        int Height;
        Rect ClipRect;
        std::vector<PackedColor> Framebuffer;
    };

    namespace {
        // Computes the inclusive clip bounds for a graphics context.
        bool GetClipBounds(const GraphicsContext* Context, int& MinX, int& MinY, int& MaxX, int& MaxY) {
            if (!Context || Context->ClipRect.Width <= ZeroValue || Context->ClipRect.Height <= ZeroValue) {
                return false;
            }

            MinX = Context->ClipRect.X;
            MinY = Context->ClipRect.Y;
            MaxX = Context->ClipRect.X + Context->ClipRect.Width - OneValue;
            MaxY = Context->ClipRect.Y + Context->ClipRect.Height - OneValue;

            return true;
        }

        // Fills a horizontal scanline segment clipped to the active clip bounds.
        void FillScanline(GraphicsContext* Context, int Y, int StartX, int EndX, PackedColor FillColor) {
            int ClipMinX = ZeroValue;
            int ClipMinY = ZeroValue;
            int ClipMaxX = ZeroValue;
            int ClipMaxY = ZeroValue;
            if (!GetClipBounds(Context, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
                return;
            }

            if (Y < ClipMinY || Y > ClipMaxY) {
                return;
            }

            int ClampedStartX = std::max(ClipMinX, StartX);
            int ClampedEndX = std::min(ClipMaxX, EndX);
            if (ClampedStartX > ClampedEndX) {
                return;
            }

            int RowOffset = Y * Context->Width;
            for (int X = ClampedStartX; X <= ClampedEndX; ++X) {
                Context->Framebuffer[RowOffset + X] = FillColor;
            }
        }

        // Samples a single ARGB pixel from a texture using normalized UV coordinates.
        uint32_t SampleTexture(const uint32_t* SrcPixels, int SrcWidth, int SrcHeight, float U, float V) {
            float ClampedU = std::clamp(U, ZeroFloat, OneFloat);
            float ClampedV = std::clamp(V, ZeroFloat, OneFloat);
            int SrcX = std::clamp(static_cast<int>(ClampedU * static_cast<float>(SrcWidth)), ZeroValue, SrcWidth - OneValue);
            int SrcY = std::clamp(static_cast<int>(ClampedV * static_cast<float>(SrcHeight)), ZeroValue, SrcHeight - OneValue);

            return SrcPixels[SrcY * SrcWidth + SrcX];
        }

        // Tests whether a pixel coordinate lies inside a rounded rectangle.
        bool IsInsideRoundedRect(int X, int Y, Rect Bounds, int CornerRadius) {
            int InnerLeft = Bounds.X + CornerRadius;
            int InnerRight = Bounds.X + Bounds.Width - OneValue - CornerRadius;
            int InnerTop = Bounds.Y + CornerRadius;
            int InnerBottom = Bounds.Y + Bounds.Height - OneValue - CornerRadius;

            if ((X >= InnerLeft && X <= InnerRight) || (Y >= InnerTop && Y <= InnerBottom)) {
                return true;
            }

            int CornerCenterX = (X < InnerLeft) ? InnerLeft : InnerRight;
            int CornerCenterY = (Y < InnerTop) ? InnerTop : InnerBottom;
            int DeltaX = X - CornerCenterX;
            int DeltaY = Y - CornerCenterY;

            return (DeltaX * DeltaX + DeltaY * DeltaY) <= (CornerRadius * CornerRadius);
        }

        // Computes the signed 2D edge function for barycentric triangle testing.
        float ComputeEdgeFunction(const TexturedVertex& StartVertex, const TexturedVertex& EndVertex, float PointX, float PointY) {
            return (PointX - StartVertex.X) * (EndVertex.Y - StartVertex.Y) - (PointY - StartVertex.Y) * (EndVertex.X - StartVertex.X);
        }
    }

    uint32_t ConvertColorToARGB(const Color& InputColor) {
        // Packs RGBA components into 0xAARRGGBB byte order.
        uint32_t AlphaPart = static_cast<uint32_t>(InputColor.A) << AlphaShift;
        uint32_t RedPart = static_cast<uint32_t>(InputColor.R) << RedShift;
        uint32_t GreenPart = static_cast<uint32_t>(InputColor.G) << GreenShift;
        uint32_t BluePart = static_cast<uint32_t>(InputColor.B);

        return AlphaPart | RedPart | GreenPart | BluePart;
    }

    GraphicsContext* GraphicsInit(int Width, int Height) {
        if (Width <= ZeroValue || Height <= ZeroValue) {
            return nullptr;
        }

        GraphicsContext* Context = new GraphicsContext();
        Context->Width = Width;
        Context->Height = Height;
        Context->ClipRect = {ZeroValue, ZeroValue, Width, Height};
        Context->Framebuffer.resize(static_cast<size_t>(Width) * static_cast<size_t>(Height));

        GraphicsClear(Context, {BlackChannel, BlackChannel, BlackChannel, FullAlpha});

        return Context;
    }

    void GraphicsSetPixel(GraphicsContext* Context, int X, int Y, Color PixelColor) {
        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(Context, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        if (X >= ClipMinX && X <= ClipMaxX && Y >= ClipMinY && Y <= ClipMaxY) {
            Context->Framebuffer[Y * Context->Width + X].Value = ConvertColorToARGB(PixelColor);
        }
    }

    void GraphicsDrawLine(GraphicsContext* Context, Point StartPoint, Point EndPoint, Color LineColor) {
        if (!Context) {
            return;
        }

        int DeltaX = std::abs(EndPoint.X - StartPoint.X);
        int DeltaY = std::abs(EndPoint.Y - StartPoint.Y);
        int StepX = (StartPoint.X < EndPoint.X) ? OneValue : NegativeOneValue;
        int StepY = (StartPoint.Y < EndPoint.Y) ? OneValue : NegativeOneValue;
        int Error = DeltaX - DeltaY;

        // Steps along the line using Bresenham's algorithm until the end point is reached.
        while (true) {
            GraphicsSetPixel(Context, StartPoint.X, StartPoint.Y, LineColor);
            if (StartPoint.X == EndPoint.X && StartPoint.Y == EndPoint.Y) {
                break;
            }

            int DoubleError = DoubleFactor * Error;
            if (DoubleError > -DeltaY) {
                Error -= DeltaY;
                StartPoint.X += StepX;
            }
            if (DoubleError < DeltaX) {
                Error += DeltaX;
                StartPoint.Y += StepY;
            }
        }
    }

    void GraphicsDrawRect(GraphicsContext* Context, Point TopLeft, Point TopRight, Point BottomLeft, Point BottomRight, Color BorderColor, Color FillColor) {
        if (!Context) {
            return;
        }

        // Fills the rectangle before drawing the border so border lines stay visible.
        PackedColor PackedFillColor = {ConvertColorToARGB(FillColor)};
        int FillStartY = std::min(TopLeft.Y, BottomRight.Y);
        int FillEndY = std::max(TopLeft.Y, BottomRight.Y);
        int FillStartX = std::min(TopLeft.X, BottomRight.X);
        int FillEndX = std::max(TopLeft.X, BottomRight.X);

        for (int Y = FillStartY; Y <= FillEndY; ++Y) {
            FillScanline(Context, Y, FillStartX, FillEndX, PackedFillColor);
        }

        // Draws the four border edges.
        GraphicsDrawLine(Context, TopLeft, TopRight, BorderColor);
        GraphicsDrawLine(Context, TopRight, BottomRight, BorderColor);
        GraphicsDrawLine(Context, BottomRight, BottomLeft, BorderColor);
        GraphicsDrawLine(Context, BottomLeft, TopLeft, BorderColor);
    }

    void GraphicsDrawTriangle(GraphicsContext* Context, Point VertexOne, Point VertexTwo, Point VertexThree, Color BorderColor, Color FillColor) {
        if (!Context) {
            return;
        }

        // Sorts the triangle vertices from top to bottom by Y-coordinate.
        PackedColor PackedFillColor = {ConvertColorToARGB(FillColor)};
        std::vector<Point> SortedVertices = {VertexOne, VertexTwo, VertexThree};
        std::sort(SortedVertices.begin(), SortedVertices.end(), [](const Point& First, const Point& Second) {
            return First.Y < Second.Y;
        });

        Point TopVertex = SortedVertices[ZeroValue];
        Point MidVertex = SortedVertices[OneValue];
        Point BottomVertex = SortedVertices[TriangleVertexCount - OneValue];
        int TotalHeight = BottomVertex.Y - TopVertex.Y;

        if (TotalHeight > ZeroValue) {
            // Fills the upper half of the triangle from the top vertex to the middle vertex.
            int UpperHeight = MidVertex.Y - TopVertex.Y;
            if (UpperHeight > ZeroValue) {
                for (int Y = TopVertex.Y; Y <= MidVertex.Y; ++Y) {
                    float LongX = static_cast<float>(Y - TopVertex.Y) * (BottomVertex.X - TopVertex.X) / TotalHeight + TopVertex.X;
                    float ShortX = static_cast<float>(Y - TopVertex.Y) * (MidVertex.X - TopVertex.X) / UpperHeight + TopVertex.X;
                    if (LongX > ShortX) {
                        std::swap(LongX, ShortX);
                    }

                    FillScanline(Context, Y, static_cast<int>(LongX), static_cast<int>(ShortX), PackedFillColor);
                }
            }

            // Fills the lower half of the triangle from the middle vertex to the bottom vertex.
            int LowerHeight = BottomVertex.Y - MidVertex.Y;
            if (LowerHeight > ZeroValue) {
                for (int Y = MidVertex.Y; Y <= BottomVertex.Y; ++Y) {
                    float LongX = static_cast<float>(Y - TopVertex.Y) * (BottomVertex.X - TopVertex.X) / TotalHeight + TopVertex.X;
                    float ShortX = static_cast<float>(Y - MidVertex.Y) * (BottomVertex.X - MidVertex.X) / LowerHeight + MidVertex.X;
                    if (LongX > ShortX) {
                        std::swap(LongX, ShortX);
                    }

                    FillScanline(Context, Y, static_cast<int>(LongX), static_cast<int>(ShortX), PackedFillColor);
                }
            }
        }

        // Draws the triangle border edges on top of the fill.
        GraphicsDrawLine(Context, VertexOne, VertexTwo, BorderColor);
        GraphicsDrawLine(Context, VertexTwo, VertexThree, BorderColor);
        GraphicsDrawLine(Context, VertexThree, VertexOne, BorderColor);
    }

    void GraphicsDrawPolygon(GraphicsContext* Context, const std::vector<Point>& Vertices, Color BorderColor, Color FillColor) {
        if (!Context || static_cast<int>(Vertices.size()) < MinPolygonVertices) {
            return;
        }

        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(Context, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        // Computes the clamped vertical bounds of the polygon.
        PackedColor PackedFillColor = {ConvertColorToARGB(FillColor)};
        int MinY = Vertices[ZeroValue].Y;
        int MaxY = Vertices[ZeroValue].Y;
        for (const Point& Vertex : Vertices) {
            MinY = std::min(MinY, Vertex.Y);
            MaxY = std::max(MaxY, Vertex.Y);
        }

        MinY = std::max(ClipMinY, MinY);
        MaxY = std::min(ClipMaxY, MaxY);

        // Scanline-fills the polygon using the even-odd intersection rule.
        for (int Y = MinY; Y <= MaxY; ++Y) {
            std::vector<int> Intersections;
            for (size_t Index = ZeroValue; Index < Vertices.size(); ++Index) {
                const Point& StartVertex = Vertices[Index];
                const Point& EndVertex = Vertices[(Index + OneValue) % Vertices.size()];
                if ((StartVertex.Y <= Y && EndVertex.Y > Y) || (EndVertex.Y <= Y && StartVertex.Y > Y)) {
                    float InterceptX = static_cast<float>(Y - StartVertex.Y) * (EndVertex.X - StartVertex.X) / (EndVertex.Y - StartVertex.Y) + StartVertex.X;
                    Intersections.push_back(static_cast<int>(InterceptX));
                }
            }

            std::sort(Intersections.begin(), Intersections.end());

            for (size_t Index = ZeroValue; Index + OneValue < Intersections.size(); Index += PairStride) {
                FillScanline(Context, Y, Intersections[Index], Intersections[Index + OneValue], PackedFillColor);
            }
        }

        // Draws the polygon border edges on top of the fill.
        for (size_t Index = ZeroValue; Index < Vertices.size(); ++Index) {
            GraphicsDrawLine(Context, Vertices[Index], Vertices[(Index + OneValue) % Vertices.size()], BorderColor);
        }
    }

    void GraphicsDrawCircle(GraphicsContext* Context, Point Center, int Radius, Color BorderColor, Color FillColor) {
        if (!Context || Radius < ZeroValue) {
            return;
        }

        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(Context, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        // Computes the clipped bounding box and squared radius thresholds.
        PackedColor PackedFillColor = {ConvertColorToARGB(FillColor)};
        PackedColor PackedBorderColor = {ConvertColorToARGB(BorderColor)};
        int StartX = std::max(ClipMinX, Center.X - Radius);
        int EndX = std::min(ClipMaxX, Center.X + Radius);
        int StartY = std::max(ClipMinY, Center.Y - Radius);
        int EndY = std::min(ClipMaxY, Center.Y + Radius);
        int OuterRadiusSquared = Radius * Radius;
        int InnerRadius = std::max(ZeroValue, Radius - OneValue);
        int InnerRadiusSquared = InnerRadius * InnerRadius;

        // Fills the interior and draws the border in a single pass using squared distance.
        for (int Y = StartY; Y <= EndY; ++Y) {
            int DeltaY = Y - Center.Y;
            int DeltaYSquared = DeltaY * DeltaY;
            int RowOffset = Y * Context->Width;

            for (int X = StartX; X <= EndX; ++X) {
                int DeltaX = X - Center.X;
                int DistanceSquared = DeltaX * DeltaX + DeltaYSquared;
                if (DistanceSquared <= OuterRadiusSquared) {
                    if (DistanceSquared >= InnerRadiusSquared) {
                        Context->Framebuffer[RowOffset + X] = PackedBorderColor;
                    } else {
                        Context->Framebuffer[RowOffset + X] = PackedFillColor;
                    }
                }
            }
        }
    }

    void GraphicsDrawBezier(GraphicsContext* Context, Point ControlZero, Point ControlOne, Point ControlTwo, Point ControlThree, Color CurveColor, int Steps) {
        if (!Context || Steps <= ZeroValue) {
            return;
        }

        Point PreviousPoint = ControlZero;

        // Samples points along the cubic Bezier curve and connects them with line segments.
        for (int StepIndex = OneValue; StepIndex <= Steps; ++StepIndex) {
            float T = static_cast<float>(StepIndex) / static_cast<float>(Steps);
            float InverseT = OneFloat - T;
            float InverseTSquared = InverseT * InverseT;
            float InverseTCubed = InverseTSquared * InverseT;
            float TSquared = T * T;
            float TCubed = TSquared * T;

            float CurveX = InverseTCubed * ControlZero.X + BezierWeight * InverseTSquared * T * ControlOne.X + BezierWeight * InverseT * TSquared * ControlTwo.X + TCubed * ControlThree.X;
            float CurveY = InverseTCubed * ControlZero.Y + BezierWeight * InverseTSquared * T * ControlOne.Y + BezierWeight * InverseT * TSquared * ControlTwo.Y + TCubed * ControlThree.Y;
            Point CurrentPoint = {static_cast<int>(CurveX), static_cast<int>(CurveY)};

            GraphicsDrawLine(Context, PreviousPoint, CurrentPoint, CurveColor);
            PreviousPoint = CurrentPoint;
        }
    }

    void GraphicsClear(GraphicsContext* Context, Color ClearColor) {
        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(Context, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        PackedColor PackedClearColor = {ConvertColorToARGB(ClearColor)};
        bool IsFullBuffer = (ClipMinX == ZeroValue && ClipMinY == ZeroValue && Context->ClipRect.Width == Context->Width && Context->ClipRect.Height == Context->Height);

        if (IsFullBuffer) {
            std::fill(Context->Framebuffer.begin(), Context->Framebuffer.end(), PackedClearColor);
            return;
        }

        for (int Y = ClipMinY; Y <= ClipMaxY; ++Y) {
            int RowOffset = Y * Context->Width;
            std::fill(Context->Framebuffer.begin() + RowOffset + ClipMinX, Context->Framebuffer.begin() + RowOffset + ClipMaxX + OneValue, PackedClearColor);
        }
    }

    void GraphicsSetClipRect(GraphicsContext* Context, Rect ClipArea) {
        if (!Context) {
            return;
        }

        int Left = std::max(ZeroValue, ClipArea.X);
        int Top = std::max(ZeroValue, ClipArea.Y);
        int Right = std::min(Context->Width, ClipArea.X + ClipArea.Width);
        int Bottom = std::min(Context->Height, ClipArea.Y + ClipArea.Height);

        Context->ClipRect = {Left, Top, std::max(ZeroValue, Right - Left), std::max(ZeroValue, Bottom - Top)};
    }

    void GraphicsResetClipRect(GraphicsContext* Context) {
        if (!Context) {
            return;
        }

        Context->ClipRect = {ZeroValue, ZeroValue, Context->Width, Context->Height};
    }

    void GraphicsBlitPixels(GraphicsContext* DestContext, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight, int DestX, int DestY) {
        if (!DestContext || !SrcPixels || SrcWidth <= ZeroValue || SrcHeight <= ZeroValue) {
            return;
        }

        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(DestContext, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        // Uses a single copy when both buffers match in size and no clipping is needed.
        bool IsExactMatch = (DestX == ZeroValue && DestY == ZeroValue && DestContext->Width == SrcWidth && DestContext->Height == SrcHeight && ClipMinX == ZeroValue && ClipMinY == ZeroValue && DestContext->ClipRect.Width == DestContext->Width && DestContext->ClipRect.Height == DestContext->Height);
        if (IsExactMatch) {
            std::memcpy(DestContext->Framebuffer.data(), SrcPixels, DestContext->Framebuffer.size() * sizeof(PackedColor));
            return;
        }

        // Computes the clipped overlap region between source and destination.
        int StartX = std::max(ClipMinX, DestX);
        int StartY = std::max(ClipMinY, DestY);
        int EndX = std::min(ClipMaxX, DestX + SrcWidth - OneValue);
        int EndY = std::min(ClipMaxY, DestY + SrcHeight - OneValue);
        if (StartX > EndX || StartY > EndY) {
            return;
        }

        size_t RowPixels = static_cast<size_t>(EndX - StartX + OneValue);
        size_t RowBytes = RowPixels * sizeof(PackedColor);
        int SrcStartX = StartX - DestX;

        for (int Y = StartY; Y <= EndY; ++Y) {
            int SrcY = Y - DestY;
            const uint32_t* SrcRow = SrcPixels + SrcY * SrcWidth + SrcStartX;
            PackedColor* DestRow = DestContext->Framebuffer.data() + Y * DestContext->Width + StartX;
            std::memcpy(DestRow, SrcRow, RowBytes);
        }
    }

    void GraphicsBlitPixelsScaled(GraphicsContext* DestContext, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight, int DestX, int DestY, int DestWidth, int DestHeight) {
        if (!DestContext || !SrcPixels || SrcWidth <= ZeroValue || SrcHeight <= ZeroValue || DestWidth <= ZeroValue || DestHeight <= ZeroValue) {
            return;
        }

        if (DestWidth == SrcWidth && DestHeight == SrcHeight) {
            GraphicsBlitPixels(DestContext, SrcPixels, SrcWidth, SrcHeight, DestX, DestY);
            return;
        }

        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(DestContext, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        // Computes the clipped destination region for the scaled blit.
        int StartX = std::max(ClipMinX, DestX);
        int StartY = std::max(ClipMinY, DestY);
        int EndX = std::min(ClipMaxX, DestX + DestWidth - OneValue);
        int EndY = std::min(ClipMaxY, DestY + DestHeight - OneValue);
        if (StartX > EndX || StartY > EndY) {
            return;
        }

        // Samples source pixels using nearest-neighbor scaling inside the clipped bounds.
        for (int Y = StartY; Y <= EndY; ++Y) {
            int SrcY = static_cast<int>((static_cast<int64_t>(Y - DestY) * SrcHeight) / DestHeight);
            const uint32_t* SrcRow = SrcPixels + SrcY * SrcWidth;
            PackedColor* DestRow = DestContext->Framebuffer.data() + Y * DestContext->Width;

            for (int X = StartX; X <= EndX; ++X) {
                int SrcX = static_cast<int>((static_cast<int64_t>(X - DestX) * SrcWidth) / DestWidth);
                DestRow[X].Value = SrcRow[SrcX];
            }
        }
    }

    void GraphicsDrawTexturedCircle(GraphicsContext* Context, Point Center, int Radius, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight) {
        if (!Context || !SrcPixels || Radius <= ZeroValue || SrcWidth <= ZeroValue || SrcHeight <= ZeroValue) {
            return;
        }

        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(Context, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        // Computes the circle bounding box and clips it to the active clip region.
        int BoxLeft = Center.X - Radius;
        int BoxTop = Center.Y - Radius;
        float Diameter = static_cast<float>(Radius * DoubleFactor);
        int StartX = std::max(ClipMinX, BoxLeft);
        int EndX = std::min(ClipMaxX, Center.X + Radius);
        int StartY = std::max(ClipMinY, BoxTop);
        int EndY = std::min(ClipMaxY, Center.Y + Radius);
        int RadiusSquared = Radius * Radius;

        // Maps pixels inside the circle onto texture UVs via the bounding square.
        for (int Y = StartY; Y <= EndY; ++Y) {
            int DeltaY = Y - Center.Y;
            int DeltaYSquared = DeltaY * DeltaY;
            float V = static_cast<float>(Y - BoxTop) / Diameter;
            PackedColor* DestRow = Context->Framebuffer.data() + Y * Context->Width;

            for (int X = StartX; X <= EndX; ++X) {
                int DeltaX = X - Center.X;
                if (DeltaX * DeltaX + DeltaYSquared <= RadiusSquared) {
                    float U = static_cast<float>(X - BoxLeft) / Diameter;
                    DestRow[X].Value = SampleTexture(SrcPixels, SrcWidth, SrcHeight, U, V);
                }
            }
        }
    }

    void GraphicsDrawTexturedRoundedRect(GraphicsContext* Context, Rect Bounds, int CornerRadius, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight) {
        if (!Context || !SrcPixels || Bounds.Width <= ZeroValue || Bounds.Height <= ZeroValue || SrcWidth <= ZeroValue || SrcHeight <= ZeroValue) {
            return;
        }

        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(Context, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        // Clamps the corner radius and clips the destination bounds.
        int MaxRadius = std::min(Bounds.Width, Bounds.Height) / HalfDivisor;
        int ClampedRadius = std::clamp(CornerRadius, ZeroValue, MaxRadius);
        int StartX = std::max(ClipMinX, Bounds.X);
        int EndX = std::min(ClipMaxX, Bounds.X + Bounds.Width - OneValue);
        int StartY = std::max(ClipMinY, Bounds.Y);
        int EndY = std::min(ClipMaxY, Bounds.Y + Bounds.Height - OneValue);
        float FloatWidth = static_cast<float>(Bounds.Width);
        float FloatHeight = static_cast<float>(Bounds.Height);

        // Maps pixels inside the rounded rectangle onto texture UVs.
        for (int Y = StartY; Y <= EndY; ++Y) {
            float V = static_cast<float>(Y - Bounds.Y) / FloatHeight;
            PackedColor* DestRow = Context->Framebuffer.data() + Y * Context->Width;

            for (int X = StartX; X <= EndX; ++X) {
                if (IsInsideRoundedRect(X, Y, Bounds, ClampedRadius)) {
                    float U = static_cast<float>(X - Bounds.X) / FloatWidth;
                    DestRow[X].Value = SampleTexture(SrcPixels, SrcWidth, SrcHeight, U, V);
                }
            }
        }
    }

    void GraphicsDrawTexturedTriangle(GraphicsContext* Context, TexturedVertex VertexZero, TexturedVertex VertexOne, TexturedVertex VertexTwo, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight) {
        if (!Context || !SrcPixels || SrcWidth <= ZeroValue || SrcHeight <= ZeroValue) {
            return;
        }

        int ClipMinX = ZeroValue;
        int ClipMinY = ZeroValue;
        int ClipMaxX = ZeroValue;
        int ClipMaxY = ZeroValue;
        if (!GetClipBounds(Context, ClipMinX, ClipMinY, ClipMaxX, ClipMaxY)) {
            return;
        }

        // Rejects degenerate triangles with zero area.
        float TotalArea = ComputeEdgeFunction(VertexZero, VertexOne, VertexTwo.X, VertexTwo.Y);
        if (TotalArea == ZeroFloat) {
            return;
        }

        // Computes the clipped bounding box of the triangle.
        int MinX = static_cast<int>(std::floor(std::min({VertexZero.X, VertexOne.X, VertexTwo.X})));
        int MaxX = static_cast<int>(std::ceil(std::max({VertexZero.X, VertexOne.X, VertexTwo.X})));
        int MinY = static_cast<int>(std::floor(std::min({VertexZero.Y, VertexOne.Y, VertexTwo.Y})));
        int MaxY = static_cast<int>(std::ceil(std::max({VertexZero.Y, VertexOne.Y, VertexTwo.Y})));
        int StartX = std::max(ClipMinX, MinX);
        int EndX = std::min(ClipMaxX, MaxX);
        int StartY = std::max(ClipMinY, MinY);
        int EndY = std::min(ClipMaxY, MaxY);
        float InverseArea = OneFloat / TotalArea;

        // Evaluates barycentric weights and interpolates UVs for every covered pixel.
        for (int Y = StartY; Y <= EndY; ++Y) {
            float SampleY = static_cast<float>(Y) + HalfFloat;
            PackedColor* DestRow = Context->Framebuffer.data() + Y * Context->Width;

            for (int X = StartX; X <= EndX; ++X) {
                float SampleX = static_cast<float>(X) + HalfFloat;
                float EdgeZero = ComputeEdgeFunction(VertexOne, VertexTwo, SampleX, SampleY);
                float EdgeOne = ComputeEdgeFunction(VertexTwo, VertexZero, SampleX, SampleY);
                float EdgeTwo = ComputeEdgeFunction(VertexZero, VertexOne, SampleX, SampleY);

                bool IsInsideCW = (EdgeZero >= ZeroFloat && EdgeOne >= ZeroFloat && EdgeTwo >= ZeroFloat);
                bool IsInsideCCW = (EdgeZero <= ZeroFloat && EdgeOne <= ZeroFloat && EdgeTwo <= ZeroFloat);
                if (IsInsideCW || IsInsideCCW) {
                    float WeightZero = EdgeZero * InverseArea;
                    float WeightOne = EdgeOne * InverseArea;
                    float WeightTwo = EdgeTwo * InverseArea;
                    float U = WeightZero * VertexZero.U + WeightOne * VertexOne.U + WeightTwo * VertexTwo.U;
                    float V = WeightZero * VertexZero.V + WeightOne * VertexOne.V + WeightTwo * VertexTwo.V;
                    DestRow[X].Value = SampleTexture(SrcPixels, SrcWidth, SrcHeight, U, V);
                }
            }
        }
    }

    void GraphicsDrawTexturedQuad(GraphicsContext* Context, TexturedVertex TopLeft, TexturedVertex TopRight, TexturedVertex BottomRight, TexturedVertex BottomLeft, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight) {
        GraphicsDrawTexturedTriangle(Context, TopLeft, TopRight, BottomRight, SrcPixels, SrcWidth, SrcHeight);
        GraphicsDrawTexturedTriangle(Context, TopLeft, BottomRight, BottomLeft, SrcPixels, SrcWidth, SrcHeight);
    }

    void GraphicsDrawTexturedPolygon(GraphicsContext* Context, const std::vector<TexturedVertex>& Vertices, const uint32_t* SrcPixels, int SrcWidth, int SrcHeight) {
        if (static_cast<int>(Vertices.size()) < MinPolygonVertices) {
            return;
        }

        // Fans triangles from the first vertex across the polygon.
        for (size_t Index = OneValue; Index + OneValue < Vertices.size(); ++Index) {
            GraphicsDrawTexturedTriangle(Context, Vertices[ZeroValue], Vertices[Index], Vertices[Index + OneValue], SrcPixels, SrcWidth, SrcHeight);
        }
    }

    void GraphicsBlit(GraphicsContext* DestContext, const GraphicsContext* SrcContext, int DestX, int DestY) {
        if (!DestContext || !SrcContext) {
            return;
        }

        const uint32_t* SrcPixels = reinterpret_cast<const uint32_t*>(SrcContext->Framebuffer.data());
        GraphicsBlitPixels(DestContext, SrcPixels, SrcContext->Width, SrcContext->Height, DestX, DestY);
    }

    const void* GraphicsGetFramebufferData(const GraphicsContext* Context) {
        return Context ? Context->Framebuffer.data() : nullptr;
    }

    int GraphicsGetFramebufferWidth(const GraphicsContext* Context) {
        return Context ? Context->Width : ZeroValue;
    }

    int GraphicsGetFramebufferHeight(const GraphicsContext* Context) {
        return Context ? Context->Height : ZeroValue;
    }

    void GraphicsShutdown(GraphicsContext* Context) {
        delete Context;
    }
}
