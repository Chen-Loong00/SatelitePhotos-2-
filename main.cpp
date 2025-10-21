#include "main.h"
#include <filament/IndexBuffer.h>
#include <filament/VertexBuffer.h>
#include <filament/Material.h>
#include <filament/TransformManager.h>
#include <utils/EntityManager.h>
#include <math/vec3.h>
#include <math/mat4.h>
#include <fstream>
#include <vector>
#include <string>

using namespace filament::math;

// Global app instance
SatellitePhotoApp* g_app = nullptr;

// Window procedure
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_PAINT:
        if (g_app) {
            g_app->render();
        }
        ValidateRect(hwnd, nullptr);
        return 0;

    case WM_SIZE:
        return 0;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

SatellitePhotoApp::SatellitePhotoApp()
{
}

SatellitePhotoApp::~SatellitePhotoApp()
{
    cleanup();
}

bool SatellitePhotoApp::initialize(HWND hwnd, int width, int height)
{
    windowWidth = width;
    windowHeight = height;

    // Create Filament engine with OpenGL backend
    engine = Engine::create(Engine::Backend::OPENGL);
    if (!engine) {
        MessageBoxA(nullptr, "Failed to create Filament engine", "Error", MB_OK);
        return false;
    }

    // Create renderer
    renderer = engine->createRenderer();
    if (!renderer) {
        MessageBoxA(nullptr, "Failed to create renderer", "Error", MB_OK);
        return false;
    }

    // Create swap chain from Windows HWND
    swapChain = engine->createSwapChain((void*)hwnd);
    if (!swapChain) {
        MessageBoxA(nullptr, "Failed to create swap chain", "Error", MB_OK);
        return false;
    }

    // Create scene
    scene = engine->createScene();
    if (!scene) {
        MessageBoxA(nullptr, "Failed to create scene", "Error", MB_OK);
        return false;
    }

    // Create view
    view = engine->createView();
    if (!view) {
        MessageBoxA(nullptr, "Failed to create view", "Error", MB_OK);
        return false;
    }
    view->setScene(scene);

    // Setup camera
    setupCamera();

    // Create material provider for glTF materials
    materialProvider = gltfio::createJitShaderProvider(engine);
    if (!materialProvider) {
        MessageBoxA(nullptr, "Failed to create material provider", "Error", MB_OK);
        return false;
    }

    // Create asset loader for glTF
    assetLoader = gltfio::AssetLoader::create({ engine, materialProvider });
    if (!assetLoader) {
        MessageBoxA(nullptr, "Failed to create asset loader", "Error", MB_OK);
        return false;
    }

    // Create resource loader for textures and buffers
    resourceLoader = new gltfio::ResourceLoader({ engine });
    if (!resourceLoader) {
        MessageBoxA(nullptr, "Failed to create resource loader", "Error", MB_OK);
        return false;
    }

    // Set clear options (dark blue background)
    Renderer::ClearOptions clearOptions;
    clearOptions.clearColor = { 0.1f, 0.125f, 0.25f, 1.0f };
    clearOptions.clear = true;
    clearOptions.discard = true;
    renderer->setClearOptions(clearOptions);

    return true;
}

void SatellitePhotoApp::setupCamera()
{
    // Create camera entity
    cameraEntity = EntityManager::get().create();
    camera = engine->createCamera(cameraEntity);

    // Set up perspective projection
    const double aspect = (double)windowWidth / (double)windowHeight;
    const double fov = 45.0;
    const double near = 0.1;
    const double far = 1000.0;

    camera->setProjection(fov, aspect, near, far, Camera::Fov::VERTICAL);

    // Position camera to view the satellite
    const mat4f eyeMatrix = mat4f::lookAt(
        float3(0, 2, 8),    // eye position (camera position)
        float3(0, 0, 0),    // target (look at origin)
        float3(0, 1, 0)     // up vector
    );

    camera->setModelMatrix(eyeMatrix);
    view->setCamera(camera);

    // Configure view settings
    filament::Viewport viewport(0, 0, (uint32_t)windowWidth, (uint32_t)windowHeight);
    view->setViewport(viewport);
    view->setVisibleLayers(0xff, 0xff);

    // Enable post-processing
    view->setPostProcessingEnabled(true);
}

void SatellitePhotoApp::loadGLBModel(const char* path)
{
    // Read GLB file
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::string error = "Failed to open GLB file: ";
        error += path;
        MessageBoxA(nullptr, error.c_str(), "Error", MB_OK);
        return;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(size);
    if (!file.read((char*)buffer.data(), size)) {
        MessageBoxA(nullptr, "Failed to read GLB file", "Error", MB_OK);
        return;
    }

    // Load asset
    asset = assetLoader->createAsset(buffer.data(), buffer.size());
    if (!asset) {
        MessageBoxA(nullptr, "Failed to create asset from GLB", "Error", MB_OK);
        return;
    }

    // Load resources (textures, buffers)
    resourceLoader->loadResources(asset);

    // Wait for resources to load
    while (!resourceLoader->asyncGetLoadProgress()) {
        Sleep(10);
    }

    // Release source data
    asset->releaseSourceData();

    // Add all entities from the asset to the scene
    const size_t entityCount = asset->getEntityCount();
    const Entity* entities = asset->getEntities();

    for (size_t i = 0; i < entityCount; i++) {
        scene->addEntity(entities[i]);
    }

    // Center and scale the model if needed
    auto& tcm = engine->getTransformManager();
    auto root = asset->getRoot();
    auto instance = tcm.getInstance(root);

    if (instance) {
        // Scale down if the model is too large
        mat4f transform = mat4f::scaling(float3(1.0f));
        tcm.setTransform(instance, transform);
    }
}

void SatellitePhotoApp::setupLighting()
{
    // Create directional light (sun light)
    sunLight = EntityManager::get().create();

    LightManager::Builder(LightManager::Type::DIRECTIONAL)
        .color(Color::toLinear<ACCURATE>({ 0.98f, 0.92f, 0.89f }))  // Warm white light
        .intensity(100000.0f)  // Sun intensity in lux
        .direction({ 0.6f, -1.0f, -0.8f })  // Light direction (pointing down and forward)
        .castShadows(true)
        .sunAngularRadius(1.9f)
        .build(*engine, sunLight);

    // Add light to scene
    scene->addEntity(sunLight);

    // Enable ambient occlusion and bloom for better visual quality
    view->setAmbientOcclusion(View::AmbientOcclusion::SSAO);
    view->setAntiAliasing(View::AntiAliasing::FXAA);

    // Set a simple skybox color (light blue)
    scene->setSkybox(nullptr);  // No skybox, just clear color
}

void SatellitePhotoApp::render()
{
    if (!engine || !renderer || !swapChain || !view) {
        return;
    }

    // Begin frame
    if (renderer->beginFrame(swapChain)) {
        // Render the view
        renderer->render(view);

        // End frame
        renderer->endFrame();
    }
}

void SatellitePhotoApp::cleanup()
{
    if (engine) {
        // Clean up asset
        if (asset) {
            assetLoader->destroyAsset(asset);
            asset = nullptr;
        }

        // Clean up loaders
        if (resourceLoader) {
            delete resourceLoader;
            resourceLoader = nullptr;
        }

        if (assetLoader) {
            gltfio::AssetLoader::destroy(&assetLoader);
            assetLoader = nullptr;
        }

        if (materialProvider) {
            delete materialProvider;
            materialProvider = nullptr;
        }

        // Clean up lights
        if (sunLight.isNull() == false) {
            engine->destroy(sunLight);
        }

        // Clean up camera
        if (camera) {
            engine->destroyCameraComponent(cameraEntity);
            EntityManager::get().destroy(cameraEntity);
        }

        // Clean up Filament objects
        if (view) {
            engine->destroy(view);
            view = nullptr;
        }

        if (scene) {
            engine->destroy(scene);
            scene = nullptr;
        }

        if (swapChain) {
            engine->destroy(swapChain);
            swapChain = nullptr;
        }

        if (renderer) {
            engine->destroy(renderer);
            renderer = nullptr;
        }

        // Destroy engine
        Engine::destroy(&engine);
        engine = nullptr;
    }
}

// Windows application entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    // Register window class
    const wchar_t CLASS_NAME[] = L"SatellitePhotoWindowClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);

    RegisterClassW(&wc);

    // Create window
    const int width = 1280;
    const int height = 720;

    RECT rect = { 0, 0, width, height };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Satellite Photo Viewer - Filament",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (hwnd == nullptr) {
        MessageBoxA(nullptr, "Failed to create window", "Error", MB_OK);
        return 1;
    }

    // Show window first
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Initialize application
    g_app = new SatellitePhotoApp();
    if (!g_app->initialize(hwnd, width, height)) {
        MessageBoxA(nullptr, "Failed to initialize application", "Error", MB_OK);
        delete g_app;
        return 1;
    }

    // Setup lighting first
    g_app->setupLighting();

    // Load the satellite model
    g_app->loadGLBModel("viaSat2/Satellite.glb");

    // Message loop with continuous rendering
    MSG msg = {};
    bool running = true;

    while (running) {
        // Process all pending messages
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (running) {
            // Render frame
            g_app->render();

            // Small delay to prevent 100% CPU usage
            Sleep(1);
        }
    }

    // Cleanup
    delete g_app;
    g_app = nullptr;

    return (int)msg.wParam;
}
