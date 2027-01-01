# Passes OTA_PASSWORD from src/config.h to the upload tool, so it is stored in one place only.
import os
import re

Import("env")

with open(os.path.join(env.subst("$PROJECT_SRC_DIR"), "config.h")) as config:
    match = re.search(r'^\s*#define\s+OTA_PASSWORD\s+"([^"]+)"', config.read(), re.M)

if not match:
    raise SystemExit("OTA_PASSWORD is missing in src/config.h, see src/config.h.example")

env.Append(UPLOADERFLAGS=["--auth=" + match.group(1)])
