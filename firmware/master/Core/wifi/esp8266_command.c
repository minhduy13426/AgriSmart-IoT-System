//
// Created by Trần Minh Khải on 24/10/25.
//
#include "esp8266_command.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "esp8266_logic.h"

// Variable definitions
UART_HandleTypeDef * esp8266_uart;
uint8_t command_buffer[100];

void esp8266_init(UART_HandleTypeDef* huart) {
    esp8266_uart = huart;
}

void esp8266_at(struct string_queue* cmd_queue){
  sprintf((char*)command_buffer, "AT\r\n");
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cwmode(string_queue * cmd_queue, char * mode){
  sprintf((char*)command_buffer, "AT+CWMODE=%s\r\n", mode);
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cwstate(string_queue* cmd_queue){
  sprintf((char*)command_buffer, "AT+CWSTATE?\r\n");
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cwjap(string_queue * cmd_queue, char * ssid, char * password){
  sprintf((char*)command_buffer, "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, password);
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cwlap(string_queue * cmd_queue){
  sprintf((char*)command_buffer, "AT+CWLAP\r\n");
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cwqap(string_queue * cmd_queue){
  sprintf((char*)command_buffer, "AT+CWQAP\r\n");
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cipstart(string_queue * cmd_queue, char * link_id, char * protocol, char * host, char * port){
  sprintf((char*)command_buffer, "AT+CIPSTART=%s,\"%s\",\"%s\",%s\r\n", link_id, protocol, host, port);
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cipsend(string_queue * cmd_queue, char * link_id, uint32_t data_length){
  if (link_id == NULL){
    sprintf((char*)command_buffer, "AT+CIPSEND=%d\r\n", (int)data_length);
  } else{
    sprintf((char*)command_buffer, "AT+CIPSEND=%s,%d\r\n", link_id, (int)data_length);
  }
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cipclose(string_queue * cmd_queue, char * link_id){
  sprintf((char*)command_buffer, "AT+CIPCLOSE=%s\r\n", link_id);
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cipmux(string_queue * cmd_queue, int enable){
  sprintf((char*)command_buffer, "AT+CIPMUX=%d\r\n", enable);
  string_queue_add(cmd_queue, (char*)command_buffer);
}
void esp8266_at_cipserver(string_queue * cmd_queue, int enable,int port){
  sprintf((char*)command_buffer, "AT+CIPSERVER=%d,%d\r\n", enable, port);
  string_queue_add(cmd_queue, (char*)command_buffer);
}

void esp8266_command_polling(string_queue * cmd_queue, uint8_t * busy){
  if (*(busy)) return;
  if (cmd_queue->is_empty) return;  // Don't process if queue is empty

  char * cmd = (char*) malloc(string_queue_get_front_len(cmd_queue));
  if (cmd == NULL) return;  // Check malloc success

  string_queue_read(cmd_queue, cmd);
  HAL_UART_Transmit(esp8266_uart, (uint8_t *)cmd, strlen(cmd), 100);
  *(busy) = 1;
  free(cmd);
}
