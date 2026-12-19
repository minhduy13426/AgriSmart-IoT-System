//
// Created by Trần Minh Khải on 20/10/25.
//

#ifndef STRING_QUEUE_STR_QUEUE_H
#define STRING_QUEUE_STR_QUEUE_H


#include "string.h"
#include "stdlib.h"
#include "stdio.h"

typedef struct str_node{
    char * content;
    struct str_node* pNext;
}str_node;

int node_init(str_node * new_node);
int node_assign_str(str_node * n, const char * str);
void node_free(str_node *n);

typedef struct string_queue{
    str_node* front;
    int size;
    int count;
    int is_empty;
    int is_full;
}string_queue;

unsigned int string_queue_get_front_len(string_queue * queue);
void string_queue_update(string_queue * queue);
int string_queue_init(string_queue * queue, int size);
int string_queue_add(string_queue * queue, const char * str);
int string_queue_read(string_queue * queue, char * str);

#endif //STRING_QUEUE_STR_QUEUE_H
