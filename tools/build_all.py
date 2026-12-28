"""Full standalone build and verification of GreasyCratez Flutez.

    python tools/build_all.py

Order: parameter contract -> programs -> probe -> native build (params.json) -> skin over baked Blender plates ->
logo check -> tile & icon -> full native + arm32 + arm64 + validator -> host_sim -> preset report -> previews -> zip.
"""
import json
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
os.chdir(root)
sdk = Path(os.environ.get("MPC_SDK", root.parents[1])).resolve()
hand = Path(os.environ.get("GC_HANDBOOK", sdk / "plugins/GreasyCratez-Handbook"))
py = sys.executable
SLUG = "flutez"


def run(*args, log=None):
    print(">", *args, flush=True)
    r = subprocess.run([str(a) for a in args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    text = r.stdout.decode(errors="replace")
    print(text, flush=True)
    if log:
        Path("build/" + log).write_text(text, encoding="utf-8")
    r.check_returncode()
    return text


def main():
    ext = ".exe" if os.name == "nt" else ""
    dll = "build/native/%s.%s" % (SLUG, "dll" if ext else "dylib" if sys.platform == "darwin" else "so")
    sim = sdk / ".sdk-tools" / ("host_sim" + ext)
    report = sdk / ".sdk-tools" / ("preset_report_check" + ext)
    Path("build").mkdir(parents=True, exist_ok=True)

    run(py, "tools/panel.py")
    run(py, "tools/bank.py")
    run(py, "tools/build_probe.py")
    run(str(root / ("build/probe" + ext)), log="probe.log")
    run(py, "tools/build_touch.py")
    run(str(root / ("build/touch" + ext)), log="touch.log")

    run(py, sdk / "tools/build.py", root, "--target", "native", log="native.log")
    if Path("tools/ww_skin.py").exists():
        shutil.rmtree("skins", ignore_errors=True)
        run(py, "tools/ww_skin.py", "build/params.json", "skins", "--preview", "docs/skin-preview", log="skin.log")
        if (hand / "tools/logo_check.py").exists():
            run(py, hand / "tools/logo_check.py", root)
        if Path("tools/chassis/tile.jpg").exists():
            run(py, sdk / "tools/make_tile.py", root, "--background", "tools/chassis/tile.jpg", "--dim", "0.14", "--blur", "0",
                "--accent", "#fff0b05a", "--font", "tools/fonts/TitilliumWeb-Black.ttf", "--name", "FLUTEZ", "--mpe", "--preview", "build/grid.png")

    run(py, sdk / "tools/build.py", root, log="sdk.log")
    run(sim, dll, "test", "--wav", "build/test.wav", log="host.log")
    if report.exists():
        run(report, dll, log="preset.log")
    else:
        print("Preset reporting checker unavailable. Run before release.")
    run(py, sdk / "tools/preview_ui.py", root, log="preview.log")
    dest = root / "docs/skin-preview/sdk"
    dest.mkdir(exist_ok=True, parents=True)
    for path in Path("build/preview").glob("TUI*.png"):
        shutil.copy(path, dest)

    run(py, sdk / "tools/package.py", root)
    ver = json.loads(Path("plugin.json").read_text(encoding="utf-8"))["version"]
    with zipfile.ZipFile("dist/%s-%s-mpc.zip" % (SLUG, ver)) as z:
        assert z.testzip() is None
        for arch in ("arm32", "arm64"):
            assert any(n.endswith("VST/%s-%s.so" % (SLUG, arch)) for n in z.namelist())
    print("Flutez standalone build and tests complete.")


if __name__ == "__main__":
    main()
