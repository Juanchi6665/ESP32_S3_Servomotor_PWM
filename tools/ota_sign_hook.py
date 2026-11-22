# Post-script de PlatformIO: tras crear firmware.bin, genera firmware.sgota (el
# paquete firmado para actualizar desde la web) si existe la clave de firma
# (tools/sign_firmware.py init). Sin clave solo avisa: la OTA queda desactivada.
import os
import runpy
from pathlib import Path

Import("env")  # noqa: F821 (lo inyecta PlatformIO/SCons)


def sign_after_build(source, target, env):  # noqa: ARG001 (firma que exige SCons)
    root = env.subst("$PROJECT_DIR")
    key = Path(root) / "keys" / "ota_signing_key.pem"
    if not key.is_file():
        print("[ota] Sin clave de firma (python tools/sign_firmware.py init): no se genera .sgota")
        return
    signer = runpy.run_path(os.path.join(root, "tools", "sign_firmware.py"))
    bin_path = Path(str(target[0]))
    out = bin_path.with_suffix(".sgota")
    try:
        size = signer["sign_file"](key, bin_path, out)
        print(f"[ota] Firmware firmado para la web: {out} ({size} bytes)")
        if not signer["header_matches"](signer["load_private_key"](key)):
            print("[ota] AVISO: include/ota_key.h no corresponde a la clave privada")
    except Exception as exc:  # pylint: disable=broad-except
        print(f"[ota] ERROR al firmar: {exc}")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", sign_after_build)  # noqa: F821
