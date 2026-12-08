#include "composite.hpp"
#include <cassert>
#include <cstddef>
#include <shape.hpp>
#include <limits>
#include <stdexcept>
#include <utility>

namespace bykov
{
  static std::size_t findAddress(const Shape* const* items, std::size_t count, const Shape* item)
  {
    std::size_t i = 0;
    while (i < count && items[i] != item)
    {
      ++i;
    }
    return i;
  }

  static bool containsComposite(const Composite& parent, const Composite& target)
  {
    if (&parent == &target)
    {
      return true;
    }
    for (std::size_t i = 0; i < parent.size(); ++i)
    {
      const Composite* const child = dynamic_cast< const Composite* >(&parent.get(i));
      if (child && containsComposite(*child, target))
      {
        return true;
      }
    }
    return false;
  }

  static bool ownsDescendant(const Composite& parent, const Shape* shape)
  {
    for (std::size_t i = 0; i < parent.size(); ++i)
    {
      const Composite* const child = dynamic_cast< const Composite* >(&parent.get(i));
      if (child && (findAddress(child->data(), child->size(), shape) < child->size() || ownsDescendant(*child, shape)))
      {
        return true;
      }
    }
    return false;
  }
}

bykov::Composite::Composite() noexcept:
  data_(nullptr),
  size_(0)
{}

bykov::Composite::Composite(const Composite& other):
  Composite()
{
  std::size_t skipped = 0;
  combine(other, 0, nullptr, 0, nullptr, false, skipped);
}

bykov::Composite::Composite(Composite&& other) noexcept:
  Composite()
{
  swap(other);
}

bykov::Composite& bykov::Composite::operator=(const Composite& other)
{
  if (this != &other)
  {
    Composite copy(other);
    swap(copy);
  }
  return *this;
}

bykov::Composite& bykov::Composite::operator=(Composite&& other) noexcept
{
  if (!containsComposite(other, *this))
  {
    Composite moved(std::move(other));
    swap(moved);
  }
  return *this;
}

bykov::Composite::~Composite()
{
  clear();
}

void bykov::Composite::swap(Composite& other) noexcept
{
  std::swap(data_, other.data_);
  std::swap(size_, other.size_);
}

std::size_t bykov::Composite::insertShape(const Composite& base, std::size_t index, Shape* shape, bool unique)
{
  if (!shape)
  {
    throw std::invalid_argument("Cannot insert a null shape");
  }
  const Composite* const group = dynamic_cast< const Composite* >(shape);
  if (group && containsComposite(*group, base))
  {
    throw std::invalid_argument("Cannot insert a group into itself");
  }
  const bool owned = findAddress(base.data_, base.size_, shape) < base.size_;
  if (!owned && ownsDescendant(base, shape))
  {
    throw std::invalid_argument("Shape already belongs to a nested group");
  }
  std::size_t skipped = 0;
  combine(base, index, &shape, 1, nullptr, unique, skipped, owned ? nullptr : shape);
  return skipped;
}

void bykov::Composite::combine(const Composite& base, std::size_t index, const Shape* const* items, std::size_t count,
    Composite* donor, bool unique, std::size_t& skipped, Shape* incoming)
{
  if (index > base.size_)
  {
    throw std::out_of_range("Invalid insertion index");
  }
  if (count > std::numeric_limits< std::size_t >::max() - base.size_)
  {
    throw std::overflow_error("Too many shapes");
  }
  if (donor && donor != &base && containsComposite(*donor, *this))
  {
    throw std::invalid_argument("Cannot move a group into its descendant");
  }
  if (this != &base && donor && containsComposite(base, *donor))
  {
    donor = nullptr;
  }
  const std::size_t limit = base.size_ + count;
  const Shape** const order = new const Shape*[limit];
  std::size_t used = 0;
  for (std::size_t i = 0; i < index; ++i)
  {
    if (!unique || findAddress(base.data_, i, base.data_[i]) == i)
    {
      order[used++] = base.data_[i];
    }
  }
  for (std::size_t i = 0; i < count; ++i)
  {
    if (!unique
        || (findAddress(base.data_, base.size_, items[i]) == base.size_ && findAddress(items, i, items[i]) == i))
    {
      order[used++] = items[i];
    }
  }
  for (std::size_t i = index; i < base.size_; ++i)
  {
    if (!unique || findAddress(base.data_, i, base.data_[i]) == i)
    {
      order[used++] = base.data_[i];
    }
  }

  Shape** next = nullptr;
  Composite copies;
  try
  {
    next = new Shape*[used];
    copies.data_ = new Shape*[used];
    for (std::size_t i = 0; i < used; ++i)
    {
      const std::size_t previous = findAddress(order, i, order[i]);
      const std::size_t owned = findAddress(data_, size_, order[i]);
      const std::size_t source = donor ? findAddress(donor->data_, donor->size_, order[i]) : 0;
      if (previous < i)
      {
        next[i] = next[previous];
      }
      else if (incoming == order[i])
      {
        next[i] = incoming;
      }
      else if (owned < size_)
      {
        next[i] = data_[owned];
      }
      else if (donor && donor != &base && source < donor->size_)
      {
        next[i] = donor->data_[source];
      }
      else
      {
        next[i] = order[i]->clone();
        copies.data_[copies.size_++] = next[i];
      }
    }
  }
  catch (...)
  {
    delete[] next;
    delete[] order;
    throw;
  }
  delete[] order;
  copies.size_ = 0;
  if (donor && donor != &base)
  {
    delete[] donor->data_;
    donor->data_ = nullptr;
    donor->size_ = 0;
  }
  delete[] data_;
  data_ = next;
  size_ = used;
  skipped = limit - used;
}

void bykov::Composite::add(std::size_t index, Shape* shape)
{
  insertShape(*this, index, shape, false);
}

void bykov::Composite::add(std::size_t index, const Composite& other)
{
  std::size_t skipped = 0;
  combine(*this, index, other.data_, other.size_, nullptr, false, skipped);
}

void bykov::Composite::add(std::size_t index, Composite&& other)
{
  std::size_t skipped = 0;
  combine(*this, index, other.data_, other.size_, &other, false, skipped);
}

bykov::Composite bykov::Composite::add(std::size_t index, Shape* shape) const
{
  Composite result;
  result.insertShape(*this, index, shape, false);
  return result;
}

bykov::Composite bykov::Composite::add(std::size_t index, const Composite& other) const
{
  std::size_t skipped = 0;
  Composite result;
  result.combine(*this, index, other.data_, other.size_, nullptr, false, skipped);
  return result;
}

bykov::Composite bykov::Composite::add(std::size_t index, Composite&& other) const
{
  std::size_t skipped = 0;
  Composite result;
  result.combine(*this, index, other.data_, other.size_, &other, false, skipped);
  return result;
}

std::size_t bykov::Composite::mergeAt(std::size_t index, Shape* shape)
{
  return insertShape(*this, index, shape, true);
}

std::size_t bykov::Composite::mergeAt(std::size_t index, const Composite& other)
{
  std::size_t skipped = 0;
  combine(*this, index, other.data_, other.size_, nullptr, true, skipped);
  return skipped;
}

std::size_t bykov::Composite::mergeAt(std::size_t index, Composite&& other)
{
  std::size_t skipped = 0;
  combine(*this, index, other.data_, other.size_, &other, true, skipped);
  return skipped;
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::mergeAt(std::size_t index, Shape* shape) const
{
  Composite result;
  const std::size_t skipped = result.insertShape(*this, index, shape, true);
  return {std::move(result), skipped};
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::mergeAt(std::size_t index, const Composite& other) const
{
  std::size_t skipped = 0;
  Composite result;
  result.combine(*this, index, other.data_, other.size_, nullptr, true, skipped);
  return {std::move(result), skipped};
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::mergeAt(std::size_t index, Composite&& other) const
{
  std::size_t skipped = 0;
  Composite result;
  result.combine(*this, index, other.data_, other.size_, &other, true, skipped);
  return {std::move(result), skipped};
}

void bykov::Composite::append(Shape* shape)
{
  add(size_, shape);
}

void bykov::Composite::append(const Composite& other)
{
  add(size_, other);
}

void bykov::Composite::append(Composite&& other)
{
  add(size_, std::move(other));
}

bykov::Composite bykov::Composite::append(Shape* shape) const
{
  return add(size_, shape);
}

bykov::Composite bykov::Composite::append(const Composite& other) const
{
  return add(size_, other);
}

bykov::Composite bykov::Composite::append(Composite&& other) const
{
  return add(size_, std::move(other));
}

std::size_t bykov::Composite::merge(Shape* shape)
{
  return mergeAt(size_, shape);
}

std::size_t bykov::Composite::merge(const Composite& other)
{
  return mergeAt(size_, other);
}

std::size_t bykov::Composite::merge(Composite&& other)
{
  return mergeAt(size_, std::move(other));
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::merge(Shape* shape) const
{
  return mergeAt(size_, shape);
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::merge(const Composite& other) const
{
  return mergeAt(size_, other);
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::merge(Composite&& other) const
{
  return mergeAt(size_, std::move(other));
}

void bykov::Composite::preappend(Shape* shape)
{
  add(0, shape);
}

void bykov::Composite::preappend(const Composite& other)
{
  add(0, other);
}

void bykov::Composite::preappend(Composite&& other)
{
  add(0, std::move(other));
}

bykov::Composite bykov::Composite::preappend(Shape* shape) const
{
  return add(0, shape);
}

bykov::Composite bykov::Composite::preappend(const Composite& other) const
{
  return add(0, other);
}

bykov::Composite bykov::Composite::preappend(Composite&& other) const
{
  return add(0, std::move(other));
}

std::size_t bykov::Composite::premerge(Shape* shape)
{
  return mergeAt(0, shape);
}

std::size_t bykov::Composite::premerge(const Composite& other)
{
  return mergeAt(0, other);
}

std::size_t bykov::Composite::premerge(Composite&& other)
{
  return mergeAt(0, std::move(other));
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::premerge(Shape* shape) const
{
  return mergeAt(0, shape);
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::premerge(const Composite& other) const
{
  return mergeAt(0, other);
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::premerge(Composite&& other) const
{
  return mergeAt(0, std::move(other));
}

std::size_t bykov::Composite::merge()
{
  const std::size_t original = size_;
  std::size_t used = 0;
  for (std::size_t i = 0; i < size_; ++i)
  {
    if (findAddress(data_, used, data_[i]) == used)
    {
      data_[used++] = data_[i];
    }
  }
  size_ = used;
  return original - used;
}

bool bykov::Composite::remove(std::size_t index) noexcept
{
  if (index >= size_)
  {
    return false;
  }
  Shape* const removed = data_[index];
  for (std::size_t i = index + 1; i < size_; ++i)
  {
    data_[i - 1] = data_[i];
  }
  --size_;
  if (findAddress(data_, size_, removed) == size_)
  {
    delete removed;
  }
  return true;
}

void bykov::Composite::clear() noexcept
{
  while (size_ > 0)
  {
    dropLast();
  }
  delete[] data_;
  data_ = nullptr;
}

bool bykov::Composite::dropFirst()
{
  if (empty())
  {
    throw std::out_of_range("Cannot drop from an empty composite");
  }
  return remove(0);
}

bool bykov::Composite::dropLast()
{
  if (empty())
  {
    throw std::out_of_range("Cannot drop from an empty composite");
  }
  return remove(size_ - 1);
}

bykov::Shape& bykov::Composite::get(std::size_t index) noexcept
{
  assert(index < size_);
  return *data_[index];
}

bykov::Shape& bykov::Composite::at(std::size_t index)
{
  if (index >= size_)
  {
    throw std::out_of_range("Invalid shape index");
  }
  return get(index);
}

bykov::Shape& bykov::Composite::first()
{
  return at(0);
}

bykov::Shape& bykov::Composite::last()
{
  return at(empty() ? 0 : size_ - 1);
}

const bykov::Shape& bykov::Composite::get(std::size_t index) const noexcept
{
  assert(index < size_);
  return *data_[index];
}

const bykov::Shape& bykov::Composite::at(std::size_t index) const
{
  if (index >= size_)
  {
    throw std::out_of_range("Invalid shape index");
  }
  return get(index);
}

const bykov::Shape& bykov::Composite::first() const
{
  return at(0);
}

const bykov::Shape& bykov::Composite::last() const
{
  return at(empty() ? 0 : size_ - 1);
}

std::size_t bykov::Composite::size() const noexcept
{
  return size_;
}

bool bykov::Composite::empty() const noexcept
{
  return size_ == 0;
}

bykov::Shape* const* bykov::Composite::data() noexcept
{
  return data_;
}

const bykov::Shape* const* bykov::Composite::data() const noexcept
{
  return data_;
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::merge() const
{
  Composite result(*this);
  const std::size_t skipped = result.merge();
  return {std::move(result), skipped};
}

std::size_t bykov::Composite::premerge()
{
  return merge();
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::premerge() const
{
  return merge();
}

std::size_t bykov::Composite::mergeAt()
{
  return merge();
}

std::pair< bykov::Composite, std::size_t > bykov::Composite::mergeAt() const
{
  return merge();
}
