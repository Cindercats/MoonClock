# Keeps this computer's folder names (and so the user name) out of the program. The
# framework's error messages include the full path of each source file; this shortens them.
Import("env")

for variable, name in (("PROJECT_PACKAGES_DIR", "packages"), ("PROJECT_DIR", "project")):
    folder = env.subst("$" + variable)
    for spelling in sorted({folder.replace("\\", "/"), folder.replace("/", "\\")}):
        env.Append(CCFLAGS=["-fmacro-prefix-map=%s=%s" % (spelling, name)])
