#pragma once

#include <juce_core/juce_core.h>
#include <vector>

class LyricsEngine {
public:
    struct LyricEntry {
        juce::String text;
        double startTime = 0.0;
        double duration = 0.0;
        juce::String language = "en";
        juce::String phoneme;

        LyricEntry() = default;
        LyricEntry(const juce::String& t, double start, double dur = 0.0)
            : text(t), startTime(start), duration(dur) {}
    };

    LyricsEngine();
    ~LyricsEngine() = default;

    void addEntry(const LyricEntry& entry);
    void addEntry(const juce::String& text, double startTime, double duration = 0.0);
    void removeEntry(int index);
    void updateEntry(int index, const LyricEntry& entry);

    void sortEntries();

    int getNumEntries() const { return (int)entries.size(); }
    const LyricEntry& getEntry(int index) const;
    LyricEntry& getEntry(int index);

    void clear() { entries.clear(); }

    juce::var exportToACEStepFormat() const;

    bool importLRC(const juce::File& file);
    bool importSRT(const juce::File& file);
    bool exportLRC(const juce::File& file) const;
    bool exportSRT(const juce::File& file) const;

    juce::String getTextAtTime(double timeSeconds) const;
    std::vector<LyricEntry> getEntriesInRange(double startTime, double endTime) const;

    juce::ValueTree serialize() const;
    void deserialize(const juce::ValueTree& state);

private:
    std::vector<LyricEntry> entries;
};

inline LyricsEngine::LyricsEngine() {
}

inline void LyricsEngine::addEntry(const LyricEntry& entry) {
    entries.push_back(entry);
    sortEntries();
}

inline void LyricsEngine::addEntry(const juce::String& text, double startTime, double duration) {
    LyricEntry entry;
    entry.text = text;
    entry.startTime = startTime;
    entry.duration = duration;
    addEntry(entry);
}

inline void LyricsEngine::removeEntry(int index) {
    if (index >= 0 && index < (int)entries.size()) {
        entries.erase(entries.begin() + index);
    }
}

inline void LyricsEngine::updateEntry(int index, const LyricEntry& entry) {
    if (index >= 0 && index < (int)entries.size()) {
        entries[index] = entry;
        sortEntries();
    }
}

inline void LyricsEngine::sortEntries() {
    std::sort(entries.begin(), entries.end(), 
        [](const LyricEntry& a, const LyricEntry& b) {
            return a.startTime < b.startTime;
        });
}

inline const LyricsEngine::LyricEntry& LyricsEngine::getEntry(int index) const {
    static LyricEntry empty;
    if (index >= 0 && index < (int)entries.size()) {
        return entries[index];
    }
    return empty;
}

inline LyricsEngine::LyricEntry& LyricsEngine::getEntry(int index) {
    static LyricEntry empty;
    if (index >= 0 && index < (int)entries.size()) {
        return entries[index];
    }
    return empty;
}

inline juce::var LyricsEngine::exportToACEStepFormat() const {
    juce::Array<juce::var> lyricsArray;
    
    for (const auto& entry : entries) {
        juce::DynamicObject::Ptr obj = new juce::DynamicObject();
        obj->setProperty("text", entry.text);
        obj->setProperty("start", entry.startTime);
        obj->setProperty("duration", entry.duration);
        obj->setProperty("language", entry.language);
        if (entry.phoneme.isNotEmpty()) {
            obj->setProperty("phoneme", entry.phoneme);
        }
        lyricsArray.add(juce::var(obj.get()));
    }
    
    return juce::var(lyricsArray);
}

inline bool LyricsEngine::importLRC(const juce::File& file) {
    if (!file.exists()) return false;
    
    auto lines = juce::StringArray::fromLines(file.loadFileAsString());
    entries.clear();
    
    for (auto line : lines) {
        line = line.trimStart();
        if (line.startsWith("[") && line.contains("]")) {
            int closeBracket = line.indexOfChar(1, ']');
            if (closeBracket > 0) {
                juce::String timeStr = line.substring(1, closeBracket);
                juce::String text = line.substring(closeBracket + 1).trimStart();
                
                double startTime = 0.0;
                auto timeParts = juce::StringArray::fromTokens(timeStr, ":", "");
                if (timeParts.size() == 2) {
                    int minutes = timeParts[0].getIntValue();
                    double seconds = timeParts[1].getDoubleValue();
                    startTime = minutes * 60.0 + seconds;
                } else if (timeParts.size() == 3) {
                    int minutes = timeParts[0].getIntValue();
                    int seconds = timeParts[1].getIntValue();
                    int hundredths = timeParts[2].getIntValue();
                    startTime = minutes * 60.0 + seconds + hundredths / 100.0;
                }
                
                if (text.isNotEmpty()) {
                    addEntry(text, startTime);
                }
            }
        }
    }
    
    return entries.size() > 0;
}

inline bool LyricsEngine::importSRT(const juce::File& file) {
    if (!file.exists()) return false;
    
    auto lines = juce::StringArray::fromLines(file.loadFileAsString());
    entries.clear();
    
    int i = 0;
    while (i < lines.size()) {
        while (i < lines.size() && lines[i].trimmed().isEmpty()) i++;
        if (i >= lines.size()) break;
        
        i++;
        if (i >= lines.size()) break;
        
        juce::String timeLine = lines[i].trimmed();
        int arrowPos = timeLine.indexOf(" --> ");
        if (arrowPos > 0) {
            juce::String startStr = timeLine.substring(0, arrowPos).trimmed();
            juce::String endStr = timeLine.substring(arrowPos + 5).trimmed();
            
            double startTime = 0.0;
            auto startParts = juce::StringArray::fromTokens(startStr, ",:", "");
            if (startParts.size() >= 2) {
                int hours = startParts[0].getIntValue();
                int minutes = startParts[1].getIntValue();
                int seconds = startParts[2].getIntValue();
                int millis = startParts.size() > 3 ? startParts[3].getIntValue() : 0;
                startTime = hours * 3600.0 + minutes * 60.0 + seconds + millis / 1000.0;
            }
            
            i++;
            juce::String text;
            while (i < lines.size() && lines[i].trimmed().isNotEmpty()) {
                if (text.isNotEmpty()) text += " ";
                text += lines[i].trimmed();
                i++;
            }
            
            if (text.isNotEmpty()) {
                addEntry(text, startTime);
            }
        }
    }
    
    return entries.size() > 0;
}

inline bool LyricsEngine::exportLRC(const juce::File& file) const {
    juce::String output;
    
    for (const auto& entry : entries) {
        int totalSeconds = (int)entry.startTime;
        int minutes = totalSeconds / 60;
        int seconds = totalSeconds % 60;
        int hundredths = (int)((entry.startTime - totalSeconds) * 100);
        
        output += "[" + juce::String::formatted("%02d:%02d.%02d", minutes, seconds, hundredths) + "]";
        output += entry.text + "\n";
    }
    
    return file.replaceWithText(output);
}

inline bool LyricsEngine::exportSRT(const juce::File& file) const {
    juce::String output;
    
    for (int i = 0; i < (int)entries.size(); i++) {
        const auto& entry = entries[i];
        
        output += juce::String(i + 1) + "\n";
        
        auto formatTime = [](double t) -> juce::String {
            int totalSeconds = (int)t;
            int hours = totalSeconds / 3600;
            int minutes = (totalSeconds % 3600) / 60;
            int seconds = totalSeconds % 60;
            int millis = (int)((t - totalSeconds) * 1000);
            return juce::String::formatted("%02d:%02d:%02d,%03d", hours, minutes, seconds, millis);
        };
        
        output += formatTime(entry.startTime) + " --> " + formatTime(entry.startTime + entry.duration) + "\n";
        output += entry.text + "\n\n";
    }
    
    return file.replaceWithText(output);
}

inline juce::String LyricsEngine::getTextAtTime(double timeSeconds) const {
    for (const auto& entry : entries) {
        if (timeSeconds >= entry.startTime && timeSeconds < entry.startTime + entry.duration) {
            return entry.text;
        }
    }
    return {};
}

inline std::vector<LyricsEngine::LyricEntry> LyricsEngine::getEntriesInRange(double startTime, double endTime) const {
    std::vector<LyricEntry> result;
    for (const auto& entry : entries) {
        if (entry.startTime >= startTime && entry.startTime < endTime) {
            result.push_back(entry);
        }
    }
    return result;
}

inline juce::ValueTree LyricsEngine::serialize() const {
    juce::ValueTree state("LYRICS");
    
    for (const auto& entry : entries) {
        juce::ValueTree entryTree("Entry");
        entryTree.setProperty("text", entry.text, nullptr);
        entryTree.setProperty("start", entry.startTime, nullptr);
        entryTree.setProperty("duration", entry.duration, nullptr);
        entryTree.setProperty("language", entry.language, nullptr);
        if (entry.phoneme.isNotEmpty()) {
            entryTree.setProperty("phoneme", entry.phoneme, nullptr);
        }
        state.addChild(entryTree, -1, nullptr);
    }
    
    return state;
}

inline void LyricsEngine::deserialize(const juce::ValueTree& state) {
    entries.clear();
    
    if (state.getType() != juce::Identifier("LYRICS")) return;
    
    for (auto child : state) {
        LyricEntry entry;
        entry.text = child.getProperty("text", "").toString();
        entry.startTime = child.getProperty("start", 0.0);
        entry.duration = child.getProperty("duration", 0.0);
        entry.language = child.getProperty("language", "en").toString();
        entry.phoneme = child.getProperty("phoneme", "").toString();
        entries.push_back(entry);
    }
    
    sortEntries();
}
