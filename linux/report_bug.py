"""Open only a fixed public issue form. Never collect local context."""
import os
import subprocess

URL = "https://github.com/Hakagi/Daybreak-Companion/issues/new?template=linux.yml"


def open_form():
    env = os.environ.copy()
    # Use the host libraries for the external desktop opener.
    original = env.pop("LD_LIBRARY_PATH_ORIG", None)
    if original is not None:
        env["LD_LIBRARY_PATH"] = original
    elif env.get("_PYI_APPLICATION_HOME_DIR"):
        env.pop("LD_LIBRARY_PATH", None)
    try:
        return subprocess.run(["xdg-open", URL], env=env, stdin=subprocess.DEVNULL,
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                              timeout=12).returncode == 0
    except (OSError, subprocess.TimeoutExpired):
        return False
