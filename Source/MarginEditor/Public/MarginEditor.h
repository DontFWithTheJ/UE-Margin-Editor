#pragma once

#include "Modules/ModuleManager.h"

class FMarginEditor : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
private:
    TSharedPtr<class IPropertyTypeIdentifier> BrushMarginIdentifier;
};