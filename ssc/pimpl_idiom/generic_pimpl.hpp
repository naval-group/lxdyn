#pragma once

// From http://herbsutter.com/gotw/_101/

#include <memory>

template <typename T>
class Pimpl {
private:
    std::unique_ptr<T> m;

public:
    Pimpl();
    template <typename... Args>
    explicit Pimpl(Args&&...);
    ~Pimpl();
    T* operator->();
    T& operator*();
};
