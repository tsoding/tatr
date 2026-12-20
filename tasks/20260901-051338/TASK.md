# Make the grep command configurable for `tatr-ref`

- STATUS: CLOSED
- PRIORITY: 100
- TAGS:

Maybe some sort of a config file in home folder. It must be per user, not per repo. You may need to use https://github.com/tsoding/shlex.h for this.

---

Also put the suffix in there (the default value for the `-s` flag of `tatr-new`)

---

We could maybe even use environment variables instead of config files? Though, for example, git can do both envars and config.

---

We need to research if majority of the common grep utilities have the same order of
arguments as the original `grep`. That is `grep <pattern> <directory>`.

- [x] grep (yes, obviously)
- [x] rg (yes)
- [x] ag (yes)
- [x] ack (yes)
- [x] ugrep (no! the first one!)

---

Remaining work

- [x] Add parameters to `TATR_EDITOR`
- [x] Update docs for `TATR_EDITOR` (include `%files`)
- [x] Create a separate task for configuration file - TASK(20261221-040426)

---

There is something to be said about this entire "Assumed format parameters at the end if none are used".
This creates a very cool dynamic. `TATR_EDITOR='vim'` or `TATR_EDITOR='ag'` is super easy and user-friendly.
But if you need more control, just by using a %-format parameter you confirm that you understand what you are doing.
But what if the user literally meant no format parameters? What is the use case for that?
Grep tools need at least `%pat`, editors need at least one file. What kinda of tool will need none and
just do exactly what you expected them in the context of `tatr ref` and `tatr ls -e`?

I can't think of such use case but I also don't want to make it impossible. If such use case occurs I guess we
may introduce another envar something like `TATR_NO_ASSUMED_CLI` which disables all the assumed format parameters
for even finer control. But until then I don't want to do anything about this as it makes the code even more
complicated.
