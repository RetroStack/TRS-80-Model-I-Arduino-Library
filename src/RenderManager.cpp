/*
 * RenderManager.cpp - Manages multiple render targets for M1Shield
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "RenderManager.h"

// Constructor - initialize empty target list
RenderManager::RenderManager() : _targetCount(0), _current(nullptr)
{
    // Initialize target array to nullptrs
    for (uint8_t i = 0; i < MAX_RENDER_TARGETS; i++)
    {
        _targets[i] = nullptr;
    }
}

// Destructor
RenderManager::~RenderManager()
{
    clearRenderTargets();
}

// Index of a target in the list; the number of targets when it is not registered
uint8_t RenderManager::_indexOf(const RenderTarget *target) const
{
    uint8_t index = 0;
    while (index < _targetCount && _targets[index] != target)
    {
        index++;
    }
    return index;
}

// Add a render target to the manager, behind the ones it has
bool RenderManager::addRenderTarget(RenderTarget *target)
{
    return insertRenderTarget(target, _targetCount);
}

// Insert a render target at an index, or behind the ones the manager has when the index lies beyond them
bool RenderManager::insertRenderTarget(RenderTarget *target, uint8_t index)
{
    if (target == nullptr || _targetCount >= MAX_RENDER_TARGETS)
    {
        return false;
    }

    if (_indexOf(target) < _targetCount)
    {
        return false; // Already registered
    }

    if (index > _targetCount)
    {
        index = _targetCount;
    }

    for (uint8_t i = _targetCount; i > index; i--)
    {
        _targets[i] = _targets[i - 1];
    }

    _targets[index] = target;
    _targetCount++;
    return true;
}

// Remove a render target from the manager
bool RenderManager::removeRenderTarget(RenderTarget *target)
{
    const uint8_t index = _indexOf(target);
    if (target == nullptr || index >= _targetCount)
    {
        return false; // No target, or target not found
    }

    // Shift remaining targets down
    for (uint8_t j = index; j < _targetCount - 1; j++)
    {
        _targets[j] = _targets[j + 1];
    }
    _targets[_targetCount - 1] = nullptr;
    _targetCount--;

    // Never leave a pass pointing at a target that is gone
    if (_current == target)
    {
        _current = nullptr;
    }
    return true;
}

// Clear all render targets
void RenderManager::clearRenderTargets()
{
    for (uint8_t i = 0; i < MAX_RENDER_TARGETS; i++)
    {
        _targets[i] = nullptr;
    }
    _targetCount = 0;
    _current = nullptr;
}

// Get number of registered render targets
uint8_t RenderManager::getRenderTargetCount() const
{
    return _targetCount;
}

// Get render target by index
RenderTarget *RenderManager::getRenderTarget(uint8_t index) const
{
    if (index < _targetCount)
    {
        return _targets[index];
    }
    return nullptr;
}

// Get the primary render target (index 0)
RenderTarget *RenderManager::getPrimaryRenderTarget() const
{
    return getRenderTarget(0);
}

// Push every enabled target
bool RenderManager::displayAll()
{
    bool allSucceeded = true;

    for (uint8_t i = 0; i < _targetCount; i++)
    {
        RenderTarget *target = _targets[i];
        if (target && target->isEnabled())
        {
            if (!target->display())
            {
                allSucceeded = false;
            }
        }
    }

    return allSucceeded;
}

// Get the target that drawing should currently resolve to
RenderTarget *RenderManager::getActiveTarget() const
{
    return _current ? _current : getPrimaryRenderTarget();
}

// Get the target being drawn, or nullptr when no pass is running
RenderTarget *RenderManager::getPassTarget() const
{
    return _current;
}

// Check whether a render pass is currently running
bool RenderManager::inRenderPass() const
{
    return _current != nullptr;
}

// Nominate the target that drawing resolves to
void RenderManager::beginRenderPass(RenderTarget *target)
{
    _current = target;
}

// Return drawing resolution to the primary target
void RenderManager::endRenderPass()
{
    _current = nullptr;
}
