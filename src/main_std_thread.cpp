#include <iostream>
#include <thread>
#include <vector>
#include <mutex>

// A std::mutex is the C++ equivalent of OpenMP's critical section.
// It ensures that only one thread can access a resource at a time.
std::mutex cout_mutex;

/**
 * @brief This is the function that each thread will execute.
 * 
 * @param thread_id The unique ID passed to the thread upon creation.
 * @param total_threads The total number of threads in the team.
 */
void hello_from_thread(int thread_id, int total_threads) {
    // To protect std::cout, we lock the mutex.
    // std::lock_guard is a safe way to do this; it automatically unlocks
    // the mutex when the guard goes out of scope (at the closing brace '}' below).
    // This is the direct equivalent of '#pragma omp critical'.
    std::lock_guard<std::mutex> lock(cout_mutex);
    
    std::cout << "Hello! I am thread number " << thread_id 
              << " of " << total_threads << " available." << std::endl;
}

int main() {
    // Set the number of threads to create.
    // We'll use 8 to match the behavior of your launch.json setting.
    const unsigned int num_threads = 8;
    
    // This vector will hold our thread objects.
    std::vector<std::thread> threads;

    // This loop is the equivalent of '#pragma omp parallel'.
    // We are explicitly creating and launching each thread.
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(hello_from_thread, i, num_threads);
    }

    // This loop is the equivalent of the implicit barrier at the end of a parallel region.
    // The main thread will wait here until every worker thread has finished.
    for (auto& t : threads) {
        t.join();
    }

    std::cout << "All threads have finished their work." << std::endl;

    return 0;
}