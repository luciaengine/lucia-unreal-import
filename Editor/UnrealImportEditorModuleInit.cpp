// Editor-module entry: registers the "Import .uasset/.umap Assets" modal overlay,
// its Assets file context-menu item (.uasset / .umap / .pak / .utoc), and the
// Tools > Import .uasset/.umap Assets... menu entry when unreal-import loads.

#include "UnrealImportModal.h"

#include "Editor/EditorPaths.h"
#include "Editor/Registries/AssetOpenerRegistry.h"
#include "Editor/Registries/EditorMenuRegistry.h"
#include "Editor/Registries/EditorPanelRegistry.h"
#include "Editor/Registries/EditorSceneCommands.h"
#include "Logger/Logger.h"
#include "Platform/Shell.h"
#include "Types/PathUtils.h"

#include <filesystem>
#include <memory>
#include <system_error>

namespace
{

GameEngine::UnrealImportModal* g_Modal = nullptr;
GameEngine::ScopedSubscription g_ToolsMenuSub;

struct TrackedUnrealImportModal final : GameEngine::UnrealImportModal
{
    ~TrackedUnrealImportModal() override
    {
        if (g_Modal == this)
            g_Modal = nullptr;
    }
};

std::filesystem::path StagedConverterDllPath()
{
    std::error_code ec;
    const std::filesystem::path packageRoot =
        std::filesystem::path(__FILE__).parent_path().parent_path();
    const std::filesystem::path packageLocal =
        packageRoot / "Tools" / "UnrealConverter.dll";
    if (std::filesystem::exists(packageLocal, ec))
        return packageLocal;

    const std::filesystem::path packageBuildOutput =
        packageRoot / "Tools" / "UnrealConverter" / "bin" / "Release" / "net10.0" /
        "UnrealConverter.dll";
    if (std::filesystem::exists(packageBuildOutput, ec))
        return packageBuildOutput;

    const std::filesystem::path projectLocal =
        GameEngine::Editor::GetCurrentEditorProjectPaths().projectRoot / "Packages" /
        "unreal-import" / "Tools" / "UnrealConverter.dll";
    if (std::filesystem::exists(projectLocal, ec))
        return projectLocal;

    const std::filesystem::path exeStaged =
        GameEngine::Platform::GetExecutablePath().parent_path() / "Packages" /
        "unreal-import" / "Tools" / "UnrealConverter.dll";
    if (std::filesystem::exists(exeStaged, ec))
        return exeStaged;

    return packageLocal;
}

bool IsUnrealAssetExtension(const std::filesystem::path& file)
{
    const std::string ext = GameEngine::LowerCaseExtension(file);
    return ext == ".uasset" || ext == ".umap" || ext == ".pak" || ext == ".utoc" || ext == ".dna";
}

void ShowImportModal(const std::filesystem::path& source)
{
    using namespace GameEngine;
    if (!g_Modal)
    {
        Logger::Log::Error("UnrealImport: menu item invoked before the modal overlay attached; "
                           "check the editor log for the overlay consumer");
        return;
    }

    const Editor::EditorProjectPaths pp = Editor::GetCurrentEditorProjectPaths();
    std::filesystem::path assetsDir = pp.projectRoot / "assets";
    std::error_code ec;
    if (std::filesystem::exists(pp.projectRoot / "Assets", ec))
        assetsDir = pp.projectRoot / "Assets";
    g_Modal->SetProjectContext(assetsDir, pp.projectCacheRoot,
                               pp.projectRoot / "AssetDatabase.assetdb");
    g_Modal->Show(source);
}

struct UnrealImportEditorModuleRegistrar
{
    UnrealImportEditorModuleRegistrar()
    {
        using namespace GameEngine;

        Editor::EditorPanelRegistry::Get().RegisterOverlay(
            {"unrealImport.modal", []() -> std::unique_ptr<UIElement> {
                 auto modal = std::make_unique<TrackedUnrealImportModal>();
                 g_Modal = modal.get();
                 modal->SetConverterDll(StagedConverterDllPath());
                 modal->SetOnOpenScene([](const std::filesystem::path& scenePath) {
                     Editor::EditorSceneCommands::Get().OpenScene(scenePath);
                 });
                 modal->SetOnOpenHumanoid([](const std::filesystem::path& humanoidPath) {
                     (void)Editor::AssetOpenerRegistry::Get().Open(humanoidPath);
                 });
                 modal->SetOnAssetsChanged([](const std::vector<std::filesystem::path>& movedFiles) {
                     const size_t failed =
                         Editor::EditorSceneCommands::Get().RegisterImportedAssets(movedFiles);
                     if (failed > 0)
                     {
                         Logger::Log::Warning(
                             "UnrealImport: {} of {} imported file(s) failed to register; "
                             "their scene references resolve after the next scan",
                             failed, movedFiles.size());
                     }
                 });
                 return modal;
             }});

        Editor::EditorMenuRegistry::Get().RegisterAssetFileMenuItem(
            {"Import .uasset/.umap Assets...", 0, {}, IsUnrealAssetExtension, ShowImportModal});

        g_ToolsMenuSub = Editor::EditorMenuRegistry::Get().RegisterMenuItem(
            {"Tools/Import .uasset/.umap Assets...", 0, []() { ShowImportModal({}); }});
    }
};

UnrealImportEditorModuleRegistrar s_Registrar;

} // namespace
