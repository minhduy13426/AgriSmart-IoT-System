//
// Created by Trần Minh Khải on 24/10/25.
//

#ifndef ESP01_ESP8266_LOGIC_H
#define ESP01_ESP8266_LOGIC_H

#include "esp8266_command.h"
#include "esp8266_signal.h"
#include "esp8266_signal_queue.h"

#define ESP8266_SIGNAL_QUEUE_SIZE 20;


void process_esp8266_signal(esp8266_signal_queue * sig_queue);
void at_command_processor(esp8266_signal * sig);
void at_response_processor(esp8266_signal * sig);
void esp_at_report_processor(esp8266_signal * sig);

// Handler functions for AT commands
void handle_at_command_at(esp8266_signal * sig);
void handle_at_command_cwmode(esp8266_signal * sig);
void handle_at_command_cwstate(esp8266_signal * sig);
void handle_at_command_cwjap(esp8266_signal * sig);
void handle_at_command_cwlap(esp8266_signal * sig);
void handle_at_command_cwqap(esp8266_signal * sig);
void handle_at_command_cipstart(esp8266_signal * sig);
void handle_at_command_cipsend(esp8266_signal * sig);
void handle_at_command_cipclose(esp8266_signal * sig);
void handle_at_command_cipmux(esp8266_signal * sig);
void handle_at_command_cipserver(esp8266_signal * sig);

// Handler functions for AT responses
void handle_at_response_ok(esp8266_signal * sig);
void handle_at_response_error(esp8266_signal * sig);
void handle_at_response_send_ok(esp8266_signal * sig);
void handle_at_response_send_fail(esp8266_signal * sig);
void handle_at_response_set_ok(esp8266_signal * sig);
void handle_at_response_detail_at(esp8266_signal * sig);
void handle_at_response_detail_cwmode(esp8266_signal * sig);
void handle_at_response_detail_cwstate(esp8266_signal * sig);
void handle_at_response_detail_cwjap(esp8266_signal * sig);
void handle_at_response_detail_cwlap(esp8266_signal * sig);
void handle_at_response_detail_cwqap(esp8266_signal * sig);
void handle_at_response_detail_cipstart(esp8266_signal * sig);
void handle_at_response_detail_cipsend(esp8266_signal * sig);
void handle_at_response_detail_cipclose(esp8266_signal * sig);
void handle_at_response_detail_cipmux(esp8266_signal * sig);
void handle_at_response_detail_cipserver(esp8266_signal * sig);

// Handler functions for ESP-AT reports
void handle_esp_report_ready(esp8266_signal * sig);
void handle_esp_report_busy_p(esp8266_signal * sig);
void handle_esp_report_wifi_connected(esp8266_signal * sig);
void handle_esp_report_wifi_got_ip(esp8266_signal * sig);
void handle_esp_report_wifi_disconnected(esp8266_signal * sig);
void handle_esp_report_network_connection_established(esp8266_signal * sig);
void handle_esp_report_network_connection_closed(esp8266_signal * sig);
void handle_esp_report_sta_connected(esp8266_signal * sig);
void handle_esp_report_dist_sta_ip(esp8266_signal * sig);
void handle_esp_report_sta_disconnected(esp8266_signal * sig);
void handle_esp_report_waiting_data(esp8266_signal * sig);
void handle_esp_report_recv_x_bytes(esp8266_signal * sig);
void handle_esp_report_ipd_packet(esp8266_signal * sig);
void handle_esp_report_other(esp8266_signal * sig);

#endif //ESP01_ESP8266_LOGIC_H
