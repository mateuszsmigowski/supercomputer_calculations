#include "include/lbm.h"
#include "include/visualizer.h"
#include <iostream>
#include <filesystem>
#include <fstream>

LBM::LBM(int nx, int ny, int n_steps, double nu) : 
    nx(nx), ny(ny), n_steps(n_steps), nu(nu), tau(3.0 * nu + 0.5),
    f(nx, ny, std::vector<double>(q)),
    macro_vars(nx, ny),
    obstacle(nx, ny, false),
    visualizer(std::make_unique<Visualizer>(static_cast<unsigned int>(nx), static_cast<unsigned int>(ny), "LBM Simulation"))
{}

// Define the destructor here, where Visualizer is a complete type.
// The default implementation is sufficient.
LBM::~LBM() = default;

void LBM::initialize() {
    const double rho0 = 1.0;
    const double ux0 = 0.0; // Initialize fluid at rest
    const double uy0 = 0.0;

    for (int x = 0; x < nx; ++x) { // This loop now initializes the fluid to be stationary
        for (int y = 0; y < ny; ++y) {
            macro_vars(x, y) = {rho0, ux0, uy0};

            for (int i = 0; i < q; ++i) {
                double cu = cx[i] * ux0 + cy[i] * uy0;
                f(x, y)[i] = w[i] * rho0 * (1.0 + 3.0 * cu + 4.5 * cu * cu - 1.5 * (ux0 * ux0 + uy0 * uy0));
            }
        }
    }
}

void LBM::run() {
    while (visualizer->isOpen()) {
        visualizer->pollEvents();

        collide_and_stream();
        apply_bc();
        // Update macroscopic variables AFTER applying boundary conditions
        update_macros();

        visualizer->update(macro_vars, obstacle); // Now this will show the correct, current state
        visualizer->display();

        current_step++;
    }
}

void LBM::collide_and_stream() {
    Grid<std::vector<double>> f_new(nx, ny, std::vector<double>(q));

    // Use a "pull" scheme for streaming. For each node (x, y), we determine
    // its new distribution functions f_new(x, y) by pulling the post-collision
    // values from its neighbors.
    for (int x = 0; x < nx; ++x) {
        for (int y = 0; y < ny; ++y) {
            for (int i = 0; i < q; ++i) {
                // Determine the neighbor's coordinates from which we are pulling
                int prev_x = (x - cx[i] + nx) % nx;
                int prev_y = (y - cy[i] + ny) % ny;

                // If the source neighbor is an obstacle, apply bounce-back.
                // The distribution arriving at (x, y) from direction i is bounced back
                // from the obstacle. This means it's equal to the distribution at the
                // source node (prev_x, prev_y) but in the opposite direction.
                if (obstacle(prev_x, prev_y)) {
                    f_new(x, y)[i] = f(prev_x, prev_y)[opposite[i]];
                } else {
                    // If the neighbor is fluid, perform collision there and pull the result.
                    const auto& macro = macro_vars(prev_x, prev_y);
                    double cu = cx[i] * macro.ux + cy[i] * macro.uy;
                    double feq = w[i] * macro.rho * (1.0 + 3.0 * cu + 4.5 * cu * cu - 1.5 * (macro.ux * macro.ux + macro.uy * macro.uy));
                    
                    // Post-collision distribution at the neighbor node (prev_x, prev_y) for direction i
                    double f_post_collision = f(prev_x, prev_y)[i] - (f(prev_x, prev_y)[i] - feq) / tau;
                    f_new(x, y)[i] = f_post_collision;
                }
            }
        }
    }
    f.swap(f_new);
}

void LBM::update_macros() {
    for (int x = 0; x < nx; ++x) {
        for (int y = 0; y < ny; ++y) {
            double density = 0.0;
            double velocity_x = 0.0;
            double velocity_y = 0.0;
            for (int i = 0; i < q; ++i) {
                density += f(x, y)[i];
            }
            if (density > 1e-6) {
                for (int i = 0; i < q; ++i) {
                    velocity_x += cx[i] * f(x, y)[i];
                    velocity_y += cy[i] * f(x, y)[i];
                }
                velocity_x /= density;
                velocity_y /= density;
            }
            macro_vars(x, y) = {density, velocity_x, velocity_y};
        }
    }
}

void LBM::apply_bc() {

    // --- Inflow, Outflow, and Walls ---
    const int pump_duration_steps = 200;
    const double rho0 = 1.0;
    const double ux_in = 0.05;

    for (int y = 0; y < ny; ++y) {
        // Left boundary (Inflow)
        if (current_step < pump_duration_steps) {
            for (int i = 0; i < q; ++i) {
                double cu = cx[i] * ux_in;
                f(0, y)[i] = w[i] * rho0 * (1.0 + 3.0 * cu + 4.5 * cu * cu - 1.5 * (ux_in * ux_in));
            }
        } else {
            // After pump stops, treat left as a wall (bounce-back for D2Q9)
            // This is a simplified wall condition.
            f(0, y)[2] = f(0, y)[1];
            f(0, y)[6] = f(0, y)[5];
            f(0, y)[7] = f(0, y)[8];
        }

        // Right boundary (Outflow)
        // Zero-gradient condition: copy distributions from the neighbor to the left.
        for (int i = 0; i < q; ++i) {
            f(nx - 1, y)[i] = f(nx - 2, y)[i];
        }
    }

    for (int x = 0; x < nx; ++x) {
        // Top boundary (Wall)
        // Half-way bounce-back for wall (D2Q9).
        f(x, 0)[4] = f(x, 0)[3]; // S from N
        f(x, 0)[7] = f(x, 0)[5]; // SW from NE
        f(x, 0)[8] = f(x, 0)[6]; // SE from NW

        // Bottom boundary (Wall)
        // Half-way bounce-back for wall (D2Q9).
        f(x, ny - 1)[3] = f(x, ny - 1)[4]; // N from S
        f(x, ny - 1)[5] = f(x, ny - 1)[7]; // NE from SW
        f(x, ny - 1)[6] = f(x, ny - 1)[8]; // NW from SE
    }
}

void LBM::set_obstacle() {
    // First circular obstacle (original)
    const int circle1_x = nx / 4;
    const int circle1_y = ny / 2;
    const int circle1_r = ny / 9;

    // Second, smaller circular obstacle
    const int circle2_x = nx / 2;
    const int circle2_y = ny / 3;
    const int circle2_r = ny / 12;

    for (int x = 0; x < nx; ++x) {
        for (int y = 0; y < ny; ++y) {
            // Check for first circle
            bool is_in_circle1 = ((x - circle1_x) * (x - circle1_x) + (y - circle1_y) * (y - circle1_y) <= circle1_r * circle1_r);

            // Check for second circle
            bool is_in_circle2 = ((x - circle2_x) * (x - circle2_x) + (y - circle2_y) * (y - circle2_y) <= circle2_r * circle2_r);

            if (is_in_circle1 || is_in_circle2) {
                obstacle(x, y) = true;
            }
        }
    }
}