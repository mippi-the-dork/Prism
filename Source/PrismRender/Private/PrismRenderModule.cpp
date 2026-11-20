#include "Modules/ModuleManager.h"
#include "Interfaces/IPluginManager.h"
#include "ShaderCore.h"
#include "Misc/Paths.h"
class FPrismRenderModule : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("Prism"));
        if (Plugin.IsValid())
        {
            const FString ShaderDirectory = FPaths::Combine(Plugin->GetBaseDir(), TEXT("Shaders"));
            if (FPaths::DirectoryExists(ShaderDirectory))
            {
                AddShaderSourceDirectoryMapping(TEXT("/Plugin/Prism"), ShaderDirectory);
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("Prism shader directory is missing: %s. Prism shader operations will be unavailable."), *ShaderDirectory);
            }
        }
    }
};
IMPLEMENT_MODULE(FPrismRenderModule, PrismRender)
