OPTIONAL_MODULE_DEFINES := \
  npc.PerfSignals=NPC_ENABLE_PERF \
  npc.PerfTypes=NPC_ENABLE_PERF \
  npc.PerfTables=NPC_ENABLE_PERF \
  npc.DicArchCounterStats=NPC_ENABLE_PERF \
  npc.PerfCounterDescriptors=NPC_ENABLE_PERF \
  npc.PerfCounterAccumulator=NPC_ENABLE_PERF

OPTIONAL_CPP_SRCS := \
  sim/PerfCounterAccumulator.cpp \
  sim/PerfCounterDescriptors.cpp
