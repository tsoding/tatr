# Some sort of lock-file mechanism

- STATUS: OPEN
- PRIORITY: 110
- TAGS: 

To block tatr commands while others are working. I need to research
how these kind of mechanisms are usually done.

---

We can probably steal some ideas from [sqlite3][1]. It locks database
if you start [`BEGIN EXCLUSIVE;`][2]

---

On a stream we instroduced locking based on [flock(2)][3]. I'm not entirely sure
if I use it correctly or if there is no pitfalls with how I approach it, so
I've put it behind a feature flag. You gotta build it with `./nob -lock` to
enable it.

I'm gonna dogfood this feature for a bit and if everything is okay I'll
eventually just perma enable it.

[1]: https://sqlite.org/index.html
[2]: https://www.sqlite.org/lang_transaction.html#deferred_immediate_and_exclusive_transactions
[3]: https://www.man7.org/linux/man-pages/man2/flock.2.html
