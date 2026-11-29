import _root_.ysyx_26030103.config._
object Elaborate extends App {
  private val targetDir = args(args.indexOf("--target-dir") + 1)
  private val configJsonPath = JsonConfig.resolvePath()
  private val config = JsonConfig.load(configJsonPath)
  private val settings = ElaborateConfig.build(config)
  ElaborateReport.print(settings.config, config.source)
  if (args.contains("--emit-chirrtl")) {
    ElaborateEmitter.emitCHIRRTL(settings, targetDir)
  } else {
    ElaborateEmitter.emit(settings, targetDir)
  }
}
