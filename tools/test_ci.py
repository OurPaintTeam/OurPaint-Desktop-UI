import unittest

import ci


class PolicyTests(unittest.TestCase):
    def test_only_guide_pr_can_skip_matrix(self):
        for event in ("push", "merge_group"):
            self.assertTrue(ci.needs_build(event, ["README.md"]))
        self.assertFalse(ci.needs_build("pull_request", ["docs/Build.md", "docs/site.css"]))
        for path in (".clang-tidy", "Lib/Actions/ActionTypes.h", "tools/docs.py", ".github/workflows/ci.yml"):
            self.assertTrue(ci.needs_build("pull_request", ["README.md", path]))

    def test_failed_cancelled_skipped_and_missing_are_blocking(self):
        jobs = {key: {"result": "success"} for key in ci.COMMON | ci.MATRIX}
        ci.verify(jobs, "true")
        for value in ("failure", "cancelled", "skipped"):
            with self.assertRaisesRegex(ValueError, "build"):
                ci.verify(dict(jobs, build={"result": value}), "true")
        del jobs["build"]
        with self.assertRaisesRegex(ValueError, "missing"):
            ci.verify(jobs, "true")

    def test_docs_still_require_success(self):
        jobs = {key: {"result": "success"} for key in ci.COMMON}
        jobs.update({key: {"result": "skipped"} for key in ci.MATRIX})
        ci.verify(jobs, "false")
        jobs["documentation"]["result"] = "failure"
        with self.assertRaisesRegex(ValueError, "documentation"):
            ci.verify(jobs, "false")


if __name__ == "__main__":
    unittest.main()
