//
// Created by Trần Minh Khải on 23/10/25.
//
#include <stdio.h>
#include "esp8266_signal.h"

int esp8266_signal_init(esp8266_signal * sig, const enum esp8266_signal_type t, const enum esp8266_message msg, const int param_num){
  if (sig == NULL) return -1;
  if (param_num > 0){
    str_array_init(&sig->parameters, param_num);
    if (sig->parameters.array == NULL)
      return -1;
  } else {
    // Initialize parameters to an empty state
    sig->parameters.array = NULL;
    sig->parameters.size = 0;
  }
  sig->type = t;
  sig->message = msg;
  return 0;
}

void esp8266_signal_free(esp8266_signal * sig){
  if (sig == NULL) return;
  str_array_free(&sig->parameters);
}
