#include "gtest/gtest.h"

#include <xbyak/xbyak.h>

#include <cstddef>

// FIXME: rewrite tests
#if 0
/// Multiplies two unsigned integers, and returns result in EAX
struct ExampleProgram : Xbyak::CodeGenerator {
  ExampleProgram() {
    mov(eax, ptr[esp + 0x4]);
    mul(ptr[esp + 0x8]);
    ret();
  }

  static int expected(unsigned a, unsigned b) { return a * b; }
};

int __cdecl add_ints(int a, int b) { return a + b; }

size_t gen_add(Xbyak::CodeGenerator* c) {
  using namespace Xbyak::util;
  size_t sz = 8u;
  c->mov(eax, ptr[esp + 0x4]);
  c->add(eax, ptr[esp + 0x8]);
  c->ret();
  return sz;
}

TEST(HookTest, XbyakCodegenTest) {
  Xbyak::CodeGenerator C;
  (void)gen_add(&C);
  auto f = C.getCode<int __cdecl (*)(const int, const int)>();
  int c = 10;

  for (int i = 0; i < c; i++) {
    for (int j = 0; j < c; j++) {
      ASSERT_EQ(add_ints(i, j), f(i, j));
      ASSERT_EQ(f(j, i), f(i, j));
    }
  }
}

TEST(HookTest, TestCodeGeneration) {
  ExampleProgram C;
  int a = 10;
  int b = 13;
  auto f = C.getCode<int __cdecl (*)(const unsigned, const unsigned)>();
  ASSERT_EQ(f(a, b), C.expected(a, b));
}
#endif
