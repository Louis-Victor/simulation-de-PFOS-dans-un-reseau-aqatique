#include "Renderer.h"
#include "Shader.h"
#include "Model.h"
#include "Camera.h"
#include "Scene.h"
#include "glHelper.h"
#include "Framebuffer.h"
#include <stdexcept>
#include <utility>

#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

Renderer::Renderer(){
    _shader = std::make_unique<Shader>("main.vert", "main.frag");
}

Renderer::~Renderer() = default;

void Renderer::beginFrame(Camera& camera){
    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    _shader->use();

    glm::mat4 projection = glm::perspective(glm::radians(fov), aspect, near, far);
    _shader->setMat4f("projMat", projection);
    _shader->setMat4f("viewMat", camera.getViewMat());
    _shader->setVec3 ("camPos",  camera.getPos());
}

void Renderer::drawModel(Model& model, const glm::mat4& modelMatrix, float shininess){
    _shader->setMat4f("modMat",  modelMatrix);
    _shader->setMat4f("normMat", glm::transpose(glm::inverse(modelMatrix)));
    _shader->setFloat("material.shininess", shininess);
    model.Draw(*_shader);
}

void Renderer::draw(Scene& scene, Camera& camera){
    beginFrame(camera);

    if(!scene.lights.empty()){
        _shader->setLight(scene.lights[0]);   // TODO: iterate all lights
    }

    for(const auto& obj : scene.objects){
        if(obj.model) drawModel(*obj.model, obj.transform, obj.shininess);
    }
}

namespace{
// Sauvegarde de l’état OpenGL avant le rendu hors écran.
struct GLState{
    GLint drawFbo, readFbo, viewport[4], program, vao, buffer, tex, rbo;
    GLint srcRGB, dstRGB, srcA, dstA, eqRGB, eqA, depthFunc;
    GLboolean blend, depthTest, scissor, pointProgram, depthMask, colorMask[4];
    GLfloat clearColor[4], pointSize, lineWidth;
    GLdouble clearDepth;
    GLState(){
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&drawFbo);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&readFbo);
        glGetIntegerv(GL_VIEWPORT,viewport);
        glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex);
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&rbo);
        glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB); glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
        glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA); glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
        glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRGB); glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);
        glGetIntegerv(GL_DEPTH_FUNC,&depthFunc);
        blend=glIsEnabled(GL_BLEND); depthTest=glIsEnabled(GL_DEPTH_TEST);
        scissor=glIsEnabled(GL_SCISSOR_TEST); pointProgram=glIsEnabled(GL_PROGRAM_POINT_SIZE);
        glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask); glGetBooleanv(GL_COLOR_WRITEMASK,colorMask);
        glGetFloatv(GL_COLOR_CLEAR_VALUE,clearColor); glGetDoublev(GL_DEPTH_CLEAR_VALUE,&clearDepth);
        glGetFloatv(GL_POINT_SIZE,&pointSize); glGetFloatv(GL_LINE_WIDTH,&lineWidth);
    }
    ~GLState(){
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawFbo); glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo);
        glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        glUseProgram(program); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glBindTexture(GL_TEXTURE_2D,tex); glBindRenderbuffer(GL_RENDERBUFFER,rbo);
        glBlendFuncSeparate(srcRGB,dstRGB,srcA,dstA); glBlendEquationSeparate(eqRGB,eqA);
        glDepthFunc(depthFunc); glDepthMask(depthMask);
        glColorMask(colorMask[0],colorMask[1],colorMask[2],colorMask[3]);
        glClearColor(clearColor[0],clearColor[1],clearColor[2],clearColor[3]); glClearDepth(clearDepth);
        glPointSize(pointSize); glLineWidth(lineWidth);
        set(GL_BLEND,blend); set(GL_DEPTH_TEST,depthTest); set(GL_SCISSOR_TEST,scissor);
        set(GL_PROGRAM_POINT_SIZE,pointProgram);
    }
    static void set(GLenum cap, GLboolean enabled){ if(enabled) glEnable(cap); else glDisable(cap); }
};

}

void Renderer::draw(Framebuffer& target, Camera& camera, const DynamicMesh& mesh, const std::vector<DrawRange>& ranges, const glm::vec4& clearColor){
    if(target.getWidth() <= 0 || target.getHeight() <= 0)
        throw std::invalid_argument("Tampon de rendu non initialisé");
    GLState save;
    if(!_coloredShader){
        auto shader = std::make_unique<Shader>("colored.vert", "colored.frag");
        GLint linked = 0;
        glGetProgramiv(shader->get(), GL_LINK_STATUS, &linked);
        if(!linked) throw std::runtime_error("Nuanceur de géométrie non lié");
        _coloredShader = std::move(shader);
    }
    target.bind();
    glViewport(0, 0, target.getWidth(), target.getHeight());
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, clearColor.a);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_PROGRAM_POINT_SIZE);
    glLineWidth(1.f);

    const float ratio = static_cast<float>(target.getWidth()) / target.getHeight();
    _coloredShader->use();
    _coloredShader->setMat4f("projMat", glm::perspective(glm::radians(fov), ratio, near, far));
    _coloredShader->setMat4f("viewMat", camera.getViewMat());

    for(const DrawRange& range : ranges){
        glDepthMask(range.depthWrite ? GL_TRUE : GL_FALSE);
        if(range.mode == GL_POINTS) glPointSize(range.pointSize);
        mesh.draw(range);
    }
}
