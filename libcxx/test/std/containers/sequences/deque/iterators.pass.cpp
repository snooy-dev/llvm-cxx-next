//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// <deque>

// Test nested types and default template args:

// template <class T, class Allocator = allocator<T> >
// class deque;

// iterator, const_iterator

#include <deque>
#include <iterator>
#include <cassert>
#include <type_traits>

#include "test_macros.h"
#include "min_allocator.h"
#if TEST_STD_VER >= 11
#  include "sized_allocator.h"
#endif

template <class Iter>
TEST_CONSTEXPR_CXX26 void test_offsets(Iter first, Iter last, int initial, int step) {
  typedef typename std::iterator_traits<Iter>::difference_type Diff;
  const Diff n = last - first;
  Iter it      = first;
  it += n;
  assert(it == last);
  it += -n;
  assert(it == first);
  it -= -n;
  assert(it == last);
  it -= n;
  assert(it == first);
  assert(first + n == last);
  assert(n + first == last);
  assert(last - n == first);

  for (Diff i = 0; i < n; ++i) {
    const Diff expected = initial + step * i;
    assert((first + i)->value == expected);
    assert((i + first)->value == expected);
    assert((last - (n - i))->value == expected);
    assert(first[i].value == expected);
    assert(last[i - n].value == expected);
  }
}

TEST_CONSTEXPR_CXX26 bool test() {
  {
    typedef std::deque<int> C;
    C c;
    C::iterator i;
    i = c.begin();
    C::const_iterator j;
    j = c.cbegin();
    assert(i == j);
  }
#if TEST_STD_VER >= 11
  {
    struct Element {
      int value;
      char padding[256]; // Cross block boundaries with a small number of elements.
    };
    using C = std::deque<Element>;
    C d;
    const C& c = d;
    ASSERT_SAME_TYPE(decltype(c.begin()), C::const_iterator);
    ASSERT_SAME_TYPE(decltype(c.end()), C::const_iterator);
    ASSERT_SAME_TYPE(decltype(c.cbegin()), C::const_iterator);
    ASSERT_SAME_TYPE(decltype(c.cend()), C::const_iterator);
    ASSERT_SAME_TYPE(decltype(*c.begin()), const Element&);
    static_assert(!std::is_convertible<C::const_iterator, C::iterator>::value, "");
    assert(c.begin() == c.end());
    assert(c.cbegin() == c.cend());
    assert(d.rbegin() == d.rend());
    assert(c.rbegin() == c.rend());
    assert(c.crbegin() == c.crend());
    test_offsets(d.begin(), d.end(), 0, 1);
    test_offsets(c.begin(), c.end(), 0, 1);
    test_offsets(d.rbegin(), d.rend(), 0, -1);
    test_offsets(c.rbegin(), c.rend(), 0, -1);

    for (int i = -1; i < 40; ++i)
      d.push_back(Element{i, {}});
    d.pop_front();

    C::const_iterator first = d.begin();
    assert(first == c.begin());
    assert(first < c.end());
    assert(c.cend() - d.begin() == 40);
    test_offsets(d.begin(), d.end(), 0, 1);
    test_offsets(c.begin(), c.end(), 0, 1);
    test_offsets(d.rbegin(), d.rend(), 39, -1);
    test_offsets(c.rbegin(), c.rend(), 39, -1);
    d.begin()[17].value = 42;
    assert(c.rbegin()[22].value == 42);
    d.rbegin()[22].value = 17;
    assert(c.begin()[17].value == 17);

    int count = 0;
    for (const auto& element : c) {
      assert(element.value == count);
      ++count;
    }
    assert(count == 40);

    count = 0;
    for (auto it = c.cbegin(); it != c.cend();) {
      auto prev = it++;
      assert(prev->value == count);
      ++count;
    }
    assert(count == 40);

    ASSERT_SAME_TYPE(decltype(*d.rbegin()), Element&);
    ASSERT_SAME_TYPE(decltype(*c.rbegin()), const Element&);
    ASSERT_SAME_TYPE(decltype(*d.crbegin()), const Element&);
    assert(d.rbegin().base() == d.end());
    assert(d.rend().base() == d.begin());
    count = 0;
    for (auto it = d.rbegin(); it != d.rend(); ++it) {
      assert(it->value == 39 - count);
      ++it->value;
      ++count;
    }
    assert(count == 40);

    count = 0;
    for (auto it = c.rbegin(); it != c.rend(); ++it) {
      assert(it->value == 40 - count);
      ++count;
    }
    assert(count == 40);

    auto last = d.rend();
    --last;
    assert(last->value == 1);
    ++last;
    assert(last == d.rend());

    auto pos = c.end();
    for (auto it = c.crbegin(); it != c.crend(); ++it) {
      auto old = pos--;
      assert(old == it.base());
      assert(pos->value == it->value);
    }
    assert(pos == c.begin());
    assert(c.crend().base() == c.begin());

    // The distance fits in a signed char, but adding the initial block offset does not.
    std::deque<Element, sized_allocator<Element, std::size_t, signed char>> narrow;
    narrow.push_front(Element{0, {}});
    for (int i = 1; i < 127; ++i)
      narrow.push_back(Element{i, {}});
    assert(narrow.end() - narrow.begin() == 127);
    test_offsets(narrow.begin(), narrow.end(), 0, 1);
    test_offsets(narrow.crbegin(), narrow.crend(), 126, -1);
  }
  {
    typedef std::deque<int, min_allocator<int>> C;
    C c;
    C::iterator i;
    i = c.begin();
    C::const_iterator j;
    j = c.cbegin();

    assert(i == j);
    assert(!(i != j));

    assert(!(i < j));
    assert((i <= j));

    assert(!(i > j));
    assert((i >= j));

#  if TEST_STD_VER >= 20
    // P1614 + LWG3352
    // When the allocator does not have operator<=> then the iterator uses a
    // fallback to provide operator<=>.
    // Make sure to test with an allocator that does not have operator<=>.
    static_assert(!std::three_way_comparable<min_allocator<int>, std::strong_ordering>);
    static_assert(std::three_way_comparable<typename C::iterator, std::strong_ordering>);

    std::same_as<std::strong_ordering> decltype(auto) r1 = i <=> j;
    assert(r1 == std::strong_ordering::equal);
#  endif
  }
#endif
#if TEST_STD_VER > 11
  { // N3644 testing
    std::deque<int>::iterator ii1{}, ii2{};
    std::deque<int>::iterator ii4 = ii1;
    std::deque<int>::const_iterator cii{};
    assert(ii1 == ii2);
    assert(ii1 == ii4);

    assert(!(ii1 != ii2));

    assert((ii1 == cii));
    assert((cii == ii1));
    assert(!(ii1 != cii));
    assert(!(cii != ii1));
    assert(!(ii1 < cii));
    assert(!(cii < ii1));
    assert((ii1 <= cii));
    assert((cii <= ii1));
    assert(!(ii1 > cii));
    assert(!(cii > ii1));
    assert((ii1 >= cii));
    assert((cii >= ii1));
    assert(cii - ii1 == 0);
    assert(ii1 - cii == 0);

    //         std::deque<int> c;
    //         assert ( ii1 != c.cbegin());
    //         assert ( cii != c.begin());
    //         assert ( cii != c.cend());
    //         assert ( ii1 != c.end());

#  if TEST_STD_VER >= 20
    // P1614 + LWG3352
    std::same_as<std::strong_ordering> decltype(auto) r1 = ii1 <=> ii2;
    assert(r1 == std::strong_ordering::equal);

    std::same_as<std::strong_ordering> decltype(auto) r2 = cii <=> ii2;
    assert(r2 == std::strong_ordering::equal);
#  endif // TEST_STD_VER > 20
  }
#endif

  return true;
}

int main(int, char**) {
  assert(test());
#if TEST_STD_VER >= 26
  static_assert(test());
#endif
  return 0;
}
