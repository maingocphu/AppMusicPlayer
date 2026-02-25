#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include "../../core/Types.h"
#include "../controller/AppCentralController.h"
#include "include/app/view/windows/LibraryWindow.h"
#include "include/app/view/windows/PlaylistWindow.h"
#include "include/app/view/windows/QueueWindow.h"
#include "include/app/view/windows/MetadataWindow.h"
#include "include/app/view/windows/HistoryWindow.h"
#include "include/app/view/windows/SettingPanel.h"
#include "include/app/view/windows/VideoPanel.h"
#include "include/app/view/windows/USBWindow.h"
#include "windows/PlayerControlBar.h"
#include "windows/PlaylistWindow.h"
#include "components/NotificationPopup.h"

#include <memory>
#include <string>
#include <thread>
#include <atomic>
#include <mutex>

// Forward declarations
struct SDL_Window;
typedef void* SDL_GLContext;

/**
 * @file MainWindow.h
 * @brief Main application window (MVC View Layer).
 *
 * Responsibilities:
 * - Set up SDL2 window + OpenGL context
 * - Initialize Dear ImGui
 * - Arrange panels according to the Block Diagram:
 *   +----------------+------------------+----------------+
 *   |   InfoPanel    |   LibraryPanel   |    Queue       |
 *   | (Left Sidebar) | (Main Content)   | (Right Sidebar)|
 *   +----------------+------------------+----------------+
 *   |              PlayerControlPanel (Bottom)           |
 *   +----------------------------------------------------+
 * - Run the main render loop
 */

namespace App {

/**
 * @brief Configuration for the main window.
 */
struct WindowConfig {
    std::string title = "Media Player Linux";
    int width = 1280;
    int height = 800;
    bool vsync = true;
    bool fullscreen = false;
    bool resizable = true;
};

/**
 * @brief Main application window.
 */
class MainWindow {
public:
    /**
     * @brief Constructor.
     * @param controller The central application controller.
     */
    explicit MainWindow(std::shared_ptr<AppCentralController> controller);
    ~MainWindow();

    // Non-copyable
    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    // ========================================================================
    // LIFECYCLE
    // ========================================================================

    /**
     * @brief Initialize the window, OpenGL, and ImGui.
     * @param config Window configuration.
     * @return true if initialization succeeded.
     */
    bool initialize(const WindowConfig& config = WindowConfig());

    /**
     * @brief Shut down and release all resources.
     */
    void shutdown();

    /**
     * @brief Run the main loop.
     * @return Exit code.
     */
    int run();

    /**
     * @brief Request the application to quit.
     */
    void requestQuit();

    // ========================================================================
    // WINDOW CONTROL
    // ========================================================================

    /**
     * @brief Set the window title.
     */
    void setTitle(const std::string& title);

    /**
     * @brief Set the window size.
     */
    void setSize(int width, int height);

    /**
     * @brief Toggle fullscreen mode.
     */
    void toggleFullscreen();

    /**
     * @brief Get the current window dimensions.
     */
    void getSize(int& width, int& height) const;

    /**
     * @brief Request a UI update (thread-safe).
     */
    void requestViewUpdate();

    /**
     * @brief Switch between dark and light themes.
     * @param isDark true for dark mode, false for light mode.
     */
    void setThemeMode(bool isDark);

    // ========================================================================
    // STATE
    // ========================================================================

    /**
     * @brief Check whether the window has been initialized.
     */
    bool isInitialized() const;

    /**
     * @brief Check whether the main loop is running.
     */
    bool isRunning() const;

private:
    std::shared_ptr<AppCentralController> controller_;

    // SDL & OpenGL
    SDL_Window* window_ = nullptr;
    SDL_GLContext glContext_ = nullptr;

    // Window state
    WindowConfig config_;
    bool initialized_ = false;
    bool running_ = false;
    bool fullscreen_ = false;

    // Sub-windows
    std::shared_ptr<LibraryWindow> libraryWindow_;
    std::shared_ptr<PlaylistWindow> playlistWindow_;
    std::shared_ptr<QueueWindow> queueWindow_;
    std::shared_ptr<MetadataWindow> metadataWindow_;
    std::shared_ptr<HistoryWindow> historyWindow_;
    std::shared_ptr<App::SettingPanel> settingPanel_;
    std::shared_ptr<App::VideoPanel> videoPanel_;
    std::shared_ptr<USBWindow> usbWindow_;
    std::unique_ptr<PlayerControlBar> playerControlBar_;
    std::unique_ptr<NotificationPopup> notificationPopup_;

    // Active main content tab
    enum class MainContentTab { LIBRARY, QUEUE, VISUALIZER, SETTINGS };
    MainContentTab activeMainTab_ = MainContentTab::LIBRARY;

    enum class MainViewMode { LIBRARY, PLAYLIST_DETAIL };
    MainViewMode mainViewMode_ = MainViewMode::LIBRARY;

    // Layout constants (Spotify-style)
    float leftSidebarWidth_ = 250.0f;
    float rightSidebarWidth_ = 300.0f;
    float bottomBarHeight_ = 90.0f;

    // Sorting state for Library
    enum class SortColumn { NONE, TITLE, ARTIST, ALBUM };
    enum class SortDirection { ASC, DESC };
    SortColumn sortColumn_ = SortColumn::NONE;
    SortDirection sortDirection_ = SortDirection::ASC;

    // Library sub-views
    enum class LibraryView { ALL_SONGS, ARTISTS, ALBUMS };
    LibraryView libraryView_ = LibraryView::ALL_SONGS;
    std::string selectedArtist_;
    std::string selectedAlbum_;

    // Folder dialog state (async)
    std::thread folderDialogThread_;
    std::atomic<bool> folderDialogOpen_{false};
    std::atomic<bool> folderDialogDone_{false};
    std::string folderDialogResult_;
    std::mutex folderDialogMutex_;

    // Separate state for Local Folders and USB
    enum class ActiveSource { LOCAL, USB };
    ActiveSource activeSource_ = ActiveSource::LOCAL;
    std::string localFolderPath_;
    std::string localSelectedPath_;

    // Async view update
    std::atomic<bool> viewUpdateRequested_{false};

    // Auto-switch Info tab
    std::string lastPlayedSongPath_;
    bool focusInfoTab_ = false;

    // Theme
    bool isDarkMode_ = true;

    // ========================================================================
    // PRIVATE METHODS
    // ========================================================================

    /**
     * @brief Check for pending view update requests from background threads.
     */
    void checkViewUpdate();

    /**
     * @brief Initialize the SDL2 subsystem.
     */
    bool initSDL();

    /**
     * @brief Initialize the OpenGL context.
     */
    bool initOpenGL();

    /**
     * @brief Initialize Dear ImGui.
     */
    bool initImGui();

    /**
     * @brief Initialize all sub-panels.
     */
    void initPanels();

    /**
     * @brief Process SDL events.
     * @return false if the application should quit.
     */
    bool processEvents();

    /**
     * @brief Begin a new ImGui frame.
     */
    void beginFrame();

    /**
     * @brief Render the entire UI.
     */
    void renderUI();

    /**
     * @brief End the frame and swap buffers.
     */
    void endFrame();

    /**
     * @brief Layout panels according to the current window dimensions.
     */
    void layoutPanels();

    /**
     * @brief Render the top menu bar (File, View, Tools, Help).
     */
    void renderTopMenu();

    /**
     * @brief Render the left sidebar (library navigation & playlists).
     */
    void renderLeftSidebar();

    /**
     * @brief Render the center panel (main content area).
     */
    void renderCenterPanel();

    /**
     * @brief Render the right sidebar (queue & info).
     */
    void renderRightSidebar();

    /**
     * @brief Render the status bar.
     */
    void renderStatusBar();

    /**
     * @brief Apply the current ImGui theme.
     */
    void applyTheme();
};

} // namespace App

#endif // MAIN_WINDOW_H
