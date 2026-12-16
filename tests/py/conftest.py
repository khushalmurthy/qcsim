import os
from pathlib import Path

import pytest

REPO_ROOT = Path(__file__).resolve().parents[2]
DEFAULT_BINARY = REPO_ROOT / "build" / "debug" / "tools" / "qcsim_run"


@pytest.fixture(scope="session")
def qcsim_run() -> Path:
    """Path to the qcsim_run binary. Override with QCSIM_RUN.

    Fails (does not skip) when the binary is missing, so a missing build
    never passes silently.
    """
    path = Path(os.environ.get("QCSIM_RUN", DEFAULT_BINARY))
    if not path.is_file() or not os.access(path, os.X_OK):
        pytest.fail(
            f"qcsim_run not found at {path}; build it "
            "(cmake --preset debug && cmake --build --preset debug) or set QCSIM_RUN"
        )
    return path
