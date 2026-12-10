#define LINUX_XORG
#include <GraphicsDGL.h>   // My graphics API header
#include <X11/Xlib.h>      // For Xorg windowing
#include <X11/Xutil.h>     // For XImage utilities
#include <iostream>        // For error output
#include <string.h>        // For memcpy
#include <unistd.h>        // For usleep (simple delay)
#include <vector>

using namespace DGL;

int main() {
    Display *x_display = XOpenDisplay(NULL); // Connect to X server

    if (x_display == NULL) {
        std::cerr << "Cannot open X display\n";
        return 1; // Exit with error code
    }

    int screen = DefaultScreen(x_display);
    Window root_window = RootWindow(x_display, screen);

    const int WINDOW_WIDTH = 640;
    const int WINDOW_HEIGHT = 480;

    Window x_window = XCreateSimpleWindow(x_display, root_window,
                                        0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
                                        5,
                                        BlackPixel(x_display, screen),
                                        WhitePixel(x_display, screen));

    XSetStandardProperties(x_display, x_window, "My DGL Graphics", "Icon Name", None, NULL, 0, NULL);

    XSelectInput(x_display, x_window, ExposureMask | ButtonPressMask | KeyPressMask);

    XMapWindow(x_display, x_window);
    XFlush(x_display);

    GC x_gc = XCreateGC(x_display, x_window, 0, NULL); // Corrected: Provide all arguments
    if (!x_gc) {
        std::cerr << "Failed to create X Graphics Context (GC)" << std::endl;
        XDestroyWindow(x_display, x_window);
        XCloseDisplay(x_display);
        return 1;
    }
    XSetForeground(x_display, x_gc, BlackPixel(x_display, screen)); // Not strictly needed for XPutImage with ZPixmap


    GraphicsContext* gfx_ctx = GraphicsInit(WINDOW_WIDTH, WINDOW_HEIGHT);
    if (!gfx_ctx) {
        std::cerr << "Failed to initialize graphics library!" << std::endl;
        XFreeGC(x_display, x_gc);
        XDestroyWindow(x_display, x_window);
        XCloseDisplay(x_display);
        return 1;
    }

    int LocationCenterW = WINDOW_WIDTH / 2;
    int LocationCenterH = WINDOW_HEIGHT / 2;

    // Create the XImage once outside the loop, directly using your graphics library's framebuffer.
    // The X server will now use this same buffer, eliminating the need for memcpy.
    XImage* x_image = XCreateImage(x_display, DefaultVisual(x_display, screen), DefaultDepth(x_display, screen),
                                    ZPixmap, 0, (char*)GraphicsGetFramebufferData(gfx_ctx),
                                    GraphicsGetFramebufferWidth(gfx_ctx),
                                    GraphicsGetFramebufferHeight(gfx_ctx), 32, 0);

    if (!x_image) {
        std::cerr << "Failed to create XImage!" << std::endl;
        GraphicsShutdown(gfx_ctx);
        XFreeGC(x_display, x_gc);
        XDestroyWindow(x_display, x_window);
        XCloseDisplay(x_display);
        return 1;
    }
    XEvent event;
    bool running = true;
    while (running) {
        while (XPending(x_display)) {
            XNextEvent(x_display, &event);
            if (event.type == KeyPress) {
                KeySym key = XLookupKeysym(&event.xkey, 0);
                if (key == XK_q) {
                    running = false;
                }
            }
            // Add more event handling as needed
            //
        }

        // --- Drawing Logic using Your API ---
        GraphicsClear(gfx_ctx, {0, 0, 0, 255}); // Clear to black (RGBA)
        

        // No memcpy needed. XPutImage will now read directly from your graphics library's buffer.
        XPutImage(x_display, x_window, x_gc, x_image, 0, 0, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
        XFlush(x_display);

        usleep(16000);
    }
    

    // X11 did not allocate the data, so we don't need to destroy the image itself.
    // GraphicsShutdown will clean up the framebuffer memory.
    GraphicsShutdown(gfx_ctx);
    XFreeGC(x_display, x_gc);
    XDestroyWindow(x_display, x_window);
    XCloseDisplay(x_display);

    return 0;
}


