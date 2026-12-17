#ifndef FOODCHAIN_H
#define FOODCHAIN_H

#include <vector>
#include <string>
#include <cstddef>
#include <functional>

namespace FoodChain{

    // E et T ont la même taille, y compris aux étapes intermédiaires de RK4.
    struct State{
        // Biomasse des populations.
        std::vector<double> E;
        // Quantité totale de polluant par espèce.
        std::vector<double> T;

        explicit State(std::size_t n);

        std::size_t size() const;
        // C_i = T_i / E_i. Retourne 0 si E_i = T_i = 0 ; sinon E_i doit être positif.
        double concentration(std::size_t i) const;

        State& operator+=(const State& other);
        State& operator-=(const State& other);
        State& operator*=(double scalar);
    };

    State operator+(const State& a, const State& b);
    State operator-(const State& a, const State& b);
    State operator*(double scalar, const State& x);
    State operator*(const State& x, double scalar);

    // Paramètre externe modifiable dans l’interface.
    struct Parameter{
        std::string label;
        double value = 0.0;
        // Borne du curseur, pas du solveur.
        double maximum = 1000.0;
        bool logarithmic = true;
    };

    // La concentration dans l’eau est imposée, indépendamment des populations.
    struct Environment{
        double waterConcentration = 0.0;
        std::vector<Parameter> parameters;
    };

    // Taux finis, non négatifs et sans effets de bord. Capturer les constantes par valeur.
    using Rate = std::function<double(const State&, const Environment&)>;
    Rate constant(double value);

    struct Species{
        std::string name;
        // Natalité.
        Rate b = constant(0.0);
        // Mortalité hors prédation.
        Rate d = constant(0.0);
        // Absorption du polluant par unité de biomasse.
        Rate gamma = constant(0.0);
        // Élimination du polluant.
        Rate mu = constant(0.0);
    };

    // Arête orientée de la proie vers le prédateur.
    struct Relation{
        std::size_t prey;
        std::size_t predator;
        // Coefficient de prédation.
        Rate c = constant(0.0);
        // Conversion de biomasse.
        Rate eta = constant(1.0);
        // Fraction du polluant ingéré retenue par le prédateur (entre 0 et 1).
        Rate tau = constant(1.0);
    };

    struct SpeciesRates{ double b, d, gamma, mu; };
    struct RelationRates{ double c, eta, tau; };

    struct Model{
        // L’ordre des espèces fixe les indices de E et T.
        std::vector<Species> species;
        std::vector<Relation> relations;
        Environment environment;

        // Évaluation et validation des taux.
        SpeciesRates rates(std::size_t i, const State& x) const;
        RelationRates relationRates(std::size_t k, const State& x) const;
        // Champ de vecteurs trophique ; t est ignoré à environnement fixé.
        State derivative(double t, const State& x) const;

        // Évaluation avec un environnement fourni, sans modifier le modèle.
        State derivative(double t, const State& x, const Environment& env) const;
    };
}

#endif
