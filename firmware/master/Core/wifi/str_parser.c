//
// Created by Trần Minh Khải on 17/10/25.
//
#include "str_parser.h"
#include "stdio.h"

int split_lines(char *buffer, char lines[MAX_LINES][MAX_LINE_LEN]) {
  int count = 0;
  char *start = buffer;
  char *pos;

  while ((pos = strstr(start, newline)) != NULL) {
    size_t len = pos - start;
    if (len >= MAX_LINE_LEN)
      len = MAX_LINE_LEN - 1;

    strncpy(lines[count], start, len);
    lines[count][len] = '\0';
    count++;

    if (count >= MAX_LINES)
      break;

    start = pos + 2; // bỏ qua "\r\n"
  }

  // phần cuối cùng (nếu không có \r\n ở cuối)
  if (*start && count < MAX_LINES) {
    strncpy(lines[count], start, MAX_LINE_LEN - 1);
    lines[count][MAX_LINE_LEN - 1] = '\0';
    count++;
  }

  return count;
}

esp8266_signal parse_line(const char * line){
  esp8266_signal sig = at_command_detector(line);
  if (sig.message != esp8266_message_null){
    return sig;
  }
  esp8266_signal_free(&sig);

  sig = at_response_detector(line);
  if (sig.message != esp8266_message_null){
    return sig;
  }
  esp8266_signal_free(&sig);

  sig = esp_at_report_detector(line);
  if (sig.message != esp8266_message_null){
    return sig;
  }
  esp8266_signal_free(&sig);

  return sig;
}

esp8266_signal at_command_detector(const char * line){
  esp8266_signal new_sig;
  esp8266_signal_init(&new_sig, esp8266_signal_at_command, esp8266_message_null, 0);

  if (line == NULL) return new_sig;

  char * ptr;
  ptr = strstr(line, "AT");
  if (ptr == NULL){
    return new_sig;
  }

  if (strstr(line, "CWMODE") != NULL){
    new_sig.message = esp8266_message_command_cwmode;
  }
  else if (strstr(line, "CWSTATE?") != NULL){
    new_sig.message = esp8266_message_command_cwstate;
  }
  else if (strstr(line, "CWJAP") != NULL){
    new_sig.message = esp8266_message_command_cwjap;
  }
  else if (strstr(line, "CWLAP") != NULL){
    new_sig.message = esp8266_message_command_cwlap;
  }
  else if (strstr(line, "CWQAP") != NULL){
    new_sig.message = esp8266_message_command_cwqap;
  }
  else if (strstr(line, "CIPSTART") != NULL){
    new_sig.message = esp8266_message_command_cipstart;
  }
  else if (strstr(line, "CIPSEND") != NULL){
    new_sig.message = esp8266_message_command_cipsend;
  }
  else if (strstr(line, "CIPCLOSE") != NULL){
    new_sig.message = esp8266_message_command_cipclose;
  }
  else if (strstr(line, "CIPMUX") != NULL){
    new_sig.message = esp8266_message_command_cipmux;
  }
  else if (strstr(line, "CIPSERVER") != NULL){
    new_sig.message = esp8266_message_command_cipserver;
  }
  else {
    if (strstr(line, "AT+") != NULL){
      new_sig.message = esp8266_message_command_undifined;
    }
    else {
      new_sig.message = esp8266_message_command_at;
    }
  }

  return new_sig;
}

esp8266_signal at_response_detector(const char * line){
  esp8266_signal new_sig;
  esp8266_signal_init(&new_sig, esp8266_signal_at_response, esp8266_message_null, 0);

  if (line == NULL) return new_sig;

  if ((strchr(line, '+')  != NULL && strstr(line, "AT") == NULL) && at_response_detail_parser(line, &new_sig) == 0) return new_sig;
  else {
    if  (strstr(line, "ERROR") != NULL) new_sig.message = esp8266_message_response_error;
    else if (strstr(line, "SEND OK") != NULL) new_sig.message = esp8266_message_response_send_ok;
    else if (strstr(line, "SEND FAIL") != NULL) new_sig.message = esp8266_message_response_send_fail;
    else if (strstr(line, "SET OK") != NULL) new_sig.message = esp8266_message_response_set_ok;
    else if (strstr(line, "OK") != NULL) new_sig.message = esp8266_message_response_ok;
  }

  return new_sig;
}

int at_response_detail_parser(const char * line, esp8266_signal * sig){
  char * ptr = strchr(line, '+');
  if (ptr == NULL) return -1;

  if (strstr(ptr + 1, "CWSTATE")){
    esp8266_signal_init(sig, esp8266_signal_at_response, esp8266_message_response_detail_cwstate, 2);
    char param1[5];
    char param2[100];
    sscanf(ptr, "+CWSTATE:%1[^,],\"%50[^\"]\"", param1, param2);
    str_array_assign(&sig->parameters, param1, 0);
    str_array_assign(&sig->parameters, param2, 1);

    return 0;
  }
  else if (strstr(ptr, "CWLAP")){
    esp8266_signal_init(sig, esp8266_signal_at_response, esp8266_message_response_detail_cwlap, 11);
    char param0[3];
    char param1[50];
    char param2[5];
    char param3[50];
    char param4[18];
    char param5[3];
    char param6[3];
    char param7[3];
    char param8[3];
    char param9[3];
    char param10[3];

    sscanf(ptr,
                         "+CWLAP:("         // Khớp với phần đầu cố định
                         "%[^,],"           // 1. (ecn)
                         "%*c%[^\"]%*c,"  // 2. (ssid) Bỏ qua ", đọc đến ", bỏ qua ", và đọc ,
                         "%[^,],"           // 3. (rssi)
                         "%*c%[^\"]%*c,"  // 4. (mac) Bỏ qua ", đọc đến ", bỏ qua ", và đọc ,
                         "%[^,],"           // 5. (channel)
                         "%[^,],"           // 6. (freq_offset)
                         "%[^,],"           // 7. (freq_cal)
                         "%[^,],"           // 8. (pairwise_cipher)
                         "%[^,],"           // 9. (group_cipher)
                         "%[^,],"           // 10. (bgn)
                         "%[^)])",          // 11. (wps) Đọc đến dấu ')'

            // Danh sách 11 biến để lưu kết quả
                         param0, param1, param2, param3,
                         param4, param5, param6, param7,
                         param8, param9, param10
    );

    str_array_assign(&sig->parameters, param0, 0);
    str_array_assign(&sig->parameters, param1, 1);
    str_array_assign(&sig->parameters, param2, 2);
    str_array_assign(&sig->parameters, param3, 3);
    str_array_assign(&sig->parameters, param4, 4);
    str_array_assign(&sig->parameters, param5, 5);
    str_array_assign(&sig->parameters, param6, 6);
    str_array_assign(&sig->parameters, param7, 7);
    str_array_assign(&sig->parameters, param8, 8);
    str_array_assign(&sig->parameters, param9, 9);
    str_array_assign(&sig->parameters, param10, 10);

    return 0;

  }

  return -1;
}

esp8266_signal esp_at_report_detector(const char * line){
  esp8266_signal new_sig;
  esp8266_signal_init(&new_sig, esp8266_signal_esp_at_report, esp8266_message_null, 0);

  if (line == NULL) return new_sig;

  if (strstr(line, "ready") != NULL) new_sig.message = esp8266_message_report_ready;
  else if (strstr(line, "busy p...") != NULL) new_sig.message = esp8266_message_report_busy_p;
  else if (strstr(line, "WIFI CONNECTED") != NULL) new_sig.message = esp8266_message_report_wifi_connected;
  else if (strstr(line, "WIFI GOT IP") != NULL) new_sig.message = esp8266_message_report_wifi_got_ip;
  else if (strstr(line, "WIFI DISCONNECT") != NULL) new_sig.message = esp8266_message_report_wifi_disconnected;
  else if (strstr(line, ">") != NULL) new_sig.message = esp8266_message_report_waiting_data;
  else at_report_with_parameter_parser(line, &new_sig);

  if (new_sig.message == esp8266_message_null){
    esp8266_signal_init(&new_sig, esp8266_signal_esp_at_report, esp8266_message_report_other, 1);
    str_array_assign(&new_sig.parameters, line, 0);
  }

  return new_sig;
}

int at_report_with_parameter_parser(const char * line, esp8266_signal * sig){
  if (line == NULL || sig == NULL) return -1;

  if (strstr(line, "CLOSED") != NULL){
    if (esp8266_signal_init(sig, esp8266_signal_esp_at_report, esp8266_message_report_network_connection_closed, 1))
      return -1;
    char l[5];
    sscanf(line, "%4[^,]", l);
    str_array_assign(&sig->parameters, l, 0);
    return 0;
  }
  else if (strstr(line, "+IPD") != NULL){
    if (esp8266_signal_init(sig, esp8266_signal_esp_at_report, esp8266_message_report_ipd_packet, 3))
      return -1;
    const char *p = line;
    char link_id[3];
    char length[5];

    // Kiểm tra chuỗi bắt đầu đúng định dạng
    if (strncmp(p, "+IPD,", 5) != 0)
      return -1;
    p += 5;

    // Tìm dấu phẩy đầu tiên -> lấy link_id
    const char *comma1 = strchr(p, ',');
    if (comma1 == NULL) return -1;
    size_t len1 = comma1 - p;
    strncpy(link_id, p, len1);
    link_id[len1] = '\0';

    // Tìm dấu phẩy thứ hai -> lấy length
    const char *comma2 = strchr(comma1 + 1, ':');
    if (comma2 == NULL) return -1;
    size_t len2 = comma2 - (comma1 + 1);
    strncpy(length, comma1 + 1, len2);
    length[len2] = '\0';

    char * data = (char*) malloc(atoi(length) * sizeof(char) + 1);

    // Lấy toàn bộ phần sau dấu ':'
    strcpy(data, comma2 + 1);
    str_array_assign(&sig->parameters, link_id, 0);
    str_array_assign(&sig->parameters, length, 1);
    str_array_assign(&sig->parameters, data, 2);
    free(data); data = NULL;
    return 0;
  }
  else if (strstr(line, "+STA_CONNECTED") != NULL){
    if (esp8266_signal_init(sig, esp8266_signal_esp_at_report, esp8266_message_report_sta_connected, 1))
      return -1;
    char * ptr = strstr(line, "+STA_CONNECTED");
    char mac[18];
    sscanf(ptr, "+STA_CONNECTED:\"%[^\"]", mac);
    str_array_assign(&sig->parameters, mac, 0);
    return 0;
  }
  else if (strstr(line, "+DIST_STA_IP") != NULL){

    if (esp8266_signal_init(sig, esp8266_signal_esp_at_report, esp8266_message_report_dist_sta_ip, 2))
      return -1;

    char * ptr = strstr(line, "+DIST_STA_IP");
    char mac[18];
    char ip[18];
    const char format[] = "+DIST_STA_IP:\"%[^\"]\",\"%[^\"]\"";
    sscanf(ptr, format, mac, ip);

    str_array_assign(&sig->parameters, mac, 0);
    str_array_assign(&sig->parameters, ip, 1);

  }
  else if (strstr(line, "+STA_DISCONNECTED") != NULL){
    if (esp8266_signal_init(sig, esp8266_signal_esp_at_report, esp8266_message_report_sta_disconnected, 1))
      return -1;
    char * ptr = strstr(line, "+STA_DISCONNECTED");
    char mac[18];
    sscanf(ptr, "+STA_DISCONNECTED:\"%[^\"]", mac);
    str_array_assign(&sig->parameters, mac, 0);
    return 0;
  }
  else if (strstr(line, "Recv") != NULL){
    if (esp8266_signal_init(sig, esp8266_signal_esp_at_report, esp8266_message_report_recv_x_bytes, 1))
      return -1;
    char * ptr = strstr(line, "Recv");
    char n[5];
    sscanf(ptr, "Recv %s bytes", n);

    str_array_assign(&sig->parameters, n, 0);
    return 0;
  }
  else if (strstr(line, "CONNECT") != NULL){
    if (esp8266_signal_init(sig, esp8266_signal_esp_at_report, esp8266_message_report_network_connection_established, 1))
      return -1;
    char l[5];
    sscanf(line, "%4[^,]", l);
    str_array_assign(&sig->parameters, l, 0);
    return 0;
  }

  return -1;
}

