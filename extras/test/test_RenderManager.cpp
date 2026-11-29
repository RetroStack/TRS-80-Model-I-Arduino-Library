/*
 * test_RenderManager.cpp - Native tests for RenderManager
 *
 * RenderManager depends only on the RenderTarget interface, so it can be
 * compiled and run on the host. Everything else in the library reaches AVR
 * registers and can only be compile-checked.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "RenderManager.h"
#include "FakeRenderTarget.h"
#include "check.h"
#include <cstdio>
#include <string>
#include <type_traits>
#include <vector>

// What the targets of this file note in display()
static std::vector<std::string> &pushed = pushedTargets();

// What a target answers when it leaves the optional parts of RenderTarget alone
static void testRenderTargetDefaults()
{
    printf("RenderTarget: what a target does not have to say\n");

    FakeRenderTarget plain("plain", 320, 240);
    const RenderTarget &plainTarget = plain;

    CHECK(!plainTarget.isMonochrome(), "a target is not monochrome unless it says so");
    CHECK(plainTarget.getProvider() == nullptr, "a target that is not a display panel has no provider");
    CHECK(std::has_virtual_destructor<RenderTarget>::value, "a target can be deleted through the interface");
}

// displayAll() with targets that fail, are disabled or are not there
static void testDisplayAllResults()
{
    printf("RenderManager: what displayAll() reports\n");

    RenderManager manager;
    pushed.clear();
    CHECK(manager.displayAll() && pushed.empty(), "with no target there is nothing to push, which is not a failure");

    FakeRenderTarget first("first", 320, 240);
    FakeRenderTarget failing("failing", 128, 64, false);
    FakeRenderTarget last("last", 320, 240);
    manager.addRenderTarget(&first);
    manager.addRenderTarget(&failing);
    manager.addRenderTarget(&last);

    pushed.clear();
    CHECK(!manager.displayAll(), "one target that fails makes the push a failure");
    CHECK(pushed.size() == 3 && pushed[0] == "display:first" && pushed[1] == "display:failing" && pushed[2] == "display:last", "and the target behind it is still pushed");

    failing.setEnabled(false);
    pushed.clear();
    CHECK(manager.displayAll() && pushed.size() == 2, "a target that would fail is not pushed while it is disabled, and fails nothing");

    first.setEnabled(false);
    last.setEnabled(false);
    pushed.clear();
    CHECK(manager.displayAll() && pushed.empty(), "with every target disabled there is nothing to push, which is not a failure");

    failing.setEnabled(true);
    pushed.clear();
    CHECK(!manager.displayAll() && pushed.size() == 1 && pushed[0] == "display:failing", "the only enabled target failing is a failure");

    first.setEnabled(true);
    pushed.clear();
    CHECK(manager.removeRenderTarget(&failing) && manager.displayAll() && pushed.size() == 1 && pushed[0] == "display:first", "with the failing target removed the push succeeds again");
}

// The order of the targets, as the names of all of them in a row
static std::string orderOf(const RenderManager &manager)
{
    std::string order;
    for (uint8_t i = 0; i < manager.getRenderTargetCount(); i++)
    {
        order += manager.getRenderTarget(i)->getName();
    }
    return order;
}

// The registry at its ends: nothing registered, every place taken, the first and the last target
static void testRegistryEdges()
{
    printf("RenderManager: the ends of the registry\n");

    RenderManager manager;
    FakeRenderTarget a("a"), b("b"), c("c"), x("x");

    CHECK(!manager.removeRenderTarget(nullptr) && !manager.removeRenderTarget(&a), "nothing can be removed from an empty manager, not even no target");
    CHECK(manager.getRenderTarget(0) == nullptr && manager.getRenderTarget(255) == nullptr, "an empty manager has no target at any index");
    manager.clearRenderTargets();
    manager.endRenderPass();
    CHECK(manager.getRenderTargetCount() == 0 && !manager.inRenderPass() && manager.displayAll(), "clearing it or ending a pass that never began changes nothing");

    manager.addRenderTarget(&a);
    manager.addRenderTarget(&b);
    manager.addRenderTarget(&c);
    CHECK(!manager.removeRenderTarget(nullptr) && manager.getRenderTargetCount() == 3, "removing no target fails and removes nothing");
    CHECK(manager.getRenderTarget(3) == nullptr && manager.getRenderTarget(255) == nullptr, "the index behind the last target, and index 255, have no target");

    CHECK(manager.insertRenderTarget(&x, 1) && orderOf(manager) == "axbc" && manager.getPrimaryRenderTarget() == &a, "a target inserted at index 1 stands behind the primary, and the others move along");

    manager.beginRenderPass(&b);
    CHECK(manager.removeRenderTarget(&x) && orderOf(manager) == "abc", "a target is removed from between two others");
    CHECK(manager.inRenderPass() && manager.getPassTarget() == &b && manager.getActiveTarget() == &b, "removing a target that is not the one being drawn leaves the pass as it is");
    CHECK(!manager.removeRenderTarget(nullptr) && orderOf(manager) == "abc" && manager.getPassTarget() == &b, "removing no target during a pass fails and leaves the targets and the pass as they are");
    CHECK(manager.removeRenderTarget(&c) && orderOf(manager) == "ab" && manager.getPassTarget() == &b, "so does removing the last target");
    CHECK(manager.removeRenderTarget(&a) && orderOf(manager) == "b" && manager.getPrimaryRenderTarget() == &b && manager.getPassTarget() == &b, "removing the primary makes the next target the primary, which the pass still draws");
    manager.endRenderPass();
    CHECK(manager.removeRenderTarget(&b) && manager.getRenderTargetCount() == 0 && manager.getPrimaryRenderTarget() == nullptr && manager.getActiveTarget() == nullptr, "with the last target removed there is no primary and no active target");
    CHECK(manager.addRenderTarget(&c) && manager.addRenderTarget(&a) && orderOf(manager) == "ca", "targets that were removed can be added again, in a new order");

    // Every place taken
    RenderManager full;
    FakeRenderTarget many[RenderManager::MAX_RENDER_TARGETS] = {{"0"}, {"1"}, {"2"}, {"3"}, {"4"}, {"5"}, {"6"}, {"7"}};
    for (uint8_t i = 0; i < RenderManager::MAX_RENDER_TARGETS; i++)
    {
        full.addRenderTarget(&many[i]);
    }
    CHECK(RenderManager::MAX_RENDER_TARGETS == 8 && orderOf(full) == "01234567", "a manager holds eight targets, in the order they were added");
    CHECK(!full.insertRenderTarget(&x, 0) && !full.insertRenderTarget(&x, 4) && !full.insertRenderTarget(&x, 8) && !full.insertRenderTarget(&x, 255), "a full manager takes no further target at any index");
    CHECK(orderOf(full) == "01234567", "and keeps the targets it has where they are");

    CHECK(full.removeRenderTarget(&many[0]) && orderOf(full) == "1234567", "removing the first of eight moves the other seven up");
    CHECK(full.insertRenderTarget(&x, 0) && orderOf(full) == "x1234567", "the place that is free again is taken by a target inserted at the front, which moves all seven back");
    CHECK(full.removeRenderTarget(&many[7]) && orderOf(full) == "x123456" && full.getRenderTarget(7) == nullptr, "removing the last of eight leaves seven and no target at index 7");

    full.clearRenderTargets();
    CHECK(full.getRenderTarget(0) == nullptr && full.addRenderTarget(&many[5]) && full.getPrimaryRenderTarget() == &many[5], "a cleared manager has no target left at index 0 and takes targets again, the first of them as the primary");
}

// Registering and removing targets, the render pass and the capacity of a manager
static void testRegistry()
{
    printf("RenderManager behaviour\n");
    RenderManager m;
    FakeRenderTarget a("A"), b("B"), c("C", false);

    CHECK(m.getRenderTargetCount() == 0, "starts empty");
    CHECK(m.getPrimaryRenderTarget() == nullptr, "no primary when empty");
    CHECK(m.getActiveTarget() == nullptr, "no active target when empty");
    CHECK(!m.inRenderPass(), "not in a pass initially");
    CHECK(m.getPassTarget() == nullptr, "pass target null outside a pass");

    CHECK(m.addRenderTarget(&a), "add A");
    CHECK(m.addRenderTarget(&b), "add B");
    CHECK(!m.addRenderTarget(&a), "duplicate add rejected");
    CHECK(m.addRenderTarget(&c), "add C (disabled)");
    CHECK(m.getRenderTargetCount() == 3, "three registered");
    CHECK(m.getPrimaryRenderTarget() == &a, "A is primary");
    CHECK(m.getActiveTarget() == &a, "active falls back to primary");

    // Pass nomination
    m.beginRenderPass(&b);
    CHECK(m.inRenderPass(), "in a pass after begin");
    CHECK(m.getActiveTarget() == &b, "active follows nomination");
    CHECK(m.getPassTarget() == &b, "pass target is B");
    m.endRenderPass();
    CHECK(!m.inRenderPass(), "pass ended");
    CHECK(m.getActiveTarget() == &a, "active back to primary");

    // Primary stays the layout authority even when disabled
    a.setEnabled(false);
    CHECK(m.getActiveTarget() == &a, "disabled primary is still the layout authority");
    a.setEnabled(true);

    // displayAll skips disabled targets
    pushed.clear();
    CHECK(m.displayAll(), "displayAll succeeds");
    CHECK(pushed.size() == 2, "displayAll pushed only the two enabled targets");
    CHECK(pushed[0] == "display:A" && pushed[1] == "display:B", "pushed A and B, not C");

    // Removing the active target must clear the nomination
    m.beginRenderPass(&b);
    CHECK(m.removeRenderTarget(&b), "remove B while it is active");
    CHECK(!m.inRenderPass(), "removing the active target ends the pass");
    CHECK(m.getActiveTarget() == &a, "active falls back after removal");
    CHECK(m.getRenderTargetCount() == 2, "two left");
    CHECK(m.getRenderTarget(0) == &a && m.getRenderTarget(1) == &c, "order preserved after shift");
    CHECK(m.getRenderTarget(2) == nullptr, "out-of-range index is null");

    // Removing a non-member
    CHECK(!m.removeRenderTarget(&b), "removing a non-member fails");

    // clear resets the nomination too
    m.beginRenderPass(&a);
    m.clearRenderTargets();
    CHECK(m.getRenderTargetCount() == 0, "cleared");
    CHECK(!m.inRenderPass(), "clear ends any pass");

    // Capacity
    RenderManager full;
    FakeRenderTarget many[RenderManager::MAX_RENDER_TARGETS + 1] = {{"0"}, {"1"}, {"2"}, {"3"}, {"4"}, {"5"}, {"6"}, {"7"}, {"8"}};
    for (uint8_t i = 0; i < RenderManager::MAX_RENDER_TARGETS; i++)
    {
        full.addRenderTarget(&many[i]);
    }
    CHECK(full.getRenderTargetCount() == RenderManager::MAX_RENDER_TARGETS, "fills to capacity");
    CHECK(!full.addRenderTarget(&many[RenderManager::MAX_RENDER_TARGETS]), "rejects past capacity");
    CHECK(!full.addRenderTarget(nullptr), "rejects null");
}

// insertRenderTarget() at the front, as M1Shield::begin() uses it when it is called again
static void testOrderedInsert()
{
    printf("Ordered insert keeps the layout authority at index 0\n");

    RenderManager im;
    FakeRenderTarget panel("panel");
    FakeRenderTarget mirror("mirror");
    FakeRenderTarget replacement("replacement");

    im.addRenderTarget(&panel);
    im.addRenderTarget(&mirror);
    CHECK(im.getPrimaryRenderTarget() == &panel, "panel starts as primary");

    // What M1Shield::begin() does when it is called a second time.
    im.removeRenderTarget(&panel);
    CHECK(im.getPrimaryRenderTarget() == &mirror, "removing the panel promotes the mirror");

    CHECK(im.insertRenderTarget(&replacement, 0), "replacement inserts at the front");
    CHECK(im.getPrimaryRenderTarget() == &replacement, "replacement is primary, not appended past the mirror");
    CHECK(im.getRenderTarget(1) == &mirror, "the mirror shifted along rather than being displaced");
    CHECK(im.getRenderTargetCount() == 2, "count is right after the insert");

    CHECK(!im.insertRenderTarget(&replacement, 0), "inserting a duplicate is rejected");
    CHECK(!im.insertRenderTarget(nullptr, 0), "inserting null is rejected");

    FakeRenderTarget tail("tail");
    CHECK(im.insertRenderTarget(&tail, 99), "an index past the end clamps to the end");
    CHECK(im.getRenderTarget(2) == &tail, "clamped insert landed last");
}

int main()
{
    testRegistry();
    testRenderTargetDefaults();
    testDisplayAllResults();
    testRegistryEdges();
    testOrderedInsert();

    return checkSummary();
}
