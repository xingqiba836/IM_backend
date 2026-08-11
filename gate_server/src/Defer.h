#pragma once

#include <utility>

template <typename F>
class Defer {
public:
    explicit Defer(F f) : _f(std::move(f)) {}
    ~Defer() { _f(); }

    Defer(const Defer&) = delete;
    Defer& operator=(const Defer&) = delete;

private:
    F _f;
};
