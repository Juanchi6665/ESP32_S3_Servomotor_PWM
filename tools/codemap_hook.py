# Pre-script de PlatformIO: regenera docs/CODEMAP.md en cada compilación para
# que el índice del código nunca quede desactualizado. Si algo falla, solo
# avisa: la compilación del firmware no depende de esto.
import os
import runpy

Import("env")  # noqa: F821 (lo inyecta PlatformIO/SCons)

root = env.subst("$PROJECT_DIR")  # noqa: F821
try:
    generator = runpy.run_path(os.path.join(root, "tools", "gen_codemap.py"))
    changed = generator["generate"](root)
    print("[codemap] docs/CODEMAP.md " + ("actualizado" if changed else "al dia"))
except Exception as exc:  # pylint: disable=broad-except
    print("[codemap] Aviso: no se pudo regenerar docs/CODEMAP.md (%s)" % exc)
