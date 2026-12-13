/*
 * ComprehensiveContent.h - Advanced ContentScreen Implementation
 *
 * Demonstrates the main ContentScreen features:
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
    int _leftOption; // The option a step of UP or DOWN has just left
    int _maxOptions;

    // Data simulation
    float _sensorData[10];
    float _drawnData[10]; // The data the charts show, so that their lines can be drawn over
    int _dataIndex;
    unsigned long _lastDataUpdate;

    // System monitoring
    unsigned long _startTime;
    int _frameCount;
    float _fps;

    // Interactive demo state: the center of the circle, in pixels from the
    // top left corner of its frame
    int _interactiveX, _interactiveY;

    // Settings
    bool _showTimestamp;
    bool _enableSound;
    int _refreshRate;

    // Performance tracking
    unsigned long _lastPerformanceUpdate;
    int _memoryUsage;
    int _cpuLoad;
    bool _activityOn; // Whether the activity dot of the status panel is lit; it changes at every refresh

    // Whether the drawing in progress puts new values over the old ones: a
    // refresh of loop() or a step of UP or DOWN, which clear nothing and so
    // do not flicker
    bool _drawOverOld;

    // Mode-specific drawing methods
    void _drawMainMenu();
    void _drawDataDisplay();
    void _drawChartView();
    void _drawSystemInfo();
    void _drawInteractiveDemo();
    void _drawSettings();

    // Where things go in the primary content area of the display being drawn
    struct ContentLayout
    {
        int left;    // Left edge of text and graphics, a margin inside the content area
        int right;   // Right edge of text and graphics
        int heading; // Row of the heading, the first line
        int body;    // First row below the heading
        int legend;  // Row of the line above the last one
        int status;  // Row of the last line
    };

    // Helper methods
    void _updateData();
    void _updateSystemMetrics();
    void _executeCurrentOption();
    void _playClick(); // A short sound of the buzzer while Enable Sound is on
    void _switchToMode(ContentMode newMode);
    void _stepTo(int option); // UP or DOWN: select the option and draw over the old picture
    void _updateModeProgress();
    ContentLayout _getLayout();                                                // Layout of the content area on the display being drawn
    int _getGraphicsHeight(const ContentLayout &layout);                       // Rows from the body down to the legend, for a chart or a frame
    void _drawHeading(const ContentLayout &layout, const __FlashStringHelper *text); // Heading on the first line of the content area
    void _beginMetricRow(const ContentLayout &layout, int y, const __FlashStringHelper *label, int valueX); // Label of a row, then cursor and color for its value
    uint16_t _levelColor(float value, float warn, float critical);             // Green up to warn, yellow up to critical, red above; converted for the display
    bool _layoutOptions(const ContentLayout &layout, int count, int &firstY, int &rowPitch);
    void _beginOptionRow(const ContentLayout &layout, bool selected, int y, int rowPitch, bool framed);
    void _drawChart(int x, int y, int width, int height);
    void _drawChartLines(int x, int y, int width, int height, const float *data, uint16_t lineColor, uint16_t pointColor); // The lines and points of a chart of ten values
    void _drawSparkline(int x, int y, int width, int height, const float *data, uint16_t lineColor, uint16_t pointColor);  // The small chart of the status panel, scaled to the range of the values
    void _drawProgressIndicator(int x, int y, int width, int value, int maxValue);
    void _handleMainMenuSelection();
    void _handleSettingsSelection();

    // Utility methods
    const __FlashStringHelper *_getModeTitle(ContentMode mode);

    // Optimized content refresh (content area only)
    void _refreshContentAreas();

    // Secondary content area methods (status panel below main content)
    void _drawSecondaryStatus();
    void _drawSecondarySystemInfo();
    void _drawSecondaryDataSummary();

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
};

#endif /* COMPREHENSIVE_CONTENT_H */
