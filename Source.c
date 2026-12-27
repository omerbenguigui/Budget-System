#define APP "BUDGET MANAGER  /  2.0"
#define MAGIC "BUDG0200"
#include "console.h"
#define LIMIT 4096
#define STORE "budget.v2"
#define BACKUP "budget.bak"
/* The OS releases the lock even after an unexpected exit. */
static int exclusive(void) {
#ifdef _WIN32
  return CreateFileA(STORE ".lock", GENERIC_READ | GENERIC_WRITE, 0, NULL,
                     OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                     NULL) != INVALID_HANDLE_VALUE;
#else
  int fd = open(STORE ".lock", O_CREAT | O_RDWR, 0600);
  return fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0;
#endif
}
enum { INCOME, EXPENSE, PAYROLL, RECURRING, CAP };
static const char *const names[] = {"Income", "Expense", "Payroll", "Recurring",
                                    "Limit"};
typedef struct {
  int type, first, last;
  char label[49], group[33];
  Money value, hours;
} Entry;
typedef struct {
  char business[49];
  int count;
  Entry items[LIMIT];
} Ledger;
typedef struct {
  Money income, expenses, payroll, fixed, cap, cost, net;
} Summary;
static Ledger book, draft;
static int month;
static int period(int y, int m) { return y * 12 + m - 1; }
static const char *date(int m) {
  static char buf[8][22];
  static unsigned k;
  char *s = buf[k++ % 8];
  snprintf(s, 22, "%04d-%02d", m / 12, m % 12 + 1);
  return s;
}
static int choose_date(void) {
  int y = integer("Year (2000-2199)", 2000, 2199);
  if (y < 0)
    return -1;
  int m = integer("Month (1-12)", 1, 12);
  return m < 0 ? -1 : period(y, m);
}
static int active(const Entry *e, int m) {
  return e->first <= m && m <= e->last;
}
static Money total(const Entry *e) {
  return e->type == PAYROLL ? (e->hours * e->value + 50) / 100 : e->value;
}
static Summary report(int m) {
  Summary s = {0};
  for (int i = 0; i < book.count; i++) {
    Entry *e = &book.items[i];
    if (!active(e, m))
      continue;
    switch (e->type) {
    case INCOME:
      s.income += e->value;
      break;
    case EXPENSE:
      s.expenses += e->value;
      break;
    case PAYROLL:
      s.payroll += total(e);
      break;
    case RECURRING:
      s.fixed += e->value;
      break;
    case CAP:
      s.cap = e->value;
      break;
    }
  }
  s.cost = s.expenses + s.payroll + s.fixed;
  s.net = s.income - s.cost;
  return s;
}
static int valid(const Ledger *l) {
  if (!valid_text(l->business, sizeof l->business) || l->count < 0 ||
      l->count > LIMIT)
    return 0;
  int limits[2400] = {0};
  for (int i = 0; i < l->count; i++) {
    const Entry *e = &l->items[i];
    if (e->type < 0 || e->type > CAP ||
        !valid_text(e->label, sizeof e->label) ||
        !valid_text(e->group, sizeof e->group) || e->value < 0 ||
        e->value > 999999999 || e->first < 24000 || e->last >= 26400 ||
        e->first > e->last || (e->type != RECURRING && e->last != e->first) ||
        e->hours < 0 || e->hours > 74400)
      return 0;
    if (e->type == CAP && limits[e->first - 24000]++)
      return 0;
  }
  return 1;
}
static int commit(void) {
  if (!valid(&draft)) {
    puts("  Invalid data. Nothing changed.");
    return 0;
  }
  if (!demo && (!write_state(BACKUP, &book, sizeof book) ||
                !write_state(STORE, &draft, sizeof draft))) {
    puts("  Save failed. Check folder permissions and free space.");
    return 0;
  }
  book = draft;
  puts(demo ? "  Updated demo only."
            : "  Saved. Previous version in budget.bak.");
  return 1;
}
static void overview(void) {
  Summary s = report(month);
  heading(date(month));
  printf("  %s\n\n", book.business);
  printf(
      "  INCOME             TOTAL COSTS        NET RESULT\n  %-19s%-19s%s\n\n",
      cash(s.income), cash(s.cost), cash(s.net));
  printf("  Expenses %s   Payroll %s   Recurring %s\n", cash(s.expenses),
         cash(s.payroll), cash(s.fixed));
  if (s.income)
    printf("  Net margin %.1f%%\n", 100.0 * (double)s.net / (double)s.income);
  if (s.cap) {
    int n = s.cost >= s.cap ? 24 : (int)(24 * s.cost / s.cap);
    printf("  [");
    for (int j = 0; j < 24; j++)
      putchar(j < n ? '#' : '.');
    printf("]  %s %s\n", s.cost > s.cap ? "OVER LIMIT by" : "Available",
           cash(llabs(s.cap - s.cost)));
  } else
    puts("  No spending limit for this month.");
  printf("  %s\n", line);
}
static void annual(void) {
  heading("YEAR IN REVIEW");
  Money in = 0, out = 0, pay = 0;
  int best = -1;
  Money high = 0;
  puts("  Month           Income         Costs       Payroll           Net");
  for (int m = month / 12 * 12; m < month / 12 * 12 + 12; m++) {
    Summary s = report(m);
    in += s.income;
    out += s.cost;
    pay += s.payroll;
    if ((s.cost || s.income) && (best < 0 || s.net > high)) {
      best = m;
      high = s.net;
    }
    printf("  %s  %13s %13s %13s %13s\n", date(m), cash(s.income), cash(s.cost),
           cash(s.payroll), cash(s.net));
  }
  printf("  %s\n  TOTAL    %13s %13s %13s %13s\n", line, cash(in), cash(out),
         cash(pay), cash(in - out));
  if (best >= 0)
    printf("  Best active month  %s    Net %s\n", date(best), cash(high));
}
static void list_month(void) {
  heading(date(month));
  int n = 0;
  for (int i = 0; i < book.count; i++) {
    Entry *e = &book.items[i];
    if (!active(e, month))
      continue;
    n++;
    printf("  %4d   %-10s %-25s %14s\n", i + 1, names[e->type], e->label,
           cash(total(e)));
    printf("         %s", e->group);
    if (e->type == PAYROLL)
      printf("   %s hours x %s", cash(e->hours), cash(e->value));
    if (e->type == RECURRING)
      printf("   %s through %s", date(e->first), date(e->last));
    puts("");
  }
  if (!n)
    puts("  No records yet.");
}
static void categories(void) {
  heading("COST BREAKDOWN");
  Summary s = report(month);
  if (!s.cost) {
    puts("  No costs this month.");
    return;
  }
  for (int i = 0; i < book.count; i++) {
    Entry *a = &book.items[i];
    if (!active(a, month) || a->type == CAP || a->type == INCOME)
      continue;
    Money v = 0;
    int seen = 0;
    for (int j = 0; j < book.count; j++) {
      Entry *b = &book.items[j];
      if (a->type == b->type && active(b, month) &&
          !strcmp(a->group, b->group)) {
        if (j < i) {
          seen = 1;
          break;
        }
        v += total(b);
      }
    }
    if (!seen)
      printf("  %-10s %-25s %14s   %5.1f%%\n", names[a->type], a->group,
             cash(v), 100.0 * (double)v / (double)s.cost);
  }
}
static void edit(int pos, int type) {
  if (pos == book.count && pos >= LIMIT) {
    puts("  Ledger full.");
    return;
  }
  draft = book;
  Entry *e = &draft.items[pos];
  if (pos == book.count) {
    draft.count++;
    *e = (Entry){.type = type, .first = month, .last = month};
  }
  heading(names[type]);
  puts("  Blank cancels the entry.");
  if (type != CAP) {
    ask(type == PAYROLL  ? "Employee name"
        : type == INCOME ? "Source"
                         : "Description",
        e->label, sizeof e->label);
    if (!*e->label)
      return;
    ask(type == PAYROLL ? "Role" : "Category", e->group, sizeof e->group);
    if (!*e->group)
      return;
  } else {
    strcpy(e->label, "Spending limit");
    strcpy(e->group, "Monthly");
  }
  e->value = amount(type == PAYROLL ? "Hourly rate" : "Amount", 0);
  if (e->value < 0)
    return;
  if (type == PAYROLL) {
    e->hours = amount("Hours (0 to 744)", 1);
    if (e->hours < 0)
      return;
    if (e->hours > 74400) {
      puts("  Hours exceed 744.");
      return;
    }
  }
  if (type == RECURRING) {
    printf("  Starts %s. Editing changes the whole series.\n", date(e->first));
    int n = integer("Months including first", 1, 26400 - e->first);
    if (n < 0)
      return;
    e->last = e->first + n - 1;
  }
  printf("  %s   %s   %s\n", e->label, date(e->first), cash(total(e)));
  if (confirm())
    commit();
}
static void manage(void) {
  list_month();
  if (!book.count) {
    pause_view();
    return;
  }
  int i = integer("Record number (blank to return)", 1, book.count) - 1;
  if (i < 0)
    return;
  Entry *e = &book.items[i];
  if (!active(e, month)) {
    puts("  Select a record shown above.");
    return;
  }
  if (e->type == RECURRING)
    puts("  This affects the full recurring series.");
  char op = key("[E] Edit   [D] Delete   [Enter] Back");
  if (op == 'E')
    edit(i, e->type);
  if (op == 'D' && confirm()) {
    draft = book;
    draft.count--;
    memmove(&draft.items[i], &draft.items[i + 1],
            (size_t)(draft.count - i) * sizeof(Entry));
    memset(&draft.items[draft.count], 0, sizeof(Entry));
    commit();
  }
}
static void reset(void) {
  puts(
      "  Clear this month's one-time records and limit. Recurring costs stay.");
  if (!confirm())
    return;
  draft = book;
  draft.count = 0;
  for (int i = 0; i < book.count; i++)
    if (book.items[i].first != month || book.items[i].type == RECURRING)
      draft.items[draft.count++] = book.items[i];
  memset(&draft.items[draft.count], 0,
         (LIMIT - (size_t)draft.count) * sizeof(Entry));
  commit();
}
#include "report.h"
static void export_year(void) {
  const char *csvname = demo ? "sample-budget.csv" : "budget.csv",
             *web = demo ? "sample-budget.html" : "budget.html";
  int jan = month / 12 * 12;
  char title[96];
  snprintf(title, sizeof title, "%s / %d", book.business, month / 12);
  FILE *f = fopen("budget.html.tmp", "wb");
  if (!f) {
    perror("HTML");
    return;
  }
  page(f, title);
  Summary year = {0};
  Money peak = 1;
  for (int m = jan; m < jan + 12; m++) {
    Summary s = report(m);
    year.income += s.income;
    year.cost += s.cost;
    if (s.cost > peak)
      peak = s.cost;
  }
  fprintf(f,
          "<h2>Income %s &nbsp; / &nbsp; Costs %s &nbsp; / &nbsp; Net "
          "%s</"
          "h2><section><table><tr><th>Period<th>Income<th>Expenses<th>Payroll<"
          "th>Recurring<th>All costs<th>Net<th>Limit",
          cash(year.income), cash(year.cost), cash(year.income - year.cost));
  for (int m = jan; m < jan + 12; m++) {
    Summary s = report(m);
    fprintf(f,
            "<tr><td>%s<td>%s<td>%s<td>%s<td>%s<td><meter max='%lld' "
            "value='%lld'></meter> %s<td class=%s>%s<td class=%s>%s",
            date(m), cash(s.income), cash(s.expenses), cash(s.payroll),
            cash(s.fixed), peak, s.cost, cash(s.cost),
            s.net < 0 ? "bad" : "good", cash(s.net),
            s.cap && s.cost > s.cap ? "bad" : "normal",
            s.cap ? cash(s.cap) : "-");
  }
  fputs("</table></section><h2>Ledger</h2>", f);
  search_box(f);
  fputs("<thead><tr><th>Period<th>Type<th>Description<th>Category / "
        "role<th>Hours<th>Rate<th>Amount</thead><tbody>",
        f);
  FILE *c = fopen("budget.csv.tmp", "wb");
  if (!c) {
    fclose(f);
    remove("budget.html.tmp");
    perror("CSV");
    return;
  }
  fputs("Month,Type,Description,Category,Hours,Rate,Amount,NetImpact\r\n", c);
  for (int m = jan; m < jan + 12; m++)
    for (int i = 0; i < book.count; i++) {
      Entry *e = &book.items[i];
      if (!active(e, m))
        continue;
      const char *h = e->type == PAYROLL ? cash(e->hours) : "",
                 *r = e->type == PAYROLL ? cash(e->value) : "";
      fprintf(f, "<tr><td>%s<td>%s<td>", date(m), names[e->type]);
      html(f, e->label);
      fputs("<td>", f);
      html(f, e->group);
      fprintf(f, "<td>%s<td>%s<td>%s", h, r, cash(total(e)));
      fprintf(c, "%s,%s,", date(m), names[e->type]);
      csv(c, e->label);
      fputc(',', c);
      csv(c, e->group);
      fprintf(c, ",%s,%s,%s,%s\r\n", h, r, cash(total(e)),
              cash(e->type == CAP      ? 0
                   : e->type == INCOME ? total(e)
                                       : -total(e)));
    }
  end_page(f);
  if (finish_file(f, "budget.html.tmp", web))
    printf("  Open %s in your browser.\n", web);
  else
    puts("  HTML export failed.");
  if (finish_file(c, "budget.csv.tmp", csvname))
    printf("  Spreadsheet: %s\n", csvname);
  else
    puts("  CSV export failed.");
}
static int legacy(FILE *f, int type) {
  char buf[512];
  int jan = month / 12 * 12;
  while (fgets(buf, sizeof buf, f)) {
    if (!strchr(buf, '\n') && !feof(f))
      return 0;
    buf[strcspn(buf, "\r\n")] = 0;
    if (!*buf)
      continue;
    if (draft.count == LIMIT)
      return 0;
    char *v[4] = {buf};
    int n = type == RECURRING ? 2 : type == INCOME ? 3 : 4;
    for (int j = 1; j < n; j++) {
      char *p = strchr(v[j - 1], ';');
      if (!p)
        return 0;
      *p = 0;
      v[j] = p + 1;
    }
    Entry *e = &draft.items[draft.count++];
    *e = (Entry){.type = type, .first = month, .last = month};
    const char *label = type == EXPENSE ? v[1] : v[0],
               *group = type == EXPENSE   ? v[0]
                        : type == PAYROLL ? v[1]
                                          : names[type];
    if (strlen(label) >= sizeof e->label || strlen(group) >= sizeof e->group ||
        !decimal(v[type == RECURRING ? 1 : n - 2], &e->value))
      return 0;
    strcpy(e->label, label);
    strcpy(e->group, group);
    if (type == RECURRING) {
      e->first = jan;
      e->last = jan + 11;
    } else if (type == PAYROLL) {
      if (!decimal(v[3], &e->hours))
        return 0;
    } else {
      int m;
      if (!number(v[n - 1], 1, 12, &m))
        return 0;
      e->first = e->last = jan + m - 1;
    }
  }
  return !ferror(f);
}
static void migrate(void) {
  if (book.count || demo) {
    puts("  Import requires an empty real ledger.");
    return;
  }
  const char *files[] = {"incomes.txt", "expenses.txt", "employees.txt",
                         "fixed_expenses.txt"};
  draft = book;
  for (int i = 0; i < 4; i++) {
    FILE *f = fopen(files[i], "r");
    if (!f && errno == ENOENT)
      continue;
    int ok = f && legacy(f, i);
    if (f)
      fclose(f);
    if (!ok) {
      printf("  Cannot import %s. Nothing changed.\n", files[i]);
      return;
    }
  }
  if (!draft.count) {
    puts("  No legacy records found.");
    return;
  }
  printf("  %d records for %d. Payroll in %s only. Fixed costs for all 12 "
         "months.\n",
         draft.count, month / 12, date(month));
  if (confirm())
    commit();
}
static void sample(void) {
  month = period(2026, 3);
  strcpy(book.business, "Cedar Street Cafe");
  for (int i = 0; i < 3; i++) {
    int m = month - 2 + i;
    book.items[book.count++] =
        (Entry){INCOME, m, m, "Counter sales", "Food", 820000 + 90000 * i, 0};
    book.items[book.count++] = (Entry){
        EXPENSE, m, m, "Fresh produce", "Supplies", 235000 + i * 10000, 0};
    book.items[book.count++] =
        (Entry){PAYROLL, m, m, "Avery", "Chef", 2250, 13800 + i * 500};
  }
  book.items[book.count++] =
      (Entry){RECURRING, month - 2, month + 9, "Rent", "Space", 145000, 0};
  book.items[book.count++] =
      (Entry){CAP, month, month, "Spending limit", "Monthly", 800000, 0};
}
int main(int argc, char **argv) {
  setup();
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  month = t ? period(t->tm_year + 1900, t->tm_mon + 1) : period(2026, 1);
  if (argc == 2 && !strcmp(argv[1], "--demo"))
    demo = 1;
  else if (argc != 1) {
    puts("Usage: BudgetManager [--demo]");
    return 1;
  }
  if (demo)
    sample();
  else {
    if (!exclusive()) {
      puts("Ledger already open or directory is read-only.");
      return 1;
    }
    int state = read_state(STORE, &book, sizeof book);
    if (state < 0 || (state && !valid(&book))) {
      puts("  Damaged or incompatible ledger. Restore budget.bak?");
      if (read_state(BACKUP, &draft, sizeof draft) != 1 || !valid(&draft) ||
          !confirm() || !write_state(STORE, &draft, sizeof draft))
        return 1;
      book = draft;
    } else if (!state) {
      heading("WELCOME");
      puts("  Create a local business ledger. Use --demo for a sample.");
      ask("Business name", book.business, sizeof book.business);
      if (!*book.business)
        return 0;
      if (!write_state(STORE, &book, sizeof book)) {
        perror("Cannot create ledger");
        return 1;
      }
    }
  }
  for (;;) {
    overview();
    puts("  [1] Income         [2] Expense        [3] Payroll\n  [4] Recurring "
         "     [5] Spending limit [6] Records / edit\n  [7] Cost split     [8] "
         "Annual report  [9] Export HTML + CSV\n  [M] Month / year   [I] "
         "Legacy import  [U] Undo last save\n  [R] Reset month    [E] Exit");
    char op = key("Choose");
    if (op >= '1' && op <= '5') {
      int type = op - '1', pos = book.count;
      if (type == CAP)
        for (int i = 0; i < book.count; i++)
          if (book.items[i].type == CAP && book.items[i].first == month)
            pos = i;
      edit(pos, type);
    } else
      switch (op) {
      case '6':
        manage();
        break;
      case '7':
        categories();
        break;
      case '8':
        annual();
        break;
      case '9':
        export_year();
        break;
      case 'M': {
        int m = choose_date();
        if (m >= 0)
          month = m;
        continue;
      }
      case 'I':
        migrate();
        break;
      case 'R':
        reset();
        break;
      case 'U':
        if (demo || read_state(BACKUP, &draft, sizeof draft) != 1 ||
            !valid(&draft))
          puts("  No valid backup.");
        else {
          puts("  Restore previous ledger?");
          if (confirm())
            commit();
        }
        break;
      case 'E':
        return 0;
      default:
        puts("  Choose a listed key.");
      }
    pause_view();
  }
}
