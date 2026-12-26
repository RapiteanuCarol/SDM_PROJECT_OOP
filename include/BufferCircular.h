#ifndef BUFFER_CIRCULAR_H
#define BUFFER_CIRCULAR_H

#include "ExceptiiSistem.h"
#include <cstddef>
#include <deque>
#include <ostream>
#include <string>
#include <type_traits>

template <typename T>
class BufferCircular {
private:
    std::size_t capacitateMax;
    std::deque<T> elemente;

public:
    explicit BufferCircular(std::size_t capacitateMax_ = 5)
        : capacitateMax(capacitateMax_), elemente() {
        if (capacitateMax == 0) {
            throw EroareValidareDate(
                "Capacitatea buffer-ului circular trebuie sa fie >= 1.",
                "BufferCircular",
                101);
        }
    }

    void adauga(const T& element) {
        if (elemente.size() >= capacitateMax) {
            elemente.pop_front();
        }
        elemente.push_back(element);
    }

    BufferCircular<T>& operator+=(const T& element) {
        adauga(element);
        return *this;
    }

    const T& operator[](std::size_t index) const {
        if (index >= elemente.size()) {
            throw EroareValidareDate(
                "Index in afara limitelor: " + std::to_string(index) +
                    " (dimensiune " + std::to_string(elemente.size()) + ").",
                "BufferCircular",
                102);
        }
        return elemente[index];
    }

    const T& getUltimul() const {
        if (elemente.empty()) {
            throw EroareValidareDate(
                "Buffer-ul circular este gol (nu exista element recent).",
                "BufferCircular",
                103);
        }
        return elemente.back();
    }

    const T& getCelMaiVechi() const {
        if (elemente.empty()) {
            throw EroareValidareDate(
                "Buffer-ul circular este gol (nu exista element vechi).",
                "BufferCircular",
                103);
        }
        return elemente.front();
    }

    void goleste() noexcept {
        elemente.clear();
    }

    bool esteGol() const noexcept {
        return elemente.empty();
    }

    bool estePlin() const noexcept {
        return elemente.size() >= capacitateMax;
    }

    std::size_t getDimensiune() const noexcept {
        return elemente.size();
    }

    std::size_t getCapacitateMaxima() const noexcept {
        return capacitateMax;
    }

    typename std::deque<T>::const_iterator begin() const noexcept {
        return elemente.cbegin();
    }

    typename std::deque<T>::const_iterator end() const noexcept {
        return elemente.cend();
    }

    // Disponibil doar pentru tipuri numerice (ex. media mobila pentru temperaturi / IAQ)
    double calculeazaMedia() const
        requires (std::is_arithmetic_v<T> && !std::is_same_v<T, bool>) {
        if (elemente.empty()) {
            return 0.0;
        }
        double suma = 0.0;
        for (const T& el : elemente) {
            suma += static_cast<double>(el);
        }
        return suma / static_cast<double>(elemente.size());
    }
};

// Operator non-membru pentru afisare (nu necesita friend)
template <typename T>
std::ostream& operator<<(std::ostream& os, const BufferCircular<T>& buf) {
    os << '[';
    for (std::size_t i = 0; i < buf.getDimensiune(); ++i) {
        if (i > 0) {
            os << ", ";
        }
        os << buf[i];
    }
    os << ']';
    return os;
}

#endif