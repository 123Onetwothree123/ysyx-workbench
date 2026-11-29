package ysyx_26030103.io.debug
import chisel3._
class DebugIO extends Bundle
    with DebugRegisterPorts
    with DebugExecPorts
    with DebugTrapPorts
