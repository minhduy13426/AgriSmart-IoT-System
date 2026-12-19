//
// Created by Trần Minh Khải on 20/10/25.
//
#include "str_queue.h"

int node_init(str_node * new_node){
  if (new_node == NULL) return -1;
  new_node->content = NULL;
  new_node->pNext = NULL;
  return 0;
}

int node_assign_str(str_node * n, const char * str){
  if (n == NULL) return -1;
  if (n->content != NULL) {
    free(n->content);
    n->content = NULL;
  }
  n->content = malloc(strlen(str) + 1);
  if (n->content == NULL) return -1;
  strcpy(n->content, str);
  return 0;
}

void node_free(str_node *n ){
  if (n == NULL) return;
  if (n->content != NULL)  {
    free(n->content);
    n->content = NULL;
  }
  n->pNext = NULL;
}

unsigned int string_queue_get_front_len(string_queue * queue){
  if (queue == NULL || queue->is_empty || queue->front == NULL) return 0;
  return strlen(queue->front->content);
}

void string_queue_update(string_queue * queue){
  if (queue == NULL) return;
  queue->is_empty = (queue->count == 0);
  queue->is_full = (queue->count == queue->size);
}

int string_queue_init(string_queue * queue, int size){
  if (queue == NULL) return -1;
  queue->front = NULL;
  queue->size = size;
  queue->count = 0;
  queue->is_empty = 1;
  queue->is_full = 0;
  return 0;
}

int string_queue_add(string_queue * queue, const char * str){
  if (queue == NULL || str == NULL || queue->is_full) return -1;
  str_node * new_node = malloc(sizeof (str_node));
  if (new_node == NULL) return -1;
  node_init(new_node);
  if (node_assign_str(new_node, str) != 0) {
    free(new_node);
    return -1;
  }

  if (queue->front == NULL) queue->front = new_node;
  else{
    str_node * current = queue->front;
    while (current->pNext != NULL) current = (str_node *) current->pNext;
    current->pNext = (struct str_node *) new_node;
  }
  queue->count += 1;
  string_queue_update(queue);
  return 0;
}

int string_queue_read(string_queue * queue, char * str){
  if(queue == NULL || queue->is_empty || str == NULL) return -1;
  str_node* temp = queue->front;
  queue->front = (str_node *) queue->front->pNext;
  queue->count -= 1;
  string_queue_update(queue);
  strcpy(str, temp->content);
  node_free(temp);
  free(temp);
  return 0;
}