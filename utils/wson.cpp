#include <utils/wson.h>

using namespace wson;

namespace {
void skip(const char *&p) {
    for (;;) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
            ++p;
        if (p[0] != '/' || p[1] != '/') return;
        while (*p && *p != '\n' && *p != '\r') ++p;
    }
}

// 键名不支持转义。成功后 p 指向值的开头。
bool readKey(const char *&p, const char *&name, size_t &length) {
    if (*p != '"') return false;
    name = ++p;
    while (*p != '"') {
        if ((U8)*p < 0x20 || *p == '\\') return false;
        ++p;
    }
    length = p - name;
    ++p;
    skip(p);
    if (*p != ':') return false;
    ++p;
    skip(p);
    return true;
}

// LoadWson 已校验数值，遍历时无需重复转换。
void skipNumber(const char *&p) {
    while (*p && *p != ',' && *p != '}' && *p != '/') ++p;
}

bool readU64(const char *&p, U64 &value) {
    bool hex = p[0] == '0' && (p[1] == 'x' || p[1] == 'X');
    if (hex) p += 2;
    const char *start = p;
    value = 0;
    for (;;) {
        U64 digit;
        if (*p >= '0' && *p <= '9') digit = *p - '0';
        else if (hex && *p >= 'a' && *p <= 'f') digit = *p - 'a' + 10;
        else if (hex && *p >= 'A' && *p <= 'F') digit = *p - 'A' + 10;
        else break;

        if (hex) {
            if (value > (UINT64_MAX >> 4)) return false;
            value = (value << 4) | digit;
        } else {
            if (value > (UINT64_MAX - digit) / 10) return false;
            value = value * 10 + digit;
        }
        ++p;
    }
    if (p == start) return false;
    if (*p == 'u' || *p == 'U') ++p;
    if (*p == 'l' || *p == 'L') {
        ++p;
        if (*p == 'l' || *p == 'L') ++p;
    }
    return true;
}

// 每层都只有对象，退出子对象与读完数字后需要的分隔符相同。
// 不指定 name 时返回右花括号之后的位置；查找时只匹配当前层。
const char *scan(const char *p, const char *name, bool validate = false) {
    size_t depth = 1;
    for (;;) {
        skip(p);
        if (*p == '}') {
            ++p;
            if (--depth == 0) {
                skip(p);
                return name ? nullptr : p;
            }
        } else {
            const char *key;
            size_t length;
            if (!readKey(p, key, length)) return nullptr;
            if (name && depth == 1) {
                size_t i = 0;
                while (i < length && key[i] == name[i]) ++i;
                if (i == length && !name[i]) return p;
            }
            if (*p == '{') {
                ++depth;
                ++p;
                continue;
            }
            if (!validate) {
                skipNumber(p);
            } else {
                U64 value;
                if (!readU64(p, value)) return nullptr;
            }
        }
        skip(p);
        if (*p == ',') ++p;
        else if (*p != '}') return nullptr;
    }
}
}

WsonObject wson::LoadWson(const char *text) {
    if (!text) return {};
    skip(text);
    if (*text != '{') return {};
    const char *end = scan(text + 1, nullptr, true);
    if (!end || *end) return {};
    return WsonObject(text + 1);
}

const char *WsonObject::find(const char *name) const {
    return body && name ? scan(body, name) : nullptr;
}

WsonObject WsonObject::getWson(const char *name) const {
    const char *p = find(name);
    return WsonObject(p && *p == '{' ? p + 1 : nullptr);
}

U64 WsonObject::getU64(const char *name, U64 fallback) const {
    const char *p = find(name);
    U64 value;
    return p && readU64(p, value) ? value : fallback;
}

bool WsonChildren::next(WsonChild &child) {
    if (!p) return false;
    skip(p);
    if (!readKey(p, child.name, child.nameLength)) return false;
    if (*p == '{') {
        child.type = WsonType::Object;
        p = scan(p + 1, nullptr);
        if (!p) return false;
    } else {
        child.type = WsonType::Uint64;
        skipNumber(p);
        skip(p);
    }
    if (*p == ',') ++p;
    return true;
}
