#include "include/app/view/MainWindow.h"
#include "include/utils/IconsFontAwesome6.h"
// #include "include/service/core/PlaylistManager.h" // Removed
#include "include/utils/Logger.h"
#include "include/core/Constants.h"

#include <cstdio>
#include <array>
#include <algorithm>

#include <SDL.h>
#include <SDL_opengl.h>
#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_opengl3.h>

namespace App {

// Helper for tree rendering
void renderTreeRecursive(
    const std::shared_ptr<MediaLibraryModel::FolderNode>& node, 
    std::shared_ptr<AppCentralController> controller, 
    const std::string& selectedPath,
    std::function<void(const std::string&)> onSelect) 
{
    if (!node) return;

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    
    // Check if selected
    if (node->getFullPath() == selectedPath) {
        flags |= ImGuiTreeNodeFlags_Selected;
    }
    
    // Check if leaf
    if (node->getChildren().empty()) {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        
        // Render Leaf
        ImGui::TreeNodeEx(node->getName().c_str(), flags);
        if (ImGui::IsItemClicked()) {
            onSelect(node->getFullPath());
        }
    } else {
        // Render Node
        bool open = ImGui::TreeNodeEx(node->getName().c_str(), flags);
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
            onSelect(node->getFullPath());
        }

        if (open) {
            for (const auto& child : node->getChildren()) {
                renderTreeRecursive(child, controller, selectedPath, onSelect);
            }
            ImGui::TreePop();
        }
    }
}

// ============================================================================
// CONSTRUCTOR / DESTRUCTOR
// ============================================================================

MainWindow::MainWindow(std::shared_ptr<AppCentralController> controller)
    : controller_(std::move(controller))
{
    Logger::getInstance().log(Logger::Level::INFO, "MainWindow created");
}

MainWindow::~MainWindow() {
    shutdown();
    Logger::getInstance().log(Logger::Level::INFO, "MainWindow destroyed");
}

// ============================================================================
// LIFECYCLE
// ============================================================================

// ============================================================================
// LIFECYCLE
// ============================================================================

/**
 * @brief Initialize the main window and all subsystems.
 * 
 * Initializes SDL2, OpenGL, ImGui, and creates all UI panels.
 * Sets up callbacks for user interaction and view updates.
 * 
 * @param config Window configuration parameters.
 * @return true if initialization was successful.
 */
bool MainWindow::initialize(const WindowConfig& config) {
    config_ = config;

    Logger::getInstance().log(Logger::Level::INFO, 
        "=== Initializing Main Window ===");

    // 1. SDL2
    if (!initSDL()) {
        Logger::getInstance().log(Logger::Level::ERROR, "Failed to init SDL2");
        return false;
    }

    // 2. OpenGL
    if (!initOpenGL()) {
        Logger::getInstance().log(Logger::Level::ERROR, "Failed to init OpenGL");
        return false;
    }

    // 3. Dear ImGui
    if (!initImGui()) {
        Logger::getInstance().log(Logger::Level::ERROR, "Failed to init ImGui");
        return false;
    }

    // 4. [FIX] Load theme setting from persistence BEFORE creating panels
    if (controller_) {
        Core::AppSettings settings = controller_->getSettings();
        isDarkMode_ = settings.darkMode;
    }

    // 5. Panels (needs isDarkMode_ to be set first)
    initPanels();
    
    // 5.1 Sync SettingPanel with loaded theme value
    if (settingPanel_) {
        settingPanel_->setDarkMode(isDarkMode_);
    }

    // 6. Apply theme
    applyTheme();

    // 6. Connect callbacks safely
    if (controller_) {
        controller_->setOnViewUpdate([this]() {
            viewUpdateRequested_.store(true);
        });
    }

    // 7. Initial refresh to load any data that was scanned before callbacks were set
    if (libraryWindow_) {
        libraryWindow_->refresh();
    }

    initialized_ = true;
    Logger::getInstance().log(Logger::Level::INFO, 
        "=== Main Window Initialized ===");

    return true;
}

void MainWindow::shutdown() {
    if (!initialized_) return;

    Logger::getInstance().log(Logger::Level::INFO, "Shutting down MainWindow");

    // Wait for folder dialog thread if running
    if (folderDialogThread_.joinable()) {
        folderDialogThread_.join();
    }

    // Cleanup panels
    libraryWindow_.reset();
    playerControlBar_.reset();
    metadataWindow_.reset();
    queueWindow_.reset();
    playlistWindow_.reset();

    // Cleanup ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    // Cleanup SDL/OpenGL
    if (glContext_) {
        SDL_GL_DeleteContext(glContext_);
        glContext_ = nullptr;
    }

    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }

    SDL_Quit();
    initialized_ = false;
}

void MainWindow::requestViewUpdate() {
    viewUpdateRequested_.store(true);
}

/**
 * @brief Start the main application loop.
 * 
 * Blocks until the application is closed.
 * Handles event processing, frame rendering, and UI updates.
 * 
 * @return Exit code (0 for success).
 */
int MainWindow::run() {
    if (!initialized_) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "MainWindow not initialized");
        return -1;
    }

    running_ = true;
    Logger::getInstance().log(Logger::Level::INFO, "Starting main loop");

    while (running_) {
        // Process events
        if (!processEvents()) {
            break;
        }

        // Begin new frame
        beginFrame();

        // Render all UI panels (Library, Player Controls, etc.)
        renderUI();

        // End frame
        endFrame();
    }

    Logger::getInstance().log(Logger::Level::INFO, "Main loop ended");
    return 0;
}

void MainWindow::requestQuit() {
    running_ = false;
}

// ============================================================================
// WINDOW CONTROL
// ============================================================================

void MainWindow::setTitle(const std::string& title) {
    if (window_) {
        SDL_SetWindowTitle(window_, title.c_str());
        config_.title = title;
    }
}

void MainWindow::setSize(int width, int height) {
    if (window_) {
        SDL_SetWindowSize(window_, width, height);
        config_.width = width;
        config_.height = height;
    }
}

void MainWindow::toggleFullscreen() {
    if (!window_) return;

    fullscreen_ = !fullscreen_;
    
    if (fullscreen_) {
        SDL_SetWindowFullscreen(window_, SDL_WINDOW_FULLSCREEN_DESKTOP);
    } else {
        SDL_SetWindowFullscreen(window_, 0);
    }
}

void MainWindow::getSize(int& width, int& height) const {
    if (window_) {
        SDL_GetWindowSize(window_, &width, &height);
    } else {
        width = config_.width;
        height = config_.height;
    }
}

// ============================================================================
// STATE
// ============================================================================

bool MainWindow::isInitialized() const {
    return initialized_;
}

bool MainWindow::isRunning() const {
    return running_;
}

// ============================================================================
// PRIVATE - INITIALIZATION
// ============================================================================

bool MainWindow::initSDL() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "SDL_Init failed: " + std::string(SDL_GetError()));
        return false;
    }

    // OpenGL attributes
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    // Create window
    Uint32 windowFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI;
    if (config_.resizable) {
        windowFlags |= SDL_WINDOW_RESIZABLE;
    }
    if (config_.fullscreen) {
        windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
        fullscreen_ = true;
    }

    window_ = SDL_CreateWindow(
        config_.title.c_str(),
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        config_.width,
        config_.height,
        windowFlags
    );

    if (!window_) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "SDL_CreateWindow failed: " + std::string(SDL_GetError()));
        return false;
    }

    Logger::getInstance().log(Logger::Level::DEBUG, "SDL2 initialized");
    return true;
}

bool MainWindow::initOpenGL() {
    glContext_ = SDL_GL_CreateContext(window_);
    if (!glContext_) {
        Logger::getInstance().log(Logger::Level::ERROR, 
            "SDL_GL_CreateContext failed: " + std::string(SDL_GetError()));
        return false;
    }

    SDL_GL_MakeCurrent(window_, glContext_);

    // VSync
    if (config_.vsync) {
        SDL_GL_SetSwapInterval(1);
    } else {
        SDL_GL_SetSwapInterval(0);
    }

    Logger::getInstance().log(Logger::Level::DEBUG, "OpenGL context created");
    return true;
}

bool MainWindow::initImGui() {
    // Create ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    // Note: DockingEnable requires imgui docking branch

    // === LOAD FONTS ===
    // Main font - Roboto Medium
    std::string fontPath = "third_party/imgui/misc/fonts/Roboto-Medium.ttf";
    ImFont* mainFont = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 16.0f);
    
    if (!mainFont) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Failed to load Roboto font, using default");
        io.Fonts->AddFontDefault();
    }
    
    // FontAwesome icons - merge into main font
    std::string faFontPath = "assets/fonts/fa-solid-900.ttf";
    static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_FA, 0 };
    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.GlyphMinAdvanceX = 16.0f;  // Monospace icons
    
    ImFont* iconFont = io.Fonts->AddFontFromFileTTF(
        faFontPath.c_str(), 15.0f, &icons_config, icons_ranges);
    
    if (!iconFont) {
        Logger::getInstance().log(Logger::Level::WARNING, 
            "Failed to load FontAwesome, icons may not display");
    } else {
        Logger::getInstance().log(Logger::Level::INFO, 
            "FontAwesome icons loaded successfully");
    }
    
    // Note: Don't call io.Fonts->Build() - newer ImGui backends handle this automatically

    // Setup Platform/Renderer backends
    const char* glslVersion = "#version 330";
    ImGui_ImplSDL2_InitForOpenGL(window_, glContext_);
    ImGui_ImplOpenGL3_Init(glslVersion);

    Logger::getInstance().log(Logger::Level::DEBUG, "ImGui initialized with custom fonts");
    return true;
}

void MainWindow::setThemeMode(bool isDark) {
    if (isDarkMode_ != isDark) {
        isDarkMode_ = isDark;
        applyTheme();
        requestViewUpdate();
        
        // [FIX] Save theme preference to settings
        if (controller_) {
            Core::AppSettings settings = controller_->getSettings();
            settings.darkMode = isDark;
            controller_->saveSettings(settings);
        }
    }
}


void MainWindow::initPanels() {

    // Create sub-windows
    libraryWindow_ = std::make_shared<LibraryWindow>(controller_);
    playlistWindow_ = std::make_shared<PlaylistWindow>(controller_);
    historyWindow_ = std::make_shared<HistoryWindow>(controller_);
    settingPanel_ = std::make_shared<SettingPanel>(); // [NEW]
    settingPanel_->setDarkMode(isDarkMode_);
    settingPanel_->setOnThemeChange([this](bool isDark) {
        setThemeMode(isDark);
    });

    videoPanel_ = std::make_shared<VideoPanel>();     // [NEW]
    usbWindow_ = std::make_shared<USBWindow>(controller_); // [NEW] USB Window

    // Wire up VideoPanel to VideoController and RenderService
    if (controller_) {
        videoPanel_->setVideoController(controller_->getVideoController());
        videoPanel_->setVideoRenderService(controller_->getVideoRenderService());
        
        // Wire Back button: Switch back to VIDEO view (Video List)
        videoPanel_->setOnBack([this]() {
            if (controller_) {
                controller_->setViewMode(Core::ViewMode::VIDEO);
            }
        });
    }
    
    // Setup USB device selection callback
    usbWindow_->setOnDeviceSelected([this](const Core::USBStorageSource& usb) {
        Logger::getInstance().log(Logger::Level::INFO, 
            "USB device selected via USBWindow: " + usb.name);
        
        // Set active source to USB
        activeSource_ = ActiveSource::USB;
        
        // Switch to USB_BROWSER view mode
        if (controller_) {
            controller_->setViewMode(Core::ViewMode::USB_BROWSER);
        }
        
        // Show notification
        if (notificationPopup_) {
            notificationPopup_->show("USB \"" + usb.name + "\" selected", "", nullptr);
        }
    });
    
    // Setup USB song double-click callback
    // Setup USB song double-click callback
    usbWindow_->setOnSongDoubleClick([this](const App::MediaFileMetadata& songMeta) {
        if (controller_) {
            auto song = songMeta.toFileDTO();
            if (song.type == Core::MediaType::VIDEO) {
                controller_->playVideo(song);
            } else {
                // [User Request] Add to Queue like Library
                // Get all songs currently in USB view
                if (usbWindow_) {
                    const auto& metadataSongs = usbWindow_->getAllSongs();
                    
                    std::vector<Core::FileDTO> queue;
                    queue.reserve(metadataSongs.size());
                    
                    for (const auto& meta : metadataSongs) {
                        // [User Request] Filter AUDIO only
                        if (meta.getMediaType() == App::CustomMediaType::Audio) {
                            queue.push_back(meta.toFileDTO());
                        }
                    }
                    
                    if (!queue.empty()) {
                        // Use playWithRandomizedQueue (matches Library behavior)
                        controller_->playWithRandomizedQueue(song, queue);
                    } else {
                        // Fallback if no audio files found (e.g. only video was selected?)
                        controller_->playSong(song);
                    }
                } else {
                    controller_->playSong(song);
                }
            }
        }
    });
    
    // Initial UI state
    // Create Queue/Metadata windows (headless-capable but used here for rendering)
    playerControlBar_ = std::make_unique<PlayerControlBar>(controller_);
    metadataWindow_ = std::make_unique<MetadataWindow>(controller_);
    queueWindow_ = std::make_unique<QueueWindow>(controller_);
    
    // Setup Playlist selection callback
    playlistWindow_->setOnPlaylistSelected([this](int) {
        mainViewMode_ = MainViewMode::PLAYLIST_DETAIL;
    });

    // Setup double-click callback
    // Setup double-click callback
    libraryWindow_->setOnSongDoubleClick([this](const App::MediaFileMetadata& songMeta) {
        if (controller_) {
            auto song = songMeta.toFileDTO();
            // Check media type
            if (song.type == Core::MediaType::VIDEO) {
                controller_->playVideo(song);
            } else {
                // [REFACTORED] Delegate to Controller
                controller_->playSongFromLibrary(song);
            }
        }
    });

    // Setup song selected callback
    // Setup song selected callback
    libraryWindow_->setOnSongSelected([this](const App::MediaFileMetadata& songMeta) {
        if (metadataWindow_) {
            metadataWindow_->showSong(songMeta.toFileDTO());
        }
    });

    // Setup playlist panel callback
    playlistWindow_->setOnSongDoubleClick([this](const App::MediaFileMetadata& song) {
        if (controller_) {
            // [REFACTORED] Delegate to Controller
            int playlistId = controller_->getSelectedPlaylistId();
            if (playlistId >= 0) {
                 controller_->playSongFromPlaylist(song.toFileDTO(), playlistId);
            } else {
                 controller_->playAndMoveToTop(song.toFileDTO());
            }
        }
    });

    // Notification Popup [NEW]
    notificationPopup_ = std::make_unique<NotificationPopup>();
    
    // Wire up Notification Callback
    controller_->setNotificationCallback([this](const std::string& msg, 
                                                const std::string& action, 
                                                std::function<void()> onAction) {
        if (notificationPopup_) {
            notificationPopup_->show(msg, action, onAction);
        }
    });

    Logger::getInstance().log(Logger::Level::DEBUG, "Panels initialized");
}

// ============================================================================
// PRIVATE - MAIN LOOP
// ============================================================================

bool MainWindow::processEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL2_ProcessEvent(&event);

        switch (event.type) {
            case SDL_QUIT:
                return false;

            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    event.window.windowID == SDL_GetWindowID(window_)) {
                    return false;
                }
                break;

            case SDL_KEYDOWN:
                // Keyboard shortcuts
                if (event.key.keysym.sym == SDLK_SPACE) {
                    if (controller_) {
                        controller_->togglePlayPause();
                    }
                } else if (event.key.keysym.sym == SDLK_F11) {
                    toggleFullscreen();
                } else if (event.key.keysym.sym == SDLK_ESCAPE && fullscreen_) {
                    toggleFullscreen();
                }
                break;
        }
    }
    return true;
}

void MainWindow::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

/**
 * @brief Render the entire user interface.
 * 
 * Updates controller state, handles asynchronous view updates,
 * lays out panels, and processes drawing commands for all UI components.
 */
void MainWindow::renderUI() {
    // Process Main Thread Updates from Controller
    if (controller_) {
        controller_->update();
    }

    // Check for async updates
    checkViewUpdate();

    // [FIX] Ensure USBWindow updates data every frame to detect USB insertion
    // even if we are in a mode where USBSidebar is not rendered (e.g. Video)
    if (usbWindow_) {
        usbWindow_->updateData();
    }

    // Lay out panels according to the current window size
    layoutPanels();

    // Render menu bar
    renderTopMenu();
    
    // Layout 3 columns
    // Left Sidebar
    renderLeftSidebar();
    
    // Center Panel
    ImGui::SameLine();
    renderCenterPanel();
    
    // Right Sidebar - Hide in VIDEO_PLAYER mode
    Core::ViewMode currentViewMode = Core::ViewMode::LIBRARY;
    if (controller_) currentViewMode = controller_->getViewMode();
    
    if (currentViewMode != Core::ViewMode::VIDEO_PLAYER) {
        ImGui::SameLine();
        renderRightSidebar();
    }
    
    // Bottom Bar - Hide in VIDEO_PLAYER mode
    if (currentViewMode != Core::ViewMode::VIDEO_PLAYER && playerControlBar_) {
        // Position at bottom
        int winW, winH;
        getSize(winW, winH);
        playerControlBar_->setPosition(0, (float)winH - bottomBarHeight_);
        playerControlBar_->setSize((float)winW, bottomBarHeight_);
        playerControlBar_->render();
    }

    // Render Notification Popup [NEW]
    if (notificationPopup_) {
        notificationPopup_->render();
    }
}

void MainWindow::endFrame() {
    ImGui::Render();

    // Clear and render
    int displayW, displayH;
    SDL_GetWindowSize(window_, &displayW, &displayH);
    glViewport(0, 0, displayW, displayH);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window_);
}

void MainWindow::layoutPanels() {
    int winW, winH;
    getSize(winW, winH);

    float menuHeight = 25.0f;
    float contentHeight = static_cast<float>(winH) - bottomBarHeight_ - menuHeight;
    float mainWidth = static_cast<float>(winW) - leftSidebarWidth_ - rightSidebarWidth_;

    // === A. LEFT SIDEBAR (Playlists - full height) ===
    if (playlistWindow_) {
        playlistWindow_->setPosition(0, menuHeight);
        playlistWindow_->setSize(leftSidebarWidth_, contentHeight);
    }

    // === B. MAIN CONTENT (Library/Song table - largest area) ===
    
    // Header Height - super compact
    float centerHeaderHeight = 60.0f;
    float centerContentHeight = contentHeight - centerHeaderHeight;
    float centerContentY = menuHeight + centerHeaderHeight;

    if (libraryWindow_) {
        libraryWindow_->setPosition(leftSidebarWidth_, centerContentY);
        libraryWindow_->setSize(mainWidth, centerContentHeight);
    }

    // === C. RIGHT SIDEBAR (Now Playing Info - full height) ===
    if (metadataWindow_) {
        metadataWindow_->setPosition(static_cast<float>(winW) - rightSidebarWidth_, menuHeight);
        metadataWindow_->setSize(rightSidebarWidth_, contentHeight);
    }

    // Queue Panel (hidden by default, can be shown as overlay)
    if (queueWindow_) {
        queueWindow_->setPosition(static_cast<float>(winW) - rightSidebarWidth_, menuHeight);
        queueWindow_->setSize(rightSidebarWidth_, contentHeight);
    }

    // === D. BOTTOM BAR (Player Controls) ===
    if (playerControlBar_) {
        playerControlBar_->setPosition(0, static_cast<float>(winH) - bottomBarHeight_);
        playerControlBar_->setSize(static_cast<float>(winW), bottomBarHeight_);
    }
}

void MainWindow::renderTopMenu() {
    // Check if folder dialog completed (from background thread)
    if (folderDialogDone_.load()) {
        folderDialogDone_.store(false);
        
        std::string folderPath;
        {
            std::lock_guard<std::mutex> lock(folderDialogMutex_);
            folderPath = folderDialogResult_;
            folderDialogResult_.clear();
        }
        
        if (!folderPath.empty()) {
            Logger::getInstance().log(Logger::Level::INFO, 
                "Selected folder: '" + folderPath + "' (Len: " + std::to_string(folderPath.length()) + ")");
            
            // Debug hidden characters
            std::string hexDebug = "Path Bytes: ";
            for (unsigned char c : folderPath) {
                char hex[4];
                snprintf(hex, sizeof(hex), "%02X ", c);
                hexDebug += hex;
            }
            Logger::getInstance().log(Logger::Level::DEBUG, hexDebug);

            // Save local folder path separately
            localFolderPath_ = folderPath;
            localSelectedPath_ = folderPath;
            activeSource_ = ActiveSource::LOCAL;

            // UPDATE: Call setRootFolder to scan local folder
            if (controller_ && controller_->getSystemController()) {
                // Ensure UI updates immediately to show "Loading..." or similar if possible
                controller_->getSystemController()->setRootFolder(folderPath);
                
                // Reset filter to ensure new songs are visible
                if (libraryWindow_) {
                    libraryWindow_->resetFilter();
                }
            }
        }
        
        // Join the dialog thread
        if (folderDialogThread_.joinable()) {
            folderDialogThread_.join();
        }
        
        // Restore window after dialog closes
        SDL_RestoreWindow(window_);
        SDL_RaiseWindow(window_);
        
        folderDialogOpen_.store(false);
    }

    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            // Disable menu item if dialog is already open
            bool dialogOpen = folderDialogOpen_.load();
            if (ImGui::MenuItem("Open Folder...", nullptr, false, !dialogOpen)) {
                Logger::getInstance().log(Logger::Level::DEBUG, "Open folder clicked");
                
                // Minimize window to avoid visual glitch with zenity
                SDL_MinimizeWindow(window_);
                
                // Launch folder dialog in background thread
                folderDialogOpen_.store(true);
                folderDialogThread_ = std::thread([this]() {
                    std::array<char, 512> buffer;
                    std::string result;
                    
                    // --directory flag ensures only folders can be selected, not files
                    FILE* pipe = popen("zenity --file-selection --directory --title=\"Select Music Folder\" 2>/dev/null", "r");
                    if (pipe) {
                        while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
                            result += buffer.data();
                        }
                        int status = pclose(pipe);
                        
                        // Remove trailing newline
                        if (!result.empty() && result.back() == '\n') {
                            result.pop_back();
                        }
                        
                        if (status == 0 && !result.empty()) {
                            std::lock_guard<std::mutex> lock(folderDialogMutex_);
                            folderDialogResult_ = result;
                        }
                    } else {
                        Logger::getInstance().log(Logger::Level::WARNING, 
                            "Failed to open folder dialog. Make sure zenity is installed.");
                    }
                    
                    folderDialogDone_.store(true);
                });
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Alt+F4")) {
                requestQuit();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Fullscreen", "F11", fullscreen_)) {
                toggleFullscreen();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Playback")) {
            if (ImGui::MenuItem("Play/Pause", "Space")) {
                if (controller_) controller_->togglePlayPause();
            }
            if (ImGui::MenuItem("Next", "Ctrl+Right")) {
                if (controller_) controller_->nextSong();
            }
            if (ImGui::MenuItem("Previous", "Ctrl+Left")) {
                if (controller_) controller_->previousSong();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("About")) {
                // TODO: About dialog
            }
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void MainWindow::renderLeftSidebar() {
    // Sidebar Style (Theme Dependent)
    // ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.10f, 1.0f));
    
    int winW, winH;
    getSize(winW, winH);
    float sidebarHeight = (float)winH - bottomBarHeight_ - 25.0f; // Minus Menu and Bottom
    
    // Render as a Window to ensure valid context
    ImGui::SetNextWindowPos(ImVec2(0, 25.0f));
    ImGui::SetNextWindowSize(ImVec2(leftSidebarWidth_, sidebarHeight));
    ImGui::Begin("LeftSidebar", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
    
    float padding = 10.0f;
    
    // === LOCAL FOLDERS SECTION ===
    ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "LOCAL FOLDERS");
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, 5));
    
    // 1. OPEN FOLDER BUTTON
    // ---------------------
    if (ImGui::Button("Open Folder...", ImVec2(leftSidebarWidth_ - padding * 2, 35))) {
        // Trigger Folder Dialog (Reuse logic from Menu)
        if (!folderDialogOpen_.load()) {
            Logger::getInstance().log(Logger::Level::DEBUG, "Open folder clicked from Sidebar");
            SDL_MinimizeWindow(window_);
            folderDialogOpen_.store(true);
            folderDialogThread_ = std::thread([this]() {
                std::array<char, 512> buffer;
                std::string result;
                FILE* pipe = popen("zenity --file-selection --directory --title=\"Select Music Folder\" 2>/dev/null", "r");
                if (pipe) {
                    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
                        result += buffer.data();
                    }
                    pclose(pipe);
                    if (!result.empty() && result.back() == '\n') result.pop_back();
                    if (!result.empty()) {
                        std::lock_guard<std::mutex> lock(folderDialogMutex_);
                        folderDialogResult_ = result;
                    }
                }
                folderDialogDone_.store(true);
            });
        }
    }

    ImGui::Dummy(ImVec2(0, 10)); // Spacing

    // 2. ROOT FOLDER INFO (shows saved localFolderPath_, independent of USB)
    // -------------------
    // Always show local folder path, even when USB is active
    if (!localFolderPath_.empty()) {
        bool isLocalActive = (activeSource_ == ActiveSource::LOCAL);
        
        if (isLocalActive) {
            ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "ROOT (Active):");
        } else {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "ROOT:");
        }
        
        // Selectable Root - clicking switches to local mode
        if (ImGui::Selectable(localFolderPath_.c_str(), isLocalActive)) {
            // Switch back to local folder
            activeSource_ = ActiveSource::LOCAL;
            if (controller_ && controller_->getSystemController()) {
                controller_->getSystemController()->setRootFolder(localFolderPath_);
            }
            if (libraryWindow_) {
                libraryWindow_->resetFilter();
            }
        }
    } else {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No folder selected");
    }

    ImGui::Separator();
    
    // 3. SUB-FOLDERS GRID/LIST
    // ------------------------
    ImGui::TextColored(ImVec4(0.18f, 0.72f, 0.47f, 1.0f), "FOLDERS");
    
    // Reduced height to 20% (half of previous 40%) to save space
    ImGui::BeginChild("SubFolderList", ImVec2(0, sidebarHeight * 0.2f), true);
    if (controller_ && controller_->getSystemController()) {
        auto browser = controller_->getSystemController();
        // TREE VIEW IMPLEMENTATION
        auto model = controller_->getMediaLibraryModel();
        if (model) {
             std::shared_ptr<MediaLibraryModel::FolderNode> rootNode = model->getFolderTree();
             if (rootNode) {
                 // Determine root node for rendering
                 std::string currentRoot = browser->getCurrentRootPath();
                 std::shared_ptr<MediaLibraryModel::FolderNode> startNode = rootNode;
                 
                 if (!currentRoot.empty()) {
                     auto specificNode = model->findNodeByPath(currentRoot);
                     if (specificNode) {
                         startNode = specificNode;
                     }
                 }

                 std::string selectedPath = browser->getSelectedFolderPath();
                 
                 // Define callback
                 auto onSelect = [this](const std::string& path) {
                     if (controller_ && controller_->getSystemController()) {
                         // Select folder (no rescan needed, just filter)
                         controller_->getSystemController()->selectSubFolder(path); 
                         if (libraryWindow_) {
                             libraryWindow_->filterByFolder(path);
                         }
                     }
                 };

                 // Render children of the correct root
                for (const auto& child : startNode->getChildren()) {
                     renderTreeRecursive(child, controller_, selectedPath, onSelect);
                }
             } else {
                 ImGui::TextDisabled("No folder structure");
             }
        } else {
             ImGui::TextDisabled("Model not available");
        }
    }
    ImGui::EndChild();

    ImGui::Separator();

    // 4. NAVIGATION BUTTONS
    // ---------------------
    ImGui::Dummy(ImVec2(0, 10));
    
    Core::ViewMode currentMode = Core::ViewMode::LIBRARY;
    if (controller_) currentMode = controller_->getViewMode();

    if (ImGui::Selectable("  [ Library ]", currentMode == Core::ViewMode::LIBRARY)) {
        if (controller_) controller_->switchToLibraryView();
    }
    if (ImGui::Selectable("  [ History ]", currentMode == Core::ViewMode::HISTORY)) {
        if (controller_) controller_->switchToHistoryView();
    }
    if (ImGui::Selectable("  [ Playlists ]", currentMode == Core::ViewMode::PLAYLIST)) {
        // Switch to Playlist Overview
        if (controller_) controller_->switchToPlaylistView(-1);
    }
    
    // Playlist List (Small) - MOVED HERE
    if (currentMode == Core::ViewMode::PLAYLIST) {
        ImGui::Indent();
        ImGui::TextDisabled("Saved Playlists:");
        if (playlistWindow_) {
            playlistWindow_->renderSidebarList();
        }
        ImGui::Unindent();
    }
    if (ImGui::Selectable("  [ Video ]", currentMode == Core::ViewMode::VIDEO)) {
        if (controller_) controller_->switchToVideoView();
    }
    
    // === USB DEVICES SECTION ===
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, 5));
    
    // Delegate USB rendering to USBWindow
    if (usbWindow_) {
        usbWindow_->renderSidebarList();
    }
    
    // Push Settings to bottom
    float availableY = ImGui::GetContentRegionAvail().y;
    // Reserve space for Settings button (approx 30px)
    if (availableY > 40.0f) {
        ImGui::Dummy(ImVec2(0, availableY - 30.0f));
    }
    
    ImGui::Separator();
    if (ImGui::Selectable("  [ Settings ]", currentMode == Core::ViewMode::SETTINGS)) {
        if (controller_) controller_->switchToSettingsView();
    }
    

    
    ImGui::End();
    // ImGui::PopStyleColor();
}

void MainWindow::renderCenterPanel() {
    int winW, winH;
    getSize(winW, winH);
    
    // Get viewMode early to decide layout
    Core::ViewMode viewMode = Core::ViewMode::LIBRARY;
    if (controller_) viewMode = controller_->getViewMode();
    
    // In VIDEO_PLAYER mode, center panel fills full width (no right sidebar) and full height (no bottom bar)
    float centerWidth = (viewMode == Core::ViewMode::VIDEO_PLAYER) 
        ? (float)winW - leftSidebarWidth_ 
        : (float)winW - leftSidebarWidth_ - rightSidebarWidth_;
    float centerTotalHeight = (viewMode == Core::ViewMode::VIDEO_PLAYER) 
        ? (float)winH - 25.0f 
        : (float)winH - bottomBarHeight_ - 25.0f;
    float menuHeight = 25.0f;
    
    // ENLARGED HEADER [User Request]
    float headerHeight = (viewMode == Core::ViewMode::VIDEO_PLAYER) ? 0.0f : 110.0f;

    if (viewMode != Core::ViewMode::VIDEO_PLAYER) {
        ImGui::SetNextWindowPos(ImVec2(leftSidebarWidth_, menuHeight));
        ImGui::SetNextWindowSize(ImVec2(centerWidth, headerHeight));
        
        // Use a child window with a distinct background for the header
        // ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.12f, 0.12f, 0.14f, 1.0f)); 
        ImGui::Begin("CenterHeader", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar);
        // ImGui::PopStyleColor();

        if (controller_) {
            auto playback = controller_->getPlaybackController();
            if (playback) {
                auto state = playback->getState();
                // Visualizer render (Placeholder)
                if (state.hasSong()) {
                    // Draw bars using FFT data if available
                    // For now just draw dummy bars= 20.0f;
                    float padding = 20.0f;
                    ImGui::SetCursorPos(ImVec2(padding, padding));
                    
                    // 1. Title (Large)
                    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
                    ImGui::SetWindowFontScale(2.5f); // Make it HUGE
                    ImGui::Text("%s", state.getCurrentSong().getDisplayName().c_str());
                    ImGui::SetWindowFontScale(1.0f);
                    ImGui::PopFont();
                    
                    // 2. Artist (Medium)
                    ImGui::SetCursorPosX(padding);
                    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
                    ImGui::SetWindowFontScale(1.3f);
                    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "%s", state.getCurrentSong().metadata.artist.c_str());
                    ImGui::SetWindowFontScale(1.0f);
                    ImGui::PopFont();

                    // 3. Album (Small)
                    ImGui::SetCursorPosX(padding);
                    ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "%s", state.getCurrentSong().metadata.album.c_str());
                    
                } else {
                     ImGui::SetCursorPos(ImVec2(20, 45));
                     ImGui::TextDisabled("No song playing");
                }
            }
        }
        ImGui::End();
    } else {
        // In VIDEO_PLAYER mode, no header - set headerHeight to 0
        headerHeight = 0.0f;
    }
    
    // 2. Render Center Content (Library or Playlist)
    // ----------------------------------------------
    // 2. Render Center Content
    // ------------------------------
    // viewMode already declared above

    if (viewMode == Core::ViewMode::LIBRARY || viewMode == Core::ViewMode::FOLDER) {
        if (libraryWindow_) {
            // Set Filter AUDIO
            libraryWindow_->setMediaTypeFilter(Core::MediaType::AUDIO);

            float contentY = menuHeight + headerHeight;
            float contentHeight = centerTotalHeight - headerHeight;
            
            ImGui::SetNextWindowPos(ImVec2(leftSidebarWidth_, contentY));
            ImGui::SetNextWindowSize(ImVec2(centerWidth, contentHeight));
            ImGui::Begin("LibraryContent", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar);
            
            libraryWindow_->setSize(centerWidth - 16, contentHeight - 16);
            libraryWindow_->render();
            
            ImGui::End();
        }
    } else if (viewMode == Core::ViewMode::VIDEO) {
        if (libraryWindow_) {
            // Set Filter VIDEO
            libraryWindow_->setMediaTypeFilter(Core::MediaType::VIDEO);

            float contentY = menuHeight + headerHeight;
            float contentHeight = centerTotalHeight - headerHeight;
            
            ImGui::SetNextWindowPos(ImVec2(leftSidebarWidth_, contentY));
            ImGui::SetNextWindowSize(ImVec2(centerWidth, contentHeight));
            ImGui::Begin("VideoListContent", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
            
            libraryWindow_->setSize(centerWidth - 16, contentHeight - 16);
            libraryWindow_->render();
            
            ImGui::End();
        }
    } else if (viewMode == Core::ViewMode::VIDEO_PLAYER) {
        if (videoPanel_) {
            float contentY = menuHeight + headerHeight;
            float contentHeight = centerTotalHeight - headerHeight;
            
            videoPanel_->setPosition(leftSidebarWidth_, contentY);
            videoPanel_->setSize(centerWidth, contentHeight);
            videoPanel_->render();
        }
    } else if (viewMode == Core::ViewMode::HISTORY) {
        if (historyWindow_) {
            float contentY = menuHeight + headerHeight;
            float contentHeight = centerTotalHeight - headerHeight;
            
            ImGui::SetNextWindowPos(ImVec2(leftSidebarWidth_, contentY));
            ImGui::SetNextWindowSize(ImVec2(centerWidth, contentHeight));
            ImGui::Begin("HistoryContent", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

            historyWindow_->setSize(centerWidth - 16, contentHeight - 16);
            historyWindow_->render();
            
            ImGui::End();
        }
    } else if (viewMode == Core::ViewMode::PLAYLIST) {
        if (playlistWindow_) {
            float contentY = menuHeight + headerHeight;
            float contentHeight = centerTotalHeight - headerHeight;
            
            ImGui::SetNextWindowPos(ImVec2(leftSidebarWidth_, contentY));
            ImGui::SetNextWindowSize(ImVec2(centerWidth, contentHeight));
            ImGui::Begin("CenterContent", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
            
            playlistWindow_->renderDetailContent();
            
            ImGui::End();
        }
    } else if (viewMode == Core::ViewMode::SETTINGS) {
        if (settingPanel_) {
            float contentY = menuHeight + headerHeight;
            float contentHeight = centerTotalHeight - headerHeight;
            
            settingPanel_->setPosition(leftSidebarWidth_, contentY);
            settingPanel_->setSize(centerWidth, contentHeight);
            settingPanel_->render();
        }
    } else if (viewMode == Core::ViewMode::USB_BROWSER) {
        // USB Browser - shows USBWindow in center panel
        if (usbWindow_) {
            float contentY = menuHeight + headerHeight;
            float contentHeight = centerTotalHeight - headerHeight;
            
            ImGui::SetNextWindowPos(ImVec2(leftSidebarWidth_, contentY));
            ImGui::SetNextWindowSize(ImVec2(centerWidth, contentHeight));
            ImGui::Begin("USBBrowserContent", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
            
            usbWindow_->setSize(centerWidth - 16, contentHeight - 16);
            usbWindow_->render();
            
            ImGui::End();
        }
    }
}

void MainWindow::renderRightSidebar() {
    // Right Sidebar: Queue (Top) + Metadata (Bottom)
    // ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.10f, 1.0f));
    
    int winW, winH;
    getSize(winW, winH);
    float sidebarHeight = (float)winH - bottomBarHeight_ - 25.0f;
    
    ImGui::SetNextWindowPos(ImVec2((float)winW - rightSidebarWidth_, 25.0f));
    ImGui::SetNextWindowSize(ImVec2(rightSidebarWidth_, sidebarHeight));
    ImGui::Begin("RightSidebar", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
    
    // Check if song changed to auto-focus Info tab
    if (controller_ && controller_->getPlaybackController()) {
        auto state = controller_->getPlaybackController()->getState();
        if (state.hasSong()) {
            if (state.getCurrentSong().filePath != lastPlayedSongPath_) {
                lastPlayedSongPath_ = state.getCurrentSong().filePath;
                setTitle(state.getCurrentSong().getDisplayName());
            }
        } else {
            // If no song is playing, clear the last played song path and window title
            lastPlayedSongPath_ = "";
            setTitle("Media Player Linux"); // Or some default title like "Media Player"
        }
    }

    // Tab bar for Queue / Info
    if (ImGui::BeginTabBar("RightSidebarTabs")) {
        // Tab Info (Default)
        ImGuiTabItemFlags infoFlags = 0;
        if (focusInfoTab_) {
            infoFlags |= ImGuiTabItemFlags_SetSelected;
            focusInfoTab_ = false;
        }

        if (ImGui::BeginTabItem("Info", nullptr, infoFlags)) {
            if (metadataWindow_) {
                metadataWindow_->setSize(rightSidebarWidth_ - 10, sidebarHeight - 40);
                metadataWindow_->showNowPlaying(); // Ensure it shows current song
                metadataWindow_->renderContent();
            }
            ImGui::EndTabItem();
        }
        
        // Tab Queue
        if (ImGui::BeginTabItem("Queue")) {
            if (queueWindow_) {
                queueWindow_->setSize(rightSidebarWidth_ - 10, sidebarHeight - 40); // Keep for state update if needed
                queueWindow_->refresh(); // Ensure data is fresh
                queueWindow_->renderContent();
            }
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }
    
    ImGui::End();
    // ImGui::PopStyleColor();
}



void MainWindow::renderStatusBar() {
    // Simple status bar at bottom
    ImGui::SetNextWindowPos(ImVec2(0, static_cast<float>(config_.height) - 20));
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(config_.width), 20));
    
    ImGui::Begin("##StatusBar", nullptr, 
                 ImGuiWindowFlags_NoTitleBar | 
                 ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoScrollbar);

    // Song count
    if (controller_) {
        auto lib = controller_->getLibraryController();
        if (lib) {
            ImGui::Text("Songs: %zu", lib->getSongCount());
        }
    }

    ImGui::SameLine(static_cast<float>(config_.width) - 150);
    ImGui::Text("Media Player Linux v1.0");

    ImGui::End();
}

void MainWindow::applyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    // === MODERN DARK THEME (Spotify-inspired) ===
    
    // Rounding and spacing
    style.WindowRounding = 8.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 6.0f;
    style.TabRounding = 6.0f;
    
    style.WindowPadding = ImVec2(12, 12);
    style.FramePadding = ImVec2(8, 4);
    style.ItemSpacing = ImVec2(8, 6);
    style.ItemInnerSpacing = ImVec2(6, 4);
    style.ScrollbarSize = 14.0f;
    style.GrabMinSize = 12.0f;
    
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    
    // Color palette - Deep dark with green accent (Spotify style)
    ImVec4* colors = style.Colors;
    
    if (isDarkMode_) {
        // Reset to base Dark theme first to clear any Light theme leftovers
        ImGui::StyleColorsDark(&style);
        
        // === DARK MODE ===
        // Backgrounds
        colors[ImGuiCol_WindowBg]           = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);  // Almost black
        colors[ImGuiCol_ChildBg]            = ImVec4(0.09f, 0.09f, 0.11f, 1.00f);
        colors[ImGuiCol_PopupBg]            = ImVec4(0.10f, 0.10f, 0.13f, 0.98f);
        colors[ImGuiCol_MenuBarBg]          = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
        
        // Borders
        colors[ImGuiCol_Border]             = ImVec4(0.20f, 0.20f, 0.25f, 0.60f);
        colors[ImGuiCol_BorderShadow]       = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        
        // Text
        colors[ImGuiCol_Text]               = ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
        colors[ImGuiCol_TextDisabled]       = ImVec4(0.50f, 0.50f, 0.55f, 1.00f);
        
        // Headers (for TreeNode, CollapsingHeader, etc.)
        colors[ImGuiCol_Header]             = ImVec4(0.12f, 0.12f, 0.15f, 1.00f);
        colors[ImGuiCol_HeaderHovered]      = ImVec4(0.18f, 0.72f, 0.47f, 0.60f);  // Green hover
        colors[ImGuiCol_HeaderActive]       = ImVec4(0.18f, 0.72f, 0.47f, 0.80f);  // Green active
        
        // Buttons - Green accent
        colors[ImGuiCol_Button]             = ImVec4(0.18f, 0.72f, 0.47f, 0.85f);  // Spotify green
        colors[ImGuiCol_ButtonHovered]      = ImVec4(0.22f, 0.80f, 0.52f, 1.00f);  // Brighter green
        colors[ImGuiCol_ButtonActive]       = ImVec4(0.14f, 0.60f, 0.40f, 1.00f);  // Darker green
        
        // Frames (input fields, etc.)
        colors[ImGuiCol_FrameBg]            = ImVec4(0.12f, 0.12f, 0.15f, 1.00f);
        colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.16f, 0.16f, 0.20f, 1.00f);
        colors[ImGuiCol_FrameBgActive]      = ImVec4(0.20f, 0.20f, 0.25f, 1.00f);
        
        // Tabs
        colors[ImGuiCol_Tab]                = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
        colors[ImGuiCol_TabHovered]         = ImVec4(0.18f, 0.72f, 0.47f, 0.70f);
        colors[ImGuiCol_TabActive]          = ImVec4(0.15f, 0.15f, 0.18f, 1.00f);
        colors[ImGuiCol_TabUnfocused]       = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
        colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
        
        // Title bar
        colors[ImGuiCol_TitleBg]            = ImVec4(0.06f, 0.06f, 0.08f, 1.00f);
        colors[ImGuiCol_TitleBgActive]      = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
        colors[ImGuiCol_TitleBgCollapsed]   = ImVec4(0.04f, 0.04f, 0.06f, 0.75f);
        
        // Scrollbar
        colors[ImGuiCol_ScrollbarBg]        = ImVec4(0.06f, 0.06f, 0.08f, 0.60f);
        colors[ImGuiCol_ScrollbarGrab]      = ImVec4(0.25f, 0.25f, 0.30f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.35f, 0.35f, 0.40f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.18f, 0.72f, 0.47f, 1.00f);
        
        // Tables
        colors[ImGuiCol_TableRowBg]         = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
        colors[ImGuiCol_TableRowBgAlt]      = ImVec4(0.09f, 0.09f, 0.11f, 1.00f);
        
        // Separators
        colors[ImGuiCol_Separator]          = ImVec4(0.20f, 0.20f, 0.25f, 0.60f);
        colors[ImGuiCol_SeparatorHovered]   = ImVec4(0.18f, 0.72f, 0.47f, 0.78f);
        colors[ImGuiCol_SeparatorActive]    = ImVec4(0.18f, 0.72f, 0.47f, 1.00f);

    } else {
        // Reset to base Light theme first
        ImGui::StyleColorsLight(&style);

        // === LIGHT MODE (HARMONIZED - COMFORT GREY) ===
        // Backgrounds: Soft Warm Grey (reduces glare)
        colors[ImGuiCol_WindowBg]           = ImVec4(0.94f, 0.95f, 0.96f, 1.00f); // #F0F2F5 - Facebook/Modern styled grey
        colors[ImGuiCol_ChildBg]            = ImVec4(1.00f, 1.00f, 1.00f, 1.00f); // Pure white content cards
        colors[ImGuiCol_PopupBg]            = ImVec4(1.00f, 1.00f, 1.00f, 0.98f);
        colors[ImGuiCol_MenuBarBg]          = ImVec4(0.94f, 0.95f, 0.96f, 1.00f);
        
        // Borders: Darker for definition
        colors[ImGuiCol_Border]             = ImVec4(0.85f, 0.85f, 0.87f, 1.00f);
        colors[ImGuiCol_BorderShadow]       = ImVec4(0.00f, 0.00f, 0.00f, 0.03f);
        
        // Text: Slate Grey
        colors[ImGuiCol_Text]               = ImVec4(0.18f, 0.22f, 0.25f, 1.00f);
        colors[ImGuiCol_TextDisabled]       = ImVec4(0.55f, 0.60f, 0.65f, 1.00f);
        
        // Headers: Subtle contrast
        colors[ImGuiCol_Header]             = ImVec4(0.90f, 0.92f, 0.94f, 1.00f); // Non-transparent to show structure
        colors[ImGuiCol_HeaderHovered]      = ImVec4(0.92f, 0.94f, 0.95f, 1.00f);
        colors[ImGuiCol_HeaderActive]       = ImVec4(0.95f, 0.97f, 0.99f, 1.00f);
        
        // Buttons
        colors[ImGuiCol_Button]             = ImVec4(0.18f, 0.72f, 0.47f, 0.85f); // Primary Green
        colors[ImGuiCol_ButtonHovered]      = ImVec4(0.22f, 0.80f, 0.52f, 1.00f);
        colors[ImGuiCol_ButtonActive]       = ImVec4(0.14f, 0.60f, 0.40f, 1.00f);
        
        // Frames: Light grey fill, darkening on hover
        colors[ImGuiCol_FrameBg]            = ImVec4(0.94f, 0.94f, 0.95f, 1.00f);
        colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.18f, 0.72f, 0.47f, 0.10f); // Subtle green tint
        colors[ImGuiCol_FrameBgActive]      = ImVec4(0.18f, 0.72f, 0.47f, 0.20f);
        
        // Tabs
        colors[ImGuiCol_Tab]                = ImVec4(0.96f, 0.96f, 0.97f, 1.00f);
        colors[ImGuiCol_TabHovered]         = ImVec4(0.18f, 0.72f, 0.47f, 0.80f);
        colors[ImGuiCol_TabActive]          = ImVec4(0.18f, 0.72f, 0.47f, 1.00f); // Active Tab is Green
        colors[ImGuiCol_TabUnfocused]       = ImVec4(0.96f, 0.96f, 0.97f, 1.00f);
        colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.90f, 0.90f, 0.91f, 1.00f);
        
        // Title Bar
        colors[ImGuiCol_TitleBg]            = ImVec4(0.96f, 0.96f, 0.97f, 1.00f);
        colors[ImGuiCol_TitleBgActive]      = ImVec4(0.96f, 0.96f, 0.97f, 1.00f);
        colors[ImGuiCol_TitleBgCollapsed]   = ImVec4(0.96f, 0.96f, 0.97f, 0.75f);
        
        // Scrollbar: Minimalist
        colors[ImGuiCol_ScrollbarBg]        = ImVec4(0.98f, 0.98f, 0.99f, 0.00f); // Transparent track
        colors[ImGuiCol_ScrollbarGrab]      = ImVec4(0.80f, 0.80f, 0.83f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.70f, 0.70f, 0.73f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.60f, 0.60f, 0.63f, 1.00f);

        // Tables
        colors[ImGuiCol_TableHeaderBg]      = ImVec4(0.95f, 0.95f, 0.96f, 1.00f); // Light grey header
        colors[ImGuiCol_TableBorderStrong]  = ImVec4(0.85f, 0.85f, 0.88f, 1.00f);
        colors[ImGuiCol_TableBorderLight]   = ImVec4(0.90f, 0.90f, 0.93f, 1.00f);
        colors[ImGuiCol_TableRowBg]         = ImVec4(1.00f, 1.00f, 1.00f, 1.00f); // White
        colors[ImGuiCol_TableRowBgAlt]      = ImVec4(0.98f, 0.98f, 0.99f, 1.00f); // Very faint grey

        // Separators
        colors[ImGuiCol_Separator]          = ImVec4(0.90f, 0.90f, 0.91f, 1.00f);
        colors[ImGuiCol_SeparatorHovered]   = ImVec4(0.18f, 0.72f, 0.47f, 0.78f);
        colors[ImGuiCol_SeparatorActive]    = ImVec4(0.18f, 0.72f, 0.47f, 1.00f);
    }
    
    // Unchanged Accent Elements (shared)
    // Sliders
    colors[ImGuiCol_SliderGrab]         = ImVec4(0.18f, 0.72f, 0.47f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.22f, 0.80f, 0.52f, 1.00f);
    
    // Selection and checks
    colors[ImGuiCol_CheckMark]          = ImVec4(0.18f, 0.72f, 0.47f, 1.00f);
    colors[ImGuiCol_TextSelectedBg]     = ImVec4(0.18f, 0.72f, 0.47f, 0.35f);
    
    // Resize grip
    colors[ImGuiCol_ResizeGrip]         = ImVec4(0.18f, 0.72f, 0.47f, 0.25f);
    colors[ImGuiCol_ResizeGripHovered]  = ImVec4(0.18f, 0.72f, 0.47f, 0.67f);
    colors[ImGuiCol_ResizeGripActive]   = ImVec4(0.18f, 0.72f, 0.47f, 0.95f);
    
    // Separator
    // colors[ImGuiCol_Separator]          = ImVec4(0.20f, 0.20f, 0.25f, 0.50f); // MOVED TO BLOCKS
    // colors[ImGuiCol_SeparatorHovered]   = ImVec4(0.18f, 0.72f, 0.47f, 0.78f); // MOVED TO BLOCKS
    // colors[ImGuiCol_SeparatorActive]    = ImVec4(0.18f, 0.72f, 0.47f, 1.00f); // MOVED TO BLOCKS
    
    // Tables - MOVED TO BLOCKS
    // colors[ImGuiCol_TableHeaderBg]      = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    // colors[ImGuiCol_TableBorderStrong]  = ImVec4(0.20f, 0.20f, 0.25f, 1.00f);
    // colors[ImGuiCol_TableBorderLight]   = ImVec4(0.15f, 0.15f, 0.18f, 1.00f);
    // colors[ImGuiCol_TableRowBg]         = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    // colors[ImGuiCol_TableRowBgAlt]      = ImVec4(0.08f, 0.08f, 0.10f, 0.50f);
    
    // Nav highlight
    colors[ImGuiCol_NavHighlight]       = ImVec4(0.18f, 0.72f, 0.47f, 1.00f);
    
    // Modal dim
    colors[ImGuiCol_ModalWindowDimBg]   = ImVec4(0.00f, 0.00f, 0.00f, 0.60f);

    Logger::getInstance().log(Logger::Level::DEBUG, "Modern dark theme applied");
}

void MainWindow::checkViewUpdate() {
    if (viewUpdateRequested_.exchange(false)) {
        Logger::getInstance().log(Logger::Level::DEBUG, "Updating view from controller notification");
        
        if (libraryWindow_) {
            libraryWindow_->refresh();
        }
        if (historyWindow_) {
            historyWindow_->refresh();
        }
        if (playlistWindow_) {
            // playlistWindow_->refresh(); // If implemented
        }
    }
}

} // namespace App
