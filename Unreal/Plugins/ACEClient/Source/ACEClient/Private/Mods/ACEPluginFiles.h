#pragma once

#include "Containers/UnrealString.h"

namespace ACEPluginFiles
{
    // Publish a complete file in one rename. A failed replacement preserves the old file.
    bool SaveUtf8(const FString& Path, const FString& Text, bool bWriteThrough = false);
    FString CleanOldLogFiles(const FString& LogDir, const FString& PluginDir, const FString& ActiveLog);
}
