#ifndef FOODCHAIN_VISUALIZER_H
#define FOODCHAIN_VISUALIZER_H

#include <array>
#include <cstddef>
#include "Camera.h"
#include "DynamicMesh.h"
#include "Framebuffer.h"

class Renderer;

namespace FoodChain{
class Simulation;
struct State;

class Visualizer{
public:
    Visualizer();
    // À détruire avant la fermeture du contexte OpenGL.
    ~Visualizer() = default;
    Visualizer(const Visualizer&) = delete;
    Visualizer& operator=(const Visualizer&) = delete;

    void draw(const Simulation& simulation, Renderer& renderer);

private:
    enum class Quantity{ Population, Toxins, Burden };
    struct Axis{
        std::size_t species = 0;
        Quantity quantity = Quantity::Population;
    };
    std::array<Axis, 3> axes{{{0, Quantity::Population},
                              {1, Quantity::Population},
                              {2, Quantity::Population}}};
    Camera camera;
    DynamicMesh mesh;
    Framebuffer framebuffer;
    float distance = 3.4f;
    float trailDuration = 20.0f, fadePower = 1.0f;
    float plotDuration = 0.0f;
    bool autoScale = true;
    bool autoFitPlots = true;
    std::array<float, 3> manualScale{{20.f, 20.f, 20.f}};
    bool invalidProjection = false;

    // Retourne NaN si la concentration est indéfinie.
    static double value(const State& x, const Axis& axis);
    void drawPhase(const Simulation& sim, Renderer& renderer);
    // Au plus 4000 échantillons par courbe.
    void drawPlots(const Simulation& sim);
    // Au plus 4096 points ; les valeurs indéfinies coupent la trajectoire.
    void renderPhase(const Simulation& sim, Renderer& renderer, int w, int h, std::array<double, 3>& scales);
};
}
#endif
