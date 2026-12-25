#include "UserPresets.h"

namespace bfk
{
namespace
{
juce::File gDirectoryOverride;
}

juce::File getDefaultUserPresetDirectory()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("Relyea").getChildFile ("BFK-3000").getChildFile ("Presets");
}

void setUserPresetDirectoryOverride (const juce::File& directory)
{
    gDirectoryOverride = directory;
}

juce::File getUserPresetDirectory()
{
    if (gDirectoryOverride != juce::File())
        return gDirectoryOverride;
    return getDefaultUserPresetDirectory();
}

std::vector<UserPresetInfo> scanUserPresets()
{
    std::vector<UserPresetInfo> presets;
    auto dir = getUserPresetDirectory();
    if (! dir.isDirectory())
        return presets;

    auto files = dir.findChildFiles (juce::File::findFiles, false, "*.bfkpreset");
    files.sort();
    for (const auto& file : files)
        presets.push_back ({ file.getFileNameWithoutExtension(), file });
    return presets;
}

bool saveUserPresetFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file, const juce::String& presetName)
{
    auto parent = file.getParentDirectory();
    if (! parent.exists() && ! parent.createDirectory())
        return false;

    auto state = apvts.copyState();
    state.setProperty ("presetName", presetName, nullptr);
    auto xml = state.createXml();
    if (xml == nullptr)
        return false;

    xml->setTagName ("BFKPreset");
    return xml->writeTo (file);
}

bool loadUserPresetFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr)
        return false;

    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.isValid())
        return false;

    if (tree.hasType ("BFKPreset"))
        tree = tree; // state was written with the preset root tag
    else if (! tree.hasType (apvts.state.getType()))
        return false;

    // APVTS replaceState expects the processor state type.
    if (tree.hasType ("BFKPreset"))
    {
        juce::ValueTree restored (apvts.state.getType());
        restored.copyPropertiesFrom (tree, nullptr);
        for (int i = 0; i < tree.getNumChildren(); ++i)
            restored.appendChild (tree.getChild (i).createCopy(), nullptr);
        tree = restored;
    }

    apvts.replaceState (tree);
    return true;
}
} // namespace bfk
