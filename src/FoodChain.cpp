#include "FoodChain.h"
#include <stdexcept>
#include <cmath>
#include <limits>

namespace FoodChain{

    // STATE

    State::State(std::size_t n)
        : E(n, 0.0), T(n, 0.0){}

    std::size_t State::size() const{
        if(E.size() != T.size())
            throw std::invalid_argument("State dimension mismatch");

        return E.size();
    }

    // COMPOUND OPERATORS

    State& State::operator+=(const State& other){
        const std::size_t n = size();

        if(n != other.size())
            throw std::invalid_argument("State dimension mismatch");

        for(std::size_t i = 0; i < n; i++){
            E[i] += other.E[i];
            T[i] += other.T[i];
        }

        return *this;
    }

    State& State::operator-=(const State& other){
        const std::size_t n = size();

        if(n != other.size())
            throw std::invalid_argument("State dimension mismatch");

        for(std::size_t i = 0; i < n; i++){
            E[i] -= other.E[i];
            T[i] -= other.T[i];
        }

        return *this;
    }

    State& State::operator*=(double scalar){
        const std::size_t n = size();

        for(std::size_t i = 0; i < n; i++){
            E[i] *= scalar;
            T[i] *= scalar;
        }

        return *this;
    }

    // BINARY OPERATORS

    State operator+(const State& a, const State& b){
        State state = a;
        state += b;
        return state;
    }

    State operator-(const State& a, const State& b){
        State state = a;
        state -= b;
        return state;
    }

    State operator*(const State& a, double scalar){
        State state = a;
        state *= scalar;
        return state;
    }

    State operator*(double scalar, const State& a){
        return a * scalar;
    }

    double State::concentration(std::size_t i) const{
        const double e = E.at(i), t = T.at(i);
        if(e > 0.0) return t / e;
        if(e == 0.0 && t == 0.0) return 0.0;
        throw std::domain_error("Charge toxique indéfinie : population nulle ou invalide");
    }

    Rate constant(double value){
        return [value](const State&, const Environment&){ return value; };
    }

    namespace{
        bool nonnegative(double v){ return std::isfinite(v) && v >= 0.0; }

        void checkState(const Model& model, const State& x, const Environment& env){
            if(x.size() != model.species.size())
                throw std::invalid_argument("Dimension du modèle invalide");
            for(std::size_t i = 0; i < x.size(); ++i){
                if(!nonnegative(x.E[i]) || !nonnegative(x.T[i]) || (x.E[i] == 0.0 && x.T[i] != 0.0))
                    throw std::domain_error("État numérique invalide");
            }
            if(!nonnegative(env.waterConcentration))
                throw std::domain_error("Concentration dans l'eau invalide");
        }

        // Si fraction est vrai, le taux doit être dans [0,1].
        double evaluate(const Rate& rate, const State& x, const Environment& env, const std::string& label, bool fraction = false){
            if(!rate) throw std::invalid_argument(label + " : fonction absente");
            const double v = rate(x, env);
            if(!nonnegative(v) || (fraction && v > 1.0))
                throw std::domain_error(label + " : coefficient invalide");
            return v;
        }

        SpeciesRates speciesRates(const Species& s, const State& x, const Environment& env){
            return {evaluate(s.b,x,env,s.name+" : natalité"),
                    evaluate(s.d,x,env,s.name+" : mortalité"),
                    evaluate(s.gamma,x,env,s.name+" : absorption"),
                    evaluate(s.mu,x,env,s.name+" : élimination")};
        }

        RelationRates edgeRates(const Relation& r, const State& x, const Environment& env){
            if(r.prey >= x.size() || r.predator >= x.size())
                throw std::out_of_range("Indice d'espèce invalide");
            return {evaluate(r.c,x,env,"Consommation"),
                    evaluate(r.eta,x,env,"Conversion démographique"),
                    evaluate(r.tau,x,env,"Transfert des toxines",true)};
        }
    }

    SpeciesRates Model::rates(std::size_t i, const State& x) const{
        checkState(*this, x, environment);
        return speciesRates(species.at(i), x, environment);
    }

    RelationRates Model::relationRates(std::size_t k, const State& x) const{
        checkState(*this, x, environment);
        return edgeRates(relations.at(k), x, environment);
    }

    State Model::derivative(double t, const State& x) const{
        return derivative(t, x, environment);
    }

    State Model::derivative(double /*t*/, const State& x, const Environment& env) const{
        checkState(*this, x, env);
        State dx(x.size());
        for(std::size_t i = 0; i < x.size(); ++i){
            const auto r = speciesRates(species[i], x, env);
            dx.E[i] = (r.b - r.d) * x.E[i];
            dx.T[i] = r.gamma * x.E[i] - (r.mu + r.d) * x.T[i];
        }
        for(const auto& edge : relations){
            const auto r = edgeRates(edge, x, env);
            const auto i = edge.prey, j = edge.predator;
            // Biomasse consommée par unité de temps.
            const double P = r.c * x.E[i] * x.E[j];
            // Quantité de polluant retirée des proies.
            const double Q = r.c * x.T[i] * x.E[j];
            dx.E[i] -= P;
            dx.E[j] += r.eta * P;
            dx.T[i] -= Q;
            dx.T[j] += r.tau * Q;
        }
        for(std::size_t i = 0; i < x.size(); ++i)
            if(!std::isfinite(dx.E[i]) || !std::isfinite(dx.T[i]))
                throw std::domain_error("Dérivée non finie");
        return dx;
    }
}
