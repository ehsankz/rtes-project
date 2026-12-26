#ifndef ACC_H
#define ACC_H
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef enum { WAITING, CLEAR_ROAD, BRAKE, FAULT } Safety;
typedef enum { IDLE, CRUISE, FOLLOW } Motion;
typedef struct {
    Safety safety;
    Motion motion;
    int speed;
    bool rain;
} Controller;
typedef struct {
    uint32_t time_ms;
    int cm;
    bool seen;
} Sample;

void step_acc(Controller *c, Sample s, uint32_t now, bool run, bool mode);
void start_tasks(void);
void trigger_ping(void);
bool button_event(int pin);
void lamps(int green, int amber, int red);
void dashboard(Controller c, int cm);
#ifdef __cplusplus
}
#endif
#endif
