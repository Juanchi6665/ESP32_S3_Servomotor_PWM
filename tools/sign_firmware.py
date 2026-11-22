#!/usr/bin/env python3
"""Firma el firmware para la actualización desde la web (OTA).

  python tools/sign_firmware.py init [--force]
      Crea el par de claves ECDSA P-256 de ESTE proyecto:
        keys/ota_signing_key.pem  clave PRIVADA: nunca sale de este PC (gitignored).
                                  Si la pierdes, la OTA deja de servir (por USB sí).
        include/ota_key.h         clave PÚBLICA: se compila dentro del firmware.
      Después hay que grabar UNA VEZ por USB un firmware que lleve esa clave.

  python tools/sign_firmware.py sign [--bin RUTA] [--out RUTA]
      Crea el paquete firmado .sgota. Normalmente no hace falta: cada compilación
      lo genera solo (tools/ota_sign_hook.py) junto a firmware.bin.

Formato del paquete .sgota (enteros little-endian):
  0   8 B  magic "SGOTA\\x01\\x00\\x00"
  8   4 B  tamaño del firmware
  12  2 B  tamaño de la firma
  14  2 B  reservado (0)
  16  ...  firma ECDSA P-256 / SHA-256 del firmware, en DER (<= 72 B)
  ..  ...  firmware (el .bin de la aplicación)
El ESP32 (src/FirmwareUpdater.cpp) solo arranca el firmware si la firma es válida.

Usa el Python de PlatformIO (trae `cryptography`).
"""

from __future__ import annotations

import argparse
import hashlib
import struct
import sys
from pathlib import Path

try:
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import ec
except ImportError:
    sys.exit("Falta el paquete 'cryptography'. Ejecuta este script con el Python de PlatformIO.")

PROJECT_ROOT = Path(__file__).resolve().parent.parent
PRIVATE_KEY = PROJECT_ROOT / "keys" / "ota_signing_key.pem"
PUBLIC_HEADER = PROJECT_ROOT / "include" / "ota_key.h"
DEFAULT_BIN = PROJECT_ROOT / ".pio" / "build" / "4d_systems_esp32s3_gen4_r8n16" / "firmware.bin"

MAGIC = b"SGOTA\x01\x00\x00"
HEADER = struct.Struct("<8sIHH")  # magic, tamaño firmware, tamaño firma, reservado
MAX_SIGNATURE = 72


def public_pem(private_key: ec.EllipticCurvePrivateKey) -> str:
    return private_key.public_key().public_bytes(
        serialization.Encoding.PEM, serialization.PublicFormat.SubjectPublicKeyInfo).decode()


def fingerprint(private_key: ec.EllipticCurvePrivateKey) -> str:
    der = private_key.public_key().public_bytes(
        serialization.Encoding.DER, serialization.PublicFormat.SubjectPublicKeyInfo)
    digest = hashlib.sha256(der).hexdigest()
    return ":".join(digest[i:i + 4] for i in range(0, 32, 4))


def load_private_key(path: Path = PRIVATE_KEY) -> ec.EllipticCurvePrivateKey:
    key = serialization.load_pem_private_key(path.read_bytes(), password=None)
    if not isinstance(key, ec.EllipticCurvePrivateKey) or key.curve.name != "secp256r1":
        raise ValueError(f"{path} no es una clave ECDSA P-256")
    return key


def header_matches(private_key: ec.EllipticCurvePrivateKey, header: Path = PUBLIC_HEADER) -> bool:
    """¿include/ota_key.h contiene la clave pública de esta clave privada?"""
    if not header.exists():
        return False
    pem = public_pem(private_key)
    text = header.read_text(encoding="utf-8")
    body = "".join(line for line in pem.splitlines() if not line.startswith("-----"))
    return body in text.replace("\\n", "").replace('"', "").replace("\n", "").replace(" ", "")


def cmd_init(force: bool) -> int:
    if PRIVATE_KEY.exists() and not force:
        print(f"Ya existe {PRIVATE_KEY.relative_to(PROJECT_ROOT)}. Usa --force para crear otra "
              "(los equipos con la clave vieja rechazarán el firmware nuevo hasta grabarlo por USB).")
        return 1
    key = ec.generate_private_key(ec.SECP256R1())
    PRIVATE_KEY.parent.mkdir(parents=True, exist_ok=True)
    PRIVATE_KEY.write_bytes(key.private_bytes(
        serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
    try:
        PRIVATE_KEY.chmod(0o600)
    except OSError:
        pass
    pem_lines = "".join(f'    "{line}\\n"\n' for line in public_pem(key).splitlines())
    PUBLIC_HEADER.write_text(
        "// GENERADO por tools/sign_firmware.py init. Clave PÚBLICA (no es secreta) con la que\n"
        "// el firmware comprueba la firma de las actualizaciones OTA. No editar.\n"
        f"// Huella SHA-256: {fingerprint(key)}\n"
        "#pragma once\n\n"
        "#define SERVO_OTA_KEY_FORMAT 1\n\n"
        "namespace ota_key {\n"
        "constexpr char kPublicKeyPem[] =\n"
        f"{pem_lines.rstrip()};\n"
        "}  // namespace ota_key\n",
        encoding="utf-8", newline="\n")
    print(f"Clave privada: {PRIVATE_KEY.relative_to(PROJECT_ROOT)}  (guárdala en lugar seguro, NO la compartas)")
    print(f"Clave pública: {PUBLIC_HEADER.relative_to(PROJECT_ROOT)}")
    print(f"Huella:        {fingerprint(key)}")
    print("Ahora compila y graba UNA VEZ por USB; después podrás actualizar desde la web.")
    return 0


def sign_file(key_path: Path, bin_path: Path, out_path: Path) -> int:
    """Crea el paquete .sgota. Devuelve su tamaño."""
    key = load_private_key(key_path)
    firmware = bin_path.read_bytes()
    if not firmware or firmware[0] != 0xE9:
        raise ValueError(f"{bin_path} no parece una imagen de aplicación ESP32 (byte mágico 0xE9)")
    signature = key.sign(firmware, ec.ECDSA(hashes.SHA256()))
    if len(signature) > MAX_SIGNATURE:
        raise ValueError("firma demasiado larga")
    package = HEADER.pack(MAGIC, len(firmware), len(signature), 0) + signature + firmware
    out_path.write_bytes(package)
    return len(package)


def cmd_sign(bin_path: Path, out_path: Path | None) -> int:
    if not PRIVATE_KEY.exists():
        print("No hay clave de firma: ejecuta primero  python tools/sign_firmware.py init")
        return 1
    if not bin_path.exists():
        print(f"No existe {bin_path}: compila primero el firmware.")
        return 1
    out = out_path or bin_path.with_suffix(".sgota")
    size = sign_file(PRIVATE_KEY, bin_path, out)
    if not header_matches(load_private_key()):
        print("AVISO: include/ota_key.h no corresponde a esta clave: el ESP32 rechazará el paquete.")
    print(f"Paquete firmado: {out} ({size} bytes)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p_init = sub.add_parser("init", help="crear el par de claves")
    p_init.add_argument("--force", action="store_true", help="sustituir una clave existente")
    p_sign = sub.add_parser("sign", help="firmar un firmware.bin")
    p_sign.add_argument("--bin", type=Path, default=DEFAULT_BIN)
    p_sign.add_argument("--out", type=Path)
    args = parser.parse_args()
    try:
        if args.command == "init":
            return cmd_init(args.force)
        return cmd_sign(args.bin, args.out)
    except ValueError as exc:
        print(f"ERROR: {exc}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
