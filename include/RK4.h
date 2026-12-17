#ifndef RK4_H
#define RK4_H

namespace Numerical{

    // Un pas de Runge-Kutta classique d’ordre 4. La validation relève de l’appelant.
    template<typename State, typename Function>
    State RK4(const Function& F, double t, const State& x, double h){
        const State k1 = F(t, x);

        const State k2 = F(t + h / 2.0, x + (h / 2.0) * k1);

        const State k3 = F(t + h / 2.0, x + (h / 2.0) * k2);

        const State k4 = F(t + h, x + h * k3);

        return x + (h / 6.0) *
            (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    }

}

#endif
