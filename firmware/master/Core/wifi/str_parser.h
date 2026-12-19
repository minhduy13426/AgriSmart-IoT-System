//
// Created by Trần Minh Khải on 17/10/25.
//

#ifndef STRING_QUEUE_STR_PARSER_H
#define STRING_QUEUE_STR_PARSER_H

#include "string.h"
#include "stdlib.h"
#include "str_array.h"
#include "esp8266_signal.h"


static const char newline[] = "\r\n";

#define MAX_LINES 30      // số dòng tối đa - reduced to save RAM
#define MAX_LINE_LEN 128  // độ dài tối đa mỗi dòng - reduced to save RAM

int split_lines(char *buffer, char lines[MAX_LINES][MAX_LINE_LEN]);

esp8266_signal parse_line(const char * line);
esp8266_signal at_command_detector(const char * line);
esp8266_signal at_response_detector(const char * line);
esp8266_signal esp_at_report_detector(const char * line);

int at_response_detail_parser(const char * line, esp8266_signal * sig);
int at_report_with_parameter_parser(const char * line, esp8266_signal * sig);

#endif //STRING_QUEUE_STR_PARSER_H
