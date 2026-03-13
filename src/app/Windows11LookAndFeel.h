#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class Windows11LookAndFeel : public juce::LookAndFeel_V4
{
public:
    Windows11LookAndFeel()
    {
        setDefaultSansSerifTypefaceName("Segoe UI Variable");
        
        setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xFFFF8C00));
        setColour(juce::DocumentWindow::backgroundColourId, juce::Colour(0xFFFF8C00));
        setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFFFFFFFF));
        setColour(juce::TextEditor::textColourId, juce::Colour(0xFF000000));
        setColour(juce::TextEditor::highlightColourId, juce::Colour(0xFF0078D4));
        setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xFF0078D4));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFFFFFFFF));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xFF000000));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xFF000000));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xFFFFFFFF));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xFF000000));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xFF0078D4));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::ToggleButton::textColourId, juce::Colour(0xFF000000));
        setColour(juce::Label::textColourId, juce::Colour(0xFF000000));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xFF0078D4));
        setColour(juce::Slider::trackColourId, juce::Colour(0xFFC4C4C4));
        setColour(juce::ScrollBar::thumbColourId, juce::Colour(0xFFC4C4C4));
        setColour(juce::ScrollBar::backgroundColourId, juce::Colour(0xFFFF8C00));
        setColour(juce::TreeView::backgroundColourId, juce::Colour(0xFFFF8C00));
        setColour(juce::ListBox::backgroundColourId, juce::Colour(0xFFFFFFFF));
        setColour(juce::TabbedComponent::backgroundColourId, juce::Colour(0xFFFF8C00));
    }
    
    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool isMouseOverButton, bool isButtonDown) override
    {
        auto bounds = button.getLocalBounds().toFloat();
        
        if (isButtonDown)
        {
            g.setColour(juce::Colour(0x005a9e));
            g.fillRoundedRectangle(bounds, 4.0f);
        }
        else if (isMouseOverButton)
        {
            g.setColour(juce::Colour(0x006cba));
            g.fillRoundedRectangle(bounds, 4.0f);
        }
        else
        {
            g.setColour(backgroundColour);
            g.fillRoundedRectangle(bounds, 4.0f);
        }
    }
    
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool isMouseOverButton, bool isButtonDown) override
    {
        auto bounds = button.getLocalBounds().toFloat();
        bool isOn = button.getToggleState();
        
        if (isOn)
        {
            g.setColour(juce::Colour(0x0078d4));
            g.fillRoundedRectangle(bounds, 4.0f);
            
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font("Segoe UI Variable", 12.0f, juce::Font::bold));
            g.drawText(button.getButtonText(), bounds, juce::Justification::centred, true);
        }
        else if (isMouseOverButton)
        {
            g.setColour(juce::Colour(0xe5e5e5));
            g.fillRoundedRectangle(bounds, 4.0f);
            
            g.setColour(juce::Colour(0x1a1a1a));
            g.setFont(juce::Font("Segoe UI Variable", 12.0f, juce::Font::plain));
            g.drawText(button.getButtonText(), bounds, juce::Justification::centred, true);
        }
        else
        {
            g.setColour(juce::Colour(0xf3f3f3));
            g.fillRoundedRectangle(bounds, 4.0f);
            
            g.setColour(juce::Colour(0x1a1a1a));
            g.setFont(juce::Font("Segoe UI Variable", 12.0f, juce::Font::plain));
            g.drawText(button.getButtonText(), bounds, juce::Justification::centred, true);
        }
    }
    
    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<int>(0, 0, width, height).toFloat();
        
        g.setColour(juce::Colour(0xffffff));
        g.fillRoundedRectangle(bounds, 4.0f);
        
        g.setColour(juce::Colour(0xc4c4c4));
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
        
        juce::Path p;
        p.addTriangle(buttonX + buttonW / 2 - 4, buttonY + buttonH / 2 - 2,
                      buttonX + buttonW / 2 + 4, buttonY + buttonH / 2 - 2,
                      buttonX + buttonW / 2, buttonY + buttonH / 2 + 3);
        g.setColour(juce::Colour(0x1a1a1a));
        g.fillPath(p);
    }
    
    void drawMenuBarItem(juce::Graphics& g, int width, int height, int itemIndex,
                         const juce::String& itemText, bool isMouseOver, bool isMouseDown,
                         bool isItemHighlighted, juce::MenuBarComponent& menuBar) override
    {
        if (isItemHighlighted || isMouseOver)
        {
            g.setColour(juce::Colour(0xe5e5e5));
            g.fillRect(0, 0, width, height);
        }
        else
        {
            g.setColour(juce::Colour(0xFF9A40));
            g.fillRect(0, 0, width, height);
        }
        
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(14.0f, juce::Font::bold));
        g.drawText(itemText, 0, 0, width, height, juce::Justification::centred, true);
    }
    
    // Menu bar background - using a simple approach
    void drawMenuBarBackground(juce::Graphics& g, const juce::MenuBarComponent& menuBar, int x, int y, int w, int h, bool isMouseOverBar)
    {
        g.fillAll(juce::Colour(0xFF9A40));
    }
    
    juce::Font getMenuBarFont(juce::MenuBarComponent&, int, const juce::String&) override
    {
        return juce::Font("Segoe UI Variable", 12.0f, juce::Font::plain);
    }
    
    juce::Font getPopupMenuFont() override
    {
        return juce::Font("Segoe UI Variable", 12.0f, juce::Font::plain);
    }
    
    juce::Font getComboBoxFont(juce::ComboBox&) override
    {
        return juce::Font("Segoe UI Variable", 12.0f, juce::Font::plain);
    }
    
    juce::Font getLabelFont(juce::Label&) override
    {
        return juce::Font("Segoe UI Variable", 12.0f, juce::Font::plain);
    }
};
