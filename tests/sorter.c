#include "../sorter.h"
#include <assert.h>
#include <stdio.h>

static void cycle(Item item, Lane expected, uint32_t t) {
    Sorter s = {0};
    Events e = {item, true, false, false};
    advance(&s, e, t);
    assert(s.phase == TRAVEL && s.lane == expected);
    // New load and changed inputs must not affect the current item.
    e.input = (Item){90, !item.blue};
    advance(&s, e, t + 1499);
    assert(s.phase == TRAVEL && s.item.mm == item.mm && s.item.blue == item.blue);
    advance(&s, e, t + 1500);
    assert(s.phase == DIVERT && s.lane == expected);
    advance(&s, e, t + 2299);
    assert(s.count[expected] == 0);
    advance(&s, e, t + 2300);
    assert(s.phase == RETURNING && s.count[expected] == 1);
    advance(&s, e, t + 2799);
    assert(s.phase == RETURNING);
    advance(&s, e, t + 2800);
    assert(s.phase == READY && s.count[0] + s.count[1] + s.count[2] == 1);
}

int main(void) {
    assert(!measure_item(2047, 0).blue && measure_item(2048, 0).blue);
    assert(measure_item(0, 0).mm == 10 && measure_item(0, 4095).mm == 90);
    for (int mm = 10; mm <= 90; ++mm) {
        cycle((Item){mm, false}, mm < 50 ? LEFT_BIN : STRAIGHT_BIN, 0);
        cycle((Item){mm, true}, mm < 50 ? RIGHT_BIN : STRAIGHT_BIN, UINT32_MAX-900);
    }
    for (int n = 0; n <= 3; ++n) {
        Sorter s = {0};
        Events e = {{30, false}, true, false, false};
        if (n >= 1) advance(&s, e, 0);
        if (n >= 2) advance(&s, e, 1500);
        if (n >= 3) advance(&s, e, 2300);
        e.stop = e.reset = true;
        advance(&s, e, 2300);
        assert(s.stopped && s.phase == READY && s.count[0] == (n == 3));
        e.stop = e.reset = false;
        advance(&s, e, 3000);
        assert(s.stopped && s.phase == READY);
        e.reset = true;
        advance(&s, e, 4000);
        assert(!s.stopped && s.phase == READY);
        assert(s.count[0] == (n == 3));
    }
    puts("PASS: 162 sorting cycles, ADC boundaries, rollover, stop in all 4 phases");
}
