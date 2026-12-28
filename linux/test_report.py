import unittest
from unittest.mock import patch
import report_bug


class Reports(unittest.TestCase):
    @patch("report_bug.subprocess.run")
    def test_open_only_fixed_url(self, run):
        run.return_value.returncode = 0
        self.assertTrue(report_bug.open_form())
        self.assertEqual(run.call_args.args[0], ["xdg-open", "https://github.com/Hakagi/Daybreak-Companion/issues/new?template=linux.yml"])
        run.return_value.returncode = 1
        self.assertFalse(report_bug.open_form())
        run.side_effect = FileNotFoundError()
        self.assertFalse(report_bug.open_form())
