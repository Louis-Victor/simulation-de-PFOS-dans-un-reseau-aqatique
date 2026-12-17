#include "Framebuffer.h"
#include <algorithm>
#include <stdexcept>

Framebuffer::Framebuffer(){
    glGenFramebuffers(1, &_fbo);
    glGenTextures(1, &_texture);
    glGenRenderbuffers(1, &_depth);
}

Framebuffer::~Framebuffer(){
    glDeleteRenderbuffers(1, &_depth);
    glDeleteTextures(1, &_texture);
    glDeleteFramebuffers(1, &_fbo);
}

int Framebuffer::maxSize(){
    GLint texture = 0, renderbuffer = 0, viewport[2]{};
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &texture);
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &renderbuffer);
    glGetIntegerv(GL_MAX_VIEWPORT_DIMS, viewport);
    return std::min({texture, renderbuffer, viewport[0], viewport[1]});
}

void Framebuffer::resize(int w, int h){
    if(w == _width && h == _height && w > 0 && h > 0) return;
    const int limit = maxSize();
    if(w <= 0 || h <= 0 || w > limit || h > limit)
        throw std::invalid_argument("Dimensions du tampon de rendu invalides");

    GLint draw, read, texture, depth;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &depth);
    GLint unpack;
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, _fbo);
    glBindTexture(GL_TEXTURE_2D, _texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _texture, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, _depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, _depth);
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpack);
    if(status != GL_FRAMEBUFFER_COMPLETE){
        _width = _height = 0;
        throw std::runtime_error("Tampon de rendu incomplet");
    }
    _width = w;
    _height = h;
}

void Framebuffer::bind() const{
    glBindFramebuffer(GL_FRAMEBUFFER, _fbo);
}
