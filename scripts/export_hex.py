# Copie automatique du .hex vers proteus/ après chaque build release
import shutil, os
try:
    from SCons.Script import DefaultEnvironment
except ImportError:
    # SCons not available, define a dummy for IDE analysis
    def DefaultEnvironment():
        return None

env = DefaultEnvironment()
def copy_hex(source, target, env):
    hex_path = str(target[0])
    shutil.copy(hex_path, "proteus/domus.hex")
    print(f"[Proteus] .hex copié → proteus/domus.hex")

env.AddPostAction("$BUILD_DIR/${PROGNAME}.hex", copy_hex)