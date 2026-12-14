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

inline juce::String latestTag (const juce::var& releases)
{
    juce::String latest = "0.0.0";
    if (auto* list = releases.getArray())
        for (const auto& item : *list)
        {
            const auto tag = item["tag_name"].toString();
            if (! (bool) item["draft"] && newer (tag, latest)) latest = tag;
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

    juce::String poll()
    {
        const auto now = juce::Time::currentTimeMillis();
        if (now >= nextCheck && ! isThreadRunning())
        {
            nextCheck = now + 3600000;
            startThread (Priority::low);
        }
        const juce::ScopedLock lock (mutex);
        return tag;
    }

private:
    void run() override
    {
        const auto cache = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                               .getChildFile ("J-Sonic/release-tag.txt");
        const auto age = juce::Time::getCurrentTime() - cache.getLastModificationTime();
        auto value = cache.getSize() < 32 ? cache.loadFileAsString().trim() : juce::String();
        std::array<int, 3> parts {};
        if (! parseVersion (value, parts) || age.inHours() >= 24 || age.inSeconds() < 0)
        {
            // Published suite releases may be marked pre-release on GitHub.
            {
                const juce::ScopedLock lock (mutex);
                stream = std::make_unique<juce::WebInputStream> (juce::URL (
                    "https://api.github.com/repos/javelinmaxx/Multi-Compressor/releases?per_page=10"), false);
            }
            stream->withConnectionTimeout (3500).withExtraHeaders ("User-Agent: J-Sonic-Suite\r\n");
            if (threadShouldExit() || ! stream->connect (nullptr) || stream->getStatusCode() != 200) return;
            juce::MemoryOutputStream data;
            data.writeFromInputStream (*stream, 512 * 1024);
            if (threadShouldExit()) return;
            const auto releases = juce::JSON::parse (data.toUTF8());
            if (! releases.isArray()) return;
            value = latestTag (releases);
            if (cache.getParentDirectory().createDirectory().wasOk()) cache.replaceWithText (value);
        }
        const juce::ScopedLock lock (mutex);
        tag = value;
    }

    std::unique_ptr<juce::WebInputStream> stream;
    juce::CriticalSection mutex;
    juce::String tag;
    juce::int64 nextCheck = 0;
};
}
