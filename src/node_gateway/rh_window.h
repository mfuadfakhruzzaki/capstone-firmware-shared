#pragma once
#include <stdbool.h>

// Only the gateway task accesses the window; radio callbacks enqueue frames.
typedef struct {
  bool has_sample;
  float minimum;
} rh_window_t;

static inline void rh_add(rh_window_t *window, float value) {
  if (!window->has_sample || value < window->minimum) window->minimum = value;
  window->has_sample = true;
}

static inline bool rh_take(rh_window_t *window, float *value) {
  if (!window->has_sample) return false;
  *value = window->minimum;
  window->has_sample = false;
  return true;
}
