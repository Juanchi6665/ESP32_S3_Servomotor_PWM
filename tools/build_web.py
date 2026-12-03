#!/usr/bin/env python3
"""Genera src/WebAssets.h a partir de los archivos reales de la web (web/).

  web/index.html   panel (requiere sesión)      -> gzip
  web/login.html   acceso (con marcador ERROR)  -> dos trozos de texto
  web/brand.html   marca común, se inserta en {{BRAND}}
  web/footer.html  pie de página común (autoría), se inserta en {{FOOTER}}
  web/style.css    estilos                      -> gzip, URL versionada
  web/app.js       lógica del panel             -> gzip, URL versionada

- {{CSS}} y {{JS}} se sustituyen por "/style.css?v=<hash>" y "/app.js?v=<hash>":
  al cambiar el archivo cambia la URL, así el navegador puede guardarlos en
  caché mucho tiempo sin quedarse con una versión vieja.
- Los comentarios HTML (<!-- -->) no se envían (salvo el marcador ERROR).
- Comprueba las reglas de seguridad de la web y FALLA si se rompen:
  nada de <script> sin src, <style>, style="" ni on*= (lo bloquearía la CSP)
  y nada de innerHTML/outerHTML/insertAdjacentHTML/document.write en el JS.
- Salida determinista (gzip con mtime=0): solo reescribe el .h si cambia.

Se ejecuta solo en cada compilación (tools/web_assets_hook.py). A mano:
  python tools/build_web.py           (regenera)
  python tools/build_web.py --check   (sale con 1 si está desactualizado)
Solo usa la biblioteca estándar.
"""

from __future__ import annotations

import gzip
import hashlib
import re
import sys
from pathlib import Path

WEB_DIR = Path("web")
OUTPUT = Path("src") / "WebAssets.h"
ERROR_MARKER = "<!--ERROR-->"


class WebRuleError(ValueError):
    """Un archivo de la web rompe una regla de seguridad."""


def read(root: Path, name: str) -> str:
    return (root / WEB_DIR / name).read_text(encoding="utf-8")


def strip_html_comments(html: str) -> str:
    return re.sub(r"<!--(?!ERROR-->).*?-->\n?", "", html, flags=re.S)


def check_html(name: str, html: str) -> None:
    rules = [
        (r"<script(?![^>]*\bsrc=)[^>]*>", "<script> inline (usa web/app.js)"),
        (r"<style\b", "<style> inline (usa web/style.css)"),
        (r"\sstyle\s*=", 'atributo style="" (usa una clase en web/style.css)'),
        (r"\son[a-z]+\s*=", "manejador on*= (usa addEventListener en web/app.js)"),
    ]
    for pattern, problem in rules:
        m = re.search(pattern, html, flags=re.I)
        if m:
            line = html.count("\n", 0, m.start()) + 1
            raise WebRuleError(f"web/{name}:{line}: {problem}. La CSP lo bloquearía.")


def check_js(name: str, js: str) -> None:
    # Sin comentarios (se conservan los saltos de línea para el número de línea).
    # "//" solo cuenta como comentario al inicio o tras un espacio: así no se
    # confunde con "https://" dentro de un texto.
    code = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), js, flags=re.S)
    code = re.sub(r"(^|\s)//[^\n]*", r"\1", code, flags=re.M)
    for api in ("innerHTML", "outerHTML", "insertAdjacentHTML", "document.write"):
        idx = code.find(api)
        if idx >= 0:
            line = code.count("\n", 0, idx) + 1
            raise WebRuleError(f"web/{name}:{line}: {api} prohibido (datos siempre con textContent).")


def short_hash(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()[:10]


def c_bytes(name: str, data: bytes) -> str:
    rows = [", ".join(f"0x{b:02x}" for b in data[i:i + 16]) for i in range(0, len(data), 16)]
    body = ",\n    ".join(rows)
    return f"constexpr uint8_t {name}[] = {{\n    {body}}};\n"


def c_text(name: str, text: str) -> str:
    if ')HTML"' in text:
        raise WebRuleError(f"{name}: el texto contiene la secuencia )HTML\" (rompe el literal C++)")
    return f'constexpr char {name}[] = R"HTML({text})HTML";\n'


def build(root: Path) -> str:
    css = read(root, "style.css")
    js = read(root, "app.js")
    brand = strip_html_comments(read(root, "brand.html")).strip()
    footer = strip_html_comments(read(root, "footer.html")).strip()
    check_js("app.js", js)

    css_url = f"/style.css?v={short_hash(css.encode())}"
    js_url = f"/app.js?v={short_hash(js.encode())}"

    def page(name: str) -> str:
        html = strip_html_comments(read(root, name))
        html = html.replace("{{BRAND}}", brand).replace("{{FOOTER}}", footer)
        html = html.replace("{{CSS}}", css_url).replace("{{JS}}", js_url)
        if "{{" in html:
            raise WebRuleError(f"web/{name}: marcador {{...}} desconocido")
        check_html(name, html)
        return html

    index = page("index.html")
    login = page("login.html")
    if login.count(ERROR_MARKER) != 1:
        raise WebRuleError(f"web/login.html: debe contener una vez el marcador {ERROR_MARKER}")
    login_head, login_tail = login.split(ERROR_MARKER)

    def gz(text: str) -> bytes:
        return gzip.compress(text.encode("utf-8"), compresslevel=9, mtime=0)

    css_gz, js_gz, index_gz = gz(css), gz(js), gz(index)
    out = [
        "// GENERADO por tools/build_web.py a partir de web/. NO EDITAR: edita web/ y compila.\n",
        "//\n",
        f"// style.css {len(css.encode())} B -> {len(css_gz)} B gzip; "
        f"app.js {len(js.encode())} B -> {len(js_gz)} B; "
        f"index.html {len(index.encode())} B -> {len(index_gz)} B.\n",
        "#pragma once\n\n#include <cstddef>\n#include <cstdint>\n\n",
        "namespace web_assets {\n\n",
        "// Comprimidos con gzip: se envían con Content-Encoding: gzip.\n",
        c_bytes("kStyleCssGz", css_gz), "\n",
        c_bytes("kAppJsGz", js_gz), "\n",
        c_bytes("kAppHtmlGz", index_gz), "\n",
        "// Login sin comprimir: el servidor inserta un mensaje de error entre los dos trozos.\n",
        c_text("kLoginHead", login_head),
        c_text("kLoginTail", login_tail),
        "\n}  // namespace web_assets\n",
    ]
    return "".join(out)


def generate(root: Path | str) -> bool:
    """Regenera src/WebAssets.h. Devuelve True si cambió. Lanza WebRuleError si una regla falla."""
    root = Path(root)
    content = build(root)
    target = root / OUTPUT
    if target.exists() and target.read_text(encoding="utf-8") == content:
        return False
    target.write_text(content, encoding="utf-8", newline="\n")
    return True


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    try:
        if "--check" in sys.argv:
            target = root / OUTPUT
            current = target.read_text(encoding="utf-8") if target.exists() else ""
            ok = current == build(root)
            print("WebAssets.h al día" if ok else "WebAssets.h DESACTUALIZADO")
            return 0 if ok else 1
        print("src/WebAssets.h " + ("actualizado" if generate(root) else "al dia"))
        return 0
    except WebRuleError as exc:
        print(f"ERROR: {exc}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
