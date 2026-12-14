/*
 * RenderManager.h - Manages multiple render targets for M1Shield
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef RENDER_MANAGER_H
#define RENDER_MANAGER_H

#include <Arduino.h>
#include "RenderTarget.h"

// Holds the registered render targets and drives them as a group.
//
// Registration order is significant: target 0 is the primary target. Outside
// a render pass M1Shield's display accessors read dimensions, colors and the
// graphics context from it; during a pass they read them from the target
// being drawn.
class RenderManager
{
public:
    static const uint8_t MAX_RENDER_TARGETS = 8; // Most render targets the manager holds

private:
    RenderTarget *_targets[MAX_RENDER_TARGETS]; // The registered targets, the primary first; the slots behind _targetCount are nullptr
    uint8_t _targetCount;                       // Number of registered targets
    RenderTarget *_current;                     // Target being drawn during a render pass; nullptr otherwise

    uint8_t _indexOf(const RenderTarget *target) const; // Index of a target in the list; the number of targets when it is not registered

public:
    RenderManager(); // Constructor - no target registered; the targets are not owned, so the manager has no destructor

    // Render target management
    bool addRenderTarget(RenderTarget *target); // Register a target behind the ones the manager has; false for nullptr, a target it has, or a full manager

    // Insert at a specific index, shifting the rest along; an index past the
    // end appends. M1Shield registers every panel through this: begin(provider)
    // at index 0, the layout authority, in front of targets registered before
    // it, and addDisplay() at the tail.
    bool insertRenderTarget(RenderTarget *target, uint8_t index);
    bool removeRenderTarget(RenderTarget *target);      // Unregister a target; false when it is not registered
    void clearRenderTargets();                          // Unregister all targets and end a render pass
    uint8_t getRenderTargetCount() const;               // Get number of registered targets
    RenderTarget *getRenderTarget(uint8_t index) const; // Get target by index, or nullptr

    // The primary target - target 0, or nullptr when none is registered
    RenderTarget *getPrimaryRenderTarget() const;

    // Push every enabled target. Returns true only if all of them succeeded;
    // with no enabled targets there is nothing to push, which is not a failure.
    bool displayAll();

    // Render pass state. During a pass one target is the active one, and M1Shield's display accessors resolve to it.
    // Outside a pass the active target is the primary, whether or not it is enabled: target 0 is the layout authority.
    RenderTarget *getActiveTarget() const;      // Current target, or the primary outside a pass
    RenderTarget *getPassTarget() const;        // Current target, or nullptr outside a pass
    bool inRenderPass() const;                  // True while a pass is running
    void beginRenderPass(RenderTarget *target); // Nominate the target that drawing resolves to
    void endRenderPass();                       // Return drawing resolution to the primary target
};

#endif /* RENDER_MANAGER_H */
