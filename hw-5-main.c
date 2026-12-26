#include "acc.h"

static Safety supervise(Safety old, Sample s, uint32_t now, bool reset) {
    if (!s.seen) return now > 250 ? FAULT : WAITING;
    if (now - s.time_ms > 250 || s.cm < 2 || s.cm > 400) return FAULT;
    if (s.cm <= 35) return BRAKE;
    if ((old == BRAKE || old == FAULT) && !(reset && s.cm >= 50)) return old;
    return CLEAR_ROAD;
}

void step_acc(Controller *c, Sample s, uint32_t now, bool run, bool mode) {
    Safety previous = c->safety;
    c->safety = supervise(previous, s, now, run);
    if (mode) c->rain = !c->rain;
    if (c->safety != CLEAR_ROAD || previous == BRAKE || previous == FAULT) {
        c->motion = IDLE;
        c->speed = 0;
        return; // A reset must never double as a start.
    }
    if (run) {
        if (c->motion != IDLE) c->motion = IDLE;
        else if (s.cm >= 50) c->motion = CRUISE;
    }
    if (c->motion == IDLE) {
        c->speed = 0;
        return;
    }
    const int gap = c->rain ? 160 : 120;
    const int limit = c->rain ? 60 : 90;
    if (s.cm < gap) c->motion = FOLLOW;
    if (s.cm >= gap + 10) c->motion = CRUISE;

    int target = limit;
    if (c->motion == FOLLOW && s.cm < gap)
        target = limit * (s.cm - 35) / (gap - 35);
    int delta = target - c->speed;
    c->speed += delta > 1 ? 1 : (delta < -3 ? -3 : delta);
}
