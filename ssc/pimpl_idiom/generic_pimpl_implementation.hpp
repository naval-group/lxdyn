#pragma once

#include <utility>

template <typename T>
Pimpl<T>::Pimpl() : m{new T{}}
{
}

template <typename T>
template <typename... Args>
Pimpl<T>::Pimpl(Args&&... args) : m{new T{std::forward<Args>(args)...}}
{
}

template <typename T>
Pimpl<T>::~Pimpl() = default;

template <typename T>
T* Pimpl<T>::operator->()
{
    return m.get();
}

template <typename T>
T& Pimpl<T>::operator*()
{
    return *m.get();
}
