# Budget Manager 3.2

[Portfolio](https://omer-benguigui.impressiveoak17.chatgpt.site/#budget) · [עברית](https://omer-benguigui.impressiveoak17.chatgpt.site/he.html#budget) · [Full video · 2:52](https://omer-benguigui.impressiveoak17.chatgpt.site/budget.html) · [Direct MP4](https://raw.githubusercontent.com/omerbenguigui/Budget-System/main/docs/studio-tour.mp4) · [LinkedIn](https://www.linkedin.com/in/omer-benguigui-04296835a/)

Check monthly income, spending and cash flow, then follow a sale back to the ledger. Set targets, collect debts, schedule costs and calculate overtime and bonuses.

**Business Studio** connects payroll, cash flow forecasts and receipt reconciliation in one financial dashboard. Run either Business Studio app independently or open the same local business in both. MiniMarket and Budget Manager share a local SQLite database. To move a business to another computer, create an encrypted backup and restore it manually on the destination.

[Download Windows x64 ZIP](https://github.com/omerbenguigui/Budget-System/releases/download/v3.2.0/BudgetManager-3.2.0-win64.zip) · [Watch Studio · 2:52](https://omer-benguigui.impressiveoak17.chatgpt.site/budget.html) · [Chapters](docs/studio-tour.md) · [Hebrew subtitles](docs/studio-tour.he.srt) · [Setup and backup](studio/README.md)

[![Full Budget Manager tour · 2:52](https://raw.githubusercontent.com/omerbenguigui/omerbenguigui/main/previews/Budget-System.png?v=full172)](https://omer-benguigui.impressiveoak17.chatgpt.site/budget.html)

Extract the entire ZIP and run **BudgetManagerStudio.exe**. Leave the terminal open while using the local browser window. Register locally and try the sample business. No cloud account or Python installation is required for offline use.

Budget Manager and MiniMarket open different views of the same Studio database under your operating system account. Use the same local login and business in both. Refresh after changes. Each business has its own ledger, inventory, staff permissions and activity log. Cloud backup is optional and manual.

## From receipt to ledger

Run this app alone or open it alongside [the companion app](https://github.com/omerbenguigui/MiniMarket-C-Project). In the sample business, sell an item at Checkout, then open **Sales & loyalty → Ledger** next to the receipt. Review the original sale, cost, refund and value returned to stock together. Select **View receipt** to check the original payment.

When both apps are open, a banner flags new records in the same business. Choose **Review changes** when ready. [Read the two-window guide](studio/README.md#two-windows-one-business).

## Reports and data

[Sample PDF](docs/sample-report.pdf) · [Inventory](docs/inventory.png) · [Receipt breakdown](docs/trace.png) · [Cloud dialog](docs/cloud.png)

![Performance drill-down](docs/performance.png)

In **Performance**, select a metric, then select a month to inspect the ledger. Use **Print / PDF** and choose Save as PDF. In **Inventory**, choose a branch and download its CSV. The sample PDF contains fictional records.

```mermaid
erDiagram
 USERS ||--o{ ROLES : holds
 FIRMS ||--o{ ROLES : grants
 FIRMS ||--o{ SYNC : tracks
 FIRMS {
   integer id PK
   text name
   text doc
   integer version
 }
 SYNC {
   integer firm FK
   text uid
   integer slot
   integer version
 }
```

Each firm stores a versioned JSON document containing stock lots, receipts and ledger entries. For a transfer, open **Cloud** on the source computer, upload the selected business, then choose **Cloud restore** under a local login on the destination. Compare the latest receipt and balances before editing. [Detailed instructions](studio/README.md#moving-to-another-computer).

## Classic C console

The original **BudgetManager.exe** and Visual Studio solution use separate files. Studio does not import those saves. The guide below covers the console edition.

[![Build and test](https://github.com/omerbenguigui/Budget-System/actions/workflows/ci.yml/badge.svg)](https://github.com/omerbenguigui/Budget-System/actions/workflows/ci.yml)

A C11 ledger for a small business. Follow a cafe from its first sale through payroll, rent and a month-end review. Everything runs locally.

**[Windows x64 download](https://github.com/omerbenguigui/Budget-System/releases/latest)** · [Visual Studio source](https://github.com/omerbenguigui/Budget-System/archive/refs/heads/main.zip) · [Classic console demo · 2:08 with music](https://raw.githubusercontent.com/omerbenguigui/Budget-System/main/docs/walkthrough.mp4) · [Transcript](docs/walkthrough.md) · [Hebrew subtitles](docs/walkthrough.he.srt)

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
