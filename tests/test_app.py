import csv
import pathlib
import subprocess
import sys
import tempfile
import unittest

root = pathlib.Path(__file__).resolve().parents[1]
app = root / ("out/BudgetManager.exe" if sys.platform == "win32" else "BudgetManager")


class ConsoleTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.path = pathlib.Path(work.name)

    def play(self, commands, *args, status=0):
        proc = subprocess.run([str(app), *args], input=commands, text=True,
                              cwd=self.path, capture_output=True, timeout=15)
        self.assertEqual(proc.returncode, status, proc.stderr + proc.stdout[-500:])
        self.assertNotIn("runtime error", proc.stderr)
        return proc.stdout

    def test_payroll_rounding_and_new_year(self):
        self.play("Cafe\nm\n2025\n12\n3\nSam\nCook\n10.01\n1.5\ny\n\n4\nRent\nSpace\n100\n2\ny\n\ne\n")
        for year, expected in [(2025, "115.02"), (2026, "100.00"), (2027, "0.00")]:
            view = self.play(f"m\n{year}\n1\n8\n")
            self.assertEqual(view.split("TOTAL ")[-1].split()[1], expected)

    def test_limit_and_cents(self):
        out = self.play("Shop\n5\n0.29\ny\n\n2\nRice\nFood\n0.30\ny\n\ne\n")
        self.assertIn("OVER LIMIT by 0.01", out)

    def test_edit_delete_and_undo(self):
        self.play("Cafe\n1\nTea\nSales\n100\ny\n\n6\n1\ne\nTea\nSales\n121\ny\n\n")
        self.assertIn("121.00", self.play("6\n1\nd\ny\n\n"))
        self.assertNotIn("121.00", self.play("e\n"))
        self.assertIn("121.00", self.play("u\ny\n\n"))

    def test_corruption(self):
        self.play("Cafe\n1\nTea\nSales\n10\ny\n")
        f = self.path / "budget.v2"
        f.write_bytes(b"short")
        self.play("n\n", status=1)
        self.assertEqual(f.read_bytes(), b"short")
        self.assertIn("Cafe", self.play("y\ne\n"))

    def test_legacy_import(self):
        (self.path / "fixed_expenses.txt").write_text("Rent;20.00\n")
        (self.path / "employees.txt").write_text("Sam;Cook;20.00;10\n")
        self.assertIn("440.00", self.play("Cafe\ni\ny\n\n8\n"))

    def test_reject_partial_legacy(self):
        (self.path / "expenses.txt").write_text("Food;Apple;2;2\nFood;Pear;-10;4\n")
        self.assertIn("Cannot import", self.play("Cafe\ni\n"))
        self.assertNotIn("2.00", self.play("8\n").split("TOTAL ")[-1].splitlines()[0])

    def test_export_escaping(self):
        self.play('Cafe <a>\n1\n=1,"2"\nSales\n1\ny\n\n9\n')
        with (self.path / "budget.csv").open(newline="") as f:
            row = next(csv.DictReader(f))
        self.assertEqual(row["Description"], """'=1,"2" """.strip())
        self.assertIn("&lt;a&gt;", (self.path / "budget.html").read_text())

    def test_sandbox(self):
        self.play("9\n", "--demo")
        self.assertFalse((self.path / "budget.v2").exists())

    def test_bad_input_and_cancel(self):
        self.play("Cafe\n1\n" + "x"*900 + "\nTea\nSales\nnan\n1.234\n2\nn\n")
        self.assertIn("No records", self.play("6\n"))

    def test_reset_keeps_fixed(self):
        out = self.play("Cafe\n4\nRent\nSpace\n3\n1\ny\n\n1\nSale\nTea\n9\ny\n\nr\ny\n\n")
        self.assertIn("-3.00", out)


if __name__ == "__main__":
    unittest.main()
