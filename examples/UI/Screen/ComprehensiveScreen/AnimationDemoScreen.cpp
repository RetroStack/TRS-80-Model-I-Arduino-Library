/*
 * AnimationDemoScreen.cpp
 *
 * Implementation of real-time animation and performance demonstration.
 */

#include "AnimationDemoScreen.h"
#include "ComprehensiveScreen.h"
#include <new>

AnimationDemoScreen::AnimationDemoScreen()
    : Screen(), showPerformanceStats(true), animationSpeed(1)
{
    // Set the screen title
    setTitle("Animation Demo");

    // Initialize animation state
    animationState.ballX = 50.0;
    animationState.ballY = 50.0;
    animationState.prevBallX = 50.0;
    animationState.prevBallY = 50.0;
    animationState.ballVelX = 2.0;
    animationState.ballVelY = 1.5;
    animationState.ballRadius = 8.0;
    animationState.ballColor = 0xFFE0; // Yellow
    animationState.bounceCount = 0;
    animationState.animationPaused = false;
    animationState.needsFullRedraw = true;

    // Initialize performance stats
    memset(&performanceStats, 0, sizeof(performanceStats));
    performanceStats.minFPS = 999.0;
    performanceStats.needsStatsUpdate = false;
}

bool AnimationDemoScreen::open()
{
    Serial.println("=== AnimationDemoScreen::open() ===");
    Serial.println("Starting animation and performance monitoring!");

    // CRITICAL: Call base class open() first to set _active flag and perform initialization
    bool result = Screen::open();
    if (!result)
    {
        Serial.println("ERROR: Base Screen::open() failed!");
        return false;
    }

    resetAnimation();
    performanceStats.frameCount = 0;
    performanceStats.lastFPSUpdate = millis();
    animationState.needsFullRedraw = true; // Force full redraw on open

    return true;
}

void AnimationDemoScreen::close()
{
    Serial.println("=== AnimationDemoScreen::close() ===");
    Serial.print("Final performance stats:");
    Serial.print(" FPS: ");
    Serial.print(performanceStats.currentFPS);
    Serial.print(" Max: ");
    Serial.print(performanceStats.maxFPS);
    Serial.print(" Min: ");
    Serial.print(performanceStats.minFPS);
    Serial.print(" Bounces: ");
    Serial.println(animationState.bounceCount);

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
    if (animationState.needsFullRedraw)
    {
        // Clear the entire screen
        display.fillScreen(M1Shield.convertColor(0x0000)); // Black background

        // Draw performance stats
        if (showPerformanceStats)
        {
            drawPerformanceStats();
        }

        // Draw controls
        drawControls();
    }
    else
    {
        // Just update performance stats area if needed
        if (showPerformanceStats && performanceStats.needsStatsUpdate)
        {
            updatePerformanceStatsArea();
        }
    }

    // Always draw the animated ball (efficiently). A paused ball stays where
    // it is, but a full redraw has wiped it.
    if (!animationState.animationPaused || animationState.needsFullRedraw)
    {
        drawAnimatedBall();
    }
}

// Draw the screen and take the two redraw requests as met
//
// _drawScreen() runs once per render target, so it leaves the requests
// standing: the first target drawn would otherwise use them up.
void AnimationDemoScreen::redraw()
{
    refresh();

    animationState.needsFullRedraw = false;
    performanceStats.needsStatsUpdate = false;
}

// Rows the ball moves between: below the top margin, above the text at the bottom
void AnimationDemoScreen::getAnimationBounds(int &startY, int &endY)
{
    startY = isSmallDisplay() ? 25 : 80;
    endY = M1Shield.getScreenHeight() - (isSmallDisplay() ? 22 : 40);

    // A display too low for a top margin does without one
    if (endY - startY < 4 * (int)animationState.ballRadius)
    {
        startY = 0;
    }
}

void AnimationDemoScreen::loop()
{
    // This is where continuous animation happens!
    updateAnimation();
    updatePerformanceMonitoring();

    // Force screen refresh for animation
    if (!animationState.animationPaused)
    {
        redraw();
    }
}

Screen *AnimationDemoScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    Serial.println("=== AnimationDemoScreen Input ===");
    Serial.print("Action during animation: ");
    Serial.println(action);

    // MENU goes back to the list of demos
    if (action & BUTTON_MENU)
    {
        return new (std::nothrow) ComprehensiveScreen();
    }

    if (action & BUTTON_UP)
    {
        adjustAnimationSpeed(true);
    }

    if (action & BUTTON_DOWN)
    {
        adjustAnimationSpeed(false);
    }

    if (action & BUTTON_LEFT)
    {
        showPerformanceStats = !showPerformanceStats;
        animationState.needsFullRedraw = true; // Redraw when toggling stats
        Serial.print("Performance stats: ");
        Serial.println(showPerformanceStats ? "ON" : "OFF");
    }

    if (action & BUTTON_RIGHT)
    {
        resetAnimation();
    }

    if (action & BUTTON_JOYSTICK)
    {
        pauseToggleAnimation();
    }

    redraw();

    return nullptr; // Stay on this screen
}

void AnimationDemoScreen::updateAnimation()
{
    if (animationState.animationPaused)
        return;

    // Store previous position for efficient clearing
    animationState.prevBallX = animationState.ballX;
    animationState.prevBallY = animationState.ballY;

    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // Update ball position (the velocity already carries the animation speed)
    animationState.ballX += animationState.ballVelX;
    animationState.ballY += animationState.ballVelY;

    // Get animation bounds
    int startY, endY;
    getAnimationBounds(startY, endY);

    // Bounce off walls
    bool bounced = false;

    if (animationState.ballX <= animationState.ballRadius ||
        animationState.ballX >= display.width() - animationState.ballRadius)
    {
        animationState.ballVelX = -animationState.ballVelX;
        bounced = true;
    }

    if (animationState.ballY <= startY + animationState.ballRadius ||
        animationState.ballY >= endY - animationState.ballRadius)
    {
        animationState.ballVelY = -animationState.ballVelY;
        bounced = true;
    }

    if (bounced)
    {
        animationState.bounceCount++;
        // Change color on bounce: three bright channels, packed as RGB565
        const uint16_t red = random(128, 256);
        const uint16_t green = random(128, 256);
        const uint16_t blue = random(128, 256);
        animationState.ballColor = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3);

        // Update stats when bounce count changes (but not full redraw)
        if (showPerformanceStats)
        {
            performanceStats.needsStatsUpdate = true;
        }
    } // Keep ball in bounds
    animationState.ballX = constrain(animationState.ballX, animationState.ballRadius,
                                     display.width() - animationState.ballRadius);
    animationState.ballY = constrain(animationState.ballY, startY + animationState.ballRadius,
                                     endY - animationState.ballRadius);
}

void AnimationDemoScreen::drawAnimatedBall()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // First, erase the ball from its previous position by drawing black circles
    if (animationState.prevBallX != animationState.ballX || animationState.prevBallY != animationState.ballY)
    {
        // Erase the filled circle
        display.fillCircle((int)animationState.prevBallX, (int)animationState.prevBallY,
                           (int)animationState.ballRadius, M1Shield.convertColor(0x0000)); // Black

        // Erase the trail circle
        display.drawCircle((int)animationState.prevBallX, (int)animationState.prevBallY,
                           (int)animationState.ballRadius + 1, M1Shield.convertColor(0x0000)); // Black
    }

    // Now draw the ball at its new position
    display.fillCircle((int)animationState.ballX, (int)animationState.ballY,
                       (int)animationState.ballRadius, M1Shield.convertColor(animationState.ballColor));

    // Draw trail effect for better visibility
    display.drawCircle((int)animationState.ballX, (int)animationState.ballY,
                       (int)animationState.ballRadius + 1,
                       M1Shield.convertColor(0x4208)); // Dark gray
}

void AnimationDemoScreen::drawPerformanceStats()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    int y = isSmallDisplay() ? display.height() - 20 : display.height() - 35;

    display.setTextSize(1);
    display.setTextColor(M1Shield.convertColor(0xFFFF));

    // Current FPS
    display.setCursor(10, y);
    display.print("FPS: ");
    display.print(performanceStats.currentFPS, 1);

    if (!isSmallDisplay())
    {
        // Max/Min FPS
        display.setCursor(80, y);
        display.print("Max: ");
        display.print(performanceStats.maxFPS, 1);

        display.setCursor(150, y);
        display.print("Min: ");
        display.print(performanceStats.minFPS, 1);

        // Bounce count
        display.setCursor(220, y);
        display.print("Bounces: ");
        display.print(animationState.bounceCount);
    }
}

void AnimationDemoScreen::updatePerformanceStatsArea()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    int y = isSmallDisplay() ? display.height() - 20 : display.height() - 35;
    int statsHeight = 10; // Height of text area

    // Clear only the stats area with black background
    display.fillRect(0, y, display.width(), statsHeight, M1Shield.convertColor(0x0000));

    // Redraw the stats in the cleared area
    display.setTextSize(1);
    display.setTextColor(M1Shield.convertColor(0xFFFF));

    // Current FPS
    display.setCursor(10, y);
    display.print("FPS: ");
    display.print(performanceStats.currentFPS, 1);

    if (!isSmallDisplay())
    {
        // Max/Min FPS
        display.setCursor(80, y);
        display.print("Max: ");
        display.print(performanceStats.maxFPS, 1);

        display.setCursor(150, y);
        display.print("Min: ");
        display.print(performanceStats.minFPS, 1);

        // Bounce count
        display.setCursor(220, y);
        display.print("Bounces: ");
        display.print(animationState.bounceCount);
    }
}

void AnimationDemoScreen::drawControls()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    int y = display.height() - 15;

    display.setTextSize(1);
    display.setTextColor(M1Shield.convertColor(0xFFE0)); // Yellow

    if (!isSmallDisplay())
    {
        display.setCursor(10, y);
        display.print("UP/DN:Speed LEFT:Stats RIGHT:Reset JOY:");
        display.print(animationState.animationPaused ? "Resume" : "Pause");
    }

    // The way out, on the line above the controls; a small display has only this line
    display.setCursor(10, isSmallDisplay() ? display.height() - 10 : y - 10);
    display.print(F("MENU:Back"));
}

void AnimationDemoScreen::updatePerformanceMonitoring()
{
    unsigned long currentTime = millis();
    performanceStats.frameCount++;

    // Calculate FPS every 500ms
    if (currentTime - performanceStats.lastFPSUpdate >= 500)
    {
        performanceStats.currentFPS = performanceStats.frameCount * 1000.0 /
                                      (currentTime - performanceStats.lastFPSUpdate);

        // Update min/max
        if (performanceStats.currentFPS > performanceStats.maxFPS)
        {
            performanceStats.maxFPS = performanceStats.currentFPS;
        }
        if (performanceStats.currentFPS < performanceStats.minFPS && performanceStats.currentFPS > 0)
        {
            performanceStats.minFPS = performanceStats.currentFPS;
        }

        performanceStats.frameCount = 0;
        performanceStats.lastFPSUpdate = currentTime;

        // Trigger stats area update when FPS updates (not full redraw)
        if (showPerformanceStats)
        {
            performanceStats.needsStatsUpdate = true;
        }
    }
}

void AnimationDemoScreen::resetAnimation()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // Start in the middle of the area the ball moves in
    int startY, endY;
    getAnimationBounds(startY, endY);

    animationState.ballX = display.width() / 2.0;
    animationState.ballY = (startY + endY) / 2.0;
    animationState.prevBallX = animationState.ballX;
    animationState.prevBallY = animationState.ballY;
    animationState.ballVelX = 2.0 * animationSpeed;
    animationState.ballVelY = 1.5 * animationSpeed;
    animationState.bounceCount = 0;
    animationState.ballColor = 0xFFE0; // Yellow
    animationState.animationPaused = false;
    animationState.needsFullRedraw = true; // Force full redraw on reset

    // Reset performance stats
    performanceStats.frameCount = 0;
    performanceStats.maxFPS = 0;
    performanceStats.minFPS = 999.0;
    performanceStats.lastFPSUpdate = millis();
    performanceStats.needsStatsUpdate = false;

    Serial.println("Animation reset!");
}

void AnimationDemoScreen::pauseToggleAnimation()
{
    animationState.animationPaused = !animationState.animationPaused;
    animationState.needsFullRedraw = true; // The controls line names what the joystick button does next
    Serial.print("Animation ");
    Serial.println(animationState.animationPaused ? "PAUSED" : "RESUMED");
}

void AnimationDemoScreen::adjustAnimationSpeed(bool increase)
{
    if (increase)
    {
        animationSpeed++;
        if (animationSpeed > 5)
            animationSpeed = 5;
    }
    else
    {
        animationSpeed--;
        if (animationSpeed < 1)
            animationSpeed = 1;
    }

    // Update velocity to match new speed
    float speedMultiplier = animationSpeed / 1.0;
    animationState.ballVelX = (animationState.ballVelX > 0 ? 2.0 : -2.0) * speedMultiplier;
    animationState.ballVelY = (animationState.ballVelY > 0 ? 1.5 : -1.5) * speedMultiplier;

    Serial.print("Animation speed: ");
    Serial.println(animationSpeed);
}
