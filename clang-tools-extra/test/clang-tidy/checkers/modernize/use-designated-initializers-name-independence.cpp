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

struct Tail { int first, second, _, _; };
Tail tail{1, 2};
// CHECK-MESSAGES: :[[@LINE-1]]:10: warning: use designated initializer list to initialize 'Tail' [modernize-use-designated-initializers]
// CHECK-FIXES: Tail tail{.first=1, .second=2};
