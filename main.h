#pragma once

#include <windows.h>
#include <filament/Engine.h>
#include <filament/Renderer.h>
#include <filament/Scene.h>
#include <filament/View.h>
#include <filament/Camera.h>
#include <filament/SwapChain.h>
#include <filament/Viewport.h>
#include <filament/LightManager.h>
#include <utils/Entity.h>
#include <gltfio/AssetLoader.h>
#include <gltfio/FilamentAsset.h>
#include <gltfio/ResourceLoader.h>
#include <gltfio/MaterialProvider.h>

using namespace filament;
using namespace utils;

class SatellitePhotoApp
{
public:
    SatellitePhotoApp();
    ~SatellitePhotoApp();

    bool initialize(HWND hwnd, int width, int height);
    void loadGLBModel(const char* path);
    void setupLighting();
    void render();
    void cleanup();

private:
    // Filament components
    Engine* engine = nullptr;
    Renderer* renderer = nullptr;
    Scene* scene = nullptr;
    View* view = nullptr;
    Camera* camera = nullptr;
    SwapChain* swapChain = nullptr;

    // glTF loader
    gltfio::MaterialProvider* materialProvider = nullptr;
    gltfio::AssetLoader* assetLoader = nullptr;
    gltfio::ResourceLoader* resourceLoader = nullptr;
    gltfio::FilamentAsset* asset = nullptr;

    // Entities
    Entity cameraEntity;
    Entity sunLight;

    // Window dimensions
    int windowWidth = 800;
    int windowHeight = 600;

    void setupCamera();
};
