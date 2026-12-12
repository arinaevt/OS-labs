#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

typedef enum {
    JSON_NULL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct {
    char* key;
    size_t key_size;
    struct JsonValue* value;
} JsonPair;

typedef struct JsonValue JsonValue;

struct JsonValue{
    JsonType type;
    union{
        int number;
        struct{
            char* str;
            size_t str_size;
        };
        struct{
            struct JsonValue** items;
            size_t items_size;
            int item_count;
        };
        struct{
            JsonPair* pairs;
            size_t pairs_size;
            int pair_count;
        };
    };
};

JsonValue* json_parse(const char* text);
void json_free(JsonValue* value);

int json_is_null(const JsonValue* v);
int json_is_number(const JsonValue* v);
int json_is_string(const JsonValue* v);
int json_is_array(const JsonValue* v);
int json_is_object(const JsonValue* v);

int json_as_number(const JsonValue* v);
const char* json_as_string(const JsonValue* v);
int json_array_size(const JsonValue* v);
JsonValue* json_array_get(const JsonValue* v, int index);
JsonValue* json_object_get(const JsonValue* v, const char* key);

#endif