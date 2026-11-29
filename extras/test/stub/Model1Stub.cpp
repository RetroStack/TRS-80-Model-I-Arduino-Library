/*
 * Model1Stub.cpp - What M1Shield asks of Model1, for native (host) tests
 *
 * Model1.cpp drives the bus through registers and timers and stays off the
 * host. M1Shield asks it two things, and this file answers them the way
 * Model1.cpp does: the refresh timer begin() was given, and TEST* as its port
 * reads. Nothing else of the class is defined, so a source that needs more of
 * it does not link.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "Model1.h"
#include "Model1LowLevel.h"

Model1Class Model1;

Model1Class::Model1Class() : _logger(nullptr),
                             _mutability(false),
                             _nextMemoryRefreshRow(0),
                             _activeRefresh(false),
                             _timer(-1),
                             _warningFlags(0)
{
}

// Keep the refresh timer, which is all of begin() that M1Shield gets to see
void Model1Class::begin(int refreshTimer)
{
    _timer = refreshTimer;
}

int Model1Class::getRefreshTimer() const
{
    return _timer;
}

bool Model1Class::hasActiveTestSignal() const
{
    return Model1LowLevel::readTEST() == LOW;
}
