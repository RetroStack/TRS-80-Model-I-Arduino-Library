/*
 * ComprehensiveContent.cpp - Advanced ContentScreen Implementation
 *
 * This example demonstrates the main ContentScreen features.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "ComprehensiveContent.h"
#include <M1Shield.h>
#include <utils.h> // freeMemory()

// Menu options for each mode. The strings and the tables of them are held in
// flash (PROGMEM). The options of the main menu are written here once: they
// are the titles of the modes they lead to as well (see _getModeTitle()).
static const char OPTION_DATA[] PROGMEM = "Data Display";
static const char OPTION_CHART[] PROGMEM = "Chart View";
static const char OPTION_SYSTEM[] PROGMEM = "System Info";
static const char OPTION_INTERACTIVE[] PROGMEM = "Interactive Demo";
static const char OPTION_SETTINGS[] PROGMEM = "Settings";
static const char OPTION_ABOUT[] PROGMEM = "About";
static const char *const MAIN_MENU_OPTIONS[] PROGMEM = {
    OPTION_DATA, OPTION_CHART, OPTION_SYSTEM, OPTION_INTERACTIVE, OPTION_SETTINGS, OPTION_ABOUT};
static const int MAIN_MENU_OPTION_COUNT = sizeof(MAIN_MENU_OPTIONS) / sizeof(MAIN_MENU_OPTIONS[0]);

static const char SETTING_TIMESTAMP[] PROGMEM = "Show Timestamp";
static const char SETTING_SOUND[] PROGMEM = "Enable Sound";
static const char SETTING_REFRESH[] PROGMEM = "Refresh Rate";
static const char SETTING_BACK[] PROGMEM = "Back to Main";
static const char *const SETTINGS_OPTIONS[] PROGMEM = {
    SETTING_TIMESTAMP, SETTING_SOUND, SETTING_REFRESH, SETTING_BACK};
static const int SETTINGS_OPTION_COUNT = sizeof(SETTINGS_OPTIONS) / sizeof(SETTINGS_OPTIONS[0]);

// An entry of one of these tables as a flash string
static const __FlashStringHelper *optionText(const char *const *table, int index)
{
    return (const __FlashStringHelper *)pgm_read_ptr(&table[index]);
}

// Spaces behind a value of a field of this many characters, which cover what
// is left of a longer old value
static void padField(Adafruit_GFX &display, size_t printed, size_t width)
{
    for (; printed < width; printed++)
    {
        display.print(' ');
    }
}

// Radius of the circle of the interactive demo: 8 pixels, or 3 in a frame
// too low for the large one
static int circleRadius(int frameHeight)
{
    return (frameHeight >= 24) ? 8 : 3;
}

ComprehensiveContent::ComprehensiveContent() : ContentScreen()
{
    _currentMode = MODE_MAIN_MENU;
    _currentOption = 0;
    _leftOption = 0;
    _maxOptions = MAIN_MENU_OPTION_COUNT;
    _dataIndex = 0;
    _lastDataUpdate = 0;
    _startTime = 0;
    _frameCount = 0;
    _fps = 0.0;
    _interactiveX = 0; // Placed in the middle of its frame when the demo opens
    _interactiveY = 0;
    _showTimestamp = true;
    _enableSound = false;
    _refreshRate = 500;
    _lastPerformanceUpdate = 0;
    _memoryUsage = 0;
    _cpuLoad = 0;
    _activityOn = false;
    _drawOverOld = false;

    // Initialize sensor data with random values
    for (int i = 0; i < 10; i++)
    {
        _sensorData[i] = random(200, 800) / 10.0f;
        _drawnData[i] = _sensorData[i];
    }
}

bool ComprehensiveContent::open()
{
    // Call parent implementation first
    if (!ContentScreen::open())
    {
        return false;
    }

    _startTime = millis();

    // Set initial mode
    _switchToMode(MODE_MAIN_MENU);

    // Show welcome message. A notification is one line: 19 characters fit a
    // display 240 pixels wide.
    notifyF(F("ContentScreen demo"));

    return true;
}

void ComprehensiveContent::_drawContent()
{
    // Clear the primary content area first, unless loop() has the values of
    // a real-time mode drawn over the old ones. Inside the drawing pass the
    // library clears it on the display being drawn only.
    if (!_drawOverOld)
    {
        clearContentArea();
    }

    _frameCount++;

    switch (_currentMode)
    {
    case MODE_MAIN_MENU:
        _drawMainMenu();
        break;
    case MODE_DATA_DISPLAY:
        _drawDataDisplay();
        break;
    case MODE_CHART_VIEW:
        _drawChartView();
        break;
    case MODE_SYSTEM_INFO:
        _drawSystemInfo();
        break;
    case MODE_INTERACTIVE_DEMO:
        _drawInteractiveDemo();
        break;
    case MODE_SETTINGS:
        _drawSettings();
        break;
    default:
        break;
    }
}

void ComprehensiveContent::_drawSecondaryContent()
{
    // Clear the secondary content area first, unless loop() has its values
    // drawn over the old ones
    if (!_drawOverOld)
    {
        clearSecondaryContentArea();
    }

    // Draw different secondary content based on current mode
    switch (_currentMode)
    {
    case MODE_DATA_DISPLAY:
    case MODE_CHART_VIEW:
        _drawSecondaryDataSummary();
        break;
    case MODE_SYSTEM_INFO:
        _drawSecondarySystemInfo();
        break;
    default:
        _drawSecondaryStatus();
        break;
    }
}

uint16_t ComprehensiveContent::_getSecondaryContentHeight() const
{
    // Secondary content area height in pixels. A display lower than 240 rows
    // has none: the 50 rows would leave too little for the content itself.
    return (M1Shield.getScreenHeight() >= 240) ? 50 : 0;
}

void ComprehensiveContent::_refreshContentAreas()
{
    // Optimized refresh: both content areas are drawn again on every enabled
    // render target and pushed, without redrawing header/footer.
    // Use this for content-only updates. Use refresh() when header/footer changes.
    // Each drawing method handles its own area clearing.
    _refreshContent();
}

// The layout of the primary content area on the display being drawn. Every
// position is taken from the content area, so that the screen fits each panel
// from 128x64 to 480x320. A small display keeps narrow margins and its lines
// close together, where every row and column counts.
ComprehensiveContent::ContentLayout ComprehensiveContent::_getLayout()
{
    const bool small = isSmallDisplay();
    const int top = _getContentTop();
    const int bottom = top + _getContentHeight();
    const int margin = small ? 3 : 9;

    ContentLayout layout;
    layout.left = _getContentLeft() + margin;
    layout.right = _getContentLeft() + _getContentWidth() - margin;
    layout.heading = top + (small ? 1 : 5);
    layout.body = top + (small ? 10 : 20);
    layout.status = bottom - (small ? 8 : 10);
    layout.legend = layout.status - (small ? 9 : 12);
    return layout;
}

// The rows a chart or a frame has between the heading and the two lines at
// the bottom, with a gap of 4 rows above the first of those
int ComprehensiveContent::_getGraphicsHeight(const ContentLayout &layout)
{
    return layout.legend - 4 - layout.body;
}

// Lay a list of options out in the content area: the row of the first option
// and the distance from one to the next. Returns whether the heading above
// and the line below the list fit as well; where the rows would then be
// closer than a line of text, the list has the whole area to itself.
bool ComprehensiveContent::_layoutOptions(const ContentLayout &layout, int count, int &firstY, int &rowPitch)
{
    // Below the heading, and the rows of the list end above the last line
    firstY = layout.heading + 11;
    rowPitch = (layout.status - 2 - firstY) / count;
    if (rowPitch >= 10)
    {
        rowPitch = min(rowPitch, 18);
        return true;
    }

    rowPitch = max(8, _getContentHeight() / count);
    firstY = _getContentTop();
    return false;
}

// Start the row of an option: highlight it when it is the selected one and
// set the color of its text. A monochrome display has no gray to highlight
// with, so there the selected row is lit and its text dark. A step of UP or
// DOWN draws the row it leaves over the old picture: its band is filled with
// the background, which covers the old highlight.
void ComprehensiveContent::_beginOptionRow(const ContentLayout &layout, bool selected, int y, int rowPitch, bool framed)
{
    Adafruit_GFX &display = M1Shield.getGFX();
    bool mono = M1Shield.isMonochrome();

    if (selected || _drawOverOld)
    {
        // The band of the highlight, a little wider than the text: dark
        // gray, or lit on a monochrome display; the background where the
        // step has left the row
        const int pad = isSmallDisplay() ? 2 : 5;
        const uint16_t band = selected ? (mono ? 0xFFFF : 0x4208) : UI_COLOR_SCREEN_BG;
        display.fillRect(layout.left - pad, y - (framed ? 2 : 0), layout.right - layout.left + 2 * pad, min(14, rowPitch),
                         M1Shield.convertColor(band));
    }

    if (selected)
    {
        display.setTextColor(M1Shield.convertColor(mono ? 0x0000 : 0xFFE0)); // Yellow
    }
    else
    {
        display.setTextColor(M1Shield.convertColor(0xBDF7)); // Light gray
    }
}

void ComprehensiveContent::_drawHeading(const ContentLayout &layout, const __FlashStringHelper *text)
{
    Adafruit_GFX &display = M1Shield.getGFX();

    display.setTextSize(1);
    display.setTextColor(M1Shield.convertColor(0xFFFF)); // White
    display.setCursor(layout.left, layout.heading);
    display.print(text);
}

void ComprehensiveContent::_beginMetricRow(const ContentLayout &layout, int y, const __FlashStringHelper *label, int valueX)
{
    Adafruit_GFX &display = M1Shield.getGFX();

    display.setTextColor(M1Shield.convertColor(0x07E0)); // Green
    display.setCursor(layout.left, y);
    display.print(label);
    display.setTextColor(M1Shield.convertColor(0xFFFF), M1Shield.convertColor(UI_COLOR_SCREEN_BG)); // White, over the old value
    display.setCursor(valueX, y);
}

uint16_t ComprehensiveContent::_levelColor(float value, float warn, float critical)
{
    if (value > critical)
        return M1Shield.convertColor(0xF800); // Red
    if (value > warn)
        return M1Shield.convertColor(0xFFE0); // Yellow
    return M1Shield.convertColor(0x07E0);     // Green
}

void ComprehensiveContent::_drawMainMenu()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    ContentLayout layout = _getLayout();
    int firstY, rowPitch;
    bool framed = _layoutOptions(layout, _maxOptions, firstY, rowPitch);

    display.setTextSize(1);

    // A step of UP or DOWN draws only what it changes: the row it leaves,
    // the row it selects and the position line
    if (framed && !_drawOverOld)
    {
        _drawHeading(layout, F("Select a demonstration:"));
    }

    // Draw menu options
    for (int i = 0; i < _maxOptions; i++)
    {
        if (_drawOverOld && i != _currentOption && i != _leftOption)
        {
            continue;
        }

        int y = firstY + (i * rowPitch);

        _beginOptionRow(layout, i == _currentOption, y, rowPitch, framed);
        display.setCursor(layout.left, y);
        display.print(optionText(MAIN_MENU_OPTIONS, i));
    }

    // Show selection indicator on the last line of the content area, over
    // the old one
    if (framed)
    {
        display.setTextColor(M1Shield.convertColor(0x07E0), M1Shield.convertColor(UI_COLOR_SCREEN_BG)); // Green
        display.setCursor(layout.left, layout.status);
        display.print(F("Option "));
        display.print(_currentOption + 1);
        display.print(F(" of "));
        display.print(_maxOptions);
    }
}

void ComprehensiveContent::_drawDataDisplay()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    ContentLayout layout = _getLayout();

    const uint16_t bg = M1Shield.convertColor(UI_COLOR_SCREEN_BG);

    // Title
    _drawHeading(layout, F("Simulated data"));

    // Columns from the content area: the value behind the label "Sensor 5: ",
    // the bar behind the widest value "100.0C " up to the right edge. Where
    // fewer than 20 pixels are left for it, the bar is left out.
    const int valueX = layout.left + 10 * UI_CHAR_WIDTH;
    const int barX = valueX + 7 * UI_CHAR_WIDTH;
    const int barWidth = layout.right - barX;

    // Data grid: the rows share what is left between title and status line
    int rowPitch = constrain((layout.status - 2 - layout.body) / 5, 9, 16);
    for (int i = 0; i < 5; i++)
    {
        int y = layout.body + (i * rowPitch);
        if (y + 8 > layout.status - 2)
        {
            break; // No room for further rows above the status line
        }

        // Sensor label
        display.setTextColor(M1Shield.convertColor(0x07E0)); // Green
        display.setCursor(layout.left, y);
        display.print(F("Sensor "));
        display.print(i + 1);
        display.print(F(":"));

        // Sensor value with color coding, over the old one: with a
        // background color, in a field as wide as "100.0C"
        float value = _sensorData[i];
        uint16_t color = _levelColor(value, 50, 70);

        display.setTextColor(color, bg);
        display.setCursor(valueX, y);
        size_t printed = display.print(value, 1);
        printed += display.print(F("C"));
        padField(display, printed, 6);

        // Value bar, filled in proportion to the value out of 100, the rest
        // of it in the background color, which covers a longer old bar
        if (barWidth >= 20)
        {
            const int fill = (int)(value * (barWidth - 2) / 100.0f);
            display.drawRect(barX, y, barWidth, 8, M1Shield.convertColor(0x8410));
            display.fillRect(barX + 1, y + 1, fill, 6, color);
            display.fillRect(barX + 1 + fill, y + 1, barWidth - 2 - fill, 6, bg);
        }
    }

    // Status information
    if (_showTimestamp)
    {
        display.setTextColor(M1Shield.convertColor(0x8410), bg); // Gray
        display.setCursor(layout.left, layout.status);       // Last line of the content area
        display.print(F("Last update: "));
        display.print(millis() / 1000);
        display.print(F(" s"));
    }
}

void ComprehensiveContent::_drawChartView()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    ContentLayout layout = _getLayout();

    _drawHeading(layout, F("Data chart"));

    // Draw chart in what is left between the title and the two legend lines
    int chartHeight = _getGraphicsHeight(layout);
    if (chartHeight >= 20)
    {
        _drawChart(layout.left, layout.body, layout.right - layout.left, chartHeight);
    }

    // Chart legend on the last two lines of the content area
    display.setTextColor(M1Shield.convertColor(0x07E0)); // Green
    display.setCursor(layout.left, layout.legend);
    display.print(F("Simulated data"));

    display.setTextColor(M1Shield.convertColor(0x8410), M1Shield.convertColor(UI_COLOR_SCREEN_BG)); // Gray, over the old count
    display.setCursor(layout.left, layout.status);
    display.print(F("Points: "));
    display.print(_dataIndex);
    display.print(F("/10"));
}

void ComprehensiveContent::_drawSystemInfo()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    ContentLayout layout = _getLayout();

    _drawHeading(layout, F("System Information"));

    // Columns from the content area: the value behind the longest label
    // "CPU (sim): ", the gauge behind the widest percentage "100% " up to the
    // right edge. Where fewer than 20 pixels are left for it, the gauge is
    // left out.
    const int valueX = layout.left + 11 * UI_CHAR_WIDTH;
    const int gaugeX = valueX + 5 * UI_CHAR_WIDTH;
    const int gaugeWidth = layout.right - gaugeX;

    // The four rows share what is left between title and frame count; a row
    // that does not fit above the frame count is left out
    int rowPitch = constrain((layout.status - 2 - layout.body) / 4, 9, 15);
    int lastRowY = layout.status - 10;
    int y = layout.body;

    // Runtime
    if (y <= lastRowY)
    {
        _beginMetricRow(layout, y, F("Runtime:"), valueX);
        display.print((millis() - _startTime) / 1000);
        display.print(F(" s"));
    }
    y += rowPitch;

    // FPS, in a field as wide as "100.0"
    if (y <= lastRowY)
    {
        _beginMetricRow(layout, y, F("FPS:"), valueX);
        padField(display, display.print(_fps, 1), 5);
    }
    y += rowPitch;

    // Memory usage (measured)
    if (y <= lastRowY)
    {
        _beginMetricRow(layout, y, F("Memory:"), valueX);
        size_t printed = display.print(_memoryUsage);
        printed += display.print(F("%"));
        padField(display, printed, 4);
        if (gaugeWidth >= 20)
        {
            _drawProgressIndicator(gaugeX, y, gaugeWidth, _memoryUsage, 100);
        }
    }
    y += rowPitch;

    // CPU load (simulated)
    if (y <= lastRowY)
    {
        _beginMetricRow(layout, y, F("CPU (sim):"), valueX);
        size_t printed = display.print(_cpuLoad);
        printed += display.print(F("%"));
        padField(display, printed, 4);
        if (gaugeWidth >= 20)
        {
            _drawProgressIndicator(gaugeX, y, gaugeWidth, _cpuLoad, 100);
        }
    }

    // Frame count on the last line of the content area, over the old one
    display.setTextColor(M1Shield.convertColor(0x8410), M1Shield.convertColor(UI_COLOR_SCREEN_BG)); // Gray
    display.setCursor(layout.left, layout.status);
    display.print(F("Frames: "));
    padField(display, display.print(_frameCount), 5);
}

void ComprehensiveContent::_drawInteractiveDemo()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    ContentLayout layout = _getLayout();

    _drawHeading(layout, F("Interactive Demo"));

    // The frame takes what is left between the title and the two lines at
    // the bottom, and the circle stays inside it, on every display it is
    // drawn on: a display smaller than the one the buttons moved it on has
    // it at the edge
    int frameWidth = layout.right - layout.left;
    int frameHeight = _getGraphicsHeight(layout);
    int radius = circleRadius(frameHeight);
    if (frameHeight >= 2 * radius + 6)
    {
        // Draw interactive element
        int x = constrain(_interactiveX, radius + 2, frameWidth - radius - 3);
        int y = constrain(_interactiveY, radius + 2, frameHeight - radius - 3);
        display.fillCircle(layout.left + x, layout.body + y, radius,
                           M1Shield.convertColor(0xF81F)); // Magenta

        // Draw bounds
        display.drawRect(layout.left, layout.body, frameWidth, frameHeight,
                         M1Shield.convertColor(0x8410));
    }

    // Instructions on the last two lines of the content area
    display.setTextColor(M1Shield.convertColor(0x07E0)); // Green
    display.setCursor(layout.left, layout.legend);
    display.print(F("[^v] [<>] Move"));

    display.setTextColor(M1Shield.convertColor(0x8410)); // Gray
    display.setCursor(layout.left, layout.status);
    display.print(F("Position: "));
    display.print(_interactiveX);
    display.print(F(","));
    display.print(_interactiveY);
}

void ComprehensiveContent::_drawSettings()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    ContentLayout layout = _getLayout();

    int firstY, rowPitch;
    bool framed = _layoutOptions(layout, SETTINGS_OPTION_COUNT, firstY, rowPitch);

    display.setTextSize(1);
    if (framed && !_drawOverOld) // A step draws the two rows it changes only
    {
        _drawHeading(layout, F("Settings Configuration"));
    }

    // The values stand in a column behind the longest option "Show Timestamp ".
    // Where the widest value "1000 ms" would not fit behind it, the column
    // moves left, but never over the text of its own option.
    const int valueColumn = min(layout.left + 15 * UI_CHAR_WIDTH, layout.right - 7 * UI_CHAR_WIDTH);

    // Draw settings options
    for (int i = 0; i < SETTINGS_OPTION_COUNT; i++)
    {
        if (_drawOverOld && i != _currentOption && i != _leftOption)
        {
            continue;
        }

        int y = firstY + (i * rowPitch);
        const __FlashStringHelper *option = optionText(SETTINGS_OPTIONS, i);

        _beginOptionRow(layout, i == _currentOption, y, rowPitch, framed);
        display.setCursor(layout.left, y);
        display.print(option);

        // Show current values
        if (i < 3)
        {
            int optionEnd = layout.left + (strlen_P((PGM_P)option) + 1) * UI_CHAR_WIDTH;
            display.setCursor(max(valueColumn, optionEnd), y);
            switch (i)
            {
            case 0:
                display.print(_showTimestamp ? F("ON") : F("OFF"));
                break;
            case 1:
                display.print(_enableSound ? F("ON") : F("OFF"));
                break;
            case 2:
                display.print(_refreshRate);
                display.print(F(" ms"));
                break;
            }
        }
    }
}

Screen *ComprehensiveContent::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // MENU leads back, as on the library's screens: to the main menu from
    // every other mode, and nowhere from the main menu itself
    if (action & BUTTON_MENU)
    {
        if (_currentMode != MODE_MAIN_MENU)
        {
            _switchToMode(MODE_MAIN_MENU);
        }
        return nullptr;
    }

    if (_currentMode == MODE_INTERACTIVE_DEMO)
    {
        // Handle interactive demo movement: five pixels a press, and the
        // circle stays inside the frame _drawInteractiveDemo() draws
        ContentLayout layout = _getLayout();
        int frameWidth = layout.right - layout.left;
        int frameHeight = _getGraphicsHeight(layout);
        int radius = circleRadius(frameHeight);

        if (action & BUTTON_UP)
        {
            _interactiveY = max(radius + 2, _interactiveY - 5);
            _refreshContentAreas();
            return nullptr;
        }
        if (action & BUTTON_DOWN)
        {
            _interactiveY = min(frameHeight - radius - 3, _interactiveY + 5);
            _refreshContentAreas();
            return nullptr;
        }
        if (action & BUTTON_LEFT)
        {
            _interactiveX = max(radius + 2, _interactiveX - 5);
            _refreshContentAreas();
            return nullptr;
        }
        if (action & BUTTON_RIGHT)
        {
            _interactiveX = min(frameWidth - radius - 3, _interactiveX + 5);
            _refreshContentAreas();
            return nullptr;
        }
    }
    else
    {
        // Handle menu navigation. In a list the selection moves, UP to the
        // option before (the count added to avoid a negative) and DOWN to the
        // next, and the buzzer clicks first, so that the sound comes with the
        // press.
        if (action & (BUTTON_UP | BUTTON_DOWN))
        {
            if (_maxOptions > 1)
            {
                _playClick();
            }
            const int step = (action & BUTTON_UP) ? _maxOptions - 1 : 1;
            _stepTo((_currentOption + step) % _maxOptions);
            return nullptr;
        }

        // SELECT, RIGHT and the joystick press activate the selected option,
        // as in the library's menus
        if (action & (BUTTON_SELECT | BUTTON_RIGHT | BUTTON_JOYSTICK))
        {
            _executeCurrentOption();
            return nullptr;
        }

        if (action & BUTTON_LEFT)
        {
            if (_currentMode != MODE_MAIN_MENU)
            {
                _switchToMode(MODE_MAIN_MENU);
                return nullptr;
            }
        }
    }

    return nullptr;
}

void ComprehensiveContent::_executeCurrentOption()
{
    // Only the two lists have options; the other modes have none to activate
    if (_currentMode == MODE_MAIN_MENU)
    {
        _playClick();
        _handleMainMenuSelection();
    }
    else if (_currentMode == MODE_SETTINGS)
    {
        _playClick();
        _handleSettingsSelection();
    }
}

// Click the buzzer while Enable Sound is on. buzz() switches it on, waits the
// 20 ms and switches it off again: nothing else runs in that time.
void ComprehensiveContent::_playClick()
{
    if (_enableSound)
    {
        M1Shield.buzz(20);
    }
}

void ComprehensiveContent::_handleMainMenuSelection()
{
    switch (_currentOption)
    {
    case 0:
        _switchToMode(MODE_DATA_DISPLAY);
        break;
    case 1:
        _switchToMode(MODE_CHART_VIEW);
        break;
    case 2:
        _switchToMode(MODE_SYSTEM_INFO);
        break;
    case 3:
        _switchToMode(MODE_INTERACTIVE_DEMO);
        break;
    case 4:
        _switchToMode(MODE_SETTINGS);
        break;
    case 5:
        // An alert is read at a glance; the explanation goes to Serial
        Serial.println(F("About: this sketch demonstrates the ContentScreen features: layout management, user feedback, real-time updates and interactive elements."));
        alertF(F("ContentScreen demo. More on Serial."));
        break;
    }
}

void ComprehensiveContent::_handleSettingsSelection()
{
    switch (_currentOption)
    {
    case 0:
        _showTimestamp = !_showTimestamp;
        // Demonstrate custom notification colors: green for enabled, red for disabled
        notifyF(_showTimestamp ? F("Timestamp enabled") : F("Timestamp disabled"), 3000, _showTimestamp ? 0x07E0 : 0xF800);
        _refreshContentAreas();
        break;
    case 1:
        _enableSound = !_enableSound;
        _playClick(); // Switching the sound on is heard at once; the press before was silent
        // Demonstrate custom notification colors: green for enabled, red for disabled
        notifyF(_enableSound ? F("Sound enabled") : F("Sound disabled"), 3000, _enableSound ? 0x07E0 : 0xF800);
        _refreshContentAreas();
        break;
    case 2:
        _refreshRate = (_refreshRate == 500) ? 1000 : ((_refreshRate == 1000) ? 250 : 500);
        // Demonstrate custom notification colors: cyan for updates
        notifyF(F("Refresh rate set"), 3000, 0x07FF);
        _refreshContentAreas();
        break;
    case 3:
        _switchToMode(MODE_MAIN_MENU);
        break;
    }
}

void ComprehensiveContent::_switchToMode(ContentMode newMode)
{
    _currentMode = newMode;
    _currentOption = 0;

    // The footer names the controls of the mode, in the notation of the
    // library's own hints: the key in brackets, then what it does here. A
    // small display has no footer.
    switch (newMode)
    {
    case MODE_MAIN_MENU:
    {
        _maxOptions = MAIN_MENU_OPTION_COUNT;
        const __FlashStringHelper *labels[] = {F("[^v] Move"), F("[S] Open")};
        setButtonItemsF(labels, 2);
        break;
    }
    case MODE_SETTINGS:
    {
        _maxOptions = SETTINGS_OPTION_COUNT;
        const __FlashStringHelper *labels[] = {F("[^v] Move"), F("[S] Select"), F("[M] Back")};
        setButtonItemsF(labels, 3);
        break;
    }
    default:
    {
        _maxOptions = 1;
        const __FlashStringHelper *labels[] = {F("[M] Back")};
        setButtonItemsF(labels, 1);
        break;
    }
    }

    // The circle of the interactive demo starts in the middle of its frame
    if (newMode == MODE_INTERACTIVE_DEMO)
    {
        ContentLayout layout = _getLayout();
        _interactiveX = (layout.right - layout.left) / 2;
        _interactiveY = _getGraphicsHeight(layout) / 2;
    }

    setTitleF(_getModeTitle(newMode));
    _updateModeProgress();
    refresh(); // Use full refresh when changing modes to update title in header
}

// A step of UP or DOWN selects the option and draws the content areas over
// the old picture, as a refresh of loop() does: clearing them would make both
// flash at every step, and at the key repeat while a button is held. In a list
// only the row the step leaves and the row it selects are drawn again.
void ComprehensiveContent::_stepTo(int option)
{
    _leftOption = _currentOption;
    _currentOption = option;
    _updateModeProgress();

    _drawOverOld = true;
    _refreshContentAreas();
    _drawOverOld = false;
}

void ComprehensiveContent::_updateModeProgress()
{
    if (_maxOptions > 1)
    {
        int progress = (_currentOption * 100) / (_maxOptions - 1);
        setProgressValue(progress);
    }
    else
    {
        setProgressValue(50); // Default for non-menu modes
    }
}

const __FlashStringHelper *ComprehensiveContent::_getModeTitle(ContentMode mode)
{
    if (mode == MODE_MAIN_MENU)
    {
        return F("Main Menu");
    }
    if (mode >= MODE_COUNT)
    {
        return F("");
    }

    // A mode is named as the option of the main menu that leads to it
    return optionText(MAIN_MENU_OPTIONS, mode - MODE_DATA_DISPLAY);
}

void ComprehensiveContent::_updateData()
{
    // Simulate sensor data updates
    for (int i = 0; i < 10; i++)
    {
        _sensorData[i] += random(-50, 51) / 100.0f;
        _sensorData[i] = constrain(_sensorData[i], 0, 100);
    }
    _dataIndex = (_dataIndex + 1) % 10;
}

void ComprehensiveContent::_updateSystemMetrics()
{
    // The memory usage is measured: the share of the SRAM that is not free
    // between the heap and the stack. The CPU load is simulated, and the
    // screen says so.
    _memoryUsage = 100 - (int)((long)freeMemory() * 100 / (RAMEND - RAMSTART + 1));
    _cpuLoad = 20 + random(0, 60);

    // Calculate FPS
    unsigned long now = millis();
    if (now - _lastPerformanceUpdate >= 1000)
    {
        _fps = _frameCount * 1000.0f / (now - _lastPerformanceUpdate);
        _frameCount = 0;
        _lastPerformanceUpdate = now;
    }
}

void ComprehensiveContent::_drawChart(int x, int y, int width, int height)
{
    Adafruit_GFX &display = M1Shield.getGFX();

    // Over the old chart, its lines are drawn again in the background color
    // first: the chart is not cleared, and does not flicker
    if (_drawOverOld)
    {
        const uint16_t bg = M1Shield.convertColor(UI_COLOR_SCREEN_BG);
        _drawChartLines(x, y, width, height, _drawnData, bg, bg);
    }

    // Draw chart border
    display.drawRect(x, y, width, height, M1Shield.convertColor(0x8410));

    // Draw data points
    _drawChartLines(x, y, width, height, _sensorData, M1Shield.convertColor(0x07E0), M1Shield.convertColor(0xFFE0)); // Green, yellow
}

void ComprehensiveContent::_drawChartLines(int x, int y, int width, int height, const float *data, uint16_t lineColor, uint16_t pointColor)
{
    Adafruit_GFX &display = M1Shield.getGFX();

    for (int i = 0; i < 9; i++)
    {
        int x1 = x + 5 + (i * (width - 10)) / 9;
        int y1 = y + height - 5 - (int)((data[i] / 100.0f) * (height - 10));
        int x2 = x + 5 + ((i + 1) * (width - 10)) / 9;
        int y2 = y + height - 5 - (int)((data[i + 1] / 100.0f) * (height - 10));

        display.drawLine(x1, y1, x2, y2, lineColor);
        display.fillCircle(x1, y1, 2, pointColor);
    }
}

void ComprehensiveContent::_drawProgressIndicator(int x, int y, int width, int value, int maxValue)
{
    Adafruit_GFX &display = M1Shield.getGFX();

    int height = 8;

    display.drawRect(x, y, width, height, M1Shield.convertColor(0x8410));

    // In 32 bits: on a wide display 100 times the width no longer fits an int,
    // which has 16 bits on this board
    int fillWidth = (int)((long)value * (width - 2) / maxValue);
    uint16_t color = _levelColor(value, 50, 75);

    // The rest in the background color, which covers a longer old fill
    display.fillRect(x + 1, y + 1, fillWidth, height - 2, color);
    display.fillRect(x + 1 + fillWidth, y + 1, width - 2 - fillWidth, height - 2, M1Shield.convertColor(UI_COLOR_SCREEN_BG));
}

void ComprehensiveContent::loop()
{
    // Call parent ContentScreen::loop() to handle notification timeouts
    ContentScreen::loop();

    unsigned long now = millis();

    // Update data at specified refresh rate
    if (now - _lastDataUpdate >= _refreshRate)
    {
        _lastDataUpdate = now;
        _updateData();
        _updateSystemMetrics();
        _activityOn = !_activityOn; // The dot of the status panel blinks with the refresh

        // Refresh display if showing real-time content. The values are
        // drawn over their old text and the charts over their old lines, so
        // nothing is cleared and nothing flickers.
        _drawOverOld = true;
        if (_currentMode == MODE_DATA_DISPLAY ||
            _currentMode == MODE_CHART_VIEW ||
            _currentMode == MODE_SYSTEM_INFO)
        {
            _refreshContentAreas();
        }
        else
        {
            // For other modes only the status panel changes. It is drawn again
            // on every render target that has one.
            M1Shield.renderAll([this]
                               {
                                   if (_getSecondaryContentHeight() > 0)
                                   {
                                       _drawSecondaryContent();
                                       M1Shield.display();
                                   }
                               });
        }
        _drawOverOld = false;

        // The charts show this data now, on every display; and a chart drawn
        // in full before the next refresh shows it as well
        memcpy(_drawnData, _sensorData, sizeof(_drawnData));
    }
}

// =====================================================================================
// Secondary Content Area Drawing Methods
// =====================================================================================

void ComprehensiveContent::_drawSecondaryStatus()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    uint16_t x = _getSecondaryContentLeft();
    uint16_t y = _getSecondaryContentTop();

    // Title
    drawSecondaryTextF(5, 5, F("STATUS"), 0xFFFF);

    // Current mode indicator with colored background, as wide as the title
    // of the mode at text size 1. It changes with the mode only, so a
    // refresh of loop() leaves it as it is.
    if (!_drawOverOld)
    {
        const __FlashStringHelper *modeTitle = _getModeTitle(_currentMode);
        display.fillRect(x + 5, y + 18, 6 + 6 * strlen_P((PGM_P)modeTitle), 12, M1Shield.convertColor(0x07E0));
        drawSecondaryTextF(8, 20, modeTitle, 0x0000);
    }

    // Runtime progress bar
    unsigned long elapsed = millis() - _startTime;
    int seconds = (elapsed / 1000) % 60;
    int minutes = (elapsed / 60000) % 60;

    // Time display, over the old time
    const uint16_t bg = M1Shield.convertColor(UI_COLOR_SCREEN_BG);
    display.setTextColor(M1Shield.convertColor(0xFFE0), bg);
    display.setCursor(x + 75, y + 5);
    if (minutes < 10)
        display.print(F("0"));
    display.print(minutes);
    display.print(F(":"));
    if (seconds < 10)
        display.print(F("0"));
    display.print(seconds);

    // FPS indicator with visual bar
    if (_fps > 0)
    {
        drawSecondaryTextF(150, 5, F("FPS: "), 0x8410);
        display.setTextColor(M1Shield.convertColor(0x8410), bg);
        padField(display, display.print(_fps, 1), 5);

        // FPS bar (target 30 FPS) inside its frame, the rest of the inside
        // in the background color
        int fpsBarWidth = (_fps > 30) ? 40 : (_fps * 40 / 30);
        int fpsFill = constrain(fpsBarWidth - 1, 0, 38);
        uint16_t fpsColor = (_fps > 25) ? M1Shield.convertColor(0x07E0) : (_fps > 15) ? M1Shield.convertColor(0xFFE0)
                                                                                    : M1Shield.convertColor(0xF800);
        display.fillRect(x + 151, y + 19, fpsFill, 4, fpsColor);
        display.fillRect(x + 151 + fpsFill, y + 19, 38 - fpsFill, 4, bg);
        display.drawRect(x + 150, y + 18, 40, 6, M1Shield.convertColor(0x8410));
    }

    // Activity indicator: a dot that loop() switches on and off at every
    // refresh, so that it blinks at the refresh rate
    uint16_t dotColor = _activityOn ? M1Shield.convertColor(0x07E0) : M1Shield.convertColor(0x0000);
    display.fillCircle(x + 220, y + 8, 3, dotColor);
}

void ComprehensiveContent::_drawSecondarySystemInfo()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    uint16_t x = _getSecondaryContentLeft();
    uint16_t y = _getSecondaryContentTop();

    // Title
    drawSecondaryTextF(5, 5, F("SYSTEM METRICS"), 0xFFFF);

    // Memory usage gauge (circular gauge)
    int centerX = x + 40;
    int centerY = y + 30;
    int radius = 12;

    // Draw memory gauge background, its inside cleared of the old needle
    display.fillCircle(centerX, centerY, radius - 1, M1Shield.convertColor(UI_COLOR_SCREEN_BG));
    display.drawCircle(centerX, centerY, radius, M1Shield.convertColor(0x8410));

    // Fill memory gauge based on usage
    float memAngle = (_memoryUsage * 270.0f / 100.0f) - 135; // -135 to 135 degrees
    int endX = centerX + (radius - 2) * cos(memAngle * PI / 180);
    int endY = centerY + (radius - 2) * sin(memAngle * PI / 180);
    display.drawLine(centerX, centerY, endX, endY, M1Shield.convertColor(0x07E0));

    // Memory percentage in center
    display.setTextColor(M1Shield.convertColor(0xFFFF));
    display.setCursor(centerX - 6, centerY - 3);
    display.print(_memoryUsage);

    // CPU load with LED-style indicators
    int cpuX = x + 80;
    int cpuY = y + 18;

    drawSecondaryTextF(80, 18, F("CPU (sim)"), 0xFFFF);

    // LED bar for CPU (10 LEDs)
    for (int i = 0; i < 10; i++)
    {
        int ledX = cpuX + i * 8;
        int ledY = cpuY + 12;
        uint16_t ledColor;

        if (i < (_cpuLoad / 10))
        {
            // Active LED color based on level: six green, two yellow, two red
            ledColor = _levelColor(i, 5, 7);
        }
        else
        {
            ledColor = M1Shield.convertColor(0x2104); // Dark gray
        }

        // The inside only: the frame keeps its color, so it does not flicker
        display.fillRect(ledX + 1, ledY + 1, 4, 6, ledColor);
        display.drawRect(ledX, ledY, 6, 8, M1Shield.convertColor(0x8410));
    }

    // Refresh rate indicator with animated bar
    drawSecondaryTextF(180, 5, F("Refresh"), 0x8410);
    display.setTextColor(M1Shield.convertColor(0x8410), M1Shield.convertColor(UI_COLOR_SCREEN_BG));
    display.setCursor(x + 180, y + 15);
    size_t printed = display.print(_refreshRate);
    printed += display.print(F(" ms"));
    padField(display, printed, 7); // As wide as "1000 ms"

    // Animated refresh indicator
    int refreshBarX = x + 180;
    int refreshBarY = y + 28;
    int animPhase = (millis() / _refreshRate) % 4;
    for (int i = 0; i < 4; i++)
    {
        uint16_t barColor = (i == animPhase) ? M1Shield.convertColor(0x07E0) : M1Shield.convertColor(0x2104);
        display.fillRect(refreshBarX + i * 8, refreshBarY, 6, 4, barColor);
    }
}

void ComprehensiveContent::_drawSecondaryDataSummary()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    uint16_t x = _getSecondaryContentLeft();
    uint16_t y = _getSecondaryContentTop();

    // Title
    drawSecondaryTextF(5, 5, F("DATA SUMMARY"), 0xFFFF);

    // Calculate data statistics
    float sum = 0, minVal = _sensorData[0], maxVal = _sensorData[0];
    for (int i = 0; i < 10; i++)
    {
        sum += _sensorData[i];
        if (_sensorData[i] < minVal)
            minVal = _sensorData[i];
        if (_sensorData[i] > maxVal)
            maxVal = _sensorData[i];
    }
    float avg = sum / 10.0f;

    // Mini sparkline chart (10 data points in 60 pixels width)
    int chartX = x + 5;
    int chartY = y + 18;
    int chartW = 60;
    int chartH = 20;

    // Over the old sparkline, its lines are drawn again in the background
    // color first: the chart is not cleared, and does not flicker
    const uint16_t bg = M1Shield.convertColor(UI_COLOR_SCREEN_BG);
    if (_drawOverOld)
    {
        _drawSparkline(chartX, chartY, chartW, chartH, _drawnData, bg, bg);
    }

    // Chart background
    display.drawRect(chartX, chartY, chartW, chartH, M1Shield.convertColor(0x8410));

    _drawSparkline(chartX, chartY, chartW, chartH, _sensorData, M1Shield.convertColor(0x07E0), M1Shield.convertColor(0xFFE0));

    // Statistics with visual indicators, over the old values
    drawSecondaryTextF(75, 18, F("Avg: "), 0x07E0);
    display.setTextColor(M1Shield.convertColor(0x07E0), bg);
    padField(display, display.print(avg, 1), 5);

    // Min/Max range indicator
    drawSecondaryTextF(75, 28, F("Range: "), 0x8410);
    display.setTextColor(M1Shield.convertColor(0x8410), bg);
    padField(display, display.print(maxVal - minVal, 1), 5);

    // Trend arrow indicator
    bool upTrend = _sensorData[9] > _sensorData[0];
    uint16_t trendRgb = upTrend ? 0x07E0 : 0xF800; // Green up, red down
    uint16_t trendColor = M1Shield.convertColor(trendRgb);

    drawSecondaryTextF(150, 18, F("Trend"), trendRgb);

    // Draw trend arrow, where the old one is cleared
    int arrowX = x + 185;
    int arrowY = y + 23;
    display.fillRect(arrowX, arrowY - 5, 11, 11, bg);
    if (upTrend)
    {
        // Up arrow
        display.drawLine(arrowX, arrowY, arrowX + 5, arrowY - 5, trendColor);
        display.drawLine(arrowX + 5, arrowY - 5, arrowX + 10, arrowY, trendColor);
        display.drawLine(arrowX + 5, arrowY - 5, arrowX + 5, arrowY + 3, trendColor);
    }
    else
    {
        // Down arrow
        display.drawLine(arrowX, arrowY, arrowX + 5, arrowY + 5, trendColor);
        display.drawLine(arrowX + 5, arrowY + 5, arrowX + 10, arrowY, trendColor);
        display.drawLine(arrowX + 5, arrowY + 5, arrowX + 5, arrowY - 3, trendColor);
    }

    // Sample count with dots
    drawSecondaryTextF(150, 32, F("Samples: 10"), 0xFFE0);

    // Draw 10 sample dots, on the row below the text
    for (int i = 0; i < 10; i++)
    {
        int dotX = x + 151 + (i * 3);
        int dotY = y + 44;
        display.fillCircle(dotX, dotY, 1, M1Shield.convertColor(0xFFE0));
    }
}

// The small chart of the status panel: ten points over its width, scaled to
// the range of the values. Values that are all one have no range to divide
// by: they are drawn as a line along the bottom.
void ComprehensiveContent::_drawSparkline(int x, int y, int width, int height, const float *data, uint16_t lineColor, uint16_t pointColor)
{
    Adafruit_GFX &display = M1Shield.getGFX();

    float minVal = data[0], maxVal = data[0];
    for (int i = 1; i < 10; i++)
    {
        minVal = min(minVal, data[i]);
        maxVal = max(maxVal, data[i]);
    }
    float range = maxVal - minVal;
    if (range <= 0)
    {
        range = 1;
    }

    // Plot data points
    for (int i = 0; i < 9; i++)
    {
        int x1 = x + (i * width / 9);
        int y1 = y + height - ((data[i] - minVal) * height / range);
        int x2 = x + ((i + 1) * width / 9);
        int y2 = y + height - ((data[i + 1] - minVal) * height / range);

        display.drawLine(x1, y1, x2, y2, lineColor);
        display.fillCircle(x1, y1, 1, pointColor);
    }

    // Last point
    int lastY = y + height - ((data[9] - minVal) * height / range);
    display.fillCircle(x + width - 1, lastY, 1, pointColor);
}
