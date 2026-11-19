"""Exercise the public visibility CLI through isolated Git and HTTP fixtures."""

import contextlib
import io
import json
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, mock_open, patch
from urllib.error import HTTPError, URLError


SCRIPT = Path(__file__).resolve().parents[1] / "git-folder-counts"


class PublicVisibilityTest(unittest.TestCase):
    """Verify repository visibility and safe fallback behavior."""

    def invoke(self, folder):
        """Run the CLI in an isolated argument and stdout context.

        Parameters: self - current test; folder - repository path.
        Returns: visibility output with its final newline stripped.
        """
        print(f"self={self!r} folder={folder!r}", file=sys.stderr)
        with contextlib.redirect_stdout(io.StringIO()) as stdout:
            with patch.object(sys, "argv", [str(SCRIPT), "--public", str(folder)]):
                runpy.run_path(SCRIPT, run_name="__main__")
        result = stdout.getvalue().strip()
        print(result, file=sys.stderr)
        return result

    def test_visibility(self):
        """Check positive, private, unsupported and unavailable origins.

        Parameters: self - current test.
        Returns: None.
        """
        print(f"self={self!r}", file=sys.stderr)
        cases = (
            ("https://github.com/Test/First.git", {"private": False, "visibility": "public"}, "1", "test/first"),
            ("git@github.com:Test/Second.git", {"private": True, "visibility": "private"}, "0", "test/second"),
            ("ssh://git@github.com/Test/Third", HTTPError("fixture", 404, "missing", None, None), "0", "test/third"),
            ("https://user:secret@github.com/Test/Fourth", URLError("offline"), "0", "test/fourth"),
            ("https://github.com.other.example/Test/First", None, "0", None),
            ("https://github.com/Test/..", None, "0", None),
            ("", None, "0", None),
        )
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp) / "workspace"
            subprocess.run(["git", "init", "-q", str(folder)], check=True)
            with patch.dict("os.environ", {"XDG_CACHE_HOME": str(Path(tmp) / "cache")}):
                for index, (origin, response, expected, identity) in enumerate(cases):
                    with self.subTest(origin=index):
                        if origin:
                            subprocess.run(["git", "-C", str(folder), "config", "remote.origin.url", origin], check=True)
                        else:
                            subprocess.run(["git", "-C", str(folder), "config", "--unset", "remote.origin.url"], check=True)
                        mock = Mock(side_effect=response) if isinstance(response, Exception) else mock_open(
                            read_data=json.dumps(response).encode())
                        with patch("urllib.request.urlopen", mock):
                            self.assertEqual(self.invoke(folder), expected)
                            if identity:
                                request = mock.call_args.args[0]
                                self.assertEqual(request.full_url, f"https://api.github.com/repos/{identity}")
                                self.assertNotIn("Authorization", request.headers)
                                if index in (0, 1, 2):
                                    self.assertEqual(self.invoke(folder), expected)
                                    self.assertEqual(mock.call_count, 1)
                            else:
                                mock.assert_not_called()
        print(None, file=sys.stderr)


if __name__ == "__main__":
    unittest.main()
