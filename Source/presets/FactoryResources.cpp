// Zugriff auf die in die EXE eingebauten Factory-Dateien (juce_add_binary_data).
#include "presets/FactoryContent.h"

#include <BinaryData.h>

namespace ga::factory
{
const char* getResource (const char* fileName, int& size)
{
    size = 0;
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        if (juce::String (BinaryData::originalFilenames[i]) == fileName)
            return BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
    return nullptr;
}
} // namespace ga::factory
