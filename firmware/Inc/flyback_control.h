#ifndef __FLYBACK_CONTROL_H__
#define __FLYBACK_CONTROL_H__

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

// voltage feedback conversion macros
#define HVVS_MAX 0.5
#define HVVS_MIN 0
#define VDDA (float )3.3
#define HV_SET_MIN 150
#define HV_SET_MAX 500
#define HVVS_OPAMP_GAIN 4

// PWM duty cycle macros
#define V_ILIM 0.5
#define PWM_P 720
#define D_MAX 0.2 

constexpr uint16_t adc_meas_min = 0;
constexpr uint16_t adc_meas_max = 0x0fff;
#define ADC_TO_V(x) (((x * 3.3f) / (float) adc_meas_max) / HVVS_OPAMP_GAIN)
#define VHV_OFFSET 0
#define V_TO_VHV(x) ((float )HV_SET_MAX/(float )(HVVS_MAX - HVVS_MIN))*(x - VHV_OFFSET)

// TODO: Fix the fact that `steps_since_armed` can overflow in a couple of hours 
typedef struct {
  uint32_t steps_since_handshake;
  uint32_t steps_since_armed;
} control_system_state_t;


#ifdef __cplusplus
}
#endif
#endif /*__ FLYBACK_CONTROL_H__ */