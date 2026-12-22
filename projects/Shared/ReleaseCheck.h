#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace suiteRelease
{
inline bool parseVersion (juce::String tag, std::array<int, 3>& numbers)
{
    if (tag.startsWithChar ('v')) tag = tag.substring (1);
    auto parts = juce::StringArray::fromTokens (tag, ".", "");
    if (parts.size() != 3) return false;
    for (int i = 0; i < 3; ++i)
    {
        if (parts[i].isEmpty() || parts[i].length() > 6 || ! parts[i].containsOnly ("0123456789"))
            return false;
        numbers[(size_t) i] = parts[i].getIntValue();
    }
    return true;
}

inline bool newer (const juce::String& tag, const juce::String& installed)
{
    std::array<int, 3> a {}, b {};
    return parseVersion (tag, a) && parseVersion (installed, b) && a > b;
}

struct Release
{
    juce::String tag, version;
};

inline Release latestRelease (const juce::var& releases, const juce::String& product)
{
    // Preserve release tags and version-table keys across display name changes.
    const auto project = product == "ANG Vocal Tuner" ? juce::String ("ANG")
                       : product == "Tan Transient Shaper" ? juce::String ("Tan")
                       : product.removeCharacters (" -");
    const auto prefix = project + "-";
    Release latest { {}, "0.0.0" };
    if (auto* list = releases.getArray())
        for (const auto& item : *list)
        {
            if ((bool) item["draft"]) continue;
            const auto tag = item["tag_name"].toString();
            juce::String version;
            if (tag.startsWith (prefix))
                version = tag.substring (prefix.length());
            else
            {
                // A numeric tag identifies the archive. Only its manifest
                // tells us whether this particular binary has changed.
                std::array<int, 3> parts {};
                if (! parseVersion (tag, parts)) continue;
                for (const auto& line : juce::StringArray::fromLines (item["body"].toString()))
                {
                    auto cells = juce::StringArray::fromTokens (line, "|", "");
                    cells.trim();
                    if (cells.size() == 4 && cells[1] == project)
                    {
                        version = cells[2];
                        break;
                    }
                }
            }
            if (newer (version, latest.version)) latest = { tag, version };
        }
    return latest;
}

// Shared by open editors of this binary. The on-disk cache also covers other
// suite plugins and DAWs. No network or file work runs on the audio thread.
class Check final : private juce::Thread
{
public:
    Check() : Thread ("J-Sonic release check") {}
    ~Check() override
    {
        signalThreadShouldExit();
        {
            const juce::ScopedLock lock (mutex);
            if (stream != nullptr) stream->cancel();
        }
        waitForThreadToExit (-1);
    }

    Release poll()
    {
        const auto now = juce::Time::currentTimeMillis();
        if (now >= nextCheck && ! isThreadRunning())
        {
            nextCheck = now + 3600000;
            startThread (Priority::low);
        }
        const juce::ScopedLock lock (mutex);
        return release;
    }

private:
    void run() override
    {
        const auto cache = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                               .getChildFile ("J-Sonic/releases.json");
        const auto age = juce::Time::getCurrentTime() - cache.getLastModificationTime();
        constexpr int limit = 1024 * 1024;
        juce::var releases;
        if (age.inHours() < 24 && age.inSeconds() >= 0 && cache.getSize() < limit)
            releases = juce::JSON::parse (cache);
        if (! releases.isArray())
        {
            // Published suite releases may be marked pre-release on GitHub.
            {
                const juce::ScopedLock lock (mutex);
                stream = std::make_unique<juce::WebInputStream> (juce::URL (
                    "https://api.github.com/repos/javelinmaxx/J-SONIC-Processor-Suite/releases?per_page=30"), false);
            }
            stream->withConnectionTimeout (3500).withExtraHeaders ("User-Agent: J-Sonic-Suite\r\n");
            if (threadShouldExit() || ! stream->connect (nullptr) || stream->getStatusCode() != 200) return;
            juce::MemoryOutputStream data;
            data.writeFromInputStream (*stream, limit);
            if (threadShouldExit()) return;
            releases = juce::JSON::parse (data.toUTF8());
            if (! releases.isArray()) return;
            if (cache.getParentDirectory().createDirectory().wasOk()) cache.replaceWithText (data.toUTF8());
        }
        const auto result = latestRelease (releases, JucePlugin_Name);
        const juce::ScopedLock lock (mutex);
        release = result;
    }

    std::unique_ptr<juce::WebInputStream> stream;
    juce::CriticalSection mutex;
    Release release;
    juce::int64 nextCheck = 0;
};
}
