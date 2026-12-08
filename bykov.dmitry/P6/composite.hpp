#ifndef COMPOSITE_HPP
#define COMPOSITE_HPP
#include <cstddef>
#include <utility>
#include <shape.hpp>

namespace bykov
{
  class Composite
  {
  public:
    Composite() noexcept;
    Composite(const Composite& other);
    Composite(Composite&& other) noexcept;
    Composite& operator=(const Composite& other);
    Composite& operator=(Composite&& other) noexcept;
    virtual ~Composite();

    void add(std::size_t index, Shape* shape);
    void add(std::size_t index, const Composite& other);
    void add(std::size_t index, Composite&& other);
    Composite add(std::size_t index, Shape* shape) const;
    Composite add(std::size_t index, const Composite& other) const;
    Composite add(std::size_t index, Composite&& other) const;
    std::size_t mergeAt(std::size_t index, Shape* shape);
    std::size_t mergeAt(std::size_t index, const Composite& other);
    std::size_t mergeAt(std::size_t index, Composite&& other);
    std::pair< Composite, std::size_t > mergeAt(std::size_t index, Shape* shape) const;
    std::pair< Composite, std::size_t > mergeAt(std::size_t index, const Composite& other) const;
    std::pair< Composite, std::size_t > mergeAt(std::size_t index, Composite&& other) const;
    void append(Shape* shape);
    void append(const Composite& other);
    void append(Composite&& other);
    Composite append(Shape* shape) const;
    Composite append(const Composite& other) const;
    Composite append(Composite&& other) const;
    std::size_t merge(Shape* shape);
    std::size_t merge(const Composite& other);
    std::size_t merge(Composite&& other);
    std::pair< Composite, std::size_t > merge(Shape* shape) const;
    std::pair< Composite, std::size_t > merge(const Composite& other) const;
    std::pair< Composite, std::size_t > merge(Composite&& other) const;
    void preappend(Shape* shape);
    void preappend(const Composite& other);
    void preappend(Composite&& other);
    Composite preappend(Shape* shape) const;
    Composite preappend(const Composite& other) const;
    Composite preappend(Composite&& other) const;
    std::size_t premerge(Shape* shape);
    std::size_t premerge(const Composite& other);
    std::size_t premerge(Composite&& other);
    std::pair< Composite, std::size_t > premerge(Shape* shape) const;
    std::pair< Composite, std::size_t > premerge(const Composite& other) const;
    std::pair< Composite, std::size_t > premerge(Composite&& other) const;

    std::pair< Composite, std::size_t > merge() const;
    std::size_t premerge();
    std::pair< Composite, std::size_t > premerge() const;
    std::size_t mergeAt();
    std::pair< Composite, std::size_t > mergeAt() const;
    std::size_t merge();
    Shape& at(std::size_t index);
    const Shape& at(std::size_t index) const;
    Shape& get(std::size_t index) noexcept;
    const Shape& get(std::size_t index) const noexcept;
    Shape& first();
    const Shape& first() const;
    Shape& last();
    const Shape& last() const;
    bool remove(std::size_t index) noexcept;
    bool dropFirst();
    bool dropLast();
    void clear() noexcept;
    std::size_t size() const noexcept;
    bool empty() const noexcept;
    Shape* const* data() noexcept;
    const Shape* const* data() const noexcept;

  private:
    Shape** data_;
    std::size_t size_;
    void swap(Composite& other) noexcept;
    std::size_t insertShape(const Composite& base, std::size_t index, Shape* shape, bool unique);
    void combine(const Composite& base, std::size_t index, const Shape* const* items, std::size_t count,
        Composite* donor, bool unique, std::size_t& skipped, Shape* incoming = nullptr);
  };
}

#endif
