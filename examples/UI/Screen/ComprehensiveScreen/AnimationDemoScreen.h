/*
 * AnimationDemoScreen.h - The animation demo of the ComprehensiveScreen example
 *
 * Demonstrates real-time updates and performance optimization:
 * - Continuous screen updates in loop()
 * - Frame rate monitoring and optimization
 * - Smooth animations and transitions
 * - Performance best practices
 * - Visual feedback systems
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef ANIMATION_DEMO_SCREEN_H
#define ANIMATION_DEMO_SCREEN_H

#include <Arduino.h>
#include <Screen.h>

class AnimationDemoScreen : public Screen
{
private:
    // Animation state
    struct AnimationState
    {
        float ballX, ballY;
        float prevBallX, prevBallY;
        float ballVelX, ballVelY;
        float ballRadius;
        uint16_t ballColor; // RGB565, converted when drawn
        uint32_t bounceCount;
        bool animationPaused;
        bool needsFullRedraw;
        bool needsTitleUpdate; // The speed on the title line changed
    } _animationState;

    // Performance monitoring. The three rates are 0 until the first one has
    // been measured, 500 ms after the start.
    struct PerformanceStats
    {
        unsigned long frameCount;
        unsigned long lastFPSUpdate;
        float currentFPS;
        float maxFPS;
        float minFPS;
        bool needsStatsUpdate;
    } _performanceStats;

    // User controls
    bool _showPerformanceStats;
    int _animationSpeed;

    void _redraw();
    int _getTitleHeight(); // Rows of the title line at the top, which shows the speed
    void _drawTitleLine();
    void _printFrameRate(Print &out, float fps); // A rate with one decimal, or "--" before the first has been measured
    void _getAnimationBounds(int &startY, int &endY);
    void _updateAnimation();
    void _drawAnimatedBall();
    int _getStatsTop(); // Row of the line of performance stats
    void _drawPerformanceStats();
    void _updatePerformanceStatsArea();
    void _drawControls();
    void _updatePerformanceMonitoring();
    void _resetAnimation();
    void _pauseToggleAnimation();
    void _adjustAnimationSpeed(bool increase);

protected:
    void _drawScreen() override;

public:
    AnimationDemoScreen();

    void loop() override;
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
    bool open() override;
    void close() override;
};

#endif /* ANIMATION_DEMO_SCREEN_H */
