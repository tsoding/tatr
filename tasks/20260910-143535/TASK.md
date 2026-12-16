# Some sort of lock-file mechanism

- STATUS: OPEN
- PRIORITY: 110
- TAGS: scope,stream

To block tatr commands while others are working. I need to research
how these kind of mechanisms are usually done.

---

We can probably steal some ideas from [sqlite3][1]. It locks database
if you start [`BEGIN EXCLUSIVE;`][2]

[1]: https://sqlite.org/index.html
[2]: https://www.sqlite.org/lang_transaction.html#deferred_immediate_and_exclusive_transactions
