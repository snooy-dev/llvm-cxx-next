// RUN: %check_clang_tidy -std=c++26-or-later %s modernize-use-designated-initializers %t
// RUN: %clang_cc1 -std=c++26 -pedantic-errors -fsyntax-only %t.cpp

int next();

struct Repeated { int _, value, _; };
Repeated full{next(), next(), next()};
// CHECK-FIXES: Repeated full{next(), next(), next()};
Repeated partial{next(), next()};
// CHECK-FIXES: Repeated partial{next(), next()};

struct Defaults { int _, value, _ = 3, extra = 4; };
Defaults defaults{1, 2};
// CHECK-FIXES: Defaults defaults{1, 2};

struct Nested { int start; Repeated inner; };
Nested nested{1, 2, 3, 4};
// CHECK-FIXES: Nested nested{1, 2, 3, 4};

struct Unique { int _, value; };
#define _ 42
Unique macro{1, 2};
// CHECK-FIXES: Unique macro{1, 2};
#undef _
#define _(x) x
Unique plain{1, 2};
// CHECK-MESSAGES: :[[@LINE-1]]:13: warning: use designated initializer list to initialize 'Unique' [modernize-use-designated-initializers]
// CHECK-FIXES: Unique plain{._=1, .value=2};
#undef _

struct Pair { int x, y; };
struct Outer { Pair _; int z; };
Outer prefix{1, 2, 3};
// CHECK-FIXES: Outer prefix{1, 2, 3};
struct Inner { Unique pair; int z; };
Inner suffix{1, 2, 3};
// CHECK-FIXES: Inner suffix{1, 2, 3};

Outer braced{{.x=1, .y=2}, 3};
// CHECK-MESSAGES: :[[@LINE-1]]:13: warning: use designated initializer list to initialize 'Outer' [modernize-use-designated-initializers]
// CHECK-FIXES: Outer braced{._={.x=1, .y=2}, .z=3};

Outer changed{1,
#define _ 42
              2, 3};
#undef _
// CHECK-FIXES: Outer changed{1,
// CHECK-FIXES-NEXT: #define _ 42
// CHECK-FIXES-NEXT: 2, 3};

// Even an ordinary prefix can become a macro between two insertions.
struct Ordinary { Pair item; int z; };
Ordinary ordinary{1,
#define item 42
                  2, 3};
#undef item
// CHECK-FIXES: Ordinary ordinary{1,
// CHECK-FIXES-NEXT: #define item 42
// CHECK-FIXES-NEXT: 2, 3};

struct Tail { int first, second, _, _; };
Tail tail{1, 2};
// CHECK-MESSAGES: :[[@LINE-1]]:10: warning: use designated initializer list to initialize 'Tail' [modernize-use-designated-initializers]
// CHECK-FIXES: Tail tail{.first=1, .second=2};
