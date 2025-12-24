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
    bool m_isOpen = true;
    bool m_showAssetList = true;
    bool m_showTexturePreview = true;
    bool m_showAssetInfo = true;
    bool m_showTools = true;

    // Asset browsing
    char m_searchBuffer[256] = "";
    // texture_id_t m_selectedTexture = TEXTURE_NONE;
    // std::vector<texture_id_t> m_filteredTextures;
    int m_selectedTexture = 0;
    std::vector<int> m_filteredTextures;
    int m_textureCount = 0;

    // Texture viewing
    ViewMode m_viewMode = VIEW_FIT_WINDOW;
    ChannelMode m_channelMode = CHANNEL_RGB;
    float m_customZoom = 1.0f;
    ImVec2 m_panOffset = { 0.0f, 0.0f };
    bool m_showGrid = false;
    bool m_showPixelInfo = false;
    ImVec2 m_mousePixelPos = { -1, -1 };
    ImVec4 m_mousePixelColor = { 0, 0, 0, 0 };

    // Tools
    bool m_showMemoryStats = false;
    bool m_showValidation = false;
    int m_compareTextureA = 0;
    int m_compareTextureB = 0;
    bool m_showComparison = false;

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
