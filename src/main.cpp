/*
  DAW AI - Main Entry Point
  ========================
  A native desktop Digital Audio Workstation with integrated AI generation.
  
  Built with JUCE framework.
  License: AGPL-3.0
 */

#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>
#include "MainWindow.h"
#include "app/Windows11LookAndFeel.h"
#include "app/DawLogger.h"

class DAWAIApplication : public juce::JUCEApplication
{
public:
    DAWAIApplication() {
        std::cout << "DAWAI: Constructor called" << std::endl;
    }
    
    const juce::String getApplicationName() override       { return "DAW AI"; }
    const juce::String getApplicationVersion() override    { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override             { return true; }
    
    void initialise(const juce::String& commandLine) override
    {
        std::cout << "DAWAI: initialise() called" << std::endl;
        LOG_INFO("DAWAI: initialise() called");
        
        std::cout << "DAWAI: Setting look and feel..." << std::endl;
        static Windows11LookAndFeel win11LookAndFeel;
        juce::Desktop::getInstance().setDefaultLookAndFeel(&win11LookAndFeel);
        
        std::cout << "DAWAI: Creating MainWindow..." << std::endl;
        LOG_INFO("DAWAI: Creating MainWindow...");
        
        try {
            mainWindow = std::make_unique<MainWindow>();
            std::cout << "DAWAI: MainWindow created successfully" << std::endl;
            LOG_INFO("DAWAI: MainWindow created");
        } catch (const std::exception& e) {
            std::cout << "DAWAI: EXCEPTION creating MainWindow: " << e.what() << std::endl;
            LOG_ERROR(juce::String("DAWAI: EXCEPTION: ") + e.what());
        } catch (...) {
            std::cout << "DAWAI: UNKNOWN EXCEPTION creating MainWindow" << std::endl;
            LOG_ERROR("DAWAI: UNKNOWN EXCEPTION creating MainWindow");
        }
        
        if (mainWindow) {
            mainWindow->setVisible(true);
            std::cout << "DAWAI: APP READY" << std::endl;
            LOG_INFO("DAWAI: APP READY");
        } else {
            std::cout << "DAWAI: APP FAILED TO START" << std::endl;
            LOG_ERROR("DAWAI: APP FAILED TO START - MainWindow is null");
        }
    }
    
    void shutdown() override
    {
        LOG_INFO("DAWAI: shutdown");
        mainWindow.reset();
    }
    
    void systemRequestedQuit() override
    {
        LOG_INFO("DAWAI: quit requested");
        quit();
    }

private:
    std::unique_ptr<class MainWindow> mainWindow;
};

// Main entry point
START_JUCE_APPLICATION(DAWAIApplication)
