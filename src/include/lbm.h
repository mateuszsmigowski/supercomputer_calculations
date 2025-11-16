#ifndef LBM_H
#define LBM_H

#include <memory>
#include "grid.h"
#include <vector>
#include <string>

struct Macroscopic {
    double rho = 1.0;
    double ux = 0.0;
    double uy = 0.0;
};

// Forward-declare the Visualizer class to break the circular dependency
class Visualizer;

class LBM {
public:
    LBM(int nx, int ny, int n_steps, double nu);
    void initialize();
    void set_obstacle();
    void run();
    ~LBM(); // Declare the destructor

private:
    void collide_and_stream();
    void apply_bc();
    void update_macros();

    const int nx, ny, n_steps;
    int current_step = 0;
    static constexpr int q = 9;
    const double nu, tau;

    // D2Q9 model constants
    // Velocities: 0, E, W, N, S, NE, NW, SW, SE
    const double w[q] = {
        4.0/9.0,  // rest
        1.0/9.0, 1.0/9.0, 1.0/9.0, 1.0/9.0, // axis-aligned
        1.0/36.0, 1.0/36.0, 1.0/36.0, 1.0/36.0 // diagonal
    };
    const int cx[q] = {0, 1, -1,  0,  0, 1, -1, -1,  1};
    const int cy[q] = {0, 0,  0,  1, -1, 1,  1, -1, -1};
    
    // Opposite directions for bounce-back
    // 0->0, 1->2, 2->1, 3->4, 4->3, 5->7, 6->8, 7->5, 8->6
    const int opposite[q] = {0, 2, 1, 4, 3, 7, 8, 5, 6};

    Grid<std::vector<double>> f;
    Grid<Macroscopic> macro_vars;
    Grid<bool> obstacle;
    std::unique_ptr<Visualizer> visualizer;
};

#endif // LBM_H
