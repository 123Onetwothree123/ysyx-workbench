package ysyx_26030103.fpu

import chisel3._
import _root_.ysyx_26030103.config._

// Berkeley HardFloat 适配层：对外 IEEE-754，内部 RecFN，FMA 可选 MulAddRecFN/ExactFMA。
class HardFloatFPU(Config: NPCConfig)
    extends HardFloatFPUBase(Config)
    with FPUResponseShell
    with HardFloatFPUArith
    with HardFloatFPUResult
    with HardFloatFPUResponse {
}
