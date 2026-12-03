#!/usr/bin/env python3
"""Genera docs/CODEMAP.md: índice del código para encontrar cosas rápido.

Todo se deduce del código fuente (archivos, API pública con números de línea,
rutas HTTP, claves JSON, espacios NVS, pines/constantes, etiquetas de log, IDs
y funciones de la web), así que el mapa nunca contradice al código.

- Se ejecuta solo en cada compilación (tools/codemap_hook.py, pre-script de
  PlatformIO) y solo reescribe el archivo si algo cambió.
- A mano:  python tools/gen_codemap.py           (regenera)
           python tools/gen_codemap.py --check   (sale con 1 si está desactualizado)

Solo usa la biblioteca estándar. Nunca lee valores de include/secrets.h (solo
los nombres que exporta).
"""

from __future__ import annotations

import hashlib
import re
import sys
from pathlib import Path

OUTPUT = Path("docs") / "CODEMAP.md"
SOURCE_GLOBS = ["src/*.h", "src/*.cpp", "web/*.html", "web/*.css", "web/*.js", "tools/*.py",
                "platformio.ini"]


# --------------------------------------------------------------- utilidades ---

def strip_comment(line: str) -> str:
    """Quita el comentario // de una línea (ignorando // dentro de "...")."""
    out, in_str, i = [], False, 0
    while i < len(line):
        c = line[i]
        if c == '"' and (i == 0 or line[i - 1] != "\\"):
            in_str = not in_str
        if not in_str and line.startswith("//", i):
            break
        out.append(c)
        i += 1
    return "".join(out).rstrip()


def trailing_comment(line: str) -> str:
    m = re.search(r"//\s*(.+)$", line)
    return m.group(1).strip() if m else ""


def squash(text: str, limit: int = 120) -> str:
    text = re.sub(r"\s+", " ", text).strip()
    return text if len(text) <= limit else text[: limit - 1] + "…"


def md_cell(text: str) -> str:
    return text.replace("|", "\\|")


def file_purpose(lines: list[str]) -> str:
    """Primera línea del primer bloque de comentarios del archivo."""
    for line in lines[:40]:
        s = line.strip()
        if s.startswith("#") or not s:
            continue
        if s.startswith("//"):
            text = s.lstrip("/").strip()
            if text:
                return text
            continue
        if s.startswith('"""') or s.startswith("'''"):
            return s.strip("\"' ")
        if s.startswith("<!--") or s.startswith("/*"):  # HTML / CSS
            return re.sub(r"^(<!--|/\*)\s*|\s*(-->|\*/)$", "", s)
        break
    return ""


# ------------------------------------------------------------ cabeceras C++ ---

DECL_RE = re.compile(r"^(?:template\s*<[^>]*>\s*)?(enum\s+class|class|struct)\s+(\w+)\b")


def parse_header(path: Path, lines: list[str]) -> list[dict]:
    """Clases/structs con sus miembros públicos (una línea por miembro)."""
    types: list[dict] = []
    stack: list[dict] = []  # {"name","depth","access","entry"}
    depth = 0
    pending = ""  # declaración multilínea en curso
    pending_line = 0

    for no, raw in enumerate(lines, 1):
        code = strip_comment(raw)
        s = code.strip()

        top = stack[-1] if stack else None
        in_public_body = top is not None and depth == top["depth"] + 1 and top["access"] == "public"

        m = DECL_RE.match(s)
        if m and "{" in s:
            kind, name = m.group(1), m.group(2)
            qualified = "::".join([t["name"] for t in stack] + [name])
            if kind == "enum class":
                body = s[s.index("{") + 1 :]
                close = body.find("}")
                values = body[:close] if close >= 0 else body
                if top is None or in_public_body:
                    types.append({"name": qualified, "kind": "enum", "line": no,
                                  "file": path, "members": [], "values": squash(values, 100)})
            elif top is None or in_public_body:
                entry = {"name": qualified, "kind": kind, "line": no, "file": path, "members": []}
                types.append(entry)
                stack.append({"name": name, "depth": depth, "access": "public" if kind == "struct" else "private",
                              "entry": entry, "open": True})
        elif s in ("public:", "private:", "protected:") and top is not None and depth == top["depth"] + 1:
            top["access"] = s[:-1]
        elif in_public_body and s and not s.startswith(("}", "#", "friend")):
            # Miembro público: acumular hasta ';' o '{' (declaraciones multilínea).
            if not pending:
                pending_line = no
            pending = (pending + " " + s).strip()
            if pending.endswith((";", "{", "}")) or "{" in pending:
                sig = pending
                if "{" in sig:  # cuerpo en línea: quedarse con la firma
                    sig = sig[: sig.index("{")].rstrip() + " {…}"
                if not sig.startswith(("static_assert",)):
                    top["entry"]["members"].append((pending_line, squash(sig)))
                pending = ""

        opens, closes = code.count("{"), code.count("}")
        depth += opens - closes
        while stack and depth <= stack[-1]["depth"]:
            stack.pop()
    return types


# --------------------------------------------------------------- fuentes C++ ---

DEF_RE = re.compile(r"^[A-Za-z_][\w:<>,\s\*&]*?\b((?:\w+::)+~?\w+)\s*\(")
FREE_RE = re.compile(r"^(?:static\s+|inline\s+)?(?:const\s+)?[A-Za-z_][\w:<>\*&]*\s+[\*&]?(\w+)\s*\(")


def opens_body(lines: list[str], index: int) -> bool:
    """¿La declaración en `index` es una definición de función? Lo es si abre '{'
    con los paréntesis ya cerrados (un objeto global como `x({...});` no lo es)."""
    text = ""
    for j in range(index, min(index + 6, len(lines))):
        for c in strip_comment(lines[j]):
            if c == "{":
                return text.count("(") > 0 and text.count("(") == text.count(")")
            if c == ";":
                return False
            text += c
    return False


def parse_definitions(lines: list[str]) -> tuple[list[tuple[int, str]], list[tuple[int, str]]]:
    """Métodos Clase::metodo y funciones libres definidos a nivel de archivo."""
    methods, helpers = [], []
    for no, raw in enumerate(lines, 1):
        if not raw or raw[0] in " \t#/}":
            continue
        line = strip_comment(raw)
        if line.endswith(";") or not opens_body(lines, no - 1):
            continue  # declaración u objeto global, no una definición de función
        m = DEF_RE.match(line)
        if m:
            methods.append((no, m.group(1)))
            continue
        f = FREE_RE.match(line)
        if f and f.group(1) not in ("if", "for", "while", "switch", "return"):
            helpers.append((no, f.group(1)))
    return methods, helpers


def function_body(lines: list[str], name: str) -> tuple[int, list[str]]:
    """Líneas del cuerpo de la función `name` (definida en columna 0)."""
    for i, raw in enumerate(lines):
        if (raw and raw[0] not in " \t/#" and re.search(rf"\b{re.escape(name)}\s*\(", raw)
                and opens_body(lines, i)):
            body = []
            for j in range(i, len(lines)):
                body.append(lines[j])
                if j > i and lines[j].startswith("}"):
                    return i + 1, body
    return 0, []


def call_sequence(body: list[str]) -> list[str]:
    """Llamadas que empiezan línea (`obj.metodo(`) en el cuerpo de una función, en orden."""
    calls = [m.group(1) for raw in body[1:]
             for m in [re.match(r"\s*([\w.]+\s*\()", strip_comment(raw))] if m]
    return [c.replace(" ", "").rstrip("(") + "()" for c in calls if not c.startswith(("if", "for"))]


# ------------------------------------------------------------------ generar ---

def collect_sources(root: Path) -> list[Path]:
    files: list[Path] = []
    for pattern in SOURCE_GLOBS:
        files.extend(sorted(root.glob(pattern)))
    return files


def source_hash(root: Path, files: list[Path]) -> str:
    h = hashlib.sha256()
    for f in files:
        h.update(f.relative_to(root).as_posix().encode())
        h.update(f.read_bytes())
    return h.hexdigest()[:12]


def build(root: Path) -> str:
    files = collect_sources(root)
    text = {f: f.read_text(encoding="utf-8", errors="replace").splitlines() for f in files}
    rel = lambda p: p.relative_to(root).as_posix()  # noqa: E731
    out: list[str] = []
    w = out.append

    w("# CODEMAP — índice generado del proyecto")
    w("")
    w("> **Generado por `tools/gen_codemap.py` en cada compilación. No editar a mano.**")
    w("> Contexto curado (arquitectura, reglas, recetas): `CLAUDE.md`.")
    w(f"> Huella de las fuentes: `{source_hash(root, files)}`")
    w("")

    # Módulos (.h + .cpp) y otros archivos
    w("## Módulos y archivos")
    w("")
    w("| Módulo / archivo | Líneas (.h / .cpp) | Propósito |")
    w("|---|---|---|")
    seen: set[Path] = set()
    for f in files:
        if f in seen:
            continue
        if f.suffix in (".h", ".cpp"):
            header, impl = f.with_suffix(".h"), f.with_suffix(".cpp")
            seen.update({header, impl})
            sizes = " / ".join(str(len(text[p])) if p in text else "—" for p in (header, impl))
            purpose = file_purpose(text[header]) if header in text else file_purpose(text[impl])
            w(f"| `src/{f.stem}` | {sizes} | {md_cell(squash(purpose, 100))} |")
        else:
            seen.add(f)
            w(f"| `{rel(f)}` | {len(text[f])} | {md_cell(squash(file_purpose(text[f]), 100))} |")
    w("")

    # Constantes y cableado de main.cpp
    main = root / "src" / "main.cpp"
    if main in text:
        lines = text[main]
        w("## Constantes de hardware y ajustes (`src/main.cpp`)")
        w("")
        w("| Constante | Valor | Línea | Nota |")
        w("|---|---|---:|---|")
        for no, raw in enumerate(lines, 1):
            m = re.match(r"\s*constexpr\s+[\w:]+\s+(k\w+)(?:\[\])?\s*=\s*(.+?);", raw)
            if m:
                note = trailing_comment(raw)
                above = lines[no - 2].strip() if no > 1 else ""
                if not note and above.startswith("//") and "---" not in above:
                    # Comentario en la(s) línea(s) de encima: tomar la primera del bloque
                    # (los separadores tipo "// ---- Ajustes ---" no cuentan).
                    k = no - 2
                    while k > 0 and lines[k - 1].strip().startswith("//") and "---" not in lines[k - 1]:
                        k -= 1
                    note = lines[k].strip().lstrip("/").strip()
                w(f"| `{m.group(1)}` | `{md_cell(m.group(2))}` | {no} | {md_cell(squash(note, 80))} |")
        w("")

        w("## Cableado (`src/main.cpp`)")
        w("")
        instances = [(no, m.group(1), m.group(2)) for no, raw in enumerate(lines, 1)
                     for m in [re.match(r"^([A-Z]\w+)\s+(\w+)\s*[({;]", raw)] if m]
        w("- Instancias globales: " + ", ".join(f"`{name}` ({typ}):{no}" for no, typ, name in instances))
        for fn in ("setup", "loop"):
            start, body = function_body(lines, fn)
            w(f"- `{fn}()` (línea {start}), en orden: " + " → ".join(f"`{c}`" for c in call_sequence(body)))
        w("")

    # Cableado de la aplicación (App es dueña de los módulos)
    app_h, app_cpp = root / "src" / "App.h", root / "src" / "App.cpp"
    if app_h in text and app_cpp in text:
        w("## Cableado de módulos (`src/App.*`)")
        w("")
        members = [(no, m.group(1), m.group(2)) for no, raw in enumerate(text[app_h], 1)
                   for m in [re.match(r"^\s{2}([A-Z]\w+)\s+(\w+_);", raw)] if m]
        w("- Módulos, en orden de construcción: "
          + ", ".join(f"`{name}` ({typ}):{no}" for no, typ, name in members))
        for fn in ("App::begin", "App::update"):
            start, body = function_body(text[app_cpp], fn)
            w(f"- `{fn}()` (`App.cpp:{start}`), en orden: "
              + " → ".join(f"`{c}`" for c in call_sequence(body)))
        w("")

    # Rutas HTTP: cada controlador las registra con addRoute({...}) (router de SecureWebServer).
    route_re = re.compile(
        r'addRoute\(\{\s*"(/[^"]*)",\s*HTTP_(\w+),\s*Access::(\w+),\s*Activity::(\w+),\s*([\w:]+),'
        r'\s*this,\s*&http::bind<(\w+),\s*&\w+::(\w+)>\s*(?:,\s*Role::(\w+)\s*)?\}\)', re.S)
    sizes: dict[str, str] = {}  # constantes de tamaño de cuerpo -> valor
    for f in files:
        for raw in text[f]:
            ms = re.search(r"constexpr\s+size_t\s+(k\w+)\s*=\s*([^;]+);", raw)
            if ms:
                sizes[ms.group(1)] = ms.group(2).strip()
    routes = []
    for f in files:
        if f.suffix != ".cpp":
            continue
        joined = "\n".join(text[f])
        defs = {name.split("::")[-1]: no for no, name in parse_definitions(text[f])[0]}
        for m in route_re.finditer(joined):
            uri, method, access, activity, body, cls, fn, role = m.groups()
            # Rol mínimo (Route::minRole, por defecto Admin); en rutas Public no se mira.
            role = "—" if access == "Public" else (role or "Admin")
            body_value = body
            for _ in range(4):  # resuelve constantes encadenadas (kMaxIoBody = Clase::kMaxBodyBytes)
                body_value = sizes.get(body_value.split("::")[-1], body_value)
            routes.append((uri, method, access, role, activity, body_value, f"{cls}::{fn}",
                           f"{rel(f)}:{defs.get(fn, joined.count(chr(10), 0, m.start()) + 1)}"))
    if routes:
        max_routes = sizes.get("kMaxRoutes", "?")
        w("## Rutas HTTP (router de `SecureWebServer`)")
        w("")
        w(f"{len(routes)} rutas de {max_routes} (`kMaxRoutes`). Acceso: Public = nada; Page = sesión "
          "o redirige a /login; Session = sesión o 401; Mutation = sesión + origen + CSRF + cuerpo "
          "(borrado al terminar). Rol = rol mínimo (`Route::minRole`, por defecto Admin; User = "
          "también «Usuario»). Background = no renueva la inactividad de la sesión.")
        w("")
        w("| Método | Ruta | Acceso | Rol | Actividad | Cuerpo máx. | Handler | Definido en |")
        w("|---|---|---|---|---|---:|---|---|")
        for uri, method, access, role, activity, body, handler, where in sorted(routes):
            w(f"| {method} | `{uri}` | {access} | {role} | {activity} | {body} | `{handler}` | `{where}` |")
        w("")
        w("### Claves JSON de las respuestas (llamadas a `JsonWriter`)")
        w("")
        key_re = re.compile(r'\.(?:string|number|boolean|beginObject|beginArray)\("(\w+)"')
        for f in files:
            if f.suffix != ".cpp":
                continue
            for no, name in parse_definitions(text[f])[0]:
                _, body = function_body(text[f], name)
                keys = list(dict.fromkeys(key_re.findall("\n".join(body))))
                if keys:
                    w(f"- `{name}` (`{rel(f)}:{no}`): " + ", ".join(f"`{k}`" for k in keys))
        w("")

    # NVS
    w("## Espacios NVS (datos persistentes)")
    w("")
    w("| Espacio | Definido en | Lo borra el restablecimiento |")
    w("|---|---|---|")
    # 1) Definiciones: `constexpr char k...Namespace[] = "x"`, recordando la
    #    clase en la que están para resolver `Clase::kNvsNamespace`.
    nvs_defs: list[tuple[str, str]] = []  # (espacio, archivo:línea)
    by_symbol: dict[str, str] = {}        # "Clase::kNombre" -> espacio
    for f in files:
        if f.suffix not in (".cpp", ".h"):
            continue
        cls = None
        for no, raw in enumerate(text[f], 1):
            mc = re.match(r"\s*class\s+(\w+)", raw)
            if mc and not raw.rstrip().endswith(";"):
                cls = mc.group(1)
            m = re.search(r'constexpr\s+char\s+(k\w*Namespace\w*)\[\]\s*=\s*"([\w-]+)"', raw)
            if m:
                nvs_defs.append((m.group(2), f"{rel(f)}:{no}"))
                if cls:
                    by_symbol[f"{cls}::{m.group(1)}"] = m.group(2)
    # 2) Listas de FactoryReset (texto literal o constante de clase).
    reset_scopes: dict[str, list[str]] = {}
    fr = root / "src" / "FactoryReset.cpp"
    if fr in text:
        current = None
        for raw in text[fr]:
            m = re.search(r"k(\w+)Namespaces\[\]\s*=", raw)
            if m:
                current = m.group(1).lower()
                continue
            if current and raw.strip().startswith("};"):
                current = None
            if current:
                code = strip_comment(raw)
                names = re.findall(r'"([\w-]+)"', code)
                names += [by_symbol[s] for s in re.findall(r"\b\w+::k\w+", code) if s in by_symbol]
                for ns in names:
                    reset_scopes.setdefault(ns, []).append(current)
    for ns, where in nvs_defs:
        scopes = ", ".join(reset_scopes.get(ns, [])) or "**NO** (¡añadir a FactoryReset!)"
        w(f"| `{ns}` | `{where}` | {scopes} |")
    w("")

    # Clases y API pública
    w("## Tipos y API pública (cabeceras)")
    w("")
    for f in files:
        if f.suffix != ".h" or f.name == "WebAssets.h":
            continue
        for t in parse_header(f, text[f]):
            loc = f"{rel(f)}:{t['line']}"
            if t["kind"] == "enum":
                w(f"- **`{t['name']}`** (enum, `{loc}`): {t['values']}")
                continue
            w(f"- **`{t['name']}`** ({t['kind']}, `{loc}`)")
            for no, sig in t["members"]:
                w(f"  - {no}: `{sig}`")
    w("")

    # Definiciones en .cpp
    w("## Definiciones (`.cpp`)")
    w("")
    for f in files:
        if f.suffix != ".cpp":
            continue
        methods, helpers = parse_definitions(text[f])
        parts = [f"{name.split('::', 1)[-1] if '::' in name else name}:{no}" for no, name in methods]
        w(f"- `{rel(f)}`: " + (", ".join(parts) if parts else "—"))
        if helpers:
            w(f"  - auxiliares: " + ", ".join(f"{name}:{no}" for no, name in helpers))
    w("")

    # Logs: macros LOGE/LOGW/LOGI/LOGD("tag", ...) de src/Log.h y textos "[tag] ..." directos.
    w("## Etiquetas de log del monitor serie")
    w("")
    w("Niveles (`SERVO_LOG_LEVEL` en platformio.ini): E=error, W=aviso, I=información, D=depuración.")
    w("")
    tags: dict[str, dict[str, set[str]]] = {}
    for f in files:
        if f.suffix in (".cpp", ".h") and f.name != "Log.h":
            for raw in text[f]:
                for level, tag in re.findall(r'\bLOG([EWID])\("([a-z]+)"', raw):
                    tags.setdefault(tag, {}).setdefault(f.name, set()).add(level)
                for tag in re.findall(r'"\[([a-z]+)\]', raw):
                    tags.setdefault(tag, {}).setdefault(f.name, set())
    for tag in sorted(tags):
        where = [name + (f" ({''.join(sorted(lv, key='EWID'.index))})" if lv else "")
                 for name, lv in sorted(tags[tag].items())]
        w(f"- `[{tag}]`: " + ", ".join(where))
    w("")

    # Web (archivos reales en web/; src/WebAssets.h lo genera tools/build_web.py)
    web_files = [f for f in files if f.parent.name == "web"]
    if web_files:
        w("## Web (`web/` → `src/WebAssets.h` generado por `tools/build_web.py`)")
        w("")
        for f in web_files:
            if f.suffix == ".html":
                ids = [(no, i) for no, raw in enumerate(text[f], 1) for i in re.findall(r'id="(\w+)"', raw)]
                if ids:
                    w(f"- IDs de `{rel(f)}`: " + ", ".join(f"`{i}`:{no}" for no, i in ids))
            if f.suffix == ".js":
                funcs = [(no, m.group(1)) for no, raw in enumerate(text[f], 1)
                         for m in [re.search(r"^\s*(?:async\s+)?function\s+(\w+)\s*\(", raw)] if m]
                w(f"- Funciones de `{rel(f)}`: " + ", ".join(f"`{n}`:{no}" for no, n in funcs))
                apis = sorted(set(re.findall(r"'(/(?:api|logout)[\w/-]*)'", "\n".join(text[f]))))
                w("- Endpoints usados por el JS: " + ", ".join(f"`{a}`" for a in apis))
        w("")

    # secrets.h (solo nombres)
    secrets = root / "include" / "secrets.h"
    w("## `include/secrets.h` (generado, no versionar)")
    w("")
    if secrets.exists():
        names = re.findall(r"constexpr\s+[\w:]+\s+(k\w+)", secrets.read_text(encoding="utf-8", errors="replace"))
        w("Existe. Exporta (solo nombres): " + ", ".join(f"`secrets::{n}`" for n in names)
          + ", y la marca `SERVO_SECRETS_FORMAT`.")
    else:
        w("**No existe**: generarlo con `tools/generate_secrets.py` antes de compilar.")
    w("")
    return "\n".join(out) + "\n"


def generate(root: Path | str) -> bool:
    """Regenera el mapa. Devuelve True si el archivo cambió."""
    root = Path(root)
    content = build(root)
    target = root / OUTPUT
    if target.exists() and target.read_text(encoding="utf-8") == content:
        return False
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(content, encoding="utf-8", newline="\n")
    return True


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    if "--check" in sys.argv:
        target = root / OUTPUT
        fresh = target.exists() and target.read_text(encoding="utf-8") == build(root)
        print("CODEMAP al día" if fresh else "CODEMAP DESACTUALIZADO: ejecuta tools/gen_codemap.py")
        sys.exit(0 if fresh else 1)
    changed = generate(root)
    print(f"{OUTPUT.as_posix()} {'actualizado' if changed else 'sin cambios'}")


if __name__ == "__main__":
    main()
