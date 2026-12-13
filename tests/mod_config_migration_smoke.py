from pathlib import Path
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from migrate_mod_config import migrate
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    old, new = root / "old", root / "new"
    old.mkdir(); new.mkdir()
    (old / "settings.conf").write_text("old")
    (old / "music").mkdir()
    (old / "music" / "song").write_bytes(b"audio")
    (old / "CameraDebug.txt").write_text("debug")
    (new / "settings.conf").write_text("new")
    assert migrate(old, new) == (1, 1)
    assert not (new / "music").exists()
    assert migrate(old, new, True) == (1, 1)
    assert (new / "settings.conf").read_text() == "new"
    assert (new / "music" / "song").read_bytes() == b"audio"
    assert not (new / "CameraDebug.txt").exists()
    assert migrate(old, new, True) == (0, 2)
    assert (old / "settings.conf").read_text() == "old"
    try:
        migrate(old, old / "nested", True)
        assert False
    except ValueError:
        pass
print("Non-destructive migration verified")
