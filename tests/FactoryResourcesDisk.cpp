// Test-Variante: liest die Factory-Dateien direkt aus dem Projektordner statt aus der EXE.
#include "presets/FactoryContent.h"

#include <map>

namespace ga::factory
{
const char* getResource (const char* fileName, int& size)
{
    static std::map<juce::String, juce::MemoryBlock> cache;
    static juce::CriticalSection lock;
    const juce::ScopedLock sl (lock);

    auto it = cache.find (fileName);
    if (it == cache.end())
    {
        const juce::File root (GA_FACTORY_DIR);
        juce::File f = root.getChildFile ("Amps").getChildFile (fileName);
        if (! f.existsAsFile())
            f = root.getChildFile ("Cabs").getChildFile (fileName);
        juce::MemoryBlock mb;
        if (! f.loadFileAsData (mb))
        {
            size = 0;
            return nullptr;
        }
        it = cache.emplace (fileName, std::move (mb)).first;
    }
    size = (int) it->second.getSize();
    return static_cast<const char*> (it->second.getData());
}
} // namespace ga::factory
