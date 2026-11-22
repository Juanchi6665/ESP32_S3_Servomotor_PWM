# Pre-script de PlatformIO: genera src/WebAssets.h desde web/ antes de compilar.
# A diferencia del CODEMAP, aquí un fallo SÍ detiene la compilación: la web
# rompería una regla de seguridad o el firmware llevaría una web desactualizada.
import os
import runpy

Import("env")  # noqa: F821 (lo inyecta PlatformIO/SCons)

root = env.subst("$PROJECT_DIR")  # noqa: F821
generator = runpy.run_path(os.path.join(root, "tools", "build_web.py"))
try:
    changed = generator["generate"](root)
    print("[web] src/WebAssets.h " + ("actualizado" if changed else "al dia"))
except generator["WebRuleError"] as exc:
    print("[web] ERROR: %s" % exc)
    env.Exit(1)  # noqa: F821
