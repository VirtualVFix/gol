/**
 * Conway's Game of Life - Vulkan Implementation
 * 
 * A complete C++17 implementation featuring:
 * - Vulkan 1.2 rendering with instanced drawing
 * - Cross-platform support (Windows & macOS with MoltenVK)
 * - Extended lifetime rules for entities
 * - Dear ImGui interface
 * - Camera system with zoom-to-fit
 * - Mouse picking for entity inspection
 * 
 * C++17 Features Used:
 * - std::optional for safe nullable types
 * - std::unique_ptr for RAII and ownership
 * - [[nodiscard]] attributes for critical return values
 * - enum class for type-safe enumerations
 * - Structured bindings
 * - if constexpr for compile-time branching
 */

#include "Application.h"
#include <iostream>
#include <exception>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    try {
        std::cout << "========================================\n";
        std::cout << "Conway's Game of Life - Vulkan Edition\n";
        std::cout << "========================================\n\n";
        
        std::cout << "Controls:\n";
        std::cout << "  SPACE      - Play/Pause\n";
        std::cout << "  S          - Step (when paused)\n";
        std::cout << "  R          - Randomize\n";
        std::cout << "  C          - Clear\n";
        std::cout << "  F          - Zoom to Fit\n";
        std::cout << "  Left Click - Select entity\n";
        std::cout << "  Right Drag - Pan camera\n";
        std::cout << "  Scroll     - Zoom in/out\n";
        std::cout << "  ESC        - Quit\n\n";

        // Create and run application
        Application app(1280, 720, "Conway's Game of Life - Vulkan");
        app.run();

        std::cout << "\nApplication exited successfully\n";
        return EXIT_SUCCESS;

    } catch (const std::exception& e) {
        std::cerr << "\n[ERROR] " << e.what() << "\n";
        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "\n[ERROR] Unknown exception occurred\n";
        return EXIT_FAILURE;
    }
}

