#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../app/DawLogger.h"

class NotificationManager
{
public:
    NotificationManager();
    ~NotificationManager() = default;

    enum class NotificationType {
        Info,
        Success,
        Warning,
        Error
    };

    struct Notification {
        juce::String title;
        juce::String message;
        NotificationType type;
        juce::Time timestamp;
        bool dismissed;
    };

    void showNotification(const juce::String& title, const juce::String& message, NotificationType type);
    void dismissNotification(int index);
    void dismissAll();

    juce::Array<Notification> getActiveNotifications() const;
    int getNumNotifications() const { return notifications.size(); }

    std::function<void(const Notification&)> onNotificationAdded;
    std::function<void(int index)> onNotificationDismissed;

    static NotificationManager& getInstance();

private:
    juce::Array<Notification> notifications;
    int maxNotifications = 5;

    void cleanupOldNotifications();
};

inline NotificationManager::NotificationManager()
{
}

inline void NotificationManager::showNotification(const juce::String& title, const juce::String& message, NotificationType type)
{
    Notification notification;
    notification.title = title;
    notification.message = message;
    notification.type = type;
    notification.timestamp = juce::Time::getCurrentTime();
    notification.dismissed = false;

    notifications.insert(0, notification);

    cleanupOldNotifications();

    if (onNotificationAdded) {
        onNotificationAdded(notification);
    }

    LOG_INFO("Notification: [" + title + "] " + message);
}

inline void NotificationManager::dismissNotification(int index)
{
    if (index >= 0 && index < notifications.size()) {
        notifications.getReference(index).dismissed = true;
        notifications.remove(index);

        if (onNotificationDismissed) {
            onNotificationDismissed(index);
        }
    }
}

inline void NotificationManager::dismissAll()
{
    notifications.clear();
    if (onNotificationDismissed) {
        onNotificationDismissed(-1);
    }
}

inline juce::Array<NotificationManager::Notification> NotificationManager::getActiveNotifications() const
{
    juce::Array<Notification> active;
    for (const auto& n : notifications) {
        if (!n.dismissed) {
            active.add(n);
        }
    }
    return active;
}

inline void NotificationManager::cleanupOldNotifications()
{
    while ((int)notifications.size() > maxNotifications) {
        notifications.remove(notifications.size() - 1);
    }
}

inline NotificationManager& NotificationManager::getInstance()
{
    static NotificationManager instance;
    return instance;
}

class NotificationComponent : public juce::Component, private juce::Timer
{
public:
    NotificationComponent();
    ~NotificationComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void addNotification(const NotificationManager::Notification& notification);
    void clearNotifications();

private:
    void timerCallback() override;

    struct NotificationItem {
        juce::String title;
        juce::String message;
        NotificationManager::NotificationType type;
        juce::Time timestamp;
    };

    std::vector<NotificationItem> items;
    static constexpr float itemHeight = 60.0f;
};

inline NotificationComponent::NotificationComponent()
{
    setSize(300, 200);
    startTimer(3000);
}

inline NotificationComponent::~NotificationComponent() = default;

inline void NotificationComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.8f));

    float y = 10.0f;
    for (const auto& item : items) {
        juce::Colour color;
        switch (item.type) {
            case NotificationManager::NotificationType::Success:
                color = juce::Colours::green;
                break;
            case NotificationManager::NotificationType::Warning:
                color = juce::Colours::orange;
                break;
            case NotificationManager::NotificationType::Error:
                color = juce::Colours::red;
                break;
            default:
                color = juce::Colours::blue;
        }

        g.setColour(color);
        g.fillRect(10, y, 5, itemHeight - 10);

        g.setColour(juce::Colours::white);
        g.setFont(14.0f);
        g.drawText(item.title, 20, y + 5, 250, 20, juce::Justification::left);

        g.setColour(juce::Colours::lightgrey);
        g.setFont(12.0f);
        g.drawText(item.message, 20, y + 25, 250, 20, juce::Justification::left);

        y += itemHeight;
    }
}

inline void NotificationComponent::resized()
{
}

inline void NotificationComponent::addNotification(const NotificationManager::Notification& notification)
{
    NotificationItem item;
    item.title = notification.title;
    item.message = notification.message;
    item.type = notification.type;
    item.timestamp = notification.timestamp;

    items.insert(items.begin(), item);

    if (items.size() > 3) {
        items.pop_back();
    }

    repaint();
    setVisible(true);
    toFront(true);
}

inline void NotificationComponent::clearNotifications()
{
    items.clear();
    repaint();
    setVisible(false);
}

inline void NotificationComponent::timerCallback()
{
    if (!items.empty()) {
        items.erase(items.begin());
        repaint();

        if (items.empty()) {
            setVisible(false);
            stopTimer();
        }
    }
}
