//
// Created by Trần Minh Khải on 23/10/25.
//

#ifndef ESP8266_SIGNAL_QUEUE_H
#define ESP8266_SIGNAL_QUEUE_H
#include "esp8266_signal.h"

typedef struct sig_node{
    esp8266_signal signal;
    struct sig_node* next;
}signal_node;

typedef struct signal_queue{
    signal_node * front;
    signal_node * rear;
    int size;
    int count;
}esp8266_signal_queue;

// Queue operations
int esp8266_signal_queue_init(esp8266_signal_queue * queue, int size);
void esp8266_signal_queue_free(esp8266_signal_queue * queue);
int esp8266_signal_queue_add(esp8266_signal_queue * queue, const esp8266_signal * sig);
int esp8266_signal_queue_read(esp8266_signal_queue * queue, esp8266_signal * sig);
int esp8266_signal_queue_is_empty(const esp8266_signal_queue * queue);
int esp8266_signal_queue_is_full(const esp8266_signal_queue * queue);

#endif //ESP8266_SIGNAL_QUEUE_H 
