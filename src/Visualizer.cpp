#include "Visualizer.h"
#include "Simulation.h"

#include "Renderer.h"
#include "glHelper.h"
#include "imgui.h"
#include "implot.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>

namespace FoodChain{
namespace{
// Sous-échantillonnage de l’historique en conservant les extrémités.
std::vector<std::size_t> indices(const std::vector<Sample>& history, double start, std::size_t limit){
    auto first = std::lower_bound(history.begin(), history.end(), start,
        [](const Sample& s, double t){ return s.time < t; });
    std::size_t offset = static_cast<std::size_t>(first-history.begin());
    std::size_t count = history.size()-offset;
    std::size_t k = std::min(count,limit);
    std::vector<std::size_t> result;
    result.reserve(k);
    for(std::size_t i=0;i<k;++i)
        result.push_back(offset + (k==1 ? count-1 : i*(count-1)/(k-1)));
    return result;
}

// Coordonnées mathématiques (x,y,z) vers OpenGL (x,z,-y).
glm::vec3 phaseToWorld(const glm::vec3& p){ return {p.x, p.z, -p.y}; }
const glm::vec3 phaseCenter(.5f, .5f, -.5f);

void segment(std::vector<ColoredVertex>& out, glm::vec3 a, glm::vec3 b, glm::vec3 c){
    a = phaseToWorld(a);
    b = phaseToWorld(b);
    out.push_back({a.x,a.y,a.z,c.r,c.g,c.b,1.f});
    out.push_back({b.x,b.y,b.z,c.r,c.g,c.b,1.f});
}
}

Visualizer::Visualizer()
    : camera(glm::vec3(2.85f, 1.94f, -2.48f), phaseCenter){
    // Synchroniser les angles de la caméra avec sa cible.
    camera.lookAt(phaseCenter);
    camera.orbit(phaseCenter, 0.f, 0.f, distance);
}
double Visualizer::value(const State& x,const Axis& axis){
    const auto i=axis.species;
    switch(axis.quantity){
        case Quantity::Population: return x.E[i];
        case Quantity::Toxins: return x.T[i];
	    case Quantity::Burden: {
			constexpr double toxinScale = 5000.0 / 0.273145;

			const double ratio = x.E[i] > 0.0
				? toxinScale * x.T[i] / x.E[i]
				: std::numeric_limits<double>::quiet_NaN();

			return std::isfinite(ratio)
				? ratio
				: std::numeric_limits<double>::quiet_NaN();
		}
    }
    return 0.0;
}

void Visualizer::renderPhase(const Simulation& sim,Renderer& renderer,int w,int h,std::array<double,3>& scales){
    const auto& history=sim.getHistory();
    const double now=sim.getTime();
    auto sampleIndices=indices(history,now-trailDuration,4096);
    invalidProjection=false;
    for(int a=0;a<3;++a){
        scales[a]=autoScale ? 0.0 : static_cast<double>(manualScale[a]);
        if(autoScale) for(auto i:sampleIndices){
            double v=value(history[i].state,axes[a]);
            if(std::isfinite(v)) scales[a]=std::max(scales[a],std::abs(v));
        }
        if(scales[a] <= 0.0) scales[a] = 1.0;
    }
    std::vector<ColoredVertex> grid, path;
    const glm::vec3 grey(.19f,.24f,.30f);
    for(int i=0;i<=5;++i){
        float u=i/5.f;
        segment(grid,{u,0,0},{u,1,0},grey);
        segment(grid,{0,u,0},{1,u,0},grey);
        segment(grid,{u,0,0},{u,0,1},grey);
        segment(grid,{0,0,u},{1,0,u},grey);
        segment(grid,{0,u,0},{0,u,1},grey);
        segment(grid,{0,0,u},{0,1,u},grey);
    }
    segment(grid,{0,0,0},{1,0,0},{.95f,.35f,.35f});
    segment(grid,{0,0,0},{0,1,0},{.35f,.9f,.5f});
    segment(grid,{0,0,0},{0,0,1},{.4f,.6f,1.f});

    // Interrompre la trajectoire aux valeurs indéfinies.
    std::vector<std::pair<GLint,GLsizei>> runs;
    std::size_t runStart=0;
    auto finishRun=[&]{ if(path.size()>runStart) runs.emplace_back(static_cast<GLint>(runStart),static_cast<GLsizei>(path.size()-runStart)); runStart=path.size(); };
    auto position=[&](const State& state, glm::vec3& out){
        for(int a=0;a<3;++a){
            double v=value(state,axes[a])/scales[a];
            if(!std::isfinite(v) || std::abs(v)>1e6){ invalidProjection=true; return false; }
            out[a]=static_cast<float>(v);
        }
        out = phaseToWorld(out);
        return true;
    };
    const glm::vec4 trailColor = hsv2rgb(.48f, .72f, .9f, 1.f);
    for(auto i:sampleIndices){
        const auto& s=history[i]; glm::vec3 p;
        if(!position(s.state,p)){ finishRun(); continue; }
        float age=static_cast<float>(std::clamp(1.0-(now-s.time)/trailDuration,0.0,1.0));
        path.push_back({p.x,p.y,p.z,trailColor.r,trailColor.g,trailColor.b,std::pow(age,fadePower)});
    }
    finishRun();
    glm::vec3 current;
    bool currentValid=position(sim.getState(),current);
    ColoredVertex point{};
    if(currentValid) point={current.x,current.y,current.z,1.f,1.f,1.f,1.f};

    std::vector<DrawRange> ranges;
    ranges.push_back({GL_LINES, 0, static_cast<GLsizei>(grid.size()), true, 1.f});
    const GLint offset = static_cast<GLint>(grid.size());
    for(const auto& run : runs){
        if(run.second >= 2)
            ranges.push_back({GL_LINE_STRIP, offset + run.first, run.second, false, 1.f});
    }
    grid.insert(grid.end(), path.begin(), path.end());
    if(currentValid){
        ranges.push_back({GL_POINTS, static_cast<GLint>(grid.size()), 1, false, 7.f});
        grid.push_back(point);
    }
    framebuffer.resize(w, h);
    mesh.upload(grid);
    camera.orbit(phaseCenter, 0.f, 0.f, distance);
    renderer.draw(framebuffer, camera, mesh, ranges);
}

void Visualizer::drawPhase(const Simulation& sim, Renderer& renderer){
    ImGui::SetNextWindowSize(ImVec2(640,720),ImGuiCond_FirstUseEver);
    if(ImGui::Begin("Espace des phases###Phase space")){
        const auto& species=sim.getModel().species;
        if(species.empty()){ ImGui::TextUnformatted("Aucune espèce"); ImGui::End(); return; }
		const char* names[] = {
			"Population",
			"Quantité totale de toxines",
			"Concentration (µg/kg)"
		};
        const char* axisNames[]={"X (rouge)","Y (vert)","Z (bleu)"};
        for(int a=0;a<3;++a){
            ImGui::PushID(a);
            auto& axis=axes[a]; axis.species=std::min(axis.species,species.size()-1);
            ImGui::TextUnformatted(axisNames[a]);
            if(ImGui::BeginCombo("Espèce",species[axis.species].name.c_str())){
                for(std::size_t i=0;i<species.size();++i){
                    ImGui::PushID(static_cast<int>(i));
                    if(ImGui::Selectable(species[i].name.c_str(),i==axis.species)) axis.species=i;
                    ImGui::PopID();
                }
                ImGui::EndCombo();
            }
            int q=static_cast<int>(axis.quantity);
            if(ImGui::Combo("Quantité",&q,names,3)) axis.quantity=static_cast<Quantity>(q);
            if(!autoScale){
                ImGui::DragFloat("Maximum de l'axe",&manualScale[a],.1f,.001f,1e9f,"%.3g",ImGuiSliderFlags_AlwaysClamp);
                if(!std::isfinite(manualScale[a]) || manualScale[a]<=0) manualScale[a]=1.f;
            }
            ImGui::PopID();
        }
        ImGui::Checkbox("Échelle automatique",&autoScale);
        ImGui::SliderFloat("Durée de la trajectoire",&trailDuration,.1f,200.f,"%.1f");
        ImGui::SliderFloat("Exposant de l'estompage",&fadePower,.2f,5.f);
        ImGui::SliderFloat("Distance de la caméra",&distance,1.5f,8.f);
        if(!std::isfinite(trailDuration) || trailDuration<=0) trailDuration=20.f;
        if(!std::isfinite(fadePower) || fadePower<=0) fadePower=1.f;
        if(!std::isfinite(distance) || distance<1.5f || distance>8.f) distance=3.4f;
        const float imageWidth=std::max(100.f,ImGui::GetContentRegionAvail().x);
        const float imageHeight=std::max(220.f,imageWidth*.70f);
        ImVec2 fbScale=ImGui::GetIO().DisplayFramebufferScale;
        int cap=std::max(1,std::min(Framebuffer::maxSize(),2048));
        float factor=std::min({std::max(.1f,fbScale.x),std::max(.1f,fbScale.y),cap/imageWidth,cap/imageHeight});
        int w=std::max(1,static_cast<int>(imageWidth*factor));
        int h=std::max(1,static_cast<int>(imageHeight*factor));
        std::array<double,3> scales{};
        renderPhase(sim,renderer,w,h,scales);
        // Inversion verticale de la texture OpenGL pour ImGui.
        ImGui::Image((ImTextureID)(std::intptr_t)framebuffer.getTexture(),ImVec2(imageWidth,imageHeight),ImVec2(0,1),ImVec2(1,0));
        if(ImGui::IsItemHovered() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)){
            auto delta=ImGui::GetIO().MouseDelta;
            camera.orbit(phaseCenter, delta.x*.5f, -delta.y*.5f, distance);
        }
        ImGui::TextUnformatted("Faire glisser l'image pour la faire pivoter.");
        for(int a=0;a<3;++a){
            double current = value(sim.getState(), axes[a]);
            ImGui::Text("%s: %s / %s",axisNames[a],species[axes[a].species].name.c_str(),names[static_cast<int>(axes[a].quantity)]);
            if(std::isfinite(current)) ImGui::Text("Valeur : %.4g | maximum : %.4g",current,scales[a]);
            else ImGui::Text("Valeur : indéfinie | maximum : %.4g",scales[a]);
        }
        if(invalidProjection) ImGui::TextWrapped("Certains échantillons sont indéfinis ou hors de la plage affichable.");
    }
    ImGui::End();
}
void Visualizer::drawPlots(const Simulation& sim){
    ImGui::SetNextWindowSize(ImVec2(580,760),ImGuiCond_FirstUseEver);
    if(ImGui::Begin("Historique###History")){
        ImGui::SliderFloat("Durée de l'historique (0 = tout)",&plotDuration,0.f,300.f,"%.1f");
        ImGui::Checkbox("Ajustement automatique des graphiques", &autoFitPlots);
        const auto& history=sim.getHistory();
        double start=plotDuration>0.f ? sim.getTime()-plotDuration : -std::numeric_limits<double>::infinity();
        auto sampleIndices=indices(history,start,4000);
        const int count=static_cast<int>(sampleIndices.size());
        std::vector<double> times, values(sampleIndices.size());
        times.reserve(sampleIndices.size());
        for(auto i:sampleIndices) times.push_back(history[i].time);
        const char* titles[]={"Populations relatives","Quantité totale de toxines","Toxines par individu"};
		const char* labels[] = {
			"E(t)/E(0)",
			"Toxines",
			"Concentration (µg/kg)"
		};
        for(int q=0;q<3;++q){
            if(ImPlot::BeginPlot(titles[q],ImVec2(-1,210))){
                ImPlotAxisFlags flags = autoFitPlots ? ImPlotAxisFlags_AutoFit : ImPlotAxisFlags_None;
                ImPlot::SetupAxes("Temps",labels[q],flags,flags);
                const auto& species=sim.getModel().species;
                for(std::size_t s=0;s<species.size();++s){
                    Axis axis{s,static_cast<Quantity>(q)};
                    for(int i=0;i<count;++i){
						values[i]=value(history[sampleIndices[i]].state,axis);
						if(axis.quantity  == Quantity::Population){
							const double E0 = sim.getInitialState().E[s];
								values[i] = E0 > 0 ? values[i]/E0: std::numeric_limits<double>::quiet_NaN();
						}
					}
                    // Identifiant unique pour chaque espèce.
                    std::string label=species[s].name+"###species"+std::to_string(s);
                    if(count>0) ImPlot::PlotLine(label.c_str(),times.data(),values.data(),count);
                }
                ImPlot::EndPlot();
            }
        }
        ImGui::Text("%d échantillons affichés sur %zu",count,history.size());
    }
    ImGui::End();
}
void Visualizer::draw(const Simulation& sim, Renderer& renderer){ drawPhase(sim, renderer); drawPlots(sim); }
}
