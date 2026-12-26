#include <assert.h>
#include <stdio.h>
#include "../acc.h"

static Controller c;
static void tick(int cm, bool start, bool mode) {
    Sample sample = {100, cm, true};
    step_acc(&c, sample, 110, start, mode);
}

int main(void) {
    Sample missing = {0};
    step_acc(&c, missing, 250, true, false);
    assert(c.safety == WAITING && !c.speed);
    step_acc(&c, missing, 251, false, false);
    assert(c.safety == FAULT);
    tick(200, true, false);
    assert(c.motion == IDLE && c.safety == CLEAR_ROAD);
    tick(49, true, false);
    assert(c.motion == IDLE);
    tick(200, true, false);
    for (int i = 0; i < 100; ++i) tick(200, false, false);
    assert(c.motion == CRUISE && c.speed == 90);
    tick(120, false, false);
    assert(c.motion == CRUISE);
    tick(119, false, false);
    assert(c.motion == FOLLOW);
    tick(129, false, false);
    assert(c.motion == FOLLOW);
    tick(130, false, false);
    assert(c.motion == CRUISE);
    tick(150, false, true);
    assert(c.rain && c.motion == FOLLOW && c.speed == 87);
    for (int i = 0; i < 40; ++i) tick(200, false, false);
    assert(c.speed == 60);
    tick(36, false, false);
    assert(c.speed == 57 && c.motion == FOLLOW);
    tick(35, true, true);
    assert(c.safety == BRAKE && c.speed == 0);
    tick(49, true, false);
    assert(c.safety == BRAKE);
    tick(50, false, false);
    assert(c.safety == BRAKE);
    tick(50, true, false);
    assert(c.safety == CLEAR_ROAD && c.motion == IDLE);
    tick(50, true, false);
    assert(c.motion == FOLLOW && c.speed == 1);
    Sample wrapped = {UINT32_MAX - 100, 220, true};
    step_acc(&c, wrapped, 149, false, false);
    assert(c.safety == CLEAR_ROAD);
    step_acc(&c, wrapped, 150, false, false);
    assert(c.safety == FAULT && c.speed == 0);
    tick(401, true, false);
    assert(c.safety == FAULT);
    tick(250, true, false);
    tick(250, true, false);
    tick(250, true, false);
    assert(c.motion == IDLE && !c.speed);
    puts("ACC boundary and transition tests passed");
}
