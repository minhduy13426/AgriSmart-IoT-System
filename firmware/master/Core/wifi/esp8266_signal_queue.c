//
// Created by Trần Minh Khải on 23/10/25.
//

//
// Created by Trần Minh Khải on 23/10/25.
//

#include "esp8266_signal_queue.h"
#include <stdlib.h>
#include <string.h>

// Initialize the signal queue
int esp8266_signal_queue_init(esp8266_signal_queue * queue, int size) {
  if (queue == NULL || size <= 0) return -1;

  queue->front = NULL;
  queue->rear = NULL;
  queue->size = size;
  queue->count = 0;

  return 0;
}

// Free all resources used by the queue
void esp8266_signal_queue_free(esp8266_signal_queue * queue) {
  if (queue == NULL) return;

  signal_node * current = queue->front;
  signal_node * next;

  while (current != NULL) {
    next = current->next;
    esp8266_signal_free(&current->signal);
    free(current);
    current = next;
  }

  queue->front = NULL;
  queue->rear = NULL;
  queue->count = 0;
}

// Add a signal to the queue
int esp8266_signal_queue_add(esp8266_signal_queue * queue, const esp8266_signal * sig) {
  if (queue == NULL || sig == NULL) return -1;

  // Check if the queue is full
  if (esp8266_signal_queue_is_full(queue)) return -1;

  // Allocate new node
  signal_node * new_node = (signal_node*)malloc(sizeof(signal_node));
  if (new_node == NULL) return -1;

  // Initialize the signal in the new node
  int result = esp8266_signal_init(&new_node->signal, sig->type, sig->message, sig->parameters.size);
  if (result != 0) {
    free(new_node);
    return -1;
  }

  // Copy parameters if any
  if (sig->parameters.size > 0 && sig->parameters.array != NULL) {
    for (int i = 0; i < sig->parameters.size; i++) {
      if (sig->parameters.array[i] != NULL) {
        if (str_array_assign(&new_node->signal.parameters, sig->parameters.array[i], i) != 0) {
          esp8266_signal_free(&new_node->signal);
          free(new_node);
          return -1;
        }
      }
    }
  }

  new_node->next = NULL;

  // Add to queue
  if (queue->rear == NULL) {
    // Queue is empty
    queue->front = new_node;
    queue->rear = new_node;
  } else {
    // Add to rear
    queue->rear->next = new_node;
    queue->rear = new_node;
  }

  queue->count++;
  return 0;
}

// Read (and remove) a signal from the queue
int esp8266_signal_queue_read(esp8266_signal_queue * queue, esp8266_signal * sig) {
  if (queue == NULL || sig == NULL) return -1;

  // Check if the queue is empty
  if (esp8266_signal_queue_is_empty(queue)) return -1;

  signal_node * node_to_read = queue->front;

  // Copy signal data
  sig->type = node_to_read->signal.type;
  sig->message = node_to_read->signal.message;

  // Copy parameters
  if (node_to_read->signal.parameters.size > 0) {
    if (str_array_init(&sig->parameters, node_to_read->signal.parameters.size) != 0) {
      goto REMOVE_NODE;
    }

    for (int i = 0; i < node_to_read->signal.parameters.size; i++) {
      if (node_to_read->signal.parameters.array[i] != NULL) {
        if (str_array_assign(&sig->parameters, node_to_read->signal.parameters.array[i], i) != 0) {
          str_array_free(&sig->parameters);
          return -1;
        }
      }
    }
  }

  // Remove node from queue
  REMOVE_NODE:
  queue->front = node_to_read->next;
  if (queue->front == NULL) {
    // Queue is now empty
    queue->rear = NULL;
  }

  // Free the node
  esp8266_signal_free(&node_to_read->signal);
  free(node_to_read);

  queue->count--;
  return 0;
}

// Check if the queue is empty
int esp8266_signal_queue_is_empty(const esp8266_signal_queue * queue) {
  if (queue == NULL) return 1;
  return (queue->count == 0);
}

// Check if the queue is full
int esp8266_signal_queue_is_full(const esp8266_signal_queue * queue) {
  if (queue == NULL) return 1;
  return (queue->count >= queue->size);
}