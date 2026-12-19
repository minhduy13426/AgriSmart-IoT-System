//
// Created by Trần Minh Khải on 20/10/25.
//

#include "str_array.h"
#include "stdlib.h"
#include "string.h"

int str_array_init(str_array* arr, int size){
  if (arr == NULL || size == 0) return -1;
  arr->size = size;
  arr->array = (char**)malloc(size * sizeof(char*));
  if (arr->array == NULL) return -1;
  int i = 0;
  for (;i < arr->size;i++){
    arr->array[i] = NULL;
  }
  return 0;
}

void str_array_free(str_array* arr){
  if (arr == NULL || (int)arr->size < 0) return;
  if (arr->size > 0) {
    int i = 0;
    for (;i < arr->size; i++){
      if (arr->array[i] != NULL)
        free(arr->array[i]);
    }
  }
  free(arr->array);
  arr->array = NULL;
  arr->size = 0;
}

int str_array_assign(str_array* arr, const char * str, const int index){
  if (arr == NULL || arr->array == NULL || str == NULL) return -1;
  if (index < 0 || index >= arr->size) return -1;

  // Giải phóng chuỗi cũ (nếu có)
  if (arr->array[index] != NULL) {
    free(arr->array[index]);
    arr->array[index] = NULL;
  }

  // Cấp phát và sao chép chuỗi mới
  arr->array[index] = malloc(strlen(str) + 1);
  if (arr->array[index] == NULL) return -1;

  strcpy(arr->array[index], str);
  return 0;
}