//
// Created by Trần Minh Khải on 24/10/25.
//

#ifndef ESP01_ESP8266_COMMAND_H
#define ESP01_ESP8266_COMMAND_H

#include "stm32f1xx.h"
#include "esp8266_signal.h"
#include "esp8266_command.h"
#include "str_queue.h"

extern UART_HandleTypeDef * esp8266_uart;

void esp8266_init(UART_HandleTypeDef* huart);
void esp8266_at               (string_queue *);
void esp8266_at_cwmode        (string_queue * ,char * mode);
void esp8266_at_cwstate       (string_queue *);
void esp8266_at_cwjap         (string_queue *, char * ssid, char * password);
void esp8266_at_cwlap         (string_queue *);
void esp8266_at_cwqap         (string_queue *);
void esp8266_at_cipstart      (string_queue *, char * link_id, char * protocol, char * host, char * port);
void esp8266_at_cipsend       (string_queue *, char * link_id, uint32_t length);
void esp8266_at_cipclose      (string_queue *, char * link_id);
void esp8266_at_cipmux        (string_queue *, int enable);
void esp8266_at_cipserver     (string_queue *, int enable, int port);
void esp8266_command_polling  (string_queue *, uint8_t *);



#endif //ESP01_ESP8266_COMMAND_H
