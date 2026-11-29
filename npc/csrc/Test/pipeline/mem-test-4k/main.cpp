// 4KiB小规模内存测试: 只测堆起始处4KiB,避开栈区(原版mem-test测整个堆会压掉自己的栈)
// 按u8/u16/u32/u64四种宽度做"写入地址模式再读回校验"
#include <am.h>
#include <klib.h>

#include "../../peripheral/common/mem_test.hpp"

static constexpr uint32_t TEST_LEN = 4096;

static const char *WidthName(std::size_t width) {
  switch (width) {
  case 1:
    return "u8";
  case 2:
    return "u16";
  case 4:
    return "u32";
  case 8:
    return "u64";
  default:
    return "?";
  }
}

// 复用 mem_test.hpp 的走查算法，但保留本测试逐宽度的 PASS/FAIL 日志。
static void LogStep(const npc_test::MemTestStep &step) {
  const char *name = WidthName(step.Width);
  if (step.Passed) {
    printf("[%s] PASS (%u bytes)\n", name, (unsigned)step.Bytes);
  } else {
    printf("[%s] FAIL at 0x%08x: expect 0x%x, got 0x%x\n", name,
           (unsigned)step.Address, (unsigned)step.Expected,
           (unsigned)step.Actual);
  }
}

int main() {
  uintptr_t begin = reinterpret_cast<uintptr_t>(heap.start);
  printf("mem-test-4k: begin=0x%08x len=0x%x\n", (unsigned)begin, (unsigned)TEST_LEN);
  const auto result = npc_test::mem_test(begin, TEST_LEN, LogStep);
  printf(result ? "MEM TEST 4K PASS\n" : "MEM TEST 4K FAIL\n");
  return result ? 0 : 1;
}
