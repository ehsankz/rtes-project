#include "sorter.h"

Item measure_item(uint16_t color, uint16_t size) {
    Item result = {(uint8_t)(10 + (size * 80u + 2047u) / 4095u), color >= 2048};
    return result;
}

Lane classify(Item item) {
    if (item.mm >= 50) return STRAIGHT_BIN;
    return item.blue ? RIGHT_BIN : LEFT_BIN;
}

static void enter_phase(Sorter *s, Phase phase, uint32_t now) {
    s->phase = phase;
    s->since = now;
}

void advance(Sorter *s, Events e, uint32_t now) {
    // Safety always precedes timers and load requests.
    if (e.stop || s->stopped) {
        s->stopped = e.stop || !e.reset;
        enter_phase(s, READY, now);
        return;
    }
    const uint32_t age = now - s->since;
    switch (s->phase) {
    case READY:
        s->item = e.input;
        s->lane = classify(e.input);
        if (e.load) enter_phase(s, TRAVEL, now);
        break;
    case TRAVEL:
        if (age >= BELT_MS) enter_phase(s, DIVERT, now);
        break;
    case DIVERT:
        if (age >= GATE_MS) {
            ++s->count[s->lane];
            enter_phase(s, RETURNING, now);
        }
        break;
    case RETURNING:
        if (age >= HOME_MS) enter_phase(s, READY, now);
        break;
    }
}
