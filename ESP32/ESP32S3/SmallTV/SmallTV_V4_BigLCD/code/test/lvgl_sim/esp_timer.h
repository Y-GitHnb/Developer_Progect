#include <stdint.h>
extern uint32_t simTime;
static inline uint64_t esp_timer_get_time(void){return 1000ULL*simTime;}
