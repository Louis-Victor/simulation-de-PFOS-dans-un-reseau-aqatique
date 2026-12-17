#include "Simulation.h"
#include "RK4.h"

#include <stdexcept>
#include <cmath>
#include <utility>

namespace FoodChain{

    // CONSTRUCTOR

    Simulation::Simulation(const Model& model, const State& initialState)
        : model(model),
          initialState(initialState),
          currentState(initialState){
        this->model.derivative(0.0, currentState);

        history.push_back({time, currentState});
    }

    // SIMULATION CONTROL

    void Simulation::step(){
        // Validation des étapes intermédiaires de RK4.
        bool invalidStage = false;
        const double p0 = getWaterConcentration();
        const double halfLife = waterHalfLife;
        // Décroissance exacte du polluant pendant le pas.
        const auto concentrationAt = [p0, halfLife](double elapsed){
            if(halfLife == 0.0 || elapsed == 0.0 || p0 == 0.0)
                return p0;
            return p0 * std::exp2(-elapsed / halfLife);
        };
        Environment stageEnvironment = model.environment;
        auto F = [this, &invalidStage, &stageEnvironment, &concentrationAt](double elapsed, const State& x){
            for(std::size_t i = 0; i < x.size(); ++i){
                if(!std::isfinite(x.E[i]) || !std::isfinite(x.T[i]) || x.E[i] < 0.0 || x.T[i] < 0.0 || (x.E[i] == 0.0 && x.T[i] != 0.0)){
                    invalidStage = true;
                    break;
                }
            }
            if(invalidStage) return State(x.size());
            stageEnvironment.waterConcentration = concentrationAt(elapsed);
            return model.derivative(time + elapsed, x, stageEnvironment);
        };

        auto reject = [this](const std::string& message){
            error = message;
            paused = true;
            accumulator = 0.0;
        };
        State next(currentState.size());
        try{
            // Temps local pour éviter la perte de précision.
            next = Numerical::RK4(F, 0.0, currentState, h);
        }catch(const std::exception& e){
            reject(e.what());
            return;
        }

        const double nextTime = time + h;
        if(invalidStage){
            reject("Étape intermédiaire de RK4 invalide. Réduisez le pas de temps.");
            return;
        }
        if(!std::isfinite(nextTime) || nextTime <= time){
            reject("Pas de temps non représentable.");
            return;
        }
        for(std::size_t i = 0; i < next.size(); ++i){
            if(!std::isfinite(next.E[i]) || !std::isfinite(next.T[i]) || next.E[i] < 0.0 || next.T[i] < 0.0 || (next.E[i] == 0.0 && next.T[i] != 0.0)){
                reject("Solution numérique invalide (population ou toxines négatives ou non finies). Réduisez le pas de temps.");
                return;
            }
        }
        currentState = std::move(next);
        // Mettre à jour la concentration après validation du pas.
        model.environment.waterConcentration = concentrationAt(h);
        time = nextTime;
        error.clear();
        history.push_back({time, currentState});
    }

    void Simulation::reset(){
        currentState = initialState;

        time = 0.0;
        accumulator = 0.0;
        paused = true;
        error.clear();

        history.clear();
        history.push_back({time, currentState});
    }

    void Simulation::update(double dt){
        if(paused)
            return;

        if(!std::isfinite(dt) || dt < 0.0)
            throw std::invalid_argument("Invalid frame time");

        accumulator += dt * speed;
        if(!std::isfinite(accumulator)){
            paused = true;
            accumulator = 0.0;
            error = "Vitesse de simulation trop élevée.";
            return;
        }

        // Limite de pas par trame.
        constexpr std::size_t maxSteps = 1000;
        std::size_t steps = 0;

        while(accumulator >= h && steps < maxSteps){
            step();
            if(paused) break;

            accumulator -= h;
            steps++;
        }
    }

    // SETTERS

    void Simulation::setTimeStep(double h){
        if(!std::isfinite(h) || h <= 0.0)
            throw std::invalid_argument("Invalid timestep");

        this->h = h;
    }

    void Simulation::setSpeed(double speed){
        if(!std::isfinite(speed) || speed < 0.0)
            throw std::invalid_argument("Invalid speed");

        this->speed = speed;
    }

    void Simulation::setPaused(bool paused){
        this->paused = paused;
    }

    void Simulation::setWaterConcentration(double value){
        if(!std::isfinite(value) || value < 0.0)
            throw std::invalid_argument("Concentration dans l'eau invalide");
        model.environment.waterConcentration = value;
    }

    void Simulation::setWaterHalfLife(double value){
        if(!std::isfinite(value) || value < 0.0)
            throw std::invalid_argument("Demi-vie du polluant invalide");
        waterHalfLife = value;
    }

    double Simulation::getWaterHalfLife() const{
        return waterHalfLife;
    }

    void Simulation::setParameter(std::size_t i, double value){
        if(!std::isfinite(value) || value < 0.0)
            throw std::invalid_argument("Paramètre invalide");
        model.environment.parameters.at(i).value = value;
    }

    double Simulation::getWaterConcentration() const{
        return model.environment.waterConcentration;
    }

    // GETTERS

    double Simulation::getTime() const{
        return time;
    }

    double Simulation::getTimeStep() const{
        return h;
    }

    double Simulation::getSpeed() const{
        return speed;
    }

    bool Simulation::isPaused() const{
        return paused;
    }

    const std::string& Simulation::getError() const{
        return error;
    }

    const Model& Simulation::getModel() const{
        return model;
    }

    const State& Simulation::getState() const{
        return currentState;
    }

    const State& Simulation::getInitialState() const{
        return initialState;
    }

    const std::vector<Sample>& Simulation::getHistory() const{
        return history;
    }
}
