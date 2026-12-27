# Budget Manager 2.0

[![Build and test](https://github.com/omerbenguigui/Budget-System/actions/workflows/ci.yml/badge.svg)](https://github.com/omerbenguigui/Budget-System/actions/workflows/ci.yml)

A C11 ledger for a small business. Follow a cafe from its first sale through payroll, rent and a month-end review. Everything runs locally.

**[Windows x64 download](https://github.com/omerbenguigui/Budget-System/releases/latest)** · [Visual Studio source](https://github.com/omerbenguigui/Budget-System/archive/refs/heads/main.zip) · [Watch 2:08 with music](https://raw.githubusercontent.com/omerbenguigui/Budget-System/main/docs/walkthrough.mp4) · [Transcript](docs/walkthrough.md) · [Hebrew subtitles](docs/walkthrough.he.srt)

[![Budget Manager tour with sample cafe figures](docs/walkthrough.gif)](https://raw.githubusercontent.com/omerbenguigui/Budget-System/main/docs/walkthrough.mp4)

Download the MP4 for chapter navigation and optional Hebrew subtitles. The preview is silent. Jump to **00:32** for payroll, **01:04** for corrections and **01:28** for the offline report.

## First five minutes

Extract the Windows ZIP into a writable folder. Double-click **Demo.cmd** for a disposable cafe, or **BudgetManager.exe** to create a ledger. Use a separate folder per business. Keep the working folder consistent across sessions.

| Key | What to try |
|---|---|
| M | Choose the year and month before posting entries. |
| 1 / 2 | Add sales and purchases. Group entries with consistent category names. |
| 3 | Record an employee, role, hourly rate and hours for this month. Add another entry for another shift or pay period. |
| 4 | Schedule a monthly expense. The first month counts toward the duration. |
| 5 | Set or replace a monthly spending limit. It covers all costs. |
| 6 | Select a visible record number to edit or delete it. Recurring changes affect the entire series. |
| 7 / 8 | Compare cost shares or review all twelve months in the selected year. |
| 9 | Refresh budget.html and budget.csv for the selected year. |
| U / R | Undo the last save or clear one month. Reset preserves recurring expenses. |
| I / E | Import the original files or exit. Confirmed changes save immediately. |

Use a decimal point and one currency per ledger. A blank field cancels a new entry. The report filter changes visible detail rows only. In spreadsheets, sum **NetImpact** for the balance. Limits contribute zero. Payroll rounds half up to the nearest cent per entry. A rate of 10.01 for 1.50 hours costs 15.02. Recurring expenses appear in future months even when sales have yet to be entered.

## Storage and migration

- Copy the original semicolon files into a fresh working directory. Supported files are `employees.txt`, `expenses.txt`, `fixed_expenses.txt` and `incomes.txt`. Pick the year with **M**, choose the month that should receive the original global payroll, then use **I**. Original fixed expenses cover January through December. Review the count before confirming. Missing files are skipped. A malformed row cancels the import.
- Keep private copies of `budget.v2` and `budget.bak`. They are versioned native binary snapshots with an integrity check. The backup holds one previous save. A damaged primary prompts for recovery if the backup is usable. Keep long-term backups separately. Use CSV for portable analysis across different systems. The lock file coordinates writers and can remain after exit.
- The limit is 4,096 records across years 2000–2199. Amounts support 7 whole digits and 2 fractional digits. Names use up to 48 bytes, categories 32. Files, reports and employee data are unencrypted. The educational model excludes tax rules, multi-user access and bank reconciliation.

## Build and verify

Open **BudgetManager.sln** in Visual Studio 2022 with Desktop development with C++, choose x64 and press Ctrl+F5. The project compiles C11. For Linux use the repository root.

```sh
gcc -std=c11 -Wall -Wextra -pedantic Source.c -o BudgetManager
./BudgetManager --demo
python3 tests/test_app.py
```

The integration suite uses temporary folders and checks rounding, year boundaries, undo, damaged saves, import and export. The Windows test runner expects an MSBuild output directory of `out/`. See [the workflow](.github/workflows/ci.yml).

[More projects by Omer Benguigui](https://github.com/omerbenguigui)
