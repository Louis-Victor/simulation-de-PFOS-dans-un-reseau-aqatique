#ifndef SIMULATION_H
#define SIMULATION_H

#include "FoodChain.h"
#include <vector>
#include <string>

namespace FoodChain{

    struct Sample{
        double time;
        State state;
    };

    class Simulation{
    private:
        Model model;

        State initialState;
        State currentState;

        double time = 0.0;
        // Pas de RK4.
        double h = 0.01;
        // Demi-vie dans l’eau ; 0 désactive la décroissance.
        double waterHalfLife = 0.0;

        // Temps simulé restant à intégrer.
        double accumulator = 0.0;
        // Temps simulé par seconde réelle.
        double speed = 1.0;

        bool paused = true;
        std::string error;

        std::vector<Sample> history;

    public:
        Simulation(const Model& model, const State& initialState);

        /*
         * Simulation control
         * En cas d’erreur, suspend la simulation et conserve le dernier état valide.
         */
        void step();
        // Restaure l’état initial et conserve les paramètres courants.
        void reset();
        // dt en secondes réelles ; au plus 1000 pas par appel.
        void update(double dt);

        // Setters
        void setTimeStep(double h);
        void setSpeed(double speed);
        void setPaused(bool paused);
        void setWaterConcentration(double value);
        // La nouvelle demi-vie s’applique sans modifier la concentration actuelle.
        void setWaterHalfLife(double value);
        void setParameter(std::size_t i, double value);

        // Getters
        double getWaterConcentration() const;
        double getWaterHalfLife() const;
        double getTime() const;
        double getTimeStep() const;
        double getSpeed() const;
        bool isPaused() const;
        const std::string& getError() const;

        const Model& getModel() const;
        const State& getState() const;
        const State& getInitialState() const;
        // Les références aux échantillons peuvent être invalidées par step, update ou reset.
        const std::vector<Sample>& getHistory() const;
    };
}

#endif
