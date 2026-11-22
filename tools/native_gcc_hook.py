# Pre-script del entorno [env:native] (pruebas en el PC): si gcc no está en el
# PATH, añade el de MSYS2 (C:\msys64\mingw64\bin) solo para esta compilación.
import os
import shutil

Import("env")  # noqa: F821 (lo inyecta PlatformIO/SCons)

CANDIDATES = [r"C:\msys64\mingw64\bin", r"C:\msys64\ucrt64\bin"]

if shutil.which("gcc", path=env["ENV"].get("PATH")) is None:  # noqa: F821
    for folder in CANDIDATES:
        if os.path.isfile(os.path.join(folder, "gcc.exe")):
            env.PrependENVPath("PATH", folder)  # noqa: F821
            print("[native] usando gcc de " + folder)
            break
    else:
        print("[native] AVISO: no se encontró gcc (instala MSYS2 o MinGW-w64)")
