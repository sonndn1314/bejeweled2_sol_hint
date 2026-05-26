#ifndef OPTIONAL_H
#define OPTIONAL_H

using namespace std;

template <typename T>
class Optional {
public:
    Optional() : hasValue_(false), value_() {}
    Optional(const T& value) : hasValue_(true), value_(value) {}

    bool has_value() const { return hasValue_; }
    operator bool() const { return hasValue_; }

    const T& value() const { return value_; }
    T& value() { return value_; }

    const T& operator*() const { return value_; }
    T& operator*() { return value_; }

    const T* operator->() const { return &value_; }
    T* operator->() { return &value_; }

    void reset() { hasValue_ = false; value_ = T(); }

private:
    bool hasValue_;
    T value_;
};

#endif
