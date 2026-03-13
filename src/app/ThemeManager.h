#pragma once

#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

class ThemeManager
{
public:
    ThemeManager();
    ~ThemeManager() = default;

    struct Theme {
        juce::Colour backgroundColour;
        juce::Colour foregroundColour;
        juce::Colour accentColour;
        juce::Colour textColour;
        juce::Colour highlightColour;
        juce::Colour errorColour;
        juce::Colour warningColour;
        juce::Colour successColour;
        
        juce::Colour trackBackground;
        juce::Colour trackAlternate;
        juce::Colour clipColour;
        juce::Colour selectionColour;
        
        juce::Colour meterGreen;
        juce::Colour meterYellow;
        juce::Colour meterRed;
        
        juce::Font defaultFont;
        
        bool useFlatDesign;
        int borderRadius;
    };

    void setCurrentTheme(const Theme& theme);
    Theme getCurrentTheme() const { return currentTheme; }

    void setThemeByName(const juce::String& name);
    juce::String getCurrentThemeName() const { return currentThemeName; }

    juce::Array<juce::String> getAvailableThemes() const;

    void loadThemeFromFile(const juce::File& file);
    void saveThemeToFile(const juce::File& file) const;

    static Theme getACEStudioTheme();
    static Theme getDefaultDarkTheme();
    static Theme getDefaultLightTheme();

    std::function<void(const Theme&)> onThemeChanged;

    static ThemeManager& getInstance();

private:
    Theme currentTheme;
    juce::String currentThemeName;
    std::map<juce::String, Theme> themes;
};

inline ThemeManager::ThemeManager()
{
    themes["Dark"] = getDefaultDarkTheme();
    themes["Light"] = getDefaultLightTheme();
    themes["ACE Studio"] = getACEStudioTheme();
    setThemeByName("ACE Studio");
}

inline void ThemeManager::setCurrentTheme(const Theme& theme)
{
    currentTheme = theme;
    if (onThemeChanged) {
        onThemeChanged(theme);
    }
}

inline void ThemeManager::setThemeByName(const juce::String& name)
{
    auto it = themes.find(name);
    if (it != themes.end()) {
        currentThemeName = name;
        setCurrentTheme(it->second);
    }
}

inline juce::Array<juce::String> ThemeManager::getAvailableThemes() const
{
    juce::Array<juce::String> result;
    for (const auto& pair : themes) {
        result.add(pair.first);
    }
    return result;
}

inline void ThemeManager::loadThemeFromFile(const juce::File& file)
{
}

inline void ThemeManager::saveThemeToFile(const juce::File& file) const
{
}

inline ThemeManager::Theme ThemeManager::getACEStudioTheme()
{
    Theme t;
    t.backgroundColour = juce::Colour(0xFF1A1A1A);
    t.foregroundColour = juce::Colour(0xFF252525);
    t.accentColour = juce::Colour(0xFF0078D4);
    t.textColour = juce::Colour(0xFFFFFFFF);
    t.highlightColour = juce::Colour(0xFF333333);
    t.errorColour = juce::Colour(0xFFFF4444);
    t.warningColour = juce::Colour(0xFFFFAA00);
    t.successColour = juce::Colour(0xFF44FF44);
    
    t.trackBackground = juce::Colour(0xFF2D2D2D);
    t.trackAlternate = juce::Colour(0xFF323232);
    t.clipColour = juce::Colour(0xFF4A9EFF);
    t.selectionColour = juce::Colour(0x600078D4);
    
    t.meterGreen = juce::Colour(0xFF00FF00);
    t.meterYellow = juce::Colour(0xFFFFFF00);
    t.meterRed = juce::Colour(0xFFFF0000);
    
    t.defaultFont = juce::Font("Segoe UI", 13.0f, juce::Font::plain);
    
    t.useFlatDesign = true;
    t.borderRadius = 3;
    
    return t;
}

inline ThemeManager::Theme ThemeManager::getDefaultDarkTheme()
{
    Theme t;
    t.backgroundColour = juce::Colour(0xFF1E1E1E);
    t.foregroundColour = juce::Colour(0xFF2D2D2D);
    t.accentColour = juce::Colour(0xFF0078D4);
    t.textColour = juce::Colour(0xFFFFFFFF);
    t.highlightColour = juce::Colour(0xFF3E3E3E);
    t.errorColour = juce::Colour(0xFFE74C3C);
    t.warningColour = juce::Colour(0xFFF39C12);
    t.successColour = juce::Colour(0xFF27AE60);
    
    t.trackBackground = juce::Colour(0xFF252525);
    t.trackAlternate = juce::Colour(0xFF2A2A2A);
    t.clipColour = juce::Colour(0xFF3498DB);
    t.selectionColour = juce::Colour(0x400078D4);
    
    t.meterGreen = juce::Colour(0xFF2ECC71);
    t.meterYellow = juce::Colour(0xFFF1C40F);
    t.meterRed = juce::Colour(0xFFE74C3C);
    
    t.defaultFont = juce::Font("Segoe UI", 14.0f, juce::Font::plain);
    
    t.useFlatDesign = true;
    t.borderRadius = 4;
    
    return t;
}

inline ThemeManager::Theme ThemeManager::getDefaultLightTheme()
{
    Theme t;
    t.backgroundColour = juce::Colour(0xFFF5F5F5);
    t.foregroundColour = juce::Colour(0xFFFFFFFF);
    t.accentColour = juce::Colour(0xFF0078D4);
    t.textColour = juce::Colour(0xFF333333);
    t.highlightColour = juce::Colour(0xFFE0E0E0);
    t.errorColour = juce::Colour(0xFFD32F2F);
    t.warningColour = juce::Colour(0xFFF57C00);
    t.successColour = juce::Colour(0xFF388E3C);
    
    t.trackBackground = juce::Colour(0xFFFFFFFF);
    t.trackAlternate = juce::Colour(0xFFF0F0F0);
    t.clipColour = juce::Colour(0xFF3498DB);
    t.selectionColour = juce::Colour(0x400078D4);
    
    t.meterGreen = juce::Colour(0xFF4CAF50);
    t.meterYellow = juce::Colour(0xFFFFC107);
    t.meterRed = juce::Colour(0xFFF44336);
    
    t.defaultFont = juce::Font("Segoe UI", 14.0f, juce::Font::plain);
    
    t.useFlatDesign = false;
    t.borderRadius = 2;
    
    return t;
}

inline ThemeManager& ThemeManager::getInstance()
{
    static ThemeManager instance;
    return instance;
}
