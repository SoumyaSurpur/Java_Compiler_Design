#!/usr/bin/env python3
"""
Local web UI for the CS COMPILER project.

Serves a single-page app and exposes a JSON API that runs
javacc.exe on the submitted Java source, then returns every phase
artifact produced by the compiler.

Only the Python standard library is used.
"""

from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
import urllib.parse
import webbrowser
from concurrent.futures import ThreadPoolExecutor
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

# ---------------------------------------------------------------------------
# Paths / configuration
# ---------------------------------------------------------------------------

WEB_DIR = Path(__file__).resolve().parent
ROOT = WEB_DIR.parent
COMPILER = ROOT / "javacc.exe"
OUTPUT_ROOT = ROOT / "output"
WORK_DIR = ROOT / "web_workspace"
SAMPLES_DIR = ROOT / "samples"
DEMO_DIR = ROOT / "demo"

MAX_BODY_BYTES = 400_000
COMPILE_TIMEOUT = 240
DEFAULT_PORT = int(os.environ.get("PORT", "8000"))
COMPILE_LOCK = threading.Lock()
BATCH_TIMEOUT = 900

try:
    sys.stdout.reconfigure(errors="replace")
    sys.stderr.reconfigure(errors="replace")
except (AttributeError, ValueError):
    pass

MIME_TYPES = {
    ".html": "text/html; charset=utf-8",
    ".css": "text/css; charset=utf-8",
    ".js": "application/javascript; charset=utf-8",
    ".json": "application/json; charset=utf-8",
    ".svg": "image/svg+xml",
    ".ico": "image/x-icon",
    ".png": "image/png",
}


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

def read_text(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def detect_class_name(code: str) -> str | None:
    """Find the class name that should be used as the .java file name."""
    clean = re.sub(r"//[^\n]*", "", code)
    clean = re.sub(r"/\*.*?\*/", "", clean, flags=re.S)

    patterns = [
        r"\bpublic\s+(?:final\s+|abstract\s+|strictfp\s+)*class\s+([A-Za-z_$][A-Za-z0-9_$]*)",
        r"\bclass\s+([A-Za-z_$][A-Za-z0-9_$]*)",
    ]

    for pattern in patterns:
        match = re.search(pattern, clean)
        if match:
            return match.group(1)

    return None


def safe_source_file(rel: str) -> Path | None:
    """Resolve a project-relative path, restricted to samples/ and demo/."""
    rel = urllib.parse.unquote(rel or "").replace("\\", "/").lstrip("/")
    candidate = (ROOT / rel).resolve()

    try:
        candidate.relative_to(ROOT)
    except ValueError:
        return None

    if candidate.suffix.lower() != ".java" or not candidate.is_file():
        return None

    allowed = [SAMPLES_DIR.resolve(), DEMO_DIR.resolve()]

    if not any(candidate.is_relative_to(folder) for folder in allowed):
        return None

    return candidate


def list_samples() -> list[dict]:
    samples: list[dict] = []

    for folder in (DEMO_DIR, SAMPLES_DIR):
        if not folder.is_dir():
            continue

        for path in sorted(folder.glob("*.java")):
            samples.append({
                "path": f"{folder.name}/{path.name}",
                "name": path.name,
                "label": f"{folder.name} / {path.name}",
                "group": folder.name,
            })

    samples.sort(key=lambda s: (s["group"] != "demo", s["name"]))
    return samples


def grab(pattern: str, text: str, default=None):
    match = re.search(pattern, text, re.MULTILINE)
    return match.group(1).strip() if match else default


def to_int(value):
    try:
        return int(value)
    except (TypeError, ValueError):
        return value


def parse_metrics(combined: str, log: str) -> dict:
    text = (combined + "\n" + log) if combined else log

    def first(pattern: str, source: str):
        return grab(pattern, source)

    tokens = to_int(
        first(r"Tokens Count\s*:\s*(\d+)", text)
        or first(r"Total Tokens Identified\s*:\s*(\d+)", log)
    )

    bnf_rules = to_int(
        first(r"BNF Rules Used\s*:\s*(\d+)", text)
        or first(r"BNF Rules Used\s*:\s*(\d+)", log)
    )

    semantic = first(r"Type Check\s*:\s*([^\n]+)", text)

    if not semantic:
        semantic = (
            "PASSED (0 Errors)"
            if "No semantic errors" in log
            else "UNKNOWN"
        )

    initial_tac = to_int(
        first(r"Initial TAC\s*:\s*(\d+)", text)
        or first(r"Initial IR Instructions\s*:\s*(\d+)", log)
    )

    optimized_tac = to_int(
        first(r"Optimized TAC\s*:\s*(\d+)", text)
        or first(r"Optimized Instructions\s*:\s*(\d+)", log)
    )

    folding = to_int(
        first(r"Constant Folding\s*\((\d+)\)", text)
        or first(r"Constant Foldings\s*:\s*(\d+)", log)
        or 0
    )

    dead_code = first(r"Dead Code Eliminated\s*\((\d+)\)", text)

    if dead_code is None:
        branches = to_int(
            first(r"Dead Branches Eliminated\s*:\s*(\d+)", log) or 0
        )
        unreachable = to_int(
            first(r"Unreachable Code Elim\w*\s*:\s*(\d+)", log) or 0
        )
        stores = to_int(
            first(r"Dead Stores Eliminated\s*:\s*(\d+)", log) or 0
        )
        dead_code = branches + unreachable + stores

    dead_code = to_int(dead_code)

    reduction = first(r"Size Reduction\s*:\s*([\d.]+)", text)
    classes = to_int(first(r"Classes Built\s*:\s*(\d+)", text))
    jvm_status = (
        first(r"JVM Status\s*:\s*([^\n]+)", text)
        or "NOT RUN"
    )

    return {
        "tokens": tokens,
        "bnfRules": bnf_rules,
        "bnfTotal": 53,
        "semantic": semantic,
        "initialTac": initial_tac,
        "optimizedTac": optimized_tac,
        "folding": folding,
        "deadCode": dead_code,
        "reduction": reduction,
        "classes": classes,
        "jvmStatus": jvm_status.strip(),
    }


def extract_errors(log: str, sem: str) -> list[str]:
    parse_errors: list[str] = []
    semantic_errors: list[str] = []
    general: list[str] = []

    for line in log.splitlines():
        stripped = line.strip()

        match = re.match(
            r"^Parse error at line (\d+):\s*(.*)$",
            stripped
        )

        if match:
            message = (
                f"[Line {match.group(1)}] ERROR: {match.group(2)}"
            )

            if message not in parse_errors:
                parse_errors.append(message)

            continue

        if stripped.startswith("[!]"):
            if (
                stripped == "[!] Parse failed. Aborting pipeline."
                and parse_errors
            ):
                continue

            general.append(stripped)

    for line in sem.splitlines():
        stripped = line.strip()

        if (
            re.match(r"\[Line \d+\]\s+ERROR:", stripped)
            and stripped not in semantic_errors
        ):
            semantic_errors.append(stripped)

    return parse_errors + semantic_errors + general


def normalize_log_for_console(log: str) -> str:
    lines = log.splitlines()

    has_parse_error = any(
        re.match(r"^Parse error at line (\d+):", line.strip())
        for line in lines
    )

    out: list[str] = []

    for line in lines:
        stripped = line.strip()

        match = re.match(
            r"^Parse error at line (\d+):\s*(.*)$",
            stripped
        )

        if match:
            indent = line[:len(line) - len(line.lstrip())]
            out.append(
                f"{indent}[Line {match.group(1)}] ERROR: {match.group(2)}"
            )
            continue

        if (
            stripped == "[!] Parse failed. Aborting pipeline."
            and has_parse_error
        ):
            continue

        out.append(line)

    return "\n".join(out)


def echo_compile_to_console(
    class_name: str,
    log: str,
    exit_code: int
) -> None:
    try:
        print()
        print("=" * 78)
        print(
            f"  WEB COMPILE: {class_name}.java   (exit {exit_code})"
        )
        print("=" * 78)
        print(normalize_log_for_console(log).rstrip())
        print("=" * 78)
        print()
        sys.stdout.flush()
    except (BrokenPipeError, OSError):
        pass


# ---------------------------------------------------------------------------
# Compile
# ---------------------------------------------------------------------------

def compile_source(code: str, run_jvm: bool) -> dict:
    started = time.time()
    class_name = detect_class_name(code)

    if not class_name:
        raise ValueError(
            "No class declaration found. Add something like: "
            "public class Main { ... }"
        )

    if not re.fullmatch(
        r"[A-Za-z_$][A-Za-z0-9_$]{0,120}",
        class_name
    ):
        raise ValueError("Invalid class name detected in the source.")

    if not COMPILER.is_file():
        raise RuntimeError(
            "javacc.exe was not found. Run build.bat in the project root first."
        )

    WORK_DIR.mkdir(exist_ok=True)

    for stale in WORK_DIR.glob("*.java"):
        stale.unlink(missing_ok=True)

    source_path = WORK_DIR / f"{class_name}.java"
    source_path.write_text(
        code,
        encoding="utf-8",
        newline="\n"
    )

    out_dir = OUTPUT_ROOT / class_name
    shutil.rmtree(out_dir, ignore_errors=True)

    command = [
        str(COMPILER),
        f"web_workspace/{class_name}.java"
    ]

    if not run_jvm:
        command.append("--no-run")

    with COMPILE_LOCK:
        proc = subprocess.run(
            command,
            cwd=str(ROOT),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=COMPILE_TIMEOUT,
            check=False,
        )

        log = proc.stdout.decode("utf-8", errors="replace")
        echo_compile_to_console(
            class_name,
            log,
            proc.returncode
        )

    def artifact(suffix: str) -> str:
        return read_text(out_dir / f"{class_name}{suffix}")

    phases = {
        "tokens": artifact(".tokens"),
        "bnf": artifact(".bnf"),
        "ast": artifact(".ast"),
        "sem": artifact(".sem"),
        "ir": artifact(".ir"),
        "optIr": artifact(".opt.ir"),
        "optReport": artifact(".opt_report.txt"),
        "tir": artifact(".opt.tir"),
        "bytecode": artifact(".bytecode"),
        "javap": artifact(".javap"),
        "output": artifact(".output"),
        "combined": artifact(".combined.txt"),
    }

    metrics = parse_metrics(phases["combined"], log)
    errors = extract_errors(log, phases["sem"])

    return {
        "ok": proc.returncode == 0,
        "exitCode": proc.returncode,
        "className": class_name,
        "sourceName": source_path.name,
        "durationMs": int((time.time() - started) * 1000),
        "ran": run_jvm,
        "metrics": metrics,
        "phases": phases,
        "log": log,
        "errors": errors,
    }


# ---------------------------------------------------------------------------
# HTTP handler
# ---------------------------------------------------------------------------

class Handler(BaseHTTPRequestHandler):
    server_version = "JavaCompilerPlayground/1.0"
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        pass

    def handle_error(self, request, client_address):
        exc = sys.exc_info()[1]

        if isinstance(
            exc,
            (
                ConnectionResetError,
                ConnectionAbortedError,
                BrokenPipeError,
            )
        ):
            return

        super().handle_error(request, client_address)

    def send_bytes(
        self,
        status: int,
        payload: bytes,
        content_type: str
    ):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(payload)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()

        try:
            self.wfile.write(payload)
        except (BrokenPipeError, ConnectionResetError):
            pass

    def send_json(self, status: int, data):
        body = json.dumps(
            data,
            ensure_ascii=False
        ).encode("utf-8")

        self.send_bytes(
            status,
            body,
            "application/json; charset=utf-8"
        )

    def send_error_json(self, status: int, message: str):
        self.send_json(status, {"error": message})

    # -- GET routes ---------------------------------------------------------

    def do_GET(self):
        parsed = urllib.parse.urlparse(self.path)
        path = parsed.path

        try:
            if path == "/api/samples":
                self.send_json(200, list_samples())
                return

            if path == "/api/source":
                query = urllib.parse.parse_qs(parsed.query)
                rel = (query.get("file") or [""])[0]
                target = safe_source_file(rel)

                if target is None:
                    self.send_error_json(
                        404,
                        "Source file not found."
                    )
                    return

                self.send_json(200, {
                    "path": rel,
                    "name": target.name,
                    "code": read_text(target),
                })
                return

            if path in ("/", "/index.html"):
                self.send_static(WEB_DIR / "index.html")
                return

            relative = urllib.parse.unquote(path).lstrip("/")
            candidate = (WEB_DIR / relative).resolve()

            try:
                candidate.relative_to(WEB_DIR.resolve())
            except ValueError:
                self.send_error_json(404, "Not found.")
                return

            if candidate.is_file():
                self.send_static(candidate)
            else:
                self.send_error_json(404, "Not found.")

        except Exception as exc:
            self.send_error_json(
                500,
                f"Server error: {exc}"
            )

    # -- POST routes --------------------------------------------------------

    def do_POST(self):
        parsed = urllib.parse.urlparse(self.path)

        # CUSTOM PARALLEL EXECUTION - EXACTLY FOUR SELECTED PROGRAMS

        if parsed.path == "/api/parallel-selected":
            try:
                try:
                    length = int(
                        self.headers.get("Content-Length", "0")
                    )
                except ValueError:
                    length = 0

                if length <= 0 or length > MAX_BODY_BYTES:
                    self.send_error_json(
                        400,
                        "Invalid request size."
                    )
                    return

                try:
                    payload = json.loads(
                        self.rfile.read(length).decode("utf-8")
                    )
                except (
                    json.JSONDecodeError,
                    UnicodeDecodeError
                ) as exc:
                    self.send_error_json(
                        400,
                        f"Invalid JSON: {exc}"
                    )
                    return

                if not isinstance(payload, dict):
                    self.send_error_json(
                        400,
                        "Invalid request data."
                    )
                    return

                files = payload.get("files")

                if (
                    not isinstance(files, list)
                    or len(files) != 4
                    or not all(
                        isinstance(item, str)
                        for item in files
                    )
                ):
                    self.send_error_json(
                        400,
                        "Select exactly four valid Java programs."
                    )
                    return

                if len(set(files)) != 4:
                    self.send_error_json(
                        400,
                        "Duplicate program selections are not allowed."
                    )
                    return

                validated = []

                for rel in files:
                    target = safe_source_file(rel)

                    if (
                        target is None
                        or not target.is_relative_to(
                            SAMPLES_DIR.resolve()
                        )
                        or target.suffix.lower() != ".java"
                    ):
                        self.send_error_json(
                            400,
                            f"Invalid sample file: {rel}"
                        )
                        return

                    validated.append((rel, target))

                if len(
                    set(target.stem for _, target in validated)
                ) != 4:
                    self.send_error_json(
                        400,
                        "Selected programs must have different filenames."
                    )
                    return

                if not COMPILER.is_file():
                    self.send_error_json(
                        500,
                        "javacc.exe not found. Run build.bat first."
                    )
                    return

                def run_one(item):
                    rel, target = item
                    started_one = time.time()
                    output_dir = OUTPUT_ROOT / target.stem

                    # Remove previous artifacts so an old PASS cannot be reused.
                    shutil.rmtree(
                        output_dir,
                        ignore_errors=True
                    )

                    command = [
                        str(COMPILER),
                        rel.replace("\\", "/"),
                        "--brief",
                    ]

                    try:
                        proc = subprocess.run(
                            command,
                            cwd=str(ROOT),
                            stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT,
                            timeout=COMPILE_TIMEOUT,
                            check=False,
                        )

                        log = proc.stdout.decode(
                            "utf-8",
                            errors="replace"
                        )

                        runtime_output = read_text(
                            output_dir / f"{target.stem}.output"
                        )

                        report = read_text(
                            output_dir / f"{target.stem}.combined.txt"
                        )

                        success = (
                            proc.returncode == 0
                            and re.search(
                                r"Mini JVM Status:\s*SUCCESS",
                                report,
                                re.IGNORECASE,
                            ) is not None
                        )

                        output = (
                            runtime_output
                            or report
                            or log
                        )

                        if not success and log:
                            output += (
                                "\n\n===== COMPILER LOG =====\n"
                                + log
                            )

                        return {
                            "name": target.name,
                            "path": rel,
                            "status": (
                                "PASS"
                                if success
                                else "FAIL"
                            ),
                            "exitCode": proc.returncode,
                            "durationMs": int(
                                (time.time() - started_one) * 1000
                            ),
                            "output": output,
                            "log": log,
                        }

                    except subprocess.TimeoutExpired:
                        return {
                            "name": target.name,
                            "path": rel,
                            "status": "FAIL",
                            "exitCode": -1,
                            "durationMs": int(
                                (time.time() - started_one) * 1000
                            ),
                            "output": "Execution timed out.",
                            "log": "Execution timed out.",
                        }

                    except Exception as exc:
                        return {
                            "name": target.name,
                            "path": rel,
                            "status": "FAIL",
                            "exitCode": -1,
                            "durationMs": int(
                                (time.time() - started_one) * 1000
                            ),
                            "output": str(exc),
                            "log": str(exc),
                        }

                started = time.time()

                # Hold the lock against normal web compile/batch requests.
                # The four worker subprocesses themselves run concurrently.
                with COMPILE_LOCK:
                    with ThreadPoolExecutor(
                        max_workers=4
                    ) as executor:
                        results = list(
                            executor.map(run_one, validated)
                        )

                self.send_json(200, {
                    "ok": all(
                        result["status"] == "PASS"
                        for result in results
                    ),
                    "mode": "custom-parallel",
                    "durationMs": int(
                        (time.time() - started) * 1000
                    ),
                    "results": results,
                })

            except Exception as exc:
                self.send_error_json(
                    500,
                    f"Custom parallel execution failed: {exc}"
                )

            return
                # CUSTOM PARALLEL EXECUTION - FOUR SELECTED PROGRAMS

        if parsed.path == "/api/parallel-selected":
            try:
                length = int(self.headers.get("Content-Length", "0"))

                if length <= 0 or length > MAX_BODY_BYTES:
                    self.send_error_json(400, "Invalid request size.")
                    return

                payload = json.loads(
                    self.rfile.read(length).decode("utf-8")
                )

                files = payload.get("files")

                if not isinstance(files, list) or len(files) != 4:
                    self.send_error_json(
                        400,
                        "Select exactly four Java programs."
                    )
                    return

                if not all(isinstance(f, str) for f in files):
                    self.send_error_json(400, "Invalid file selection.")
                    return

                if len(set(files)) != 4:
                    self.send_error_json(
                        400,
                        "Duplicate selections are not allowed."
                    )
                    return

                selected = []

                for rel in files:
                    target = safe_source_file(rel)

                    if (
                        target is None
                        or not target.is_relative_to(SAMPLES_DIR.resolve())
                    ):
                        self.send_error_json(
                            400,
                            f"Invalid sample file: {rel}"
                        )
                        return

                    selected.append((rel, target))

                if len(set(target.stem for _, target in selected)) != 4:
                    self.send_error_json(
                        400,
                        "All four programs must have different filenames."
                    )
                    return

                if not COMPILER.is_file():
                    self.send_error_json(500, "javacc.exe not found.")
                    return

                def run_one(item):
                    rel, target = item
                    started = time.time()
                    output_dir = OUTPUT_ROOT / target.stem

                    shutil.rmtree(output_dir, ignore_errors=True)

                    try:
                        proc = subprocess.run(
                            [
                                str(COMPILER),
                                rel.replace("\\", "/"),
                                "--brief"
                            ],
                            cwd=str(ROOT),
                            stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT,
                            timeout=COMPILE_TIMEOUT,
                            check=False
                        )

                        log = proc.stdout.decode(
                            "utf-8",
                            errors="replace"
                        )

                        runtime_output = read_text(
                            output_dir / f"{target.stem}.output"
                        )

                        report = read_text(
                            output_dir / f"{target.stem}.combined.txt"
                        )

                        success = (
                            proc.returncode == 0
                            and re.search(
                                r"Mini JVM Status:\s*SUCCESS",
                                report,
                                re.IGNORECASE
                            ) is not None
                        )

                        return {
                            "name": target.name,
                            "path": rel,
                            "status": "PASS" if success else "FAIL",
                            "exitCode": proc.returncode,
                            "durationMs": int(
                                (time.time() - started) * 1000
                            ),
                            "output": runtime_output or report or log,
                            "log": log
                        }

                    except subprocess.TimeoutExpired:
                        return {
                            "name": target.name,
                            "path": rel,
                            "status": "FAIL",
                            "exitCode": -1,
                            "durationMs": int(
                                (time.time() - started) * 1000
                            ),
                            "output": "Execution timed out.",
                            "log": "Execution timed out."
                        }

                    except Exception as exc:
                        return {
                            "name": target.name,
                            "path": rel,
                            "status": "FAIL",
                            "exitCode": -1,
                            "durationMs": int(
                                (time.time() - started) * 1000
                            ),
                            "output": str(exc),
                            "log": str(exc)
                        }

                started = time.time()

                with COMPILE_LOCK:
                    with ThreadPoolExecutor(max_workers=4) as executor:
                        results = list(executor.map(run_one, selected))

                self.send_json(200, {
                    "ok": all(
                        r["status"] == "PASS" for r in results
                    ),
                    "mode": "custom-parallel",
                    "durationMs": int(
                        (time.time() - started) * 1000
                    ),
                    "results": results
                })

            except Exception as exc:
                self.send_error_json(
                    500,
                    f"Custom parallel execution failed: {exc}"
                )

            return

        # Run the project's existing 21-program serial or parallel test script.

        if parsed.path == "/api/batch-run":
            try:
                length = int(
                    self.headers.get("Content-Length") or 0
                )
            except ValueError:
                length = 0

            if length <= 0 or length > 10_000:
                self.send_error_json(
                    400,
                    "Invalid request body."
                )
                return

            try:
                payload = json.loads(
                    self.rfile.read(length).decode("utf-8")
                )
            except (
                json.JSONDecodeError,
                UnicodeDecodeError
            ) as exc:
                self.send_error_json(
                    400,
                    f"Invalid JSON: {exc}"
                )
                return

            mode = payload.get("mode")

            scripts = {
                "serial": ROOT / "run_all.bat",
                "parallel": ROOT / "run_parallel.ps1",
            }

            if mode not in scripts:
                self.send_error_json(
                    400,
                    "Mode must be 'serial' or 'parallel'."
                )
                return

            script = scripts[mode]

            if not script.is_file():
                self.send_error_json(
                    404,
                    f"{script.name} was not found in the project folder."
                )
                return

            if mode == "serial":
                command = [
                    "cmd.exe",
                    "/c",
                    str(script)
                ]
            else:
                command = [
                    "powershell.exe",
                    "-NoProfile",
                    "-ExecutionPolicy",
                    "Bypass",
                    "-File",
                    str(script),
                ]

            started = time.time()

            try:
                with COMPILE_LOCK:
                    proc = subprocess.run(
                        command,
                        cwd=str(ROOT),
                        stdout=subprocess.PIPE,
                        stderr=subprocess.STDOUT,
                        timeout=BATCH_TIMEOUT,
                        check=False,
                    )

                log = proc.stdout.decode(
                    "utf-8",
                    errors="replace"
                )

                self.send_json(200, {
                    "ok": proc.returncode == 0,
                    "mode": mode,
                    "exitCode": proc.returncode,
                    "durationMs": int(
                        (time.time() - started) * 1000
                    ),
                    "log": log,
                })

            except subprocess.TimeoutExpired:
                self.send_error_json(
                    504,
                    "Batch execution timed out after 15 minutes."
                )

            except Exception as exc:
                self.send_error_json(
                    500,
                    f"Batch execution failed: {exc}"
                )

            return

        if parsed.path != "/api/compile":
            self.send_error_json(404, "Not found.")
            return

        try:
            length = int(
                self.headers.get("Content-Length") or 0
            )
        except ValueError:
            length = 0

        if length <= 0:
            self.send_error_json(
                400,
                "Empty request body."
            )
            return

        if length > MAX_BODY_BYTES:
            self.send_error_json(
                413,
                "Source is too large (max 400 KB)."
            )
            return

        try:
            payload = json.loads(
                self.rfile.read(length).decode("utf-8")
            )
        except (
            json.JSONDecodeError,
            UnicodeDecodeError
        ) as exc:
            self.send_error_json(
                400,
                f"Invalid JSON: {exc}"
            )
            return

        code = payload.get("code", "")
        run_jvm = bool(payload.get("run", True))

        if not isinstance(code, str) or not code.strip():
            self.send_error_json(
                400,
                "No source code supplied."
            )
            return

        try:
            result = compile_source(code, run_jvm)
            self.send_json(200, result)

        except ValueError as exc:
            self.send_error_json(
                400,
                str(exc)
            )

        except subprocess.TimeoutExpired:
            self.send_error_json(
                504,
                "Compilation timed out. Try a smaller program."
            )

        except Exception as exc:
            self.send_error_json(
                500,
                f"Compilation failed: {exc}"
            )

    # -- static files -------------------------------------------------------

    def send_static(self, path: Path):
        try:
            data = path.read_bytes()
        except OSError:
            self.send_error_json(
                404,
                "Not found."
            )
            return

        content_type = MIME_TYPES.get(
            path.suffix.lower(),
            "application/octet-stream"
        )

        self.send_bytes(
            200,
            data,
            content_type
        )


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------

class QuietThreadingHTTPServer(ThreadingHTTPServer):
    """Silence normal client-disconnect tracebacks."""

    daemon_threads = True

    def handle_error(self, request, client_address):
        exc = sys.exc_info()[1]

        if isinstance(
            exc,
            (
                ConnectionResetError,
                ConnectionAbortedError,
                BrokenPipeError,
                TimeoutError,
            )
        ):
            return

        super().handle_error(request, client_address)


def main() -> int:
    if not COMPILER.is_file():
        print("[!] javacc.exe not found in the project root.")
        print("    Build it first with:  build.bat")
        return 1

    open_browser = "--no-browser" not in sys.argv
    port = DEFAULT_PORT
    httpd = None

    for candidate in range(port, port + 12):
        try:
            httpd = QuietThreadingHTTPServer(
                ("127.0.0.1", candidate),
                Handler
            )
            port = candidate
            break
        except OSError:
            continue

    if httpd is None:
        print("[!] Could not bind to a local port (8000-8011).")
        return 1

    url = f"http://127.0.0.1:{port}/"

    print()
    print("  ==================================================")
    print("                JAVA COMPILER - WEB UI")
    print("  ==================================================")
    print(f"  URL    : {url}")
    print("  Phases : scanner, parser, semantic, TAC, optimizer, bytecode, run")
    print("  Stop   : Ctrl+C")
    print()

    if open_browser:
        threading.Timer(
            0.6,
            lambda: webbrowser.open(url)
        ).start()

    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        print("\n  Server stopped.")
    finally:
        httpd.server_close()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())