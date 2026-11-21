/*
 * AnimationDemoScreen.h
 *
 * Demonstrates real-time updates and performance optimization:
 * - Continuous screen updates in loop()
 * - Frame rate monitoring and optimization
 * - Smooth animations and transitions
 * - Performance best practices
 * - Visual feedback systems
 */

#ifndef ANIMATION_DEMO_SCREEN_H
#define ANIMATION_DEMO_SCREEN_H

#include <Arduino.h>
#include <Screen.h>
#include <M1Shield.h>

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
        int bounceCount;
        bool animationPaused;
        bool needsFullRedraw;
    } _animationState;

    // Performance monitoring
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

    void redraw();
    void getAnimationBounds(int &startY, int &endY);
    void updateAnimation();
    void drawAnimatedBall();
    int getStatsTop(); // Row of the line of performance stats
    void drawPerformanceStats();
    void updatePerformanceStatsArea();
    void drawControls();
    void updatePerformanceMonitoring();
    void resetAnimation();
    void pauseToggleAnimation();
    void adjustAnimationSpeed(bool increase);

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
