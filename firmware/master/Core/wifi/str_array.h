//
// Created by Trần Minh Khải on 20/10/25.
//

#ifndef STRING_QUEUE_STR_ARRAY_H
#define STRING_QUEUE_STR_ARRAY_H

typedef struct str_array{
    int size;
    char ** array;
}str_array;

int str_array_init(str_array* arr, int size);
void str_array_free(str_array* arr);
int str_array_assign(str_array* arr ,const char * str, int index);

#endif //STRING_QUEUE_STR_ARRAY_H
