#ifndef GRID_H
#define GRID_H

#include <vector>
#include <type_traits> // Required for std::enable_if and std::is_same
#include <cstddef>

template <typename T>
class Grid {
public:
    Grid() : nx(0), ny(0) {}
    Grid(int nx, int ny, const T& initial_value = T())
        : nx(nx), ny(ny), data(nx * ny, initial_value) {}

    // Overload for all types EXCEPT bool (for writing)
    template <typename U = T>
    typename std::enable_if<!std::is_same<U, bool>::value, U&>::type
    operator()(int x, int y) {
        return this->data[y * this->nx + x];
    }

    // Overload specifically for bool (for writing), returning the proxy object
    template <typename U = T>
    typename std::enable_if<std::is_same<U, bool>::value, typename std::vector<bool>::reference>::type
    operator()(int x, int y) {
        return this->data[y * this->nx + x];
    }

    // Overload for const access (reading) for all types
    T operator()(int x, int y) const {
        return this->data[y * this->nx + x];
    }

    void resize(int new_nx, int new_ny, const T& value = T()) {
       this->nx = new_nx;
        this->ny = new_ny;
        this->data.assign(this->nx * this->ny, value);
    }

    void swap(Grid& other) {
        std::swap(this->data, other.data); // No change needed here
    }

private:
    int nx, ny;
    std::vector<T> data;
};

#endif // GRID_H
