#include "asset_inspector.h"
#include "Game/Assets/assets.h"
#include "SDL3/SDL_render.h"

#include <algorithm>

AssetInspector::AssetInspector()
{
    // m_filteredTextures.reserve(256);
    // Initialize filtered textures with all textures
    for(int i = 1; i < MAX_TEXTURES; ++i) { // Skip TEXTURE_NONE
        m_filteredTextures.push_back(static_cast<texture_id_t>(i));
    }
}

void AssetInspector::Render(asset_manager_t *assetManager, bool asset_inspector_stats)
{
    if(!m_isOpen) return;

    ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_FirstUseEver);

    if(ImGui::Begin("Asset Inspector", &asset_inspector_stats)) {
        RenderMenuBar();

        // Main layout with splitter
        ImGui::Columns(2, "InspectorLayout", true);

        // Left panel - Asset list
        if(m_showAssetList) {
            RenderAssetList(assetManager);
        }

        ImGui::NextColumn();

        // Right panel - Preview and info
        if(m_showTexturePreview) {
            RenderTexturePreview(assetManager);
        }

        if(m_showAssetInfo) {
            RenderAssetInfo(assetManager);
        }

        if(m_showTools) {
            RenderTools(assetManager);
        }

        ImGui::Columns(1);
    }
    ImGui::End();

    // Separate windows
    if(m_showComparison) {
        RenderComparisonWindow(assetManager);
    }
}

void AssetInspector::RenderMenuBar()
{
    if(ImGui::BeginMenuBar()) {
        if(ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Asset List", nullptr, &m_showAssetList);
            ImGui::MenuItem("Texture Preview", nullptr, &m_showTexturePreview);
            ImGui::MenuItem("Asset Info", nullptr, &m_showAssetInfo);
            ImGui::MenuItem("Tools", nullptr, &m_showTools);
            ImGui::EndMenu();
        }

        if(ImGui::BeginMenu("Tools")) {
            ImGui::MenuItem("Memory Statistics", nullptr, &m_showMemoryStats);
            ImGui::MenuItem("Asset Validation", nullptr, &m_showValidation);
            ImGui::MenuItem("Texture Comparison", nullptr, &m_showComparison);
            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }
}

void AssetInspector::RenderAssetList(asset_manager_t *assetManager)
{
    ImGui::Text("Assets (%zu)", m_filteredTextures.size());

    // Search bar
    if(ImGui::InputText("Search", m_searchBuffer, sizeof(m_searchBuffer))) {
        FilterTextures(assetManager);
    }

    ImGui::Separator();

    // Asset list
    if(ImGui::BeginChild("AssetList", ImVec2(0, 300))) {
        for(auto index : m_filteredTextures) {
            texture_asset_t *asset = GetTextureAsset(assetManager, index);
            if(!asset) continue;

            bool isSelected = (m_selectedTexture == index);

            // Get display name from filename or enum
            std::string displayName = GetTextureDisplayName(index, asset);

            if(ImGui::Selectable(displayName.c_str(), isSelected)) {
                m_selectedTexture = index;
                ResetViewState();
            }

            // Show loading status
            if(asset->texture == nullptr) {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(1, 0, 0, 1), "[Not Loaded]");
            } else if(asset->texture == nullptr) {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(1, 1, 0, 1), "[GPU Only]");
            }
        }
    }
    ImGui::EndChild();

    // Asset operations
    if(ImGui::Button("Reload Selected") && m_selectedTexture != TEXTURE_NONE) {
        // TODO: Implement reload functionality
        // ReloadTexture(assetManager, m_selectedTexture);
    }

    ImGui::SameLine();
    if(ImGui::Button("Reload All")) {
        // TODO: Implement reload all functionality
        // ReloadAllTextures(assetManager);
    }
}

void AssetInspector::RenderTexturePreview(asset_manager_t *assetManager)
{
    ImGui::Text("Texture Preview");

    texture_asset_t *selectedAsset = GetTextureAsset(assetManager, m_selectedTexture);
    if(!selectedAsset || !selectedAsset->texture) {
        ImGui::Text("No texture selected or texture not loaded");
        return;
    }

    // Preview controls
    RenderPreviewControls();

    ImGui::Separator();

    // Get texture dimensions
    int texWidth, texHeight;
    // SDL_QueryTexture(selectedAsset->texture, nullptr, nullptr, &texWidth, &texHeight);
    texHeight = selectedAsset->texture->h;
    texWidth = selectedAsset->texture->w;

    // Calculate display size based on view mode
    ImVec2 displaySize = CalculateDisplaySize(texWidth, texHeight);

    // Preview area
    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    canvasSize.y = std::min(canvasSize.y, 400.0f); // Limit height

    ImDrawList *drawList = ImGui::GetWindowDrawList();

    // Draw checkerboard background for transparency
    DrawCheckerboardBackground(drawList, canvasPos, canvasSize);

    // Calculate texture position (centered with pan offset)
    ImVec2 texturePos;
    texturePos.x = canvasPos.x + (canvasSize.x - displaySize.x) * 0.5f + m_panOffset.x;
    texturePos.y = canvasPos.y + (canvasSize.y - displaySize.y) * 0.5f + m_panOffset.y;

    // Draw texture with channel filtering
    ImVec4 tintColor = GetChannelTint();
    drawList->AddImage(
        selectedAsset->texture,
        texturePos,
        ImVec2(texturePos.x + displaySize.x, texturePos.y + displaySize.y),
        ImVec2(0, 0),
        ImVec2(1, 1),
        ImGui::ColorConvertFloat4ToU32(tintColor));

    // Draw grid overlay
    if(m_showGrid) {
        DrawGridOverlay(drawList, texturePos, displaySize, texWidth, texHeight);
    }

    // Handle mouse interaction
    HandlePreviewInteraction(canvasPos, canvasSize, texturePos, displaySize, texWidth, texHeight);

    // Invisible button for input handling
    ImGui::SetCursorScreenPos(canvasPos);
    ImGui::InvisibleButton("TexturePreview", canvasSize);

    // Show pixel information
    if(m_showPixelInfo && m_mousePixelPos.x >= 0) {
        ImGui::Text(
            "Pixel: (%.0f, %.0f) RGBA: (%.3f, %.3f, %.3f, %.3f)",
            m_mousePixelPos.x,
            m_mousePixelPos.y,
            m_mousePixelColor.x,
            m_mousePixelColor.y,
            m_mousePixelColor.z,
            m_mousePixelColor.w);
    }
}

void AssetInspector::RenderPreviewControls()
{
    // View mode
    const char *viewModeNames[] = { "Fit Window", "Actual Size", "Custom Zoom" };
    int currentViewMode = static_cast<int>(m_viewMode);
    if(ImGui::Combo("View Mode", &currentViewMode, viewModeNames, 3)) {
        m_viewMode = static_cast<ViewMode>(currentViewMode);
    }

    // Custom zoom
    if(m_viewMode == VIEW_CUSTOM_ZOOM) {
        ImGui::SliderFloat("Zoom", &m_customZoom, MIN_ZOOM, MAX_ZOOM, "%.1fx");
    }

    // Channel mode
    const char *channelNames[] = { "RGB", "Red", "Green", "Blue", "Alpha", "Grayscale" };
    int currentChannel = static_cast<int>(m_channelMode);
    if(ImGui::Combo("Channels", &currentChannel, channelNames, 6)) {
        m_channelMode = static_cast<ChannelMode>(currentChannel);
    }

    // Display options
    ImGui::Checkbox("Show Grid", &m_showGrid);
    ImGui::SameLine();
    ImGui::Checkbox("Pixel Info", &m_showPixelInfo);

    // Reset view
    if(ImGui::Button("Reset View")) {
        ResetViewState();
    }
}

void AssetInspector::RenderAssetInfo(asset_manager_t *assetManager)
{
    ImGui::Text("Asset Information");
    ImGui::Separator();

    texture_asset_t *selectedAsset = GetTextureAsset(assetManager, m_selectedTexture);
    if(!selectedAsset) {
        ImGui::Text("No asset selected");
        return;
    }

    ImGui::Text("ID: %d", static_cast<int>(m_selectedTexture));
    ImGui::Text("Filename: %s", selectedAsset->filename ? selectedAsset->filename : "N/A");

    if(selectedAsset->texture) {
        int width, height;
        SDL_PixelFormat format;
        width = selectedAsset->texture->h;
        height = selectedAsset->texture->w;
        format = selectedAsset->texture->format;

        ImGui::Text("Dimensions: %d x %d", width, height);
        ImGui::Text("Format: %s", SDL_GetPixelFormatName(format));
        // ImGui::Text(
        //     "Access: %s",
        //     access == SDL_TEXTUREACCESS_STATIC      ? "Static"
        //     : access == SDL_TEXTUREACCESS_STREAMING ? "Streaming"
        //                                             : "Target");

        // Estimate memory usage
        int bpp = 4; // Assume 32-bit for estimation
        size_t memoryUsage = width * height * bpp;
        ImGui::Text("Est. Memory: %.2f KB", memoryUsage / 1024.0f);
    } else {
        ImGui::Text("Texture: Not loaded");
    }

    if(selectedAsset->texture) {
        ImGui::Text("Texture: Available (%d x %d)", selectedAsset->texture->w, selectedAsset->texture->h);
    } else {
        ImGui::Text("Texture: Not available");
    }
}

void AssetInspector::RenderTools(asset_manager_t *assetManager)
{
    if(ImGui::CollapsingHeader("Tools")) {

        if(m_showMemoryStats) {
            RenderMemoryStats(assetManager);
        }

        if(m_showValidation) {
            RenderValidation(assetManager);
        }
    }
}

void AssetInspector::RenderMemoryStats(asset_manager_t *assetManager)
{
    ImGui::Text("Memory Statistics");
    ImGui::Separator();

    size_t totalMemory = 0;
    int loadedTextures = 0;

    for(int i = 1; i < TEXTURE_COUNT; ++i) {
        texture_asset_t *asset = GetTextureAsset(assetManager, static_cast<texture_id_t>(i));
        if(asset && asset->texture) {
            int width, height;
            width = asset->texture->h;
            height = asset->texture->w;
            totalMemory += width * height * 4; // Assume 32-bit
            loadedTextures++;
        }
    }

    ImGui::Text("Loaded Textures: %d / %d", loadedTextures, TEXTURE_COUNT - 1);
    ImGui::Text("Est. GPU Memory: %.2f MB", totalMemory / (1024.0f * 1024.0f));
    ImGui::Text(
        "Avg. Texture Size: %.2f KB", loadedTextures > 0 ? ((float)totalMemory / loadedTextures) / 1024.0f : 0.0f);
}

void AssetInspector::RenderValidation(asset_manager_t *assetManager)
{
    ImGui::Text("Asset Validation");
    ImGui::Separator();

    int missingTextures = 0;
    int nonPowerOfTwo = 0;

    for(int i = 1; i < TEXTURE_COUNT; ++i) {
        texture_asset_t *asset = GetTextureAsset(assetManager, static_cast<texture_id_t>(i));
        if(!asset || !asset->texture) {
            missingTextures++;
            continue;
        }

        int width, height;
        width = asset->texture->h;
        height = asset->texture->w;

        // Check power of 2
        if(!IsPowerOfTwo(width) || !IsPowerOfTwo(height)) {
            nonPowerOfTwo++;
        }
    }

    if(missingTextures > 0) {
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "Missing Textures: %d", missingTextures);
    } else {
        ImGui::TextColored(ImVec4(0, 1, 0, 1), "All textures loaded");
    }

    if(nonPowerOfTwo > 0) {
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "Non-Power-of-2: %d", nonPowerOfTwo);
    }
}

void AssetInspector::RenderComparisonWindow(asset_manager_t *assetManager)
{
    ImGui::SetNextWindowSize(ImVec2(600, 400), ImGuiCond_FirstUseEver);

    if(ImGui::Begin("Texture Comparison", &m_showComparison)) {
        // Texture selection
        RenderTextureCombo("Texture A", m_compareTextureA);
        RenderTextureCombo("Texture B", m_compareTextureB);

        ImGui::Separator();

        // Side-by-side comparison
        texture_asset_t *assetA = GetTextureAsset(assetManager, m_compareTextureA);
        texture_asset_t *assetB = GetTextureAsset(assetManager, m_compareTextureB);

        ImGui::Columns(2);

        if(assetA && assetA->texture) {
            ImGui::Text("Texture A");
            int widthA, heightA;
            widthA = assetA->texture->h;
            heightA = assetA->texture->w;
            ImVec2 sizeA = ImVec2(200, 200 * (float)heightA / widthA);
            ImGui::Image(assetA->texture, sizeA);
            ImGui::Text("Size: %d x %d", widthA, heightA);
        }

        ImGui::NextColumn();

        if(assetB && assetB->texture) {
            ImGui::Text("Texture B");
            int widthB, heightB;
            widthB = assetA->texture->h;
            heightB = assetA->texture->w;
            ImVec2 sizeB = ImVec2(200, 200 * (float)heightB / widthB);
            ImGui::Image(assetB->texture, sizeB);
            ImGui::Text("Size: %d x %d", widthB, heightB);
        }

        ImGui::Columns(1);
    }
    ImGui::End();
}

// Helper functions
texture_asset_t *AssetInspector::GetTextureAsset(asset_manager_t *assetManager, int id)
{
    if(!assetManager || id > MAX_TEXTURES) {
        return nullptr;
    }

    return assetManager->texture_asset[id];
}

std::string AssetInspector::GetTextureDisplayName(int id, texture_asset_t *asset)
{
    // Convert enum to readable name (you might want to maintain a lookup table)
    std::string name = "TEXTURE_" + std::to_string(static_cast<int>(id));

    if(asset && asset->filename) {
        // Extract filename without path
        const char *filename = strrchr(asset->filename, '/');
        if(!filename) filename = strrchr(asset->filename, '\\');
        if(filename)
            filename++;
        else
            filename = asset->filename;

        name = std::string(filename);
    }

    return name;
}

void AssetInspector::FilterTextures(asset_manager_t *assetManager)
{
    m_filteredTextures.clear();

    std::string searchLower = m_searchBuffer;
    std::transform(searchLower.begin(), searchLower.end(), searchLower.begin(), ::tolower);

    for(uint32_t i = 0; i < assetManager->texture_count; i++) {
        texture_asset_t *asset = GetTextureAsset(assetManager, i);
        std::string displayName = GetTextureDisplayName(i, asset);
        std::transform(displayName.begin(), displayName.end(), displayName.begin(), ::tolower);
        if(searchLower.empty() || displayName.find(searchLower) != std::string::npos) {
            m_filteredTextures.push_back(i);
        }
    }

    // for(int i = 1; i < TEXTURE_COUNT; ++i) {
    //     texture_id_t id = static_cast<texture_id_t>(i);
    //     texture_asset_t *asset = GetTextureAsset(assetManager, id);
    //
    //     std::string displayName = GetTextureDisplayName(id, asset);
    //     std::transform(displayName.begin(), displayName.end(), displayName.begin(), ::tolower);
    //
    //     if(searchLower.empty() || displayName.find(searchLower) != std::string::npos) {
    //         m_filteredTextures.push_back(id);
    //     }
    // }
}

ImVec2 AssetInspector::CalculateDisplaySize(int texWidth, int texHeight)
{
    ImVec2 availSize = ImGui::GetContentRegionAvail();
    availSize.y = std::min(availSize.y, 400.0f);

    switch(m_viewMode) {
    case VIEW_FIT_WINDOW: {
        float scaleX = availSize.x / texWidth;
        float scaleY = availSize.y / texHeight;
        float scale = std::min(scaleX, scaleY);
        return ImVec2(texWidth * scale, texHeight * scale);
    }
    case VIEW_ACTUAL_SIZE: return ImVec2(texWidth, texHeight);
    case VIEW_CUSTOM_ZOOM: return ImVec2(texWidth * m_customZoom, texHeight * m_customZoom);
    }
    return ImVec2(texWidth, texHeight);
}

ImVec4 AssetInspector::GetChannelTint()
{
    switch(m_channelMode) {
    case CHANNEL_RGB: return ImVec4(1, 1, 1, 1);
    case CHANNEL_RED: return ImVec4(1, 0, 0, 1);
    case CHANNEL_GREEN: return ImVec4(0, 1, 0, 1);
    case CHANNEL_BLUE: return ImVec4(0, 0, 1, 1);
    case CHANNEL_ALPHA: return ImVec4(1, 1, 1, 1); // Special handling needed
    case CHANNEL_GRAYSCALE: return ImVec4(0.299f, 0.587f, 0.114f, 1);
    }
    return ImVec4(1, 1, 1, 1);
}

void AssetInspector::DrawCheckerboardBackground(ImDrawList *drawList, ImVec2 pos, ImVec2 size)
{
    const ImU32 col1 = IM_COL32(128, 128, 128, 255);
    const ImU32 col2 = IM_COL32(96, 96, 96, 255);
    const float checkSize = 16.0f;

    for(float y = 0; y < size.y; y += checkSize) {
        for(float x = 0; x < size.x; x += checkSize) {
            int checkX = static_cast<int>(x / checkSize);
            int checkY = static_cast<int>(y / checkSize);
            ImU32 color = ((checkX + checkY) % 2) ? col1 : col2;

            drawList->AddRectFilled(
                ImVec2(pos.x + x, pos.y + y),
                ImVec2(pos.x + std::min(x + checkSize, size.x), pos.y + std::min(y + checkSize, size.y)),
                color);
        }
    }
}

void AssetInspector::DrawGridOverlay(
    ImDrawList *drawList,
    ImVec2 texturePos,
    ImVec2 displaySize,
    int texWidth,
    int texHeight)
{
    const ImU32 gridColor = IM_COL32(255, 255, 255, 64);
    float pixelSizeX = displaySize.x / texWidth;
    float pixelSizeY = displaySize.y / texHeight;

    // Only draw grid if pixels are large enough
    if(pixelSizeX > 4.0f && pixelSizeY > 4.0f) {
        // Vertical lines
        for(int x = 0; x <= texWidth; ++x) {
            float posX = texturePos.x + x * pixelSizeX;
            drawList->AddLine(ImVec2(posX, texturePos.y), ImVec2(posX, texturePos.y + displaySize.y), gridColor);
        }

        // Horizontal lines
        for(int y = 0; y <= texHeight; ++y) {
            float posY = texturePos.y + y * pixelSizeY;
            drawList->AddLine(ImVec2(texturePos.x, posY), ImVec2(texturePos.x + displaySize.x, posY), gridColor);
        }
    }
}

void AssetInspector::HandlePreviewInteraction(
    ImVec2 canvasPos,
    ImVec2 canvasSize,
    ImVec2 texturePos,
    ImVec2 displaySize,
    int texWidth,
    int texHeight)
{
    // FIXME: placeholder for warning
    if(!canvasPos.x || canvasSize.y) {
    }

    ImGuiIO &io = ImGui::GetIO();

    // Pan with middle mouse button
    if(ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle)) {
        m_panOffset.x += io.MouseDelta.x;
        m_panOffset.y += io.MouseDelta.y;
    }

    // Zoom with mouse wheel
    if(ImGui::IsItemHovered() && io.MouseWheel != 0.0f) {
        if(m_viewMode == VIEW_CUSTOM_ZOOM) {
            float zoomFactor = 1.0f + io.MouseWheel * 0.1f;
            m_customZoom = std::clamp(m_customZoom * zoomFactor, MIN_ZOOM, MAX_ZOOM);
        }
    }

    // Pixel inspection
    if(ImGui::IsItemHovered() && m_showPixelInfo) {
        ImVec2 mousePos = ImGui::GetMousePos();
        ImVec2 relativePos;
        relativePos.x = (mousePos.x - texturePos.x) / displaySize.x * texWidth;
        relativePos.y = (mousePos.y - texturePos.y) / displaySize.y * texHeight;

        if(relativePos.x >= 0 && relativePos.x < texWidth && relativePos.y >= 0 && relativePos.y < texHeight) {
            m_mousePixelPos = relativePos;
            // TODO: Sample pixel color from texture/surface
            // This would require accessing the pixel data
            m_mousePixelColor = ImVec4(1, 1, 1, 1); // Placeholder
        } else {
            m_mousePixelPos = ImVec2(-1, -1);
        }
    }
}

void AssetInspector::RenderTextureCombo(const char *label, int selectedTexture)
{
    const char *previewText =
        selectedTexture == TEXTURE_NONE ? "None" : GetTextureDisplayName(selectedTexture, nullptr).c_str();

    if(ImGui::BeginCombo(label, previewText)) {
        for(int i = 0; i < MAX_TEXTURES; ++i) {
            texture_id_t id = static_cast<texture_id_t>(i);
            std::string name = GetTextureDisplayName(id, nullptr);

            bool isSelected = (selectedTexture == id);
            if(ImGui::Selectable(name.c_str(), isSelected)) {
                selectedTexture = id;
            }
            if(isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
}

void AssetInspector::ResetViewState()
{
    m_panOffset = ImVec2(0, 0);
    m_customZoom = 1.0f;
}

bool AssetInspector::IsPowerOfTwo(int value)
{
    return value > 0 && (value & (value - 1)) == 0;
}

// Usage example:
// AssetInspector inspector;
// inspector.Render(&gameState.assetManager);
