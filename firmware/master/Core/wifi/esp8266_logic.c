//
// Created by Trần Minh Khải on 24/10/25.
//
#include <malloc.h>
#include "esp8266_logic.h"
#include "esp8266_command.h"
#include "esp8266_signal.h"
#include "stm32f1xx.h"

// Variable definitions

void process_esp8266_signal(esp8266_signal_queue* sig_queue){
  // 1. check if the signal queue is empty
  if (esp8266_signal_queue_is_empty(sig_queue)) return;

  // 2. read the front of the fifo
  esp8266_signal * sig = malloc(sizeof(struct  esp8266_signal));
  esp8266_signal_queue_read(sig_queue, sig);

  switch (sig->type) {
    case esp8266_signal_at_command:
      at_command_processor(sig);
      break;
    case esp8266_signal_at_response:
      at_response_processor(sig);
      break;
    case esp8266_signal_esp_at_report:
      esp_at_report_processor(sig);
      break;
    default:
      free(sig);
      return;
  }
  free(sig);
}
void at_command_processor(esp8266_signal * sig){
  switch (sig->message) {
    case esp8266_message_command_at:
      handle_at_command_at(sig);
      break;
    case esp8266_message_command_cwmode:
      handle_at_command_cwmode(sig);
      break;
    case esp8266_message_command_cwstate:
      handle_at_command_cwstate(sig);
      break;
    case esp8266_message_command_cwjap:
      handle_at_command_cwjap(sig);
      break;
    case esp8266_message_command_cwlap:
      handle_at_command_cwlap(sig);
      break;
    case esp8266_message_command_cwqap:
      handle_at_command_cwqap(sig);
      break;
    case esp8266_message_command_cipstart:
      handle_at_command_cipstart(sig);
      break;
    case esp8266_message_command_cipsend:
      handle_at_command_cipsend(sig);
      break;
    case esp8266_message_command_cipclose:
      handle_at_command_cipclose(sig);
      break;
    case esp8266_message_command_cipmux:
      handle_at_command_cipmux(sig);
      break;
    case esp8266_message_command_cipserver:
      handle_at_command_cipserver(sig);
      break;
    case esp8266_message_command_undifined:
    default:
      return;
  }
}
void at_response_processor(esp8266_signal * sig){
  switch (sig->message) {
    case esp8266_message_response_ok:
      handle_at_response_ok(sig);
      break;
    case esp8266_message_response_error:
      handle_at_response_error(sig);
      break;
    case esp8266_message_response_send_ok:
      handle_at_response_send_ok(sig);
      break;
    case esp8266_message_response_send_fail:
      handle_at_response_send_fail(sig);
      break;
    case esp8266_message_response_set_ok:
      handle_at_response_set_ok(sig);
      break;
    case esp8266_message_response_detail_at:
      handle_at_response_detail_at(sig);
      break;
    case esp8266_message_response_detail_cwmode:
      handle_at_response_detail_cwmode(sig);
      break;
    case esp8266_message_response_detail_cwstate:
      handle_at_response_detail_cwstate(sig);
      break;
    case esp8266_message_response_detail_cwjap:
      handle_at_response_detail_cwjap(sig);
      break;
    case esp8266_message_response_detail_cwlap:
      handle_at_response_detail_cwlap(sig);
      break;
    case esp8266_message_response_detail_cwqap:
      handle_at_response_detail_cwqap(sig);
      break;
    case esp8266_message_response_detail_cipstart:
      handle_at_response_detail_cipstart(sig);
      break;
    case esp8266_message_response_detail_cipsend:
      handle_at_response_detail_cipsend(sig);
      break;
    case esp8266_message_response_detail_cipclose:
      handle_at_response_detail_cipclose(sig);
      break;
    case esp8266_message_response_detail_cipmux:
      handle_at_response_detail_cipmux(sig);
      break;
    case esp8266_message_response_detail_cipserver:
      handle_at_response_detail_cipserver(sig);
      break;
    default:
      return;
  }
}
void esp_at_report_processor(esp8266_signal * sig){
  switch (sig->message) {
    case esp8266_message_report_ready:
      handle_esp_report_ready(sig);
      break;
    case esp8266_message_report_busy_p:
      handle_esp_report_busy_p(sig);
      break;
    case esp8266_message_report_wifi_connected:
      handle_esp_report_wifi_connected(sig);
      break;
    case esp8266_message_report_wifi_got_ip:
      handle_esp_report_wifi_got_ip(sig);
      break;
    case esp8266_message_report_wifi_disconnected:
      handle_esp_report_wifi_disconnected(sig);
      break;
    case esp8266_message_report_network_connection_established:
      handle_esp_report_network_connection_established(sig);
      break;
    case esp8266_message_report_network_connection_closed:
      handle_esp_report_network_connection_closed(sig);
      break;
    case esp8266_message_report_sta_connected:
      handle_esp_report_sta_connected(sig);
      break;
    case esp8266_message_report_dist_sta_ip:
      handle_esp_report_dist_sta_ip(sig);
      break;
    case esp8266_message_report_sta_disconnected:
      handle_esp_report_sta_disconnected(sig);
      break;
    case esp8266_message_report_waiting_data:
      handle_esp_report_waiting_data(sig);
      break;
    case esp8266_message_report_recv_x_bytes:
      handle_esp_report_recv_x_bytes(sig);
      break;
    case esp8266_message_report_ipd_packet:
      handle_esp_report_ipd_packet(sig);
      break;
    case esp8266_message_report_other:
      handle_esp_report_other(sig);
      break;
    default:
      return;
  }
}

// ========== AT Command Handlers ==========
__attribute__((weak)) void handle_at_command_at(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cwmode(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cwstate(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cwjap(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cwlap(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cwqap(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cipstart(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cipsend(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cipclose(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cipmux(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_command_cipserver(esp8266_signal * sig) { (void)sig; }

// ========== AT Response Handlers ==========
__attribute__((weak))void handle_at_response_ok(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_error(esp8266_signal * sig) { (void)sig;}
__attribute__((weak)) void handle_at_response_send_ok(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_send_fail(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_set_ok(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_at(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cwmode(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cwstate(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cwjap(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cwlap(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cwqap(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cipstart(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cipsend(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cipclose(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cipmux(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_at_response_detail_cipserver(esp8266_signal * sig) { (void)sig; }

// ========== ESP-AT Report Handlers ==========
__attribute__((weak)) void handle_esp_report_ready(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_busy_p(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_wifi_connected(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_wifi_got_ip(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_wifi_disconnected(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_network_connection_established(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_network_connection_closed(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_sta_connected(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_dist_sta_ip(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_sta_disconnected(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_waiting_data(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_recv_x_bytes(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_ipd_packet(esp8266_signal * sig) { (void)sig; }
__attribute__((weak)) void handle_esp_report_other(esp8266_signal * sig) { (void)sig; }