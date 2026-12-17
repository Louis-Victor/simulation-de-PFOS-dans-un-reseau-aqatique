#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <GL/glew.h>

class Framebuffer{
public:
    Framebuffer();
    ~Framebuffer();
    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    void resize(int width, int height);
    void bind() const;
    GLuint getTexture() const{ return _texture; }
    int getWidth() const{ return _width; }
    int getHeight() const{ return _height; }
    static int maxSize();

private:
    GLuint _fbo = 0, _texture = 0, _depth = 0;
    int _width = 0, _height = 0;
};

#endif
