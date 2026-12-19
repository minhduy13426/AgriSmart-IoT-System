//
// Created by Trần Minh Khải on 23/10/25.
//

#ifndef ESP8266_SIGNAL_H
#define ESP8266_SIGNAL_H

#include "str_array.h"

enum esp8266_signal_type {
    esp8266_signal_at_command = 0,
    esp8266_signal_at_response,
    esp8266_signal_esp_at_report
};

enum esp8266_message{
    esp8266_message_response_ok =0,
    esp8266_message_response_error,
    esp8266_message_response_send_ok,
    esp8266_message_response_send_fail,
    esp8266_message_response_set_ok,
    esp8266_message_report_ready,
    esp8266_message_report_busy_p,
    esp8266_message_report_wifi_connected,
    esp8266_message_report_wifi_got_ip,
    esp8266_message_report_wifi_disconnected,
    esp8266_message_report_network_connection_established,
    esp8266_message_report_network_connection_closed,
    esp8266_message_report_sta_connected,
    esp8266_message_report_dist_sta_ip,
    esp8266_message_report_sta_disconnected,
    esp8266_message_report_waiting_data,
    esp8266_message_report_recv_x_bytes,
    esp8266_message_report_ipd_packet,
    esp8266_message_report_other,
    esp8266_message_command_at,
    esp8266_message_command_cwmode,
    esp8266_message_command_cwstate,
    esp8266_message_command_cwjap,
    esp8266_message_command_cwlap,
    esp8266_message_command_cwqap,
    esp8266_message_command_cipstart,
    esp8266_message_command_cipsend,
    esp8266_message_command_cipclose,
    esp8266_message_command_cipmux,
    esp8266_message_command_cipserver,
    esp8266_message_command_undifined,
    esp8266_message_response_detail_at,
    esp8266_message_response_detail_cwmode,
    esp8266_message_response_detail_cwstate,
    esp8266_message_response_detail_cwjap,
    esp8266_message_response_detail_cwlap,
    esp8266_message_response_detail_cwqap,
    esp8266_message_response_detail_cipstart,
    esp8266_message_response_detail_cipsend,
    esp8266_message_response_detail_cipclose,
    esp8266_message_response_detail_cipmux,
    esp8266_message_response_detail_cipserver,
    esp8266_message_null = -1,
};

extern enum esp8266_message expecting_signal;

typedef struct esp8266_signal{
    enum esp8266_signal_type type;
    enum esp8266_message message;
    str_array parameters;
}esp8266_signal;

int esp8266_signal_init(esp8266_signal * sig, enum esp8266_signal_type t, enum esp8266_message msg, int param_num);
void esp8266_signal_free(esp8266_signal * sig);

#endif //STRING_QUEUE_ESP8266_SIGNAL_H
