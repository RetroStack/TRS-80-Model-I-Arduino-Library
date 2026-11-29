/*
 * AnimationDemoScreen.cpp - Implementation of real-time animation and performance demonstration
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "AnimationDemoScreen.h"
#include "ComprehensiveScreen.h"
#include <M1Shield.h>
#include <new>

AnimationDemoScreen::AnimationDemoScreen()
    : Screen(), _showPerformanceStats(true), _animationSpeed(1)
{
    // Set the screen title
    setTitleF(F("Animation Demo"));

    // Initialize animation state
    _animationState.ballX = 50.0;
    _animationState.ballY = 50.0;
    _animationState.prevBallX = 50.0;
    _animationState.prevBallY = 50.0;
    _animationState.ballVelX = 2.0;
    _animationState.ballVelY = 1.5;
    _animationState.ballRadius = 8.0;
    _animationState.ballColor = 0xFFE0; // Yellow
    _animationState.bounceCount = 0;
    _animationState.animationPaused = false;
    _animationState.needsFullRedraw = true;
    _animationState.needsTitleUpdate = false;

    // Initialize performance stats: nothing measured yet
    memset(&_performanceStats, 0, sizeof(_performanceStats));
}

bool AnimationDemoScreen::open()
{
    // CRITICAL: Call base class open() first to set _active flag and perform initialization
    bool result = Screen::open();
    if (!result)
    {
        Serial.println(F("ERROR: Base Screen::open() failed!"));
        return false;
    }

    Serial.println(F("Starting animation and performance monitoring!"));

    _resetAnimation();
    _performanceStats.frameCount = 0;
    _performanceStats.lastFPSUpdate = millis();
    _animationState.needsFullRedraw = true; // Force full redraw on open

    return true;
}

void AnimationDemoScreen::close()
{
    Serial.print(F("Final performance stats:"));
    Serial.print(F(" FPS: "));
    _printFrameRate(Serial, _performanceStats.currentFPS);
    Serial.print(F(" Max: "));
    _printFrameRate(Serial, _performanceStats.maxFPS);
    Serial.print(F(" Min: "));
    _printFrameRate(Serial, _performanceStats.minFPS);
    Serial.print(F(" Bounces: "));
    Serial.println(_animationState.bounceCount);

    // CRITICAL: Call base class close() to properly deactivate the screen
    Screen::close();
}

void AnimationDemoScreen::_drawScreen()
{
    if (!isActive())
        return;

    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // Only do full screen redraw when necessary
    if (_animationState.needsFullRedraw)
    {
        // Clear the entire screen
        display.fillScreen(M1Shield.convertColor(0x0000)); // Black background

        // Draw the title and the speed
        _drawTitleLine();

        // Draw performance stats
        if (_showPerformanceStats)
        {
            _drawPerformanceStats();
        }

        // Draw controls
        _drawControls();
    }
    else
    {
        // Just update the title line and the performance stats area if needed
        if (_animationState.needsTitleUpdate)
        {
            _drawTitleLine();
        }
        if (_showPerformanceStats && _performanceStats.needsStatsUpdate)
        {
            _updatePerformanceStatsArea();
        }
    }

    // Always draw the animated ball (efficiently). A paused ball stays where
    // it is, but a full redraw has wiped it.
    if (!_animationState.animationPaused || _animationState.needsFullRedraw)
    {
        _drawAnimatedBall();
    }
}

// Draw the screen and take the two redraw requests as met
//
// _drawScreen() runs once per render target, so it leaves the requests
// standing: the first target drawn would otherwise use them up.
void AnimationDemoScreen::_redraw()
{
    refresh();

    _animationState.needsFullRedraw = false;
    _animationState.needsTitleUpdate = false;
    _performanceStats.needsStatsUpdate = false;
}

int AnimationDemoScreen::_getTitleHeight()
{
    return isSmallDisplay() ? 9 : 16;
}

// The line at the top: the title and the speed, or on a small display the
// speed alone. It is cleared first, so that it can be drawn again on its own
// when the speed changes; the ball never enters it.
void AnimationDemoScreen::_drawTitleLine()
{
    Adafruit_GFX &display = M1Shield.getGFX();
    const bool small = isSmallDisplay();

    display.fillRect(0, 0, display.width(), _getTitleHeight(), M1Shield.convertColor(0x0000));
    display.setTextSize(1);
    display.setTextColor(M1Shield.convertColor(0xFFFF));

    if (!small)
    {
        display.setCursor(10, 4);
        display.print(F("Animation Demo"));
    }

    // "Speed n/5" is 9 characters: at the right end of the line
    display.setCursor(small ? 0 : display.width() - 64, small ? 0 : 4);
    display.print(F("Speed "));
    display.print(_animationSpeed);
    display.print(F("/5"));
}

// A frame rate as the stats show it. Before the first measurement, in the
// first 500 ms, there is none, and the rate is 0: it shows as "--".
void AnimationDemoScreen::_printFrameRate(Print &out, float fps)
{
    if (fps > 0)
    {
        out.print(fps, 1);
    }
    else
    {
        out.print(F("--"));
    }
}

// Rows the ball moves between: below the title line, above the text at the bottom
void AnimationDemoScreen::_getAnimationBounds(int &startY, int &endY)
{
    startY = _getTitleHeight() + 1;
    endY = M1Shield.getScreenHeight() - (isSmallDisplay() ? 22 : 40);

    // A display too low for a top margin does without one
    if (endY - startY < 4 * (int)_animationState.ballRadius)
    {
        startY = 0;
    }
}

void AnimationDemoScreen::loop()
{
    // This is where continuous animation happens!
    _updateAnimation();
    _updatePerformanceMonitoring();

    // Force screen refresh for animation
    if (!_animationState.animationPaused)
    {
        _redraw();
    }
}

Screen *AnimationDemoScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // MENU goes back to the list of demos
    if (action & BUTTON_MENU)
    {
        return new (std::nothrow) ComprehensiveScreen();
    }

    if (action & BUTTON_UP)
    {
        _adjustAnimationSpeed(true);
    }

    if (action & BUTTON_DOWN)
    {
        _adjustAnimationSpeed(false);
    }

    if (action & BUTTON_LEFT)
    {
        _showPerformanceStats = !_showPerformanceStats;
        _animationState.needsFullRedraw = true; // Redraw when toggling stats
        Serial.print(F("Performance stats: "));
        Serial.println(_showPerformanceStats ? F("ON") : F("OFF"));
    }

    if (action & BUTTON_RIGHT)
    {
        _resetAnimation();
    }

    if (action & BUTTON_JOYSTICK)
    {
        _pauseToggleAnimation();
    }

    _redraw();

    return nullptr; // Stay on this screen
}

void AnimationDemoScreen::_updateAnimation()
{
    if (_animationState.animationPaused)
        return;

    // Store previous position for efficient clearing
    _animationState.prevBallX = _animationState.ballX;
    _animationState.prevBallY = _animationState.ballY;

    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // Update ball position (the velocity already carries the animation speed)
    _animationState.ballX += _animationState.ballVelX;
    _animationState.ballY += _animationState.ballVelY;

    // Get animation bounds
    int startY, endY;
    _getAnimationBounds(startY, endY);

    // Bounce off walls
    bool bounced = false;

    if (_animationState.ballX <= _animationState.ballRadius ||
        _animationState.ballX >= display.width() - _animationState.ballRadius)
    {
        _animationState.ballVelX = -_animationState.ballVelX;
        bounced = true;
    }

    if (_animationState.ballY <= startY + _animationState.ballRadius ||
        _animationState.ballY >= endY - _animationState.ballRadius)
    {
        _animationState.ballVelY = -_animationState.ballVelY;
        bounced = true;
    }

    if (bounced)
    {
        _animationState.bounceCount++;
        // Change color on bounce: three bright channels, packed as RGB565
        const uint16_t red = random(128, 256);
        const uint16_t green = random(128, 256);
        const uint16_t blue = random(128, 256);
        _animationState.ballColor = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3);

        // Update stats when bounce count changes (but not full redraw)
        if (_showPerformanceStats)
        {
            _performanceStats.needsStatsUpdate = true;
        }
    } // Keep ball in bounds
    _animationState.ballX = constrain(_animationState.ballX, _animationState.ballRadius,
                                     display.width() - _animationState.ballRadius);
    _animationState.ballY = constrain(_animationState.ballY, startY + _animationState.ballRadius,
                                     endY - _animationState.ballRadius);
}

void AnimationDemoScreen::_drawAnimatedBall()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // First, erase the ball from its previous position by drawing black circles
    if (_animationState.prevBallX != _animationState.ballX || _animationState.prevBallY != _animationState.ballY)
    {
        // Erase the filled circle
        display.fillCircle((int)_animationState.prevBallX, (int)_animationState.prevBallY,
                           (int)_animationState.ballRadius, M1Shield.convertColor(0x0000)); // Black

        // Erase the trail circle
        display.drawCircle((int)_animationState.prevBallX, (int)_animationState.prevBallY,
                           (int)_animationState.ballRadius + 1, M1Shield.convertColor(0x0000)); // Black
    }

    // Now draw the ball at its new position
    display.fillCircle((int)_animationState.ballX, (int)_animationState.ballY,
                       (int)_animationState.ballRadius, M1Shield.convertColor(_animationState.ballColor));

    // Draw trail effect for better visibility
    display.drawCircle((int)_animationState.ballX, (int)_animationState.ballY,
                       (int)_animationState.ballRadius + 1,
                       M1Shield.convertColor(0x4208)); // Dark gray
}

int AnimationDemoScreen::_getStatsTop()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    return isSmallDisplay() ? display.height() - 20 : display.height() - 35;
}

void AnimationDemoScreen::_drawPerformanceStats()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    int y = _getStatsTop();

    display.setTextSize(1);
    display.setTextColor(M1Shield.convertColor(0xFFFF));

    // Current FPS
    display.setCursor(10, y);
    display.print(F("FPS: "));
    _printFrameRate(display, _performanceStats.currentFPS);

    if (!isSmallDisplay())
    {
        // Max/Min FPS
        display.setCursor(80, y);
        display.print(F("Max: "));
        _printFrameRate(display, _performanceStats.maxFPS);

        display.setCursor(150, y);
        display.print(F("Min: "));
        _printFrameRate(display, _performanceStats.minFPS);

        // Bounce count, where the display is wide enough for a fourth value
        if (display.width() >= 300)
        {
            display.setCursor(220, y);
            display.print(F("Bounces: "));
            display.print(_animationState.bounceCount);
        }
    }
}

void AnimationDemoScreen::_updatePerformanceStatsArea()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    int statsHeight = 10; // Height of text area

    // Clear only the stats area with black background
    display.fillRect(0, _getStatsTop(), display.width(), statsHeight, M1Shield.convertColor(0x0000));

    // Redraw the stats in the cleared area
    _drawPerformanceStats();
}

void AnimationDemoScreen::_drawControls()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    const bool small = isSmallDisplay();
    int y = display.height() - 15;

    display.setTextSize(1);
    display.setTextColor(M1Shield.convertColor(0xFFE0)); // Yellow

    // The keys in brackets, [Joy] being the press of the joystick. The line
    // fits a display 240 pixels wide.
    if (!small)
    {
        display.setCursor(10, y);
        display.print(F("[^v] Speed  [<] Stats  [>] Reset"));
    }

    // The way out and the pause, on the line above the controls. A small
    // display has only this line, without the spaces behind the keys.
    display.setCursor(10, small ? display.height() - 10 : y - 10);
    display.print(small ? F("[M]Back [Joy]") : F("[M] Back  [Joy] "));
    display.print(_animationState.animationPaused ? F("Resume") : F("Pause"));
}

void AnimationDemoScreen::_updatePerformanceMonitoring()
{
    unsigned long currentTime = millis();
    _performanceStats.frameCount++;

    // Calculate FPS every 500ms
    if (currentTime - _performanceStats.lastFPSUpdate >= 500)
    {
        _performanceStats.currentFPS = _performanceStats.frameCount * 1000.0 /
                                      (currentTime - _performanceStats.lastFPSUpdate);

        // Update min/max. The first rate measured is both; until then they
        // are 0, which no measured rate is.
        if (_performanceStats.minFPS == 0 || _performanceStats.currentFPS < _performanceStats.minFPS)
        {
            _performanceStats.minFPS = _performanceStats.currentFPS;
        }
        if (_performanceStats.currentFPS > _performanceStats.maxFPS)
        {
            _performanceStats.maxFPS = _performanceStats.currentFPS;
        }

        _performanceStats.frameCount = 0;
        _performanceStats.lastFPSUpdate = currentTime;

        // Trigger stats area update when FPS updates (not full redraw)
        if (_showPerformanceStats)
        {
            _performanceStats.needsStatsUpdate = true;
        }
    }
}

void AnimationDemoScreen::_resetAnimation()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // Start in the middle of the area the ball moves in
    int startY, endY;
    _getAnimationBounds(startY, endY);

    _animationState.ballX = display.width() / 2.0;
    _animationState.ballY = (startY + endY) / 2.0;
    _animationState.prevBallX = _animationState.ballX;
    _animationState.prevBallY = _animationState.ballY;
    _animationState.ballVelX = 2.0 * _animationSpeed;
    _animationState.ballVelY = 1.5 * _animationSpeed;
    _animationState.bounceCount = 0;
    _animationState.ballColor = 0xFFE0; // Yellow
    _animationState.animationPaused = false;
    _animationState.needsFullRedraw = true; // Force full redraw on reset

    // Reset performance stats: nothing measured yet
    _performanceStats.frameCount = 0;
    _performanceStats.currentFPS = 0;
    _performanceStats.maxFPS = 0;
    _performanceStats.minFPS = 0;
    _performanceStats.lastFPSUpdate = millis();
    _performanceStats.needsStatsUpdate = false;

    Serial.println(F("Animation reset!"));
}

void AnimationDemoScreen::_pauseToggleAnimation()
{
    _animationState.animationPaused = !_animationState.animationPaused;
    _animationState.needsFullRedraw = true; // The controls line names what the joystick button does next
    Serial.print(F("Animation "));
    Serial.println(_animationState.animationPaused ? F("PAUSED") : F("RESUMED"));
}

void AnimationDemoScreen::_adjustAnimationSpeed(bool increase)
{
    if (increase)
    {
        _animationSpeed++;
        if (_animationSpeed > 5)
            _animationSpeed = 5;
    }
    else
    {
        _animationSpeed--;
        if (_animationSpeed < 1)
            _animationSpeed = 1;
    }

    // Update velocity to match new speed
    float speedMultiplier = _animationSpeed / 1.0;
    _animationState.ballVelX = (_animationState.ballVelX > 0 ? 2.0 : -2.0) * speedMultiplier;
    _animationState.ballVelY = (_animationState.ballVelY > 0 ? 1.5 : -1.5) * speedMultiplier;
    _animationState.needsTitleUpdate = true; // The title line shows the speed

    Serial.print(F("Animation speed: "));
    Serial.println(_animationSpeed);
}
