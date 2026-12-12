#include "parser.h"
#include "basic.h"
#include <string.h>
#include <unistd.h>

typedef struct {
    const char* text;
    int pos;
} Parser;

static void skip_whitespace(Parser* p) {
    while (p->text[p->pos] == ' ' ||
           p->text[p->pos] == '\t' ||
           p->text[p->pos] == '\n' ||
           p->text[p->pos] == '\r') {
        p->pos++;
    }
}

static JsonValue* json_alloc(JsonType type) {
    JsonValue* v = (JsonValue*)my_alloc(sizeof(JsonValue));
    if (!v) return NULL;
    memset(v, 0, sizeof(JsonValue));
    v->type = type;
    return v;
}

static char* parse_string_content(Parser* p, size_t* out_size) {
    if (p->text[p->pos] != '"') return NULL;
    p->pos++;
    
    int start = p->pos;
    while (p->text[p->pos] != '\0' && p->text[p->pos] != '"') {
        if (p->text[p->pos] == '\\') p->pos++;
        p->pos++;
    }
    
    if (p->text[p->pos] != '"') {
        char msg[] = "JSON: unclosed string\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return NULL;
    }
    
    int len = p->pos - start;
    char* str = (char*)my_alloc(len + 1);
    if (!str) return NULL;
    
    int j = 0;
    int i = start;
    while(i < start + len){
        if (p->text[i] == '\\' && i + 1 < start + len) {
            i++;
            switch (p->text[i]) {
                case '"':  str[j++] = '"'; break;
                case '\\': str[j++] = '\\'; break;
                case 'n':  str[j++] = '\n'; break;
                case 't':  str[j++] = '\t'; break;
                case 'r':  str[j++] = '\r'; break;
                default:   str[j++] = p->text[i]; break;
            }
        } else {
            str[j++] = p->text[i];
        }
        i++;
    }
    str[j] = '\0';
    
    p->pos++;
    if (out_size) *out_size = len + 1;
    return str;
}

static JsonValue* parse_string(Parser* p) {
    size_t str_size;
    char* str = parse_string_content(p, &str_size);
    if (!str) return NULL;
    
    JsonValue* v = json_alloc(JSON_STRING);
    v->str = str;
    v->str_size = str_size;
    return v;
}

static JsonValue* parse_number(Parser* p) {
    int sign = 1;
    if (p->text[p->pos] == '-') {
        sign = -1;
        p->pos++;
    }
    
    int num = 0;
    int has_digits = 0;
    while (p->text[p->pos] >= '0' && p->text[p->pos] <= '9') {
        num = num * 10 + (p->text[p->pos] - '0');
        p->pos++;
        has_digits = 1;
    }
    
    if (!has_digits) {
        char msg[] = "JSON: not number, but was waited :(\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return NULL;
    }
    
    JsonValue* v = json_alloc(JSON_NUMBER);
    v->number = sign * num;
    return v;
}

static JsonValue* parse_null(Parser* p) {
    if (strncmp(&p->text[p->pos], "null", 4) == 0) {
        p->pos += 4;
        return json_alloc(JSON_NULL);
    }
    char msg[] = "error: JSON invalid\n";
    write(STDERR_FILENO, msg, sizeof(msg) - 1);
    return NULL;
}

static JsonValue* parse_value(Parser* p);

static JsonValue* parse_array(Parser* p) {
    if (p->text[p->pos] != '[') return NULL;
    p->pos++;
    
    JsonValue* arr = json_alloc(JSON_ARRAY);
    int capacity = 4;
    arr->items = (JsonValue**)my_alloc(capacity * sizeof(JsonValue*));
    arr->items_size = capacity * sizeof(JsonValue*);
    arr->item_count = 0;
    
    skip_whitespace(p);
    
    if (p->text[p->pos] == ']') {
        p->pos++;
        return arr;
    }
    
    while (1) {
        skip_whitespace(p);
        JsonValue* item = parse_value(p);
        if (!item) {
            json_free(arr);
            return NULL;
        }
        
        if (arr->item_count >= capacity) {
            int new_capacity = capacity * 2;
            JsonValue** new_items = (JsonValue**)my_alloc(new_capacity * sizeof(JsonValue*));
            if (!new_items) {
                json_free(item);
                json_free(arr);
                return NULL;
            }
            memcpy(new_items, arr->items, arr->item_count * sizeof(JsonValue*));
            my_free(arr->items, arr->items_size);
            arr->items = new_items;
            arr->items_size = new_capacity * sizeof(JsonValue*);
            capacity = new_capacity;
        }
        
        arr->items[arr->item_count++] = item;
        
        skip_whitespace(p);
        if (p->text[p->pos] == ',') {
            p->pos++;
            continue;
        }
        if (p->text[p->pos] == ']') {
            p->pos++;
            break;
        }
        char msg[] = "JSON: ','  ']' was expected in array\n\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        json_free(arr);
        return NULL;
    }
    
    return arr;
}

static JsonValue* parse_object(Parser* p) {
    if (p->text[p->pos] != '{') return NULL;
    p->pos++;
    
    JsonValue* obj = json_alloc(JSON_OBJECT);
    int capacity = 4;
    obj->pairs = (JsonPair*)my_alloc(capacity * sizeof(JsonPair));
    obj->pairs_size = capacity * sizeof(JsonPair);
    obj->pair_count = 0;
    memset(obj->pairs, 0, obj->pairs_size);
    
    skip_whitespace(p);
    
    if (p->text[p->pos] == '}') {
        p->pos++;
        return obj;
    }
    
    while (1) {
        skip_whitespace(p);
        
        if (p->text[p->pos] != '"') {
            char msg[] = "JSON: object's key must be a string\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            json_free(obj);
            return NULL;
        }
        size_t key_size;
        char* key = parse_string_content(p, &key_size);
        if (!key) {
            json_free(obj);
            return NULL;
        }
        
        skip_whitespace(p);
        if (p->text[p->pos] != ':') {
            char msg[] = "JSON: ':' after key was expected\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            my_free(key, key_size);
            json_free(obj);
            return NULL;
        }
        p->pos++;
        
        skip_whitespace(p);
        JsonValue* value = parse_value(p);
        if (!value) {
            my_free(key, key_size);
            json_free(obj);
            return NULL;
        }
        
        if (obj->pair_count >= capacity) {
            int new_capacity = capacity * 2;
            JsonPair* new_pairs = (JsonPair*)my_alloc(new_capacity * sizeof(JsonPair));
            if (!new_pairs) {
                my_free(key, key_size);
                json_free(value);
                json_free(obj);
                return NULL;
            }
            memset(new_pairs, 0, new_capacity * sizeof(JsonPair));
            memcpy(new_pairs, obj->pairs, obj->pair_count * sizeof(JsonPair));
            my_free(obj->pairs, obj->pairs_size);
            obj->pairs = new_pairs;
            obj->pairs_size = new_capacity * sizeof(JsonPair);
            capacity = new_capacity;
        }
        
        obj->pairs[obj->pair_count].key = key;
        obj->pairs[obj->pair_count].key_size = key_size;
        obj->pairs[obj->pair_count].value = value;
        obj->pair_count++;
        
        skip_whitespace(p);
        if (p->text[p->pos] == ',') {
            p->pos++;
            continue;
        }
        if (p->text[p->pos] == '}') {
            p->pos++;
            break;
        }
        char msg[] = "JSON: ',' or '}' was expected in object\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        json_free(obj);
        return NULL;
    }
    
    return obj;
}

static JsonValue* parse_value(Parser* p) {
    skip_whitespace(p);
    
    char c = p->text[p->pos];
    if (c == '"') return parse_string(p);
    if (c == '{') return parse_object(p);
    if (c == '[') return parse_array(p);
    if (c == 'n') return parse_null(p);
    if (c == '-' || (c >= '0' && c <= '9')) return parse_number(p);
    
    char msg[] = "JSON: unknown symbol\n";
    write(STDERR_FILENO, msg, sizeof(msg) - 1);
    return NULL;
}

JsonValue* json_parse(const char* text) {
    if (!text) return NULL;
    
    Parser p = {text, 0};
    JsonValue* result = parse_value(&p);
    
    if (result) {
        skip_whitespace(&p);
        if (p.text[p.pos] != '\0') {
            char msg[] = "JSON: extra characters after the value\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            json_free(result);
            return NULL;
        }
    }
    
    return result;
}

void json_free(JsonValue* v) {
    if (!v) return;
    
    switch (v->type) {
        case JSON_STRING:
            if (v->str) my_free(v->str, v->str_size);
            break;
        case JSON_ARRAY:
            if (v->items) {
                for (int i = 0; i < v->item_count; i++) {
                    json_free(v->items[i]);
                }
                my_free(v->items, v->items_size);
            }
            break;
        case JSON_OBJECT:
            if (v->pairs) {
                for (int i = 0; i < v->pair_count; i++) {
                    if (v->pairs[i].key) my_free(v->pairs[i].key, v->pairs[i].key_size);
                    json_free(v->pairs[i].value);
                }
                my_free(v->pairs, v->pairs_size);
            }
            break;
        default:
            break;
    }
    
    my_free(v, sizeof(JsonValue));
}

int json_is_null(const JsonValue* v){
    return v && v->type == JSON_NULL;
}
int json_is_number(const JsonValue* v){
        return v && v->type == JSON_NUMBER;
    }
int json_is_string(const JsonValue* v){
    return v && v->type == JSON_STRING;
}
int json_is_array(const JsonValue* v){
    return v && v->type == JSON_ARRAY;
}
int json_is_object(const JsonValue* v){
    return v && v->type == JSON_OBJECT;
}

int json_as_number(const JsonValue* v) {
    return (v && v->type == JSON_NUMBER) ? v->number : 0;
}

const char* json_as_string(const JsonValue* v) {
    return (v && v->type == JSON_STRING) ? v->str : NULL;
}

int json_array_size(const JsonValue* v) {
    return (v && v->type == JSON_ARRAY) ? v->item_count : 0;
}

JsonValue* json_array_get(const JsonValue* v, int index) {
    if (!v || v->type != JSON_ARRAY) return NULL;
    if (index < 0 || index >= v->item_count) return NULL;
    return v->items[index];
}

JsonValue* json_object_get(const JsonValue* v, const char* key) {
    if (!v || v->type != JSON_OBJECT || !key) return NULL;
    for (int i = 0; i < v->pair_count; i++) {
        if (strcmp(v->pairs[i].key, key) == 0) {
            return v->pairs[i].value;
        }
    }
    return NULL;
}