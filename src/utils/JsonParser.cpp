#include "JsonParser.h"
#include <cctype>
#include <stdexcept>

size_t JsonParser::index = 0;
std::string JsonParser::json = "";

JsonValue JsonParser::parse(const std::string& jsonStr) {
    index = 0;
    json = jsonStr;
    skipWhitespace();
    JsonValue result = parseValue();
    skipWhitespace();
    return result;
}

void JsonParser::skipWhitespace() {
    while (index < json.length() && std::isspace(json[index])) {
        index++;
    }
}

JsonValue JsonParser::parseValue() {
    skipWhitespace();
    if (index >= json.length()) {
        return JsonValue();
    }

    char c = json[index];
    if (c == '{') return parseObject();
    if (c == '[') return parseArray();
    if (c == '"') return parseString();
    if (c == 't' || c == 'f') return parseBool();
    if (c == 'n') return parseNull();
    if (std::isdigit(c) || c == '-') return parseNumber();

    throw std::runtime_error("Unexpected character");
}

JsonValue JsonParser::parseObject() {
    index++; // 跳过 '{'
    std::unordered_map<std::string, JsonValue> object;
    
    skipWhitespace();
    if (json[index] == '}') {
        index++;
        return JsonValue(object);
    }

    while (true) {
        skipWhitespace();
        if (json[index] != '"') {
            throw std::runtime_error("Expected '\"' in object key");
        }
        
        auto key = parseString().asString();
        
        skipWhitespace();
        if (json[index] != ':') {
            throw std::runtime_error("Expected ':' in object");
        }
        index++;
        
        auto value = parseValue();
        object[key] = value;
        
        skipWhitespace();
        if (json[index] == '}') {
            index++;
            break;
        }
        if (json[index] != ',') {
            throw std::runtime_error("Expected ',' or '}' in object");
        }
        index++;
    }
    
    return JsonValue(object);
}

JsonValue JsonParser::parseArray() {
    index++; // 跳过 '['
    std::vector<JsonValue> array;
    
    skipWhitespace();
    if (json[index] == ']') {
        index++;
        return JsonValue(array);
    }

    while (true) {
        array.push_back(parseValue());
        
        skipWhitespace();
        if (json[index] == ']') {
            index++;
            break;
        }
        if (json[index] != ',') {
            throw std::runtime_error("Expected ',' or ']' in array");
        }
        index++;
        skipWhitespace();
    }
    
    return JsonValue(array);
}

JsonValue JsonParser::parseString() {
    index++; // 跳过开始的 '"'
    std::string result;
    
    while (index < json.length() && json[index] != '"') {
        if (json[index] == '\\') {
            index++;
            if (index >= json.length()) break;
            switch (json[index]) {
                case '"': result += '"'; break;
                case '\\': result += '\\'; break;
                case '/': result += '/'; break;
                case 'b': result += '\b'; break;
                case 'f': result += '\f'; break;
                case 'n': result += '\n'; break;
                case 'r': result += '\r'; break;
                case 't': result += '\t'; break;
                default: result += json[index];
            }
        } else {
            result += json[index];
        }
        index++;
    }
    
    if (index >= json.length()) {
        throw std::runtime_error("Unterminated string");
    }
    index++; // 跳过结束的 '"'
    return JsonValue(result);
}

JsonValue JsonParser::parseNumber() {
    size_t start = index;
    
    if (json[index] == '-') index++;
    while (index < json.length() && std::isdigit(json[index])) index++;
    
    if (index < json.length() && json[index] == '.') {
        index++;
        while (index < json.length() && std::isdigit(json[index])) index++;
    }
    
    if (index < json.length() && (json[index] == 'e' || json[index] == 'E')) {
        index++;
        if (index < json.length() && (json[index] == '+' || json[index] == '-')) index++;
        while (index < json.length() && std::isdigit(json[index])) index++;
    }
    
    std::string numStr = json.substr(start, index - start);
    return JsonValue(std::stod(numStr));
}

JsonValue JsonParser::parseBool() {
    if (json.substr(index, 4) == "true") {
        index += 4;
        return JsonValue(true);
    } else if (json.substr(index, 5) == "false") {
        index += 5;
        return JsonValue(false);
    }
    throw std::runtime_error("Expected boolean");
}

JsonValue JsonParser::parseNull() {
    if (json.substr(index, 4) == "null") {
        index += 4;
        return JsonValue();
    }
    throw std::runtime_error("Expected null");
}

std::string JsonValue::toString() const {
    switch (type) {
        case NULL_TYPE:
            return "null";
        case BOOL:
            return std::any_cast<bool>(value) ? "true" : "false";
        case NUMBER:
            return std::to_string(std::any_cast<double>(value));
        case STRING:
            return "\"" + std::any_cast<std::string>(value) + "\"";
        case ARRAY: {
            std::string result = "[";
            auto arr = std::any_cast<std::vector<JsonValue>>(value);
            for (size_t i = 0; i < arr.size(); i++) {
                if (i > 0) result += ",";
                result += arr[i].toString();
            }
            result += "]";
            return result;
        }
        case OBJECT: {
            std::string result = "{";
            auto obj = std::any_cast<std::unordered_map<std::string, JsonValue>>(value);
            bool first = true;
            for (const auto& pair : obj) {
                if (!first) result += ",";
                result += "\"" + pair.first + "\":" + pair.second.toString();
                first = false;
            }
            result += "}";
            return result;
        }
        default:
            return "";
    }
}

std::string JsonParser::stringify(const JsonValue& value) {
    return value.toString();
}