package ysyx_26030103.fpu
import _root_.ysyx_26030103.config._
class FudianFPU(Config: NPCConfig)
    extends FudianFPUBase(Config)
    with FPUResponseShell
    with FudianFPUArith
    with FudianFPUResult
    with FudianFPUResponse {
}
