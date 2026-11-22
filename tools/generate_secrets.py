#!/usr/bin/env python3
"""Genera include/secrets.h para el firmware del servo.

Contenido generado:
  - Nombre (SSID) y clave de la red Wi-Fi que creará el ESP32 (punto de acceso).
  - Hash PBKDF2-HMAC-SHA256 (con sal aleatoria) de la contraseña de
    administrador. La contraseña en claro NO se guarda en ningún sitio.
  - Certificado TLS autofirmado ECDSA P-256 y su clave privada, nuevos en cada
    ejecución y únicos para este dispositivo.

Uso (desde la raíz del proyecto, con el Python de PlatformIO):
  Windows:  %USERPROFILE%\\.platformio\\penv\\Scripts\\python.exe tools\\generate_secrets.py
  Linux/Mac: ~/.platformio/penv/bin/python tools/generate_secrets.py

El certificado incluye por defecto la IP del punto de acceso (192.168.4.1).

Si la entrada estándar no es una terminal, lee los valores línea a línea
(SSID, clave Wi-Fi, contraseña admin, repetición) para poder automatizarlo.
"""

from __future__ import annotations

import argparse
import datetime
import getpass
import hashlib
import ipaddress
import os
import secrets
import sys
from pathlib import Path

try:
    from cryptography import x509
    from cryptography.hazmat.primitives import hashes, serialization
    from cryptography.hazmat.primitives.asymmetric import ec
    from cryptography.x509.oid import ExtendedKeyUsageOID, NameOID
except ImportError:
    sys.exit(
        "Falta el paquete 'cryptography'. Ejecuta este script con el Python de "
        "PlatformIO (ver la cabecera del archivo) o instala: pip install cryptography"
    )

PROJECT_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OUTPUT = PROJECT_ROOT / "include" / "secrets.h"
CERT_EXPORT = PROJECT_ROOT / "certs" / "servo-esp32.crt"

# Coste del hash. Más iteraciones = más lento para un atacante que haya leído
# la flash, pero también más lento cada login en el ESP32 (el monitor serie
# muestra cuánto tarda; ~1 s es un buen equilibrio).
DEFAULT_ITERATIONS = 20000
DEFAULT_AP_IP = "192.168.4.1"  # WifiSupervisor::kApIp
MIN_ADMIN_PASSWORD = 12
MAX_ADMIN_PASSWORD = 128  # coincide con maxlength del formulario


def read_value(label: str, secret: bool) -> str:
    if not sys.stdin.isatty():
        line = sys.stdin.readline()
        if not line:
            sys.exit(f"Entrada terminada antes de leer: {label}")
        return line.rstrip("\r\n")
    return getpass.getpass(f"{label}: ") if secret else input(f"{label}: ")


def c_string(text: str) -> str:
    """Literal C seguro: ASCII imprimible tal cual, el resto como octal \\ooo."""
    out = []
    for byte in text.encode("utf-8"):
        char = chr(byte)
        if char in '\\"':
            out.append("\\" + char)
        elif 0x20 <= byte < 0x7F and char != "?":  # '?' evita trígrafos
            out.append(char)
        else:
            out.append(f"\\{byte:03o}")
    return '"' + "".join(out) + '"'


def c_bytes(data: bytes) -> str:
    return ", ".join(f"0x{b:02x}" for b in data)


def build_certificate(hostname: str, ips: list[ipaddress.IPv4Address], days: int):
    key = ec.generate_private_key(ec.SECP256R1())
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, hostname)])
    # "<hostname>.local" es el nombre mDNS: válido aunque el router cambie la IP.
    alt_names: list[x509.GeneralName] = [x509.DNSName(hostname), x509.DNSName(hostname + ".local")]
    alt_names += [x509.IPAddress(ip) for ip in ips]
    # La validez TOTAL (desde not_before) no puede pasar de 825 días: iOS/macOS
    # rechazan sin opción de continuar un certificado que exceda ese límite.
    not_before = datetime.datetime.now(datetime.timezone.utc) - datetime.timedelta(minutes=5)
    cert = (
        x509.CertificateBuilder()
        .subject_name(name)
        .issuer_name(name)
        .public_key(key.public_key())
        .serial_number(x509.random_serial_number())
        .not_valid_before(not_before)
        .not_valid_after(not_before + datetime.timedelta(days=days))
        .add_extension(x509.SubjectAlternativeName(alt_names), critical=False)
        .add_extension(x509.BasicConstraints(ca=False, path_length=None), critical=True)
        .add_extension(
            x509.KeyUsage(
                digital_signature=True, content_commitment=False, key_encipherment=False,
                data_encipherment=False, key_agreement=False, key_cert_sign=False,
                crl_sign=False, encipher_only=False, decipher_only=False,
            ),
            critical=True,
        )
        .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.SERVER_AUTH]), critical=False)
        .sign(key, hashes.SHA256())
    )
    cert_pem = cert.public_bytes(serialization.Encoding.PEM).decode("ascii")
    key_pem = key.private_bytes(
        serialization.Encoding.PEM,
        serialization.PrivateFormat.PKCS8,
        serialization.NoEncryption(),
    ).decode("ascii")
    fingerprint = cert.fingerprint(hashes.SHA256()).hex(":").upper()
    return cert_pem, key_pem, fingerprint


def write_private(path: Path, content: str) -> None:
    """Escritura atómica: si algo falla a mitad, el archivo anterior queda intacto
    en lugar de quedar vacío o a medias."""
    path.parent.mkdir(parents=True, exist_ok=True)
    temp = path.with_name(path.name + ".tmp")
    fd = os.open(temp, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)  # solo el propietario
    try:
        with os.fdopen(fd, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(content)
        os.replace(temp, path)
    finally:
        if temp.exists():
            temp.unlink()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--ip", action="append", default=None,
                        help=f"IP del ESP32 para el certificado (repetible, por defecto {DEFAULT_AP_IP})")
    parser.add_argument("--hostname", default="servo-esp32",
                        help="nombre del ESP32 (debe coincidir con kHostname de main.cpp)")
    parser.add_argument("--days", type=int, default=820,
                        help="validez del certificado en días (máx. 825 por Apple)")
    parser.add_argument("--iterations", type=int, default=DEFAULT_ITERATIONS)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--cert-out", type=Path, default=CERT_EXPORT,
                        help="dónde exportar el certificado público")
    parser.add_argument("--force", action="store_true", help="sobrescribir un secrets.h existente")
    args = parser.parse_args()

    # Un secrets.h vacío (p. ej. de un intento fallido) se puede reemplazar sin --force.
    if args.output.exists() and args.output.stat().st_size > 0 and not args.force:
        sys.exit(f"{args.output} ya existe. Usa --force para regenerar (cambia certificado y claves).")
    if not 1 <= args.days <= 825:
        sys.exit("--days debe estar entre 1 y 825 (límite de Apple; más días = rechazo en iPhone/Mac).")
    if args.iterations < 10000:
        sys.exit("--iterations debe ser al menos 10000.")
    try:
        ips = [ipaddress.IPv4Address(ip) for ip in (args.ip or [DEFAULT_AP_IP])]
    except ipaddress.AddressValueError as exc:
        sys.exit(f"IP no válida: {exc}")

    ssid = read_value("Nombre (SSID) de la red que creará el ESP32", secret=False)
    if not 1 <= len(ssid.encode("utf-8")) <= 32:
        sys.exit("El SSID debe tener entre 1 y 32 bytes.")
    wifi_password = read_value("Clave de esa red (WPA2/WPA3, 8-63 caracteres)", secret=True)
    if not 8 <= len(wifi_password.encode("utf-8")) <= 63:
        sys.exit("La clave debe tener entre 8 y 63 caracteres (no se admiten redes abiertas).")

    admin_password = read_value(f"Contraseña de administrador web (mín. {MIN_ADMIN_PASSWORD})", secret=True)
    if not MIN_ADMIN_PASSWORD <= len(admin_password) <= MAX_ADMIN_PASSWORD:
        sys.exit(f"La contraseña debe tener entre {MIN_ADMIN_PASSWORD} y {MAX_ADMIN_PASSWORD} caracteres.")
    if read_value("Repite la contraseña", secret=True) != admin_password:
        sys.exit("Las contraseñas no coinciden.")

    salt = secrets.token_bytes(16)
    digest = hashlib.pbkdf2_hmac("sha256", admin_password.encode("utf-8"), salt, args.iterations, 32)
    del admin_password

    cert_pem, key_pem, fingerprint = build_certificate(args.hostname, ips, args.days)
    generated = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")

    header = f"""// GENERADO por tools/generate_secrets.py el {generated}.
// CONTIENE SECRETOS: no lo subas a git ni lo compartas (está en .gitignore).
#pragma once

#include <stdint.h>

#define SERVO_SECRETS_FORMAT 1  // main.cpp comprueba esta marca

namespace secrets {{

// Red Wi-Fi propia (punto de acceso) que crea el ESP32.
constexpr char kWifiSsid[] = {c_string(ssid)};
constexpr char kWifiPassword[] = {c_string(wifi_password)};

// PBKDF2-HMAC-SHA256(contraseña, sal, iteraciones) -> 32 bytes.
constexpr uint32_t kAdminPbkdf2Iterations = {args.iterations};
constexpr uint8_t kAdminSalt[16] = {{{c_bytes(salt)}}};
constexpr uint8_t kAdminHash[32] = {{{c_bytes(digest)}}};

// Certificado autofirmado ECDSA P-256, válido {args.days} días.
// Huella SHA-256 (compárala con la que muestra el navegador):
// {fingerprint}
constexpr char kServerCertPem[] = R"PEM({cert_pem})PEM";
constexpr char kServerKeyPem[] = R"PEM({key_pem})PEM";

}}  // namespace secrets
"""
    write_private(args.output, header)
    args.cert_out.parent.mkdir(parents=True, exist_ok=True)
    args.cert_out.write_text(cert_pem, encoding="ascii")  # público: para importarlo como confiable

    print(f"\nGenerado: {args.output}")
    print(f"Certificado público (para importar en tu equipo): {args.cert_out}")
    print(f"Huella SHA-256: {fingerprint}")
    print("Certificado válido para: " + ", ".join(str(ip) for ip in ips))


if __name__ == "__main__":
    main()
