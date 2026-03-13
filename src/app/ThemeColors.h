#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class ThemeColors {
public:
    static constexpr juce::Colour backgroundDark() { return juce::Colour(0xFF1A1A1A); }
    static constexpr juce::Colour backgroundPanel() { return juce::Colour(0xFF2D2D2D); }
    static constexpr juce::Colour backgroundLight() { return juce::Colour(0xFF333333); }
    static constexpr juce::Colour backgroundLighter() { return juce::Colour(0xFF404040); }
    
    static constexpr juce::Colour selection() { return juce::Colour(0xFF0078D4); }
    static constexpr juce::Colour selectionTransparent() { return juce::Colour(0x400078D4); }
    
    static constexpr juce::Colour textPrimary() { return juce::Colours::white; }
    static constexpr juce::Colour textSecondary() { return juce::Colours::grey; }
    
    static constexpr juce::Colour meterGreen() { return juce::Colours::green; }
    static constexpr juce::Colour meterYellow() { return juce::Colours::yellow; }
    static constexpr juce::Colour meterRed() { return juce::Colours::red; }
    
    static constexpr juce::Colour trackDefault() { return juce::Colour(0xFF808080); }
    
    static constexpr juce::Colour chordTrackBackground() { return juce::Colour(0xFF1A2A1A); }
    static constexpr juce::Colour chordTrackEvent() { return juce::Colour(0xFF2A4A2A); }
    
    static constexpr juce::Colour vocalLaneBackground() { return juce::Colour(0xFF1A1A2E); }
    static constexpr juce::Colour vocalLaneAuto() { return juce::Colour(0xFF252540); }
    
    static constexpr juce::Colour gridLine() { return juce::Colour(0xFF444444); }
    static constexpr juce::Colour gridLineDark() { return juce::Colour(0xFF3A3A3A); }
    static constexpr juce::Colour gridLineDarker() { return juce::Colour(0xFF2A2A2A); }
    
    static constexpr juce::Colour pianoWhiteKey() { return juce::Colour(0xFF2B2B2B); }
    static constexpr juce::Colour pianoBlackKey() { return juce::Colour(0xFF1E1E1E); }
    
    static constexpr juce::Colour noteDefault() { return juce::Colour(0xFF3A5A3A); }
    static constexpr juce::Colour noteSelected() { return juce::Colour(0xFF5A7A5A); }
    static constexpr juce::Colour noteWarning() { return juce::Colours::red; }
};

class ThemeFonts {
public:
    static constexpr float fontSizeSmall() { return 10.0f; }
    static constexpr float fontSizeNormal() { return 12.0f; }
    static constexpr float fontSizeLarge() { return 14.0f; }
    static constexpr float fontSizeTitle() { return 16.0f; }
    
    static juce::Font defaultFont() { return juce::Font(fontSizeNormal()); }
    static juce::Font boldFont() { return juce::Font(fontSizeNormal(), juce::Font::bold); }
    static juce::Font smallFont() { return juce::Font(fontSizeSmall()); }
};

class ThemeDimensions {
public:
    static constexpr int trackHeaderWidth() { return 180; }
    static constexpr int trackHeightDefault() { return 64; }
    static constexpr int timeRulerHeight() { return 28; }
    static constexpr int toolbarHeight() { return 32; }
    static constexpr int globalTracksHeight() { return 60; }
    
    static constexpr int mixerStripWidth() { return 80; }
    static constexpr int masterStripWidth() { return 100; }
    
    static constexpr int buttonSize() { return 22; }
    static constexpr int sliderHeight() { return 14; }
};
