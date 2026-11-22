# Comprehensive ContentScreen Example

A complete demonstration of ALL ContentScreen features, showcasing advanced layouts, real-time data visualization, interactive elements, and complex state management.

## What This Example Does

This comprehensive ContentScreen example demonstrates:

1. **Multiple Content Modes**: Six different display modes with unique functionality
2. **Advanced Layout Management**: Dynamic header, footer, and content area updates
3. **Secondary Content Area**: Status panel below main content showing mode-specific information
4. **Real-time Data Visualization**: Live sensor data display and charting
5. **Interactive Elements**: User-controllable graphics and movement
6. **System Monitoring**: Performance metrics and resource tracking
7. **Settings Management**: Configurable options with immediate feedback
8. **Complex Navigation**: Multi-level menu hierarchies and mode switching
9. **User Feedback Systems**: Advanced alerts, confirmations, and notifications

## Available Modes

### 1. Main Menu

- **Purpose**: Central navigation hub
- **Features**: Six selectable options with visual highlighting
- **Navigation**: Up/Down to navigate, Menu to select
- **Progress**: Shows selection position (0-100%)

### 2. Data Display

- **Purpose**: Real-time sensor monitoring
- **Features**: 5 simulated sensors with color-coded values and bar graphs
- **Updates**: Automatic refresh every 250-1000ms (configurable)
- **Indicators**: Temperature readings with status colors (green/yellow/red)

### 3. Chart View

- **Purpose**: Historical data visualization
- **Features**: Line chart with 10 data points, animated updates
- **Graphics**: Connected data points with circular markers
- **Legend**: Shows current data point count and timing

### 4. System Info

- **Purpose**: Performance monitoring dashboard
- **Features**: Runtime, FPS, memory usage, CPU load
- **Metrics**: Real-time calculations with progress indicators
- **Tracking**: Frame count and performance statistics

### 5. Interactive Demo

- **Purpose**: User-controlled interactive elements
- **Features**: Moveable circle within bounded area
- **Controls**: Arrow keys move the circle, Menu exits
- **Feedback**: Real-time position display

### 6. Settings

- **Purpose**: Configuration management
- **Features**: Toggle options and value adjustments
- **Options**: Timestamp display, sound, refresh rate
- **Persistence**: Settings apply immediately to other modes

## What You'll Learn

### Advanced ContentScreen Techniques

- Multiple content mode management
- Dynamic layout switching
- **Secondary content area implementation** with mode-specific status panels
- Real-time content updates
- Interactive element handling
- State persistence across modes

### Secondary Content Area Features

This example showcases the secondary content area positioned below the main content. Its labels are written with `drawSecondaryText()` and `drawSecondaryTextF()`; values, bars and gauges use **direct graphics rendering**:

- **Status Panel**: Visual runtime indicators, mode display with colored backgrounds, FPS bars, and activity indicators (default modes)
- **System Metrics Panel**: Circular memory gauge, LED-style CPU load indicators, and animated refresh rate bars (System Info mode)
- **Data Summary Panel**: Mini sparkline charts, trend arrows, visual statistics, and sample count dots (Data Display/Chart modes)
- **Automatic Layout**: Primary content height adjusts automatically for secondary area
- **Graphics-Based**: Uses direct Adafruit_GFX calls for visual elements instead of text-based drawing

### Data Visualization

- Creating custom charts and graphs
- Color-coded status indicators
- Progress bars and meters
- Animated data updates
- Performance monitoring displays

### User Interface Design

- Multi-level navigation systems
- Context-sensitive controls
- Dynamic header/footer updates
- Visual feedback and highlighting
- Responsive layout adaptation

### Real-time Systems

- Configurable refresh rates
- Performance optimization
- Memory and resource management
- Frame rate monitoring
- Efficient display updates

## Controls by Mode

### Main Menu & Settings

- **Up/Down Buttons**: Navigate through options
- **Menu Button**: Select current option
- **Left Button**: Return to main menu (from other modes)

### Interactive Demo

- **Up/Down/Left/Right**: Move the circle
- **Menu Button**: Exit to main menu

### Data/Chart/System Views

- **Menu or Left Button**: Return to main menu
- **Automatic Updates**: Content refreshes automatically

## Expected Behavior

### Visual Elements

- **Header**: Dynamic titles and progress bars
- **Footer**: Context-sensitive control hints
- **Content**: Mode-specific displays with real-time updates
- **Colors**: Consistent color coding across all modes

### Custom Notification Colors

This example demonstrates the new custom notification background color feature:

- **Green notifications** (0x07E0): For "enabled" states (timestamp/sound on)
- **Red notifications** (0xF800): For "disabled" states (timestamp/sound off)
- **Cyan notifications** (0x07FF): For update confirmations (refresh rate changes)
- **Default yellow** (0xFFE0): For welcome messages and general notifications

Usage example:

```cpp
// Green for enabled state
notifyF(F("Feature enabled"), 3000, 0x07E0);

// Red for disabled state
notifyF(F("Feature disabled"), 3000, 0xF800);

// Cyan for updates
notifyF(F("Settings updated"), 3000, 0x07FF);
```

### Performance

- **Smooth Navigation**: Instant response to button presses
- **Real-time Updates**: Data refreshes at configurable intervals
- **Efficient Rendering**: Optimized drawing for smooth operation
- **Resource Monitoring**: Live performance metrics display

## Hardware Requirements

- **M1Shield** with display
- **Arduino Mega 2560**
- Any **supported display** (ST7789, ILI9341, ST7735, etc.)
- **Working buttons** for full navigation
- **Sufficient memory** for complex state management

## Code Architecture

### Class Structure

```cpp
class ComprehensiveContent : public ContentScreen
{
    ContentMode _currentMode;          // Current display mode
    float _sensorData[10];            // Simulated sensor data
    unsigned long _lastDataUpdate;    // Update timing
    int _frameCount;                  // Performance tracking
    // ... and many more state variables
};
```

### Key Methods

#### Mode Management

```cpp
void switchToMode(ContentMode newMode)     // Change display mode
void updateModeProgress()                  // Update progress bar
const char* getModeTitle(ContentMode)     // Get mode-specific title
```

#### Drawing Methods

```cpp
void drawMainMenu()                       // Main navigation menu
void drawDataDisplay()                    // Real-time data view
void drawChartView()                      // Data visualization
void drawSystemInfo()                     // Performance metrics
void drawInteractiveDemo()                // Interactive elements
void drawSettings()                       // Configuration options
```

#### Data Management

```cpp
void updateData()                         // Simulate sensor data
void updateSystemMetrics()                // Calculate performance
void drawChart(int x, int y, int w, int h) // Custom chart drawing
void drawProgressIndicator(...)           // Progress bars
```

## Advanced Features Demonstrated

### 1. Dynamic Layout Management

- Headers and footers change based on current mode
- Progress bars reflect different types of progress
- Content area adapts to different display requirements

### 2. Real-time Data Systems

- Configurable refresh rates (250ms to 1000ms)
- Efficient update scheduling
- Performance monitoring and optimization

### 3. Interactive Graphics

- User-controllable elements
- Bounded movement with collision detection
- Real-time coordinate tracking and display

### 4. Data Visualization

- Custom line charts with connected points
- Color-coded status indicators
- Animated progress bars and meters
- Multi-value data displays

### 5. State Management

- Multiple mode switching with state preservation
- Settings persistence across mode changes
- Complex navigation hierarchies
- Context-sensitive control schemes

## Customization Opportunities

### Data Sources

1. **Replace Simulated Data**: Connect real sensors for live data
2. **Add New Data Types**: Extend beyond temperature to other metrics
3. **Historical Storage**: Implement data logging and playback
4. **Network Data**: Fetch data from external sources

### Visualization Enhancements

1. **New Chart Types**: Bar charts, pie charts, scatter plots
2. **Animation Effects**: Smooth transitions and effects
3. **Color Themes**: Multiple visual themes and schemes
4. **Display Adaptation**: Optimize for different screen sizes

### Interactive Elements

1. **Games and Demos**: Add interactive games or simulations
2. **Control Interfaces**: Create control panels for external devices
3. **Configuration Tools**: Build complex settings interfaces
4. **Data Entry**: Implement text and numeric input systems

### Performance Optimization

1. **Selective Updates**: Update only changed content areas
2. **Memory Management**: Optimize for large datasets
3. **Display Buffering**: Implement double buffering for smoother updates
4. **Power Management**: Add sleep modes and efficiency features

## Learning Progression

### 1. Study the Code Structure

- Examine the mode enumeration and state management
- Understand the drawing method organization
- Review the navigation and input handling

### 2. Experiment with Modifications

- Change the number of sensors or data points
- Modify colors and visual styling
- Adjust refresh rates and timing

### 3. Add New Features

- Create additional modes with new functionality
- Implement new data visualization techniques
- Add configuration options and settings

### 4. Build Your Own Application

- Use this as a template for your specific project
- Adapt the architecture for your data and requirements
- Implement your own custom ContentScreen applications

## Performance Notes

### Optimization Techniques Used

- **Selective Refreshing**: Only update content when necessary
- **Efficient Drawing**: Minimize redundant drawing operations
- **Memory Management**: Careful variable and array sizing
- **Timing Control**: Configurable update intervals

### Performance Monitoring

- **FPS Tracking**: Real-time frame rate calculation
- **Memory Usage**: The share of SRAM in use, measured with `freeMemory()`
- **CPU Load**: Simulated processing load tracking
- **Frame Counting**: Total frame count tracking

## Troubleshooting

### Common Issues

1. **Slow Performance**: Reduce refresh rate or simplify drawing
2. **Memory Issues**: Reduce data array sizes or optimize variables
3. **Display Artifacts**: Check for proper display initialization
4. **Navigation Problems**: Verify button connections and handling

### Debug Features

- Serial output for mode changes and selections
- Performance metrics displayed on screen
- Frame rate monitoring for optimization
- State information for troubleshooting

## Next Steps

After mastering this comprehensive example:

1. **Build Real Applications**: Use as foundation for actual projects
2. **Optimize for Your Hardware**: Adapt for specific display and memory constraints
3. **Add Network Features**: Integrate WiFi or Bluetooth connectivity
4. **Create Specialized Tools**: Build measurement, control, or monitoring applications
5. **Contribute Back**: Share your enhancements with the community
