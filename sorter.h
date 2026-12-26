#ifndef SORTER_H
#define SORTER_H
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { BELT_MS = 1500, GATE_MS = 800, HOME_MS = 500 };
typedef enum { READY, TRAVEL, DIVERT, RETURNING } Phase;
typedef enum { LEFT_BIN, RIGHT_BIN, STRAIGHT_BIN } Lane;
typedef struct { uint8_t mm; bool blue; } Item;
typedef struct {
    Phase phase;
    Lane lane;
    Item item;
    uint32_t since;
    uint32_t count[3];
    bool stopped;
} Sorter;
typedef struct {
    Item input;
    bool load, reset, stop;
} Events;

Item measure_item(uint16_t color, uint16_t size);
Lane classify(Item item);
void advance(Sorter *s, Events e, uint32_t now);
void stop_irq(void);
void start_line(void);
Events read_panel(void);
void actuate(const Sorter *s);
void render_panel(const Sorter *s, uint32_t age);
#ifdef __cplusplus
}
#endif
#endif
