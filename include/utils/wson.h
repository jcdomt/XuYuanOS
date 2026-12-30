#pragma once

#include <utils/types.h>

// 只读视图：根对象和子对象使用期间，原字符串必须保持有效且不变。
class WsonObject {
    const char *body;
    explicit WsonObject(const char *p) : body(p) {}
    const char *find(const char *name) const;
    friend WsonObject LoadWson(const char *text);

public:
    WsonObject() : body(nullptr) {}
    bool valid() const { return body != nullptr; }

    // 键不存在或类型不符时，分别返回无效对象和 fallback。
    WsonObject getWson(const char *name) const;
    U64 getU64(const char *name, U64 fallback = 0) const;
};

// 输入为以 NUL 结尾的字符串，语法错误或数值溢出时返回无效对象。
WsonObject LoadWson(const char *text);
