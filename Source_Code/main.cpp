/**
 * @file main.cpp
 * @brief Entry point for the Media Player Linux application.
 *
 * Responsibilities:
 * - Initialize Logger and core components
 * - Create AppCentralController
 * - Run MainWindow with the main render loop
 * - Handle exceptions to prevent abrupt crashes [NFR-06]
 *
 * @author Media Player Team
 * @date 2026
 */

#include "include/app/controller/AppCentralController.h"
#include "include/app/view/MainWindow.h"
#include "include/utils/Logger.h"
#include "include/core/Constants.h"

#include <iostream>
#include <exception>
#include <csignal>
#include <memory>

// Forward declarations
void signalHandler(int signal);
void printBanner();
void printUsage(const char* programName);

// Global pointers for signal handling
std::shared_ptr<App::AppCentralController> g_controller = nullptr;
std::unique_ptr<App::MainWindow> g_mainWindow = nullptr;

/**
 * @brief Main entry point.
 */
int main(int argc, char* argv[]) {
    // ========================================================================
    // 1. INITIALIZATION
    // ========================================================================
    
    printBanner();

    // Initialize Logger (singleton)
    Logger& logger = Logger::getInstance();
    logger.log(Logger::Level::INFO, "=== Application Starting ===");

    // Register OS signal handlers for graceful shutdown
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    // Parse command-line arguments
    std::string initialDirectory = "";
    bool debugMode = false;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "-d" || arg == "--debug") {
            debugMode = true;
        } else if (arg == "-v" || arg == "--version") {
            std::cout << "Media Player Linux v" << Config::APP_VERSION << std::endl;
            return 0;
        } else if (!arg.empty() && arg[0] != '-') {
            // Positional argument: directory to scan
            initialDirectory = arg;
        }
    }

    if (debugMode) {
        logger.log(Logger::Level::DEBUG, "Debug mode enabled");
    }

    // ========================================================================
    // 2. MAIN APPLICATION (wrapped in try-catch to guarantee no crash)
    // ========================================================================
    
    int exitCode = 0;

    try {
        // Create the central controller
        std::cout << "[DEBUG] Creating AppCentralController..." << std::endl;
        g_controller = std::make_shared<App::AppCentralController>();

        // Initialize all services, models, and sub-controllers
        std::cout << "[DEBUG] Initializing AppCentralController..." << std::endl;
        if (!g_controller->initialize()) {
            std::cerr << "[ERROR] Failed to initialize AppCentralController" << std::endl;
            return 1;
        }
        std::cout << "[DEBUG] AppCentralController initialized OK" << std::endl;

        // Scan the directory if specified on the command line
        if (!initialDirectory.empty()) {
            std::cout << "[DEBUG] Scanning: " << initialDirectory << std::endl;
            g_controller->scanDirectory(initialDirectory);
        }

        // Create and initialize the main window (SDL2 + OpenGL + ImGui)
        std::cout << "[DEBUG] Creating MainWindow..." << std::endl;
        g_mainWindow = std::make_unique<App::MainWindow>(g_controller);

        App::WindowConfig windowConfig;
        windowConfig.title = Config::APP_NAME;
        windowConfig.width = Config::DEFAULT_WINDOW_WIDTH;
        windowConfig.height = Config::DEFAULT_WINDOW_HEIGHT;
        windowConfig.vsync = true;
        windowConfig.resizable = true;

        std::cout << "[DEBUG] Initializing MainWindow..." << std::endl;
        if (!g_mainWindow->initialize(windowConfig)) {
            std::cerr << "[ERROR] Failed to initialize MainWindow" << std::endl;
            return 1;
        }
        std::cout << "[DEBUG] MainWindow initialized OK" << std::endl;

        // Register callback to refresh the view when the controller signals changes
        g_controller->setOnViewUpdate([&]() {
            if (g_mainWindow) {
                g_mainWindow->requestViewUpdate();
            }
        });

        // ====================================================================
        // 3. MAIN LOOP
        // ====================================================================
        
        std::cout << "[DEBUG] Starting main loop..." << std::endl;
        exitCode = g_mainWindow->run();

    } catch (const std::exception& e) {
        // Catch standard exceptions
        logger.log(Logger::Level::ERROR, 
            "Exception caught: " + std::string(e.what()));
        std::cerr << "Fatal error: " << e.what() << std::endl;
        exitCode = 1;

    } catch (...) {
        // Catch all other exceptions
        logger.log(Logger::Level::ERROR, 
            "Unknown exception caught");
        std::cerr << "Fatal error: Unknown exception" << std::endl;
        exitCode = 1;
    }

    // ========================================================================
    // 4. CLEANUP
    // ========================================================================
    
    logger.log(Logger::Level::INFO, "Shutting down...");

    // Shut down MainWindow first (releases SDL/OpenGL resources)
    if (g_mainWindow) {
        g_mainWindow->shutdown();
        g_mainWindow.reset();
    }

    // Shut down the controller (stops services, saves state)
    if (g_controller) {
        g_controller->shutdown();
        g_controller.reset();
    }

    logger.log(Logger::Level::INFO, "=== Application Exited ===");

    return exitCode;
}

/**
 * @brief Signal handler for SIGINT and SIGTERM — requests a graceful quit.
 */
void signalHandler(int signal) {
    Logger::getInstance().log(Logger::Level::WARNING, 
        "Signal received: " + std::to_string(signal));

    if (g_mainWindow) {
        g_mainWindow->requestQuit();
    }
}

/**
 * @brief Print the startup ASCII banner.
 */
void printBanner() {
    std::cout << R"(
  __  __          _ _       ____  _                       
 |  \/  | ___  __| (_) __ _|  _ \| | __ _ _   _  ___ _ __ 
 | |\/| |/ _ \/ _` | |/ _` | |_) | |/ _` | | | |/ _ \ '__|
 | |  | |  __/ (_| | | (_| |  __/| | (_| | |_| |  __/ |   
 |_|  |_|\___|\__,_|_|\__,_|_|   |_|\__,_|\__, |\___|_|   
                                           |___/           
    )" << std::endl;
    std::cout << "  Media Player for Linux - Version " << Config::APP_VERSION << std::endl;
    std::cout << "  =================================================" << std::endl;
    std::cout << std::endl;
}

/**
 * @brief Print command-line usage instructions.
 */
void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [OPTIONS] [DIRECTORY]" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -h, --help     Show this help message" << std::endl;
    std::cout << "  -v, --version  Show version information" << std::endl;
    std::cout << "  -d, --debug    Enable debug logging" << std::endl;
    std::cout << std::endl;
    std::cout << "Arguments:" << std::endl;
    std::cout << "  DIRECTORY      Initial directory to scan for media files" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  " << programName << "                    # Start with empty library" << std::endl;
    std::cout << "  " << programName << " ~/Music            # Scan ~/Music on startup" << std::endl;
    std::cout << "  " << programName << " -d /media/usb      # Debug mode, scan USB" << std::endl;
}
