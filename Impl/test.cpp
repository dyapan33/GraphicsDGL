#define STB_IMAGE_IMPLEMENTATION
#include "API/ImageLoader/stb_image.h"
#include <stdio.h>
#include <string>
#include <iostream>



int main() {
    struct Texture {
        int Width;
        int Height;
        int Channels;
    } Texture;
    unsigned char* img = stbi_load("test.jpg", &Texture.Width, &Texture.Height, &Texture.Channels, 3);
    if (img == NULL) {
        printf("Error in loading the image\n");
        exit(1);
    }
    stbi_image_free(img);
}


