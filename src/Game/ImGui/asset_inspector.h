#ifndef ASSET_INSPECTOR_H
#define ASSET_INSPECTOR_H

// #include "assets.h"
#include "dear-imgui/imgui.h"

#include <string>
#include <vector>

// Forward declarations matching your AssetManager structure
struct GameRenderInfo_t;
struct asset_manager_t;
struct texture_asset_t;

// Create this in the application layer and pass it to the game library.
class AssetInspector
{
  public:
    enum ViewMode { VIEW_FIT_WINDOW, VIEW_ACTUAL_SIZE, VIEW_CUSTOM_ZOOM };

    enum ChannelMode { CHANNEL_RGB, CHANNEL_RED, CHANNEL_GREEN, CHANNEL_BLUE, CHANNEL_ALPHA, CHANNEL_GRAYSCALE };

  private:
    // Inspector state
    bool isOpen = true;
    bool showAssetList = true;
    bool showTexturePreview = true;
    bool showAssetInfo = true;
    bool showTools = true;

    // Asset browsing
    char searchBuffer[256] = "";
    // texture_id_t selectedTexture = TEXTURE_NONE;
    // std::vector<texture_id_t> filteredTextures;
    int selectedTexture = 0;
    std::vector<int> filteredTextures;
    int textureCount = 0;

    // Texture viewing
    ViewMode viewMode = VIEW_FIT_WINDOW;
    ChannelMode channelMode = CHANNEL_RGB;
    float customZoom = 1.0f;
    ImVec2 panOffset = { 0.0f, 0.0f };
    bool showGrid = false;
    bool showPixelInfo = false;
    ImVec2 mousePixelPos = { -1, -1 };
    ImVec4 mousePixelColor = { 0, 0, 0, 0 };

    // Tools
    bool showMemoryStats = false;
    bool showValidation = false;
    int compareTextureA = 0;
    int compareTextureB = 0;
    bool showComparison = false;

    // Constants
    static constexpr float MIN_ZOOM = 0.1f;
    static constexpr float MAX_ZOOM = 10.0f;
    static constexpr int GRID_SIZE = 16;

  public:
    AssetInspector();

    void Render(asset_manager_t *assetManagerr, bool asset_inspector_stats);

  private:
    void RenderMenuBar();

    void RenderAssetList(asset_manager_t *assetManager);

    void RenderTexturePreview(asset_manager_t *assetManager);

    void RenderPreviewControls();

    void RenderAssetInfo(asset_manager_t *assetManager);

    void RenderTools(asset_manager_t *assetManager);

    void RenderMemoryStats(asset_manager_t *assetManager);

    void RenderValidation(asset_manager_t *assetManager);

    void RenderComparisonWindow(asset_manager_t *assetManager);

    // Helper functions
    texture_asset_t *GetTextureAsset(asset_manager_t *assetManager, int id);

    std::string GetTextureDisplayName(int id, texture_asset_t *asset);

    void FilterTextures(asset_manager_t *assetManager);

    ImVec2 CalculateDisplaySize(int texWidth, int texHeight);

    ImVec4 GetChannelTint();

    void DrawCheckerboardBackground(ImDrawList *drawList, ImVec2 pos, ImVec2 size);

    void DrawGridOverlay(ImDrawList *drawList, ImVec2 texturePos, ImVec2 displaySize, int texWidth, int texHeight);

    void HandlePreviewInteraction(
        ImVec2 canvasPos,
        ImVec2 canvasSize,
        ImVec2 texturePos,
        ImVec2 displaySize,
        int texWidth,
        int texHeight);

    void RenderTextureCombo(const char *label, int selectedTexture);

    void ResetViewState();

    bool IsPowerOfTwo(int value);
};

// Usage example:
// AssetInspector inspector;
// inspector.Render(&gameState.assetManager);
#endif
