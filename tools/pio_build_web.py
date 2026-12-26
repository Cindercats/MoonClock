# PlatformIO runs this before every build (see platformio.ini: extra_scripts).
Import("env")  # noqa: F821  (provided by PlatformIO)
import importlib.util
import os

root = env.subst("$PROJECT_DIR")  # noqa: F821
spec = importlib.util.spec_from_file_location("build_web", os.path.join(root, "tools", "build_web.py"))
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
module.build(root)
