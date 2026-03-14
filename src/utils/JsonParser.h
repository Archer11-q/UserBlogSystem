#ifndef JSONPARSER_H
#define JSONPARSER_H

#include <string>
#include <unordered_map>
#include <vector>
#include <any>

class JsonValue {
public:
    enum Type { NULL_TYPE, BOOL, NUMBER, STRING, ARRAY, OBJECT };

    JsonValue() : type(NULL_TYPE) {}
    JsonValue(bool b) : type(BOOL), value(b) {}
    JsonValue(double n) : type(NUMBER), value(n) {}
    JsonValue(const std::string& s) : type(STRING), value(s) {}
    JsonValue(const char* s) : type(STRING), value(std::string(s)) {}
    JsonValue(const std::vector<JsonValue>& arr) : type(ARRAY), value(arr) {}
    JsonValue(const std::unordered_map<std::string, JsonValue>& obj) : type(OBJECT), value(obj) {}

    Type getType() const { return type; }
    
    bool asBool() const { return std::any_cast<bool>(value); }
    double asNumber() const { return std::any_cast<double>(value); }
    std::string asString() const { return std::any_cast<std::string>(value); }
    std::vector<JsonValue> asArray() const { return std::any_cast<std::vector<JsonValue>>(value); }
    std::unordered_map<std::string, JsonValue> asObject() const { 
        return std::any_cast<std::unordered_map<std::string, JsonValue>>(value); 
    }

    std::string toString() const;

private:
    Type type;
    std::any value;
};

class JsonParser {
public:
    static JsonValue parse(const std::string& json);
    static std::string stringify(const JsonValue& value);

private:
    static size_t index;
    static std::string json;
    
    static void skipWhitespace();
    static JsonValue parseValue();
    static JsonValue parseObject();
    static JsonValue parseArray();
    static JsonValue parseString();
    static JsonValue parseNumber();
    static JsonValue parseBool();
    static JsonValue parseNull();
};

#endif