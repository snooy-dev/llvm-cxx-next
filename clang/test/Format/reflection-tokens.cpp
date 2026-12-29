// RUN: grep -v "^//" %s | clang-format -assume-filename=%s \
// RUN:   -style="{Standard: c++26, ColumnLimit: 40}" > %t
// RUN: FileCheck %s < %t
// RUN: clang-format -assume-filename=%s \
// RUN:   -style="{Standard: c++26, ColumnLimit: 40}" < %t | diff %t -

auto value=[:^^int:]{};
// CHECK: auto value = [: ^^int :] {};
auto g=[:::N::r:]{};
// CHECK: auto g = [::: N::r :] {};
auto t=[:/*x*/ r /*y*/:]{};
// CHECK: auto t = [: /*x*/ r /*y*/ :] {};
auto s=^^ /*type*/ int;
// CHECK: auto s = ^^/*type*/ int;

auto x=^ ^int;
// CHECK: auto x = ^ ^int;
auto y=[ :r: ];
// CHECK: auto y = [ :r: ];
auto z=arr[::idx];
// CHECK: auto z = arr[::idx];
int a[:>={1};
// CHECK: int a[:> = {1};

using T=[:a_long_reflection_name_that_exceeds_the_limit:];
// CHECK: using T = [:
// CHECK: a_long_reflection_name_that_exceeds_the_limit:]

auto a1=^\
^int;
// CHECK: auto a1 = ^^int;
#define REF ^\
^int
// CHECK: #define REF ^^int
auto a2=^\
\
^int;
// CHECK: auto a2 = ^^int;
auto b=^ \
^int;
// CHECK: auto b = ^ ^int;
auto c=^\
 ^int;
// CHECK: auto c = ^ ^int;
auto d=^\
/*gap*/^int;
// CHECK: auto d = ^/*gap*/ ^int;

auto p=[\
:r:\
]{};
// CHECK: auto p = [: r :] {};
auto u=[\
:::r:]{};
// CHECK: auto u = [::: r :] {};
auto v=[::\
:r:]{};
// CHECK: auto v = [::: r :] {};
auto w=[ \
:r:\
 ];
// CHECK: auto w = [ :r: ];
