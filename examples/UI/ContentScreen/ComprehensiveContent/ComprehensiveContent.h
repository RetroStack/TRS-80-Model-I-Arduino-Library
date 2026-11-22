/*
 * ComprehensiveContent.h - Advanced ContentScreen Implementation
 *
 * Demonstrates ALL ContentScreen features:
 * - Multiple content modes and layouts
 * - Advanced user feedback systems
 * - Real-time data visualization
 * - Custom graphics and charts
 * - Dynamic progress tracking
 * - Complex state management
 * - Performance monitoring
 * - Interactive elements
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef COMPREHENSIVE_CONTENT_H
#define COMPREHENSIVE_CONTENT_H

#include <ContentScreen.h>

enum ContentMode
{
    MODE_MAIN_MENU,
    MODE_DATA_DISPLAY,
    MODE_CHART_VIEW,
    MODE_SYSTEM_INFO,
    MODE_INTERACTIVE_DEMO,
    MODE_SETTINGS,
    MODE_COUNT
};

class ComprehensiveContent : public ContentScreen
{
private:
    // State management
    ContentMode _currentMode;
    int _currentOption;
    int _maxOptions;

    // Data simulation
    float _sensorData[10];
    int _dataIndex;
    unsigned long _lastDataUpdate;

    // System monitoring
    unsigned long _startTime;
    int _frameCount;
    float _fps;

    // Interactive demo state
    int _interactiveX, _interactiveY;

    // Settings
    bool _showTimestamp;
    bool _enableSound;
    int _refreshRate;

    // Performance tracking
    unsigned long _lastPerformanceUpdate;
    int _memoryUsage;
    int _cpuLoad;

    // Mode-specific drawing methods
    void drawMainMenu();
    void drawDataDisplay();
    void drawChartView();
    void drawSystemInfo();
    void drawInteractiveDemo();
    void drawSettings();

    // Helper methods
    void updateData();
    void updateSystemMetrics();
    void executeCurrentOption();
    void switchToMode(ContentMode newMode);
    void updateModeProgress();
    void drawHeading(const __FlashStringHelper *text);            // Heading on the first line of the content area
    void beginMetricRow(int y, const __FlashStringHelper *label); // Label of a row, then cursor and color for its value
    uint16_t levelColor(float value, float warn, float critical); // Green up to warn, yellow up to critical, red above; converted for the display
    bool layoutOptions(int count, int &firstY, int &rowPitch);
    void beginOptionRow(bool selected, int y, int rowPitch, bool framed);
    void drawChart(int x, int y, int width, int height);
    void drawProgressIndicator(int x, int y, int value, int maxValue);
    void handleMainMenuSelection();
    void handleSettingsSelection();

    // Utility methods
    const __FlashStringHelper *getModeTitle(ContentMode mode);

    // Secondary content area methods (status panel below main content)
    void drawSecondaryStatus();
    void drawSecondarySystemInfo();
    void drawSecondaryDataSummary();

protected:
    // Override ContentScreen drawing hooks
    void _drawContent() override;
    void _drawSecondaryContent() override;
    uint16_t _getSecondaryContentHeight() const override;

public:
    ComprehensiveContent();

    // Override ContentScreen methods
    bool open() override;
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
    void loop() override;

    // Optimized content refresh (content area only)
    void refreshContent();
};

#endif /* COMPREHENSIVE_CONTENT_H */
