#include "include/lbm.h"

int main() {
    const int nx = 500;
    const int ny = 100;
    const int n_steps = 10000;
    const double nu = 0.01;

    LBM simulation(nx, ny, n_steps, nu);
    simulation.initialize();
    simulation.set_obstacle();
    simulation.run();

    return 0;
}