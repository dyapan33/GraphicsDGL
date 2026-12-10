### GETTING STARTED
Disclaimer: this library does not handle window creation. It only handles 2D Graphics.

## How to include this library into your C/C++ code
To include this library into your C/C++ code - you first need to link it to your program. Next, you need to include GraphicsDGL.h like this:
#include <GraphicsDGL.h>
above your include of GraphicsDGL.h you need to specify your platform using the #define syntax, here are your options:
#define LINUX_XORG
#define LINUX_WAYLAND
#define WIN
#define MAC
Ok, now you got the library included! Well done!

## How to Initialise
To Initialise, it's pretty simple, just type in:
GraphicsContext* [CTX] = GraphicsInit(WINDOW_WIDTH, WINDOW_HEIGHT);
The "[CTX]" you can replace with anything you want. The WINDOW_WIDTH and WINDOW_HEIGHT you have to replace with your window's height and width.

## How to draw a line
To draw a line you need to type in "GraphicsDrawLine();", inside the parenthesis, you need to type the CTX you set, the Start Point, End Point, and the color of the line.

## Colors
GraphicsDGL uses the RGBA format. Here is how RGBA looks like:
R    B    G    A
255, 255, 255, 255   --> This color is white in RGBA (Red, Green, Blue, Alpha)
The A of RGBA stands for Alpha, this means how opaque the color is. 255 is the max.

## Identifiers
You may see in drawing functions part of this library there are identifiers, this is how the system can identify your shape, say you want to resize the shape using a line of code, you will need to parse in the shape's identifier.<b> Make sure all identifiers are different.</b>

## How to draw a rectangle
To draw a rectangle, you need to type in "GraphicsDrawRect()", inside the parenthesis, you need to type the CTX you set, the Identifier to this rectangle, The top left coordinate (in curly brackets), top right coordinate, bottom left coordinate and the bottom right coordinate, the border color of the rectangle, and finally it takes the inside color of the rectangle.

## How to draw a triangle
To draw a triangle, you need to type in "GraphicsDrawTriangle()", inside the parenthesis, you need to type the CTX you set, the Identifier to this triangle, V1 (V stands for Vertex) coordinate, V2 coordinate, V3 coordinate, the border color of the triangle, and finally it takes the inside color of the triangle.

## How to draw a circle
To draw a circle you need to type in "GraphicsDrawCircle()" and then type in your CTX, again, type in the Identifier, then the radius of the circle (100 is the max), the border color, and finally the Inside color.

## GraphicsClear() function
DISCLAIMER: If your using X11, you need to add an event listener for every time the window resizes and recall this functiony
---
The GraphicsClear function will change the color of the window.

## Shutting down the library
At the end of your program, you need to call GraphicsShutdown(), it only takes your CTX that you defined in the Init Function.

## More primatives/drawing textures
To draw more primatives (shapes) and textures look at the PrimativesAndImages.md file, this covers how to draw more advanced primatives, how to render an image/texture to the screen and how to use transformations.

## Font rendering
If you want to find out how to render fonts, go to FontRendering.md.


