"""Negative checks for the documentation build, without changing the checkout."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import docs


class DocumentationTests(unittest.TestCase):
    def test_bad_source_link_and_private_page(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(docs, "ROOT", Path(folder)):
            page = Path(folder, "README.md")
            page.write_text("# Example\n[bad](missing.md)", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "missing.md"):
                docs.markdown("README.md", "dev")
            page.write_text("# Example\n[internal](AGENTS.md)", encoding="utf-8")
            Path(folder, "AGENTS.md").touch()
            with self.assertRaisesRegex(ValueError, "private Markdown"):
                docs.markdown("README.md", "dev")

    def test_missing_image_and_fragment(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            for path in docs.PAGES:
                (root / (docs.page_id(path) + ".html")).touch()
            (root / "classUIManager.html").write_text("setMainEditorWindowRender", encoding="utf-8")
            index = root / "index.html"
            index.write_text('<img src="absent.png">', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "absent.png"):
                docs.check_site(root)
            index.write_text('<a href="guide_build.html#gone">Build</a>', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "missing anchor"):
                docs.check_site(root)


if __name__ == "__main__":
    unittest.main()
